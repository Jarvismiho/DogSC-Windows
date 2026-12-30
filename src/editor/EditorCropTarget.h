#pragma once
#include "core/RecorderProject.h"

namespace dogsc {
// A crop gesture keeps its target even when the playhead moves or the inspector takes focus.
struct EditorCropTarget {
    QString sourceId;
    QString segmentId;
    double start = 0, end = 0;
    bool onlySegment = false;
    bool inserted = false;

    static EditorCropTarget at(const RecorderProject &, double time, const QString &selection);
    NormalizedCrop current(const RecorderProject &) const;
    void apply(RecorderProject &, NormalizedCrop) const;
};
} // namespace dogsc
