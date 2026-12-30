// Adapted from DogSC RecorderCore/KeyboardHintTiming.swift (MIT).
#pragma once
#include "KeyboardHints.h"
#include <mutex>

namespace dogsc {
struct KeyboardHintClip {
    QString key, part, group;
    KeyboardActivity activity;
    KeyboardHintEdit edit;
    double start = 0, end = 0, lower = 0, upper = 0;
    qsizetype firstClock = 0, lastClock = 0;
    QStringList markers;
};

struct KeyboardHintSnapshot {
    QVector<KeyboardHintClip> clips;
    QVector<KeyboardMarker> windows;
};

// A prepared pointer track owns the clocks. Changing hint edits rebuilds only
// this snapshot, shared by the timeline, preview and export.
class KeyboardHintTiming {
  public:
    KeyboardHintSnapshot resolve(const QVector<PointerGroup> &groups,
                                 const QVector<KeyboardMarker> &markers,
                                 const KeyboardHintEdits &edits) const;
    static bool adjust(KeyboardHintEdits &edits, const QVector<PointerGroup> &groups,
                       const KeyboardHintClip &clip, double start, double end,
                       std::optional<double> splitAt = std::nullopt);
    static void setEdit(KeyboardHintEdits &edits, const QVector<PointerGroup> &groups,
                        const KeyboardHintClip &clip, const KeyboardHintEdit &edit);
  private:
    mutable std::mutex m_mutex;
    mutable std::optional<KeyboardHintEdits> m_last;
    mutable KeyboardHintSnapshot m_snapshot;
};
} // namespace dogsc
