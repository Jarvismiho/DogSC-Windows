#include "ProjectAppearance.h"
#include "ProjectStore.h"
#include "core/PortableMotion.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>

namespace dogsc::ProjectAppearance {
namespace {
const QString filename = QStringLiteral("dogsc-windows-appearance-v1.json");
constexpr qint64 maxBytes = 8 * 1024 * 1024;
struct Lane {
    QString name;
    QString pathKey;
    QStringList fields;
};
const QStringList subtitleFields{"position", "strokeWidth", "strokeColor", "backgroundColor"};
const QList<Lane> lanes{
    {"animationClips", "sourcePath", {"templateKind", "title", "subtitle", "badgeText", "rotationDegrees",
        "accentColor", "backgroundColor", "textColor", "backgroundOpacity", "enterDuration",
        "exitDuration", "aboveCamera"}},
    {"stickerClips", "relativePath", {"titleSpec"}},
    {"videoClips", "sourcePath", {"rotationDegrees", "aboveCamera", "cornerRadius", "isMuted"}},
    {"subtitleCues", {}, subtitleFields},
};

QByteArray localBytes(const RecordingSession &session, const QString &relative) {
    const auto resolved = ProjectStore::resolve(relative, session);
    if (resolved.isEmpty())
        return {};
    QFile file(resolved);
    if (!file.open(QIODevice::ReadOnly) || file.size() > maxBytes)
        return {};
    return file.read(maxBytes);
}

void writeFile(const QString &path, const QByteArray &data) {
    if (QFileInfo(path).isSymLink())
        throw std::runtime_error("工程附加文件不能是快捷链接");
    QSaveFile dest(path);
    dest.setDirectWriteFallback(false);
    if (!dest.open(QIODevice::WriteOnly) || dest.write(data) != data.size() || !dest.commit())
        throw std::runtime_error("无法保存工程附加文件");
}

// macOS loads HTML from a package-relative path. Use immutable, content-named files
// so an edit cannot replace the document referenced by an earlier undo state.
void exportHtml(QJsonObject &clip, const RecordingSession &session) {
    const bool authored = clip.value("templateKind") == "customHtml";
    const auto pathHint = clip.value("sourcePath").toString();
    if (!authored && !pathHint.isEmpty() && !pathHint.startsWith("motion-"))
        return;
    const auto html = authored ? clip.value("htmlSource").toString().toUtf8()
                               : PortableMotion::templateDocument(AnimationClip::decode(clip)).toUtf8();
    if (html.trimmed().isEmpty())
        return;
    if (html.size() > maxBytes)
        throw std::runtime_error("单个 HTML 动效超过 8 MB，无法写入跨平台工程");
    const auto source = clip["sourcePath"].toString();
    if (!source.isEmpty() && localBytes(session, source) == html)
        return;
    const QString name = "motion-" + QString::fromLatin1(
        QCryptographicHash::hash(html, QCryptographicHash::Sha256).toHex()) + ".html";
    const QString path = session.recordingPath(name);
    if (!QFileInfo::exists(path))
        writeFile(path, html);
    else if (localBytes(session, name) != html)
        throw std::runtime_error("动效资源发生冲突，请保留当前工程副本");
    clip["sourcePath"] = name;
}

QString identity(const QJsonObject &doc) {
    return doc["createdAt"].toString().left(19) + "|" +
           doc["media"].toObject()["screen"].toObject()["relativePath"].toString();
}
} // namespace

QJsonObject prepare(QJsonObject document, const RecordingSession &session) {
    auto timeline = document["timeline"].toObject();
    QJsonObject styles;
    for (const auto &lane : lanes) {
        auto clips = timeline.value(lane.name).toArray();
        QJsonObject entries;
        for (int i = 0; i < clips.size(); ++i) {
            auto clip = clips.at(i).toObject();
            if (lane.name == "animationClips") {
                exportHtml(clip, session);
                clips[i] = clip;
            }
            const auto fields = lane.name == "subtitleCues" ? clip.value("styleOverride").toObject() : clip;
            QJsonObject extra;
            for (const auto &key : lane.fields)
                if (fields.contains(key))
                    extra.insert(key, fields.value(key));
            if (extra.isEmpty())
                continue;
            entries.insert(clip.value("id").toString().toUpper(),
                           QJsonObject{{"source", clip.value(lane.pathKey).toString()},
                                       {"face", clip.value("titleCard").toObject().value("face")},
                                       {"values", extra}});
        }
        if (!entries.isEmpty())
            styles.insert(lane.name, entries);
        if (lane.name == "animationClips" && !clips.isEmpty())
            timeline.insert(lane.name, clips);
    }
    // Swift 0.4.3 stores the name and range but has no marker status field.
    QJsonObject markerStates;
    for (const auto &value : document.value("recordingMarkers").toArray()) {
        const auto marker = value.toObject();
        const auto kind = marker.value("kind").toString();
        if (kind == "note" || kind == "done")
            markerStates.insert(marker.value("id").toString().toUpper(), kind);
    }
    if (!markerStates.isEmpty())
        styles.insert("markerStates", markerStates);
    const auto subtitle = timeline.value("subtitleStyle").toObject();
    QJsonObject global;
    for (const auto &field : subtitleFields)
        if (subtitle.contains(field))
            global.insert(field, subtitle.value(field));
    if (!global.isEmpty())
        styles.insert("subtitleStyle", global);
    document.insert("timeline", timeline);
    const auto dest = session.recordingPath(filename);
    if (!styles.isEmpty() || QFileInfo::exists(dest)) {
        const QJsonObject data{{"project", identity(document)}, {"styles", styles}};
        const auto bytes = QJsonDocument(data).toJson(QJsonDocument::Compact);
        if (bytes.size() <= maxBytes && bytes != localBytes(session, filename))
            writeFile(dest, bytes);
    }
    return document;
}

QJsonObject restore(QJsonObject document, const RecordingSession &session) {
    const auto data = QJsonDocument::fromJson(localBytes(session, filename)).object();
    const auto styles = data["project"].toString() == identity(document)
                            ? data["styles"].toObject() : QJsonObject{};
    auto timeline = document["timeline"].toObject();
    for (const auto &lane : lanes) {
        const auto entries = styles.value(lane.name).toObject();
        auto clips = timeline.value(lane.name).toArray();
        if (clips.isEmpty() || (entries.isEmpty() && lane.name != "animationClips"))
            continue;
        for (int i = 0; i < clips.size(); ++i) {
            auto clip = clips.at(i).toObject();
            const auto source = clip.value(lane.pathKey).toString();
            const auto entry = entries.value(clip.value("id").toString().toUpper()).toObject();
            if (lane.name == "animationClips" && clip.value("htmlSource").toString().isEmpty() &&
                (source.endsWith(".html", Qt::CaseInsensitive) || source.endsWith(".dmhtml", Qt::CaseInsensitive))) {
                const auto bytes = localBytes(session, source);
                if (!bytes.isEmpty())
                    clip["htmlSource"] = QString::fromUtf8(bytes);
            }
            if (!entry.isEmpty() && entry["source"].toString() == source) {
                const auto extra = entry["values"].toObject();
                const bool subtitle = lane.name == "subtitleCues";
                auto fields = subtitle ? clip.value("styleOverride").toObject() : clip;
                for (const auto &key : lane.fields) {
                    if (fields.contains(key) || !extra.contains(key))
                        continue;
                    if (key == "titleSpec") {
                        const auto card = clip.value("titleCard").toObject();
                        if (card.isEmpty() || entry["face"] != card["face"])
                            continue;
                        auto spec = extra[key].toObject();
                        spec["text"] = card["text"];
                        spec["textColor"] = card["ink"];
                        fields.insert(key, spec);
                    } else if (!subtitle || !fields.isEmpty()) {
                        fields.insert(key, extra[key]);
                    }
                }
                if (!subtitle)
                    clip = fields;
                else if (!fields.isEmpty())
                    clip["styleOverride"] = fields;
            }
            if (lane.name == "animationClips" && clip.contains("templateKind") &&
                clip.value("templateKind") != "customHtml" &&
                clip.value("htmlSource").toString().contains("name=\"dogsc-template\""))
                clip.remove("htmlSource");
            clips[i] = clip;
        }
        timeline.insert(lane.name, clips);
    }
    const auto markerStates = styles.value("markerStates").toObject();
    if (!markerStates.isEmpty()) {
        auto markers = document.value("recordingMarkers").toArray();
        for (qsizetype i = 0; i < markers.size(); ++i) {
            auto marker = markers.at(i).toObject();
            const auto id = marker.value("id").toString().toUpper();
            if (!marker.contains("kind") && !marker.contains("noteState") &&
                !marker.contains("status") && markerStates.contains(id)) {
                marker["kind"] = markerStates.value(id);
                markers[i] = marker;
            }
        }
        document.insert("recordingMarkers", markers);
    }
    auto subtitle = timeline.value("subtitleStyle").toObject();
    const auto global = styles.value("subtitleStyle").toObject();
    if (!subtitle.isEmpty() && !global.isEmpty()) {
        for (const auto &field : subtitleFields)
            if (!subtitle.contains(field) && global.contains(field))
                subtitle.insert(field, global.value(field));
        timeline.insert("subtitleStyle", subtitle);
    }
    document.insert("timeline", timeline);
    return document;
}
} // namespace dogsc::ProjectAppearance
