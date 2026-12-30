#pragma once
#include "core/ProjectTimeline.h"

namespace dogsc {
// The scene reads crop from the live project. A crop never changes decoded media
// or the time mapping, so it must not invalidate an otherwise ready transport.
inline bool sameMediaSequence(const SourceSequence &a, const SourceSequence &b) {
    if (!a.segments || !b.segments)
        return !a.segments && !b.segments;
    if (a.segments->size() != b.segments->size())
        return false;
    if (a.segments->constData() == b.segments->constData())
        return true;
    for (qsizetype i = 0; i < a.segments->size(); ++i) {
        auto segment = a.segments->at(i);
        const auto &other = b.segments->at(i);
        segment.crop = other.crop;
        if (segment != other)
            return false;
    }
    return true;
}
} // namespace dogsc
