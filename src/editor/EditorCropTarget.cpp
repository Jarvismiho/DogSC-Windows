#include "EditorCropTarget.h"

namespace dogsc {
EditorCropTarget EditorCropTarget::at(const RecorderProject &project, double time,
                                      const QString &selection) {
    const auto &sequence = project.timeline.sourceSequence.segments;
    if (!sequence || sequence->isEmpty())
        return {};
    EditorCropTarget target;
    double start = 0;
    for (const auto &s : *sequence) {
        const double end = start + s.sourceDuration / s.playbackRate;
        const bool selected = s.id == selection;
        if (selected || time >= start || target.segmentId.isEmpty())
            target = {s.sourceId, s.id, start, end, s.crop.has_value() || s.isExternalMedia(),
                      s.isExternalMedia()};
        if (selected)
            break;
        start = end;
    }
    return target;
}
NormalizedCrop EditorCropTarget::current(const RecorderProject &p) const {
    if (onlySegment && p.timeline.sourceSequence.segments)
        for (const auto &s : *p.timeline.sourceSequence.segments)
            if (s.id == segmentId)
                return p.resolvedCrop(s);
    if (const auto *source = p.findAdditionalSource(sourceId))
        return source->crop.clamped();
    return p.canvas.crop.clamped();
}
void EditorCropTarget::apply(RecorderProject &p, NormalizedCrop crop) const {
    crop = crop.clamped();
    if (!segmentId.isEmpty() && p.timeline.sourceSequence.segments) {
        for (auto &s : *p.timeline.sourceSequence.segments) {
            if (s.id != segmentId)
                continue;
            if (onlySegment) {
                s.crop = crop;
                return;
            }
            s.crop.reset();
            break;
        }
    }
    if (sourceId.isEmpty() || sourceId == QLatin1String(kPrimaryRecordingSourceId))
        p.canvas.crop = crop;
    else
        for (auto &source : p.additionalSources)
            if (source.id == sourceId) {
                source.crop = crop;
                break;
            }
}
} // namespace dogsc
