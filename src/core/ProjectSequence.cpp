// RecordingSegment and InsertedMedia interchange, RecorderCore 0.4.3.
#include "ProjectTimeline.h"
#include "JsonContract.h"
#include <cmath>

namespace dogsc {
namespace {
using namespace json;
Segment decodeSegment(const QJsonObject &o, SceneStyles *styles) {
    Segment s;
    s.id = uuid(o, "id");
    s.sourceStart = requiredNumber(o, "sourceStart");
    s.sourceDuration = requiredNumber(o, "sourceDuration");
    s.playbackRate = number(o, "playbackRate", 1);
    if (!std::isfinite(s.playbackRate) || s.playbackRate <= 0)
        s.playbackRate = 1;
    if (present(o, "sourceID"))
        s.sourceId = uuid(o, "sourceID");
    else if (present(o, "sourceId"))
        s.sourceId = uuid(o, "sourceId");
    if (present(o, "media")) {
        auto media = requiredObject(o, "media");
        s.mediaPath = requiredString(media, "path");
        s.mediaName = requiredString(media, "name");
        s.mediaFileDuration = requiredNumber(media, "fileDuration");
        media.remove("path");
        media.remove("name");
        media.remove("fileDuration");
        s.mediaOptions = media;
    } else {
        // Windows 23–27 kept these values directly on the segment.
        s.mediaPath = string(o, "mediaPath");
        s.mediaName = string(o, "mediaName");
        s.mediaFileDuration = number(o, "mediaFileDuration", 0);
    }
    s.isFreezeFrame = boolean(o, "isFreezeFrame", false);
    if (present(o, "crop"))
        s.crop = decodeCrop(requiredObject(o, "crop"));
    if (styles && present(o, "sceneStyle"))
        styles->insert(s.id, SegmentSceneStyle::decode(requiredObject(o, "sceneStyle")));
    return s;
}
} // namespace

SourceSequence SourceSequence::decode(const QJsonObject &o, SceneStyles *styles) {
    const auto kind = requiredString(o, "kind");
    if (kind == "fullRecording")
        return {};
    if (kind != "edited" || !present(o, "segments"))
        fail("sourceSequence");
    QVector<Segment> result;
    for (const auto &value : array(o, "segments")) {
        if (!value.isObject())
            fail("segments");
        result.push_back(decodeSegment(value.toObject(), styles));
    }
    return {result};
}

QJsonObject SourceSequence::encode() const {
    return encode({});
}

QJsonObject SourceSequence::encode(const SceneStyles &styles) const {
    if (!segments)
        return {{"kind", "fullRecording"}};
    QJsonArray values;
    for (const auto &s : *segments) {
        QJsonObject o{{"id", s.id}, {"sourceStart", s.sourceStart},
                      {"sourceDuration", s.sourceDuration}, {"playbackRate", s.playbackRate}};
        if (!s.sourceId.isEmpty() && s.sourceId != QLatin1String(kPrimaryRecordingSourceId))
            o["sourceID"] = s.sourceId;
        if (s.isExternalMedia()) {
            auto media = s.mediaOptions;
            media["path"] = s.mediaPath;
            media["name"] = s.mediaName;
            media["fileDuration"] = s.mediaFileDuration;
            o["media"] = media;
        }
        if (s.isFreezeFrame)
            o["isFreezeFrame"] = true;
        if (s.crop)
            o["crop"] = encodeCrop(*s.crop);
        if (auto it = styles.constFind(s.id); it != styles.cend())
            o["sceneStyle"] = it->encode();
        values.append(o);
    }
    return {{"kind", "edited"}, {"segments", values}};
}
} // namespace dogsc
