// RecorderCore MediaFolderIndex: Swift encodes [UUID: UUID] as alternating keys and values.
#include "ProjectTimeline.h"
#include "JsonContract.h"
#include <QDateTime>

namespace dogsc {
namespace {
using namespace json;
const QStringList kinds{"video", "audio", "image", "animation"};
}

ProjectMediaAsset ProjectMediaAsset::decode(const QJsonObject &o) {
    ProjectMediaAsset a;
    a.id = uuid(o, "id");
    a.name = string(o, "name");
    a.relativePath = requiredString(o, present(o, "path") ? "path" : "relativePath");
    a.kind = enumeration(o, "kind", kinds, Kind::video);
    a.duration = std::max(number(o, "duration", 0), 0.0);
    a.width = int(std::max<qint64>(integer(o, "width", 0), 0));
    a.height = int(std::max<qint64>(integer(o, "height", 0), 0));
    a.importedAt = string(o, "importedAt");
    const auto legacyFolder = string(o, "folderId").trimmed();
    if (!legacyFolder.isEmpty())
        a.folderId = legacyFolder;
    return a;
}

QJsonObject ProjectMediaAsset::encode() const {
    QJsonObject o{{"id", id}, {"name", name}, {"path", relativePath}, {"kind", label(kind, kinds)},
                  {"importedAt", importedAt.isEmpty() ? QStringLiteral("1970-01-01T00:00:00Z")
                                                      : importedAt},
                  {"duration", duration}};
    if (width > 0)
        o["width"] = width;
    if (height > 0)
        o["height"] = height;
    return o;
}

MediaFolder MediaFolder::decode(const QJsonObject &o) {
    MediaFolder f;
    if (present(o, "id"))
        f.id = uuid(o, "id");
    f.name = string(o, "name").trimmed();
    f.generatedKind = string(o, "generatedKind");
    return f;
}
QJsonObject MediaFolder::encode() const {
    QJsonObject o{{"id", id}, {"name", name}};
    if (!generatedKind.isEmpty())
        o["generatedKind"] = generatedKind;
    return o;
}

void ProjectTimeline::decodeMediaLibrary(const QJsonObject &o) {
    const bool legacy = o.value("mediaFolders").isArray();
    const auto index = legacy ? QJsonObject{} : object(o, "mediaFolders");
    const auto folders = legacy ? array(o, "mediaFolders") : array(index, "folders");
    for (const auto &item : folders) {
        if (!item.isObject())
            fail("mediaFolders");
        mediaFolders.append(MediaFolder::decode(item.toObject()));
    }
    const auto pairs = array(index, "membership");
    if (pairs.size() % 2)
        fail("membership");
    QHash<QString, QString> membership;
    for (qsizetype i = 0; i < pairs.size(); i += 2)
        membership.insert(uuid({{"id", pairs[i]}}, "id"), uuid({{"id", pairs[i + 1]}}, "id"));
    for (const auto &item : array(o, "mediaAssets")) {
        if (!item.isObject())
            fail("mediaAssets");
        auto asset = ProjectMediaAsset::decode(item.toObject());
        if (auto it = membership.constFind(asset.id); it != membership.cend())
            asset.folderId = it.value();
        mediaAssets.append(std::move(asset));
    }
}

void ProjectTimeline::encodeMediaLibrary(QJsonObject &o) const {
    QJsonArray folders, membership, assets;
    for (const auto &folder : mediaFolders)
        folders.append(folder.encode());
    for (const auto &asset : mediaAssets) {
        assets.append(asset.encode());
        if (asset.folderId && !asset.folderId->isEmpty()) {
            membership.append(asset.id);
            membership.append(*asset.folderId);
        }
    }
    if (!folders.isEmpty() || !membership.isEmpty())
        o["mediaFolders"] = QJsonObject{{"folders", folders}, {"membership", membership}};
    if (!assets.isEmpty())
        o["mediaAssets"] = assets;
}
} // namespace dogsc
