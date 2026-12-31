#include "RecorderProject.h"
#include "JsonContract.h"
#include <QSet>
#include <cmath>
namespace dogsc {
namespace {
using namespace json;
void validateVersion(qint64 version) {
    if (version < minimumProjectVersion)
        throw std::invalid_argument(QString("项目版本 %1 过旧；当前应用最低支持版本 %2。")
                                        .arg(version)
                                        .arg(minimumProjectVersion)
                                        .toStdString());
    if (version > currentProjectVersion)
        throw std::invalid_argument(QString("项目版本 %1 来自更新的应用；当前应用只支持到版本 "
                                            "%2，为避免损坏项目已停止打开或写入。")
                                        .arg(version)
                                        .arg(currentProjectVersion)
                                        .toStdString());
}
void decodeLegacyExportFields(const QJsonObject &o) {
    // These decode-only fields are still type checked before the schema branch,
    // even for supported versions, exactly as in RecorderProject.init(from:).
    if (present(o, "capture")) {
        const auto c = object(o, "capture");
        if (present(c, "exportFrameRate"))
            (void)ExportSettings::decode(
                {{"frameRate", c["exportFrameRate"]}, {"resolution", "原始素材"}});
    }
    if (present(o, "canvas")) {
        const auto c = object(o, "canvas");
        if (present(c, "resolution"))
            (void)ExportSettings::decode({{"frameRate", 60}, {"resolution", c["resolution"]}});
    }
}
} // namespace
MediaReference decodeMediaReference(const QJsonObject &o) {
    MediaReference r;
    r.relativePath = requiredString(o, "relativePath");
    r.startOffset = number(o, "startOffset", 0);
    r.sourceStartTime = number(o, "sourceStartTime", 0);
    r.sourceTimeScale = optionalNumber(o, "sourceTimeScale");
    r.sourceEndTime = optionalNumber(o, "sourceEndTime");
    for (const auto &v : array(o, "syncAnchors")) {
        if (!v.isObject())
            fail("syncAnchors");
        const auto a = v.toObject();
        r.syncAnchors.push_back(
            {requiredNumber(a, "sourceTime"), requiredNumber(a, "offset"), uuid(a, "id")});
    }
    r.normalize();
    return r;
}
QJsonObject encodeMediaReference(const MediaReference &r) {
    QJsonArray anchors;
    for (const auto &a : r.syncAnchors)
        anchors.append(
            QJsonObject{{"id", a.id}, {"sourceTime", a.sourceTime}, {"offset", a.offset}});
    QJsonObject o{{"relativePath", r.relativePath},
                  {"startOffset", r.startOffset},
                  {"sourceStartTime", r.sourceStartTime},
                  {"syncAnchors", anchors}};
    encodeOptional(o, "sourceTimeScale", r.sourceTimeScale);
    encodeOptional(o, "sourceEndTime", r.sourceEndTime);
    return o;
}
MediaManifest decodeMediaManifest(const QJsonObject &o) {
    MediaManifest m;
    m.screen = decodeMediaReference(requiredObject(o, "screen"));
    if (present(o, "camera"))
        m.camera = decodeMediaReference(object(o, "camera"));
    if (present(o, "microphone"))
        m.microphone = decodeMediaReference(object(o, "microphone"));
    if (present(o, "pointerEvents"))
        m.pointerEvents = decodeMediaReference(object(o, "pointerEvents"));
    return m;
}
QJsonObject encodeMediaManifest(const MediaManifest &m) {
    QJsonObject o{{"screen", encodeMediaReference(m.screen)}};
    if (m.camera)
        o["camera"] = encodeMediaReference(*m.camera);
    if (m.microphone)
        o["microphone"] = encodeMediaReference(*m.microphone);
    if (m.pointerEvents)
        o["pointerEvents"] = encodeMediaReference(*m.pointerEvents);
    return o;
}
RecordingSource RecordingSource::decode(const QJsonObject &o) {
    RecordingSource s;
    s.id = uuid(o, "id");
    s.title = string(o, present(o, "name") ? "name" : "title", "导入录屏");
    if (present(o, "capture"))
        s.capture = CaptureConfiguration::decode(object(o, "capture"));
    s.media = decodeMediaManifest(requiredObject(o, "media"));
    if (present(o, "crop"))
        s.crop = decodeCrop(object(o, "crop"));
    if (present(o, "cameraContentCrop"))
        s.cameraContentCrop = decodeCrop(object(o, "cameraContentCrop"));
    if (present(o, "cameraAppearance"))
        s.cameraAppearance = CameraStyle::decode(object(o, "cameraAppearance"));
    if (present(o, "screenAppearance"))
        s.screenAppearance = ScreenCardAppearance::decode(object(o, "screenAppearance"));
    s.colorIndex = int(std::max<qint64>(integer(o, "colorIndex", 0), 0));
    s.duration = std::max(number(o, "duration", 0), 0.0);
    return s;
}
QJsonObject RecordingSource::encode() const {
    QJsonObject o{{"id", id}, {"name", title}, {"capture", capture.encode()},
                  {"media", encodeMediaManifest(media)}, {"crop", encodeCrop(crop)},
                  {"colorIndex", colorIndex}};
    if (cameraContentCrop)
        o["cameraContentCrop"] = encodeCrop(*cameraContentCrop);
    if (cameraAppearance)
        o["cameraAppearance"] = cameraAppearance->encode();
    if (screenAppearance)
        o["screenAppearance"] = screenAppearance->encode();
    if (duration > 0)
        o["duration"] = duration;
    return o;
}
const RecordingSource *RecorderProject::findAdditionalSource(const QString &sourceId) const {
    if (sourceId.isEmpty() || sourceId == QLatin1String(kPrimaryRecordingSourceId))
        return nullptr;
    for (const auto &s : additionalSources)
        if (s.id == sourceId)
            return &s;
    return nullptr;
}
NormalizedCrop RecorderProject::resolvedCrop(const Segment &segment) const {
    if (segment.crop)
        return segment.crop->clamped();
    if (segment.isExternalMedia())
        return {};
    if (const auto *source = findAdditionalSource(segment.sourceId))
        return source->crop.clamped();
    return canvas.crop.clamped();
}

ResolvedProjectScene RecorderProject::resolvedSceneAt(double outputTime, double) const {
    if (!timeline.sourceSequence.segments || timeline.sourceSequence.segments->isEmpty())
        return {*this, 0.0, QString::fromLatin1(kPrimaryRecordingSourceId)};
    const auto &segments = *timeline.sourceSequence.segments;
    const double safeTime = std::isfinite(outputTime) ? std::max(outputTime, 0.0) : 0.0;
    double start = 0, end = 0;
    qsizetype idx = 0;
    for (; idx < segments.size(); ++idx) {
        const auto &s = segments[idx];
        end = start + s.sourceDuration / std::max(s.playbackRate, 1e-6);
        if (safeTime < end - 1e-6 || idx + 1 == segments.size())
            break;
        start = end;
    }
    const auto &current = segments[idx];
    auto styledFor = [&](const Segment &s) {
        RecorderProject copy = *this;
        copy.canvas.crop = resolvedCrop(s);
        if (s.isExternalMedia()) {
            if (s.mediaOptions.contains("screenAppearance")) {
                const auto card = ScreenCardAppearance::decode(s.mediaOptions["screenAppearance"].toObject());
                if (!s.mediaOptions["usesFrameStyle"].toBool() || card != ScreenCardAppearance{})
                    copy.canvas.card() = card;
            }
        } else if (const auto *source = findAdditionalSource(s.sourceId)) {
            if (source->cameraAppearance)
                copy.camera = *source->cameraAppearance;
            if (source->screenAppearance)
                copy.canvas.card() = *source->screenAppearance;
        }
        if (const auto it = timeline.segmentSceneStyles.constFind(s.id);
            it != timeline.segmentSceneStyles.cend())
            it->applyTo(copy.canvas, copy.camera, copy.cursorStyle, copy.motion);
        return copy;
    };

    RecorderProject resolved = styledFor(current);
    double fadeBlack = 0.0;

    // Outgoing half of a dip-to-black transition into the next segment.
    if (idx + 1 < segments.size()) {
        const auto nextIt = timeline.segmentTransitions.constFind(segments[idx + 1].id);
        if (nextIt != timeline.segmentTransitions.cend() &&
            nextIt->kind == SegmentTransitionKind::dipToBlack) {
            const double halfDur = std::max(nextIt->duration * 0.5, 0.025);
            const double remaining = end - safeTime;
            if (remaining >= 0.0 && remaining < halfDur) {
                fadeBlack = std::max(fadeBlack, smoothstepTransition(halfDur - remaining, halfDur));
            }
        }
    }

    // Incoming transition from the previous segment.
    if (idx > 0) {
        const auto &prevSpan = segments[idx - 1];
        const auto &currSpan = segments[idx];
        const RecorderProject prevStyled = styledFor(prevSpan);
        const bool stylesDiffer = prevStyled.canvas != resolved.canvas ||
                                  prevStyled.camera != resolved.camera ||
                                  prevSpan.resolvedSourceId() != currSpan.resolvedSourceId();
        std::optional<SegmentTransition> trans;
        if (const auto it = timeline.segmentTransitions.constFind(currSpan.id);
            it != timeline.segmentTransitions.cend()) {
            trans = *it;
        } else if (stylesDiffer) {
            trans = SegmentTransition{SegmentTransitionKind::smoothSettle, 0.24};
        }
        if (trans) {
            const double elapsed = safeTime - start;
            if (trans->kind == SegmentTransitionKind::smoothSettle && elapsed >= 0.0) {
                const double canvasDur = std::max(trans->duration, 0.05);
                const double cameraDur = canvasDur * 1.5;
                if (elapsed < canvasDur) {
                    resolved.canvas = blendCanvasStyle(prevStyled.canvas, resolved.canvas,
                                                       smoothstepTransition(elapsed, canvasDur));
                }
                if (elapsed < cameraDur) {
                    resolved.camera = blendCameraStyle(prevStyled.camera, resolved.camera,
                                                       smoothstepTransition(elapsed, cameraDur));
                }
            } else if (trans->kind == SegmentTransitionKind::dipToBlack && elapsed >= 0.0) {
                const double halfDur = std::max(trans->duration * 0.5, 0.025);
                if (elapsed < halfDur) {
                    fadeBlack = std::max(fadeBlack, 1.0 - smoothstepTransition(elapsed, halfDur));
                }
            }
        }
    }

    const auto *source = findAdditionalSource(current.sourceId);
    return {std::move(resolved), std::clamp(fadeBlack, 0.0, 1.0), current.resolvedSourceId(),
            current.id, start, source ? source->cameraContentCrop : std::nullopt};
}
RecorderProject RecorderProject::decode(const QJsonObject &o) {
    const qint64 decodedVersion = present(o, "version") ? requiredInteger(o, "version") : 1;
    validateVersion(decodedVersion);
    decodeLegacyExportFields(o);
    RecorderProject p;
    p.title = string(o, "title", "未命名录制");
    if (present(o, "createdAt")) {
        const auto text = requiredString(o, "createdAt");
        p.createdAt = QDateTime::fromString(text, Qt::ISODate);
        if (!p.createdAt.isValid() || p.createdAt.timeSpec() == Qt::LocalTime)
            fail("createdAt");
        p.createdAt = p.createdAt.toUTC();
    }
    if (present(o, "capture"))
        p.capture = CaptureConfiguration::decode(object(o, "capture"));
    // Swift container.contains(canvas) distinguishes an explicit null from a missing field.
    if (o.contains("canvas"))
        p.canvas = CanvasStyle::decode(requiredObject(o, "canvas"));
    if (present(o, "camera"))
        p.camera = CameraStyle::decode(object(o, "camera"));
    if (present(o, "audio"))
        p.audio = AudioStyle::decode(object(o, "audio"));
    if (present(o, "motion"))
        p.motion = MotionStyle::decode(object(o, "motion"));
    if (present(o, "openingSequence"))
        p.openingSequence = OpeningSequence::decode(object(o, "openingSequence"));
    if (present(o, "cursorStyle"))
        p.cursorStyle = CursorStyle::decode(object(o, "cursorStyle"));
    p.exportSettings = ExportSettings::decode(requiredObject(o, "exportSettings"));
    const auto timeline = requiredObject(o, "timeline");
    p.timeline = ProjectTimeline::decode(timeline);
    if (present(timeline, "keyboardHintStyle"))
        p.canvas.keyboardHints = KeyboardHintStyle::decode(object(timeline, "keyboardHintStyle"));
    p.canvas.keyboardHints.isVisible =
        boolean(timeline, "showsKeyboardHints", p.canvas.keyboardHints.isVisible);
    if (present(o, "media"))
        p.media = decodeMediaManifest(object(o, "media"));
    QSet<QString> sourceIds{QString::fromLatin1(kPrimaryRecordingSourceId)};
    for (const auto &v : array(o, "additionalSources")) {
        if (!v.isObject())
            fail("additionalSources");
        auto src = RecordingSource::decode(v.toObject());
        if (sourceIds.contains(src.id))
            fail("additionalSources");
        if (decodedVersion < 28 && !src.screenAppearance)
            src.screenAppearance = p.canvas.card();
        sourceIds.insert(src.id);
        p.additionalSources.push_back(std::move(src));
    }
    QSet<QString> markerIds;
    for (const auto &v : array(o, "recordingMarkers")) {
        if (!v.isObject())
            fail("recordingMarkers");
        const auto m = v.toObject();
        RecordingMarker marker{uuid(m, "id"), requiredNumber(m, "sourceTime"),
                               requiredInteger(m, "number"),
                               present(m, "sourceID") ? uuid(m, "sourceID") : QString{},
                               m.value("name").toString(string(m, "label"))};
        marker.duration = std::max(0.0, m.value("duration").toDouble());
        const auto state = m.value("kind").toString(m.value("noteState").toString(m.value("status").toString()));
        if (state == "note" || state == "done")
            marker.kind = state;
        marker.insertedSourceId = m.value("insertedSourceID").toString();
        // Swift's synthesized marker decoder bypasses its convenience initializer.
        if (std::isfinite(marker.sourceTime) && marker.sourceTime >= 0 && marker.number > 0 &&
            !markerIds.contains(marker.id)) {
            markerIds.insert(marker.id);
            p.recordingMarkers.push_back(marker);
        }
    }
    return p;
}
QJsonObject RecorderProject::encode() const {
    validateVersion(version);
    if (!createdAt.isValid())
        fail("createdAt");
    QJsonArray markers;
    for (const auto &m : recordingMarkers) {
        QJsonObject obj{{"id", m.id}, {"sourceTime", m.sourceTime}, {"number", m.number}};
        if (!m.sourceId.isEmpty() && m.sourceId != QLatin1String(kPrimaryRecordingSourceId))
            obj["sourceID"] = m.sourceId;
        if (!m.label.isEmpty())
            obj["label"] = obj["name"] = m.label;
        if (!m.kind.isEmpty())
            obj["kind"] = m.kind;
        if (m.duration > 0)
            obj["duration"] = m.duration;
        if (!m.insertedSourceId.isEmpty())
            obj["insertedSourceID"] = m.insertedSourceId;
        markers.append(obj);
    }
    auto edit = timeline.encode();
    if (!canvas.keyboardHints.isDefault()) {
        edit["showsKeyboardHints"] = canvas.keyboardHints.isVisible;
        edit["keyboardHintStyle"] = canvas.keyboardHints.encode();
    }
    QJsonObject o{{"version", currentProjectVersion},
                  {"title", title},
                  {"createdAt", createdAt.toUTC().toString(Qt::ISODate)},
                  {"capture", capture.encode()},
                  {"canvas", canvas.encode()},
                  {"camera", camera.encode()},
                  {"audio", audio.encode()},
                  {"motion", motion.encode()},
                  {"openingSequence", openingSequence.encode()},
                  {"cursorStyle", cursorStyle.encode()},
                  {"exportSettings", exportSettings.encode()},
                  {"timeline", edit},
                  {"recordingMarkers", markers}};
    if (media)
        o["media"] = encodeMediaManifest(*media);
    if (!additionalSources.isEmpty()) {
        QJsonArray sources;
        for (const auto &s : additionalSources)
            sources.append(s.encode());
        o["additionalSources"] = sources;
    }
    return o;
}
} // namespace dogsc
