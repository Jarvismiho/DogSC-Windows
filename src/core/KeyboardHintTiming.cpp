// Adapted from DogSC RecorderCore/KeyboardHintTiming.swift (MIT).
#include "KeyboardHintTiming.h"
#include <QJsonArray>
#include <QUuid>
#include <algorithm>
#include <cmath>

namespace dogsc {
namespace {
QString uuid() { return QUuid::createUuid().toString(QUuid::WithoutBraces).toUpper(); }
bool contiguous(const PointerGroup &a, const PointerGroup &b) {
    return !a.sourceId.isEmpty() && a.sourceId == b.sourceId &&
           std::abs(a.outputStart + a.outputDuration - b.outputStart) < 1e-7 &&
           std::abs(a.sourceStart + a.outputDuration * a.playbackRate - b.sourceStart) < 1e-7;
}
void appendParts(QVector<KeyboardHintClip> &clips, const PointerGroup &clock, const QString &run,
                 const KeyboardHintEdits &edits) {
    const auto parts = edits.parts.value(clock.segmentId).toArray();
    for (const auto &item : parts) {
        const auto obj = item.toObject();
        KeyboardHintClip clip;
        clip.part = obj["id"].toString();
        clip.key = clip.part + "/" + run;
        clip.group = obj["group"].toString();
        clip.activity = KeyboardActivity::fromProjectName(obj["activity"].toString());
        clip.edit = KeyboardHintEdit::decode(obj["edit"].toObject());
        clip.start = std::max(clock.outputStart, clock.outputTime(obj["start"].toDouble()));
        clip.end = std::min(clock.outputStart + clock.outputDuration, clock.outputTime(obj["end"].toDouble()));
        if (!clip.part.isEmpty() && !clip.edit.removed && clip.activity.isValid() && clip.start < clip.end)
            clips.append(clip);
    }
}
} // namespace

KeyboardHintSnapshot KeyboardHintTiming::resolve(const QVector<PointerGroup> &groups,
                                                  const QVector<KeyboardMarker> &markers,
                                                  const KeyboardHintEdits &edits) const {
    std::lock_guard lock(m_mutex);
    if (m_last && *m_last == edits)
        return m_snapshot;
    KeyboardHintSnapshot result;
    qsizetype mark = 0;
    for (qsizetype first = 0, last; first < groups.size(); first = last + 1) {
        last = first;
        while (last + 1 < groups.size() && contiguous(groups[last], groups[last + 1]))
            ++last;
        const double begin = groups[first].outputStart;
        const double end = groups[last].outputStart + groups[last].outputDuration;
        QVector<KeyboardHintClip> items;
        while (mark < markers.size() && markers[mark].startTime < end) {
            const auto &m = markers[mark++];
            const auto edit = edits.editForKey(m.key());
            if (edit.removed || !edit.timingGroup.isEmpty())
                continue;
            KeyboardHintClip clip;
            clip.key = m.key();
            clip.activity = m.activity;
            clip.edit = edit;
            clip.start = m.startTime;
            clip.end = m.endTime;
            clip.markers.append(m.key());
            while (mark < markers.size() && markers[mark].startTime < end && markers[mark].joinsPrevious &&
                   edits.editForKey(markers[mark].key()) == edit) {
                clip.markers.append(markers[mark].key());
                clip.end = markers[mark++].endTime;
            }
            items.append(clip);
        }
        if (!edits.parts.isEmpty()) {
            for (auto i = first; i <= last; ++i)
                appendParts(items, groups[i], groups[first].segmentId, edits);
            std::stable_sort(items.begin(), items.end(), [](const auto &a, const auto &b) {
                return a.start < b.start;
            });
        }
        const auto base = result.clips.size();
        for (auto &clip : items) {
            if (result.clips.size() > base) {
                auto &prior = result.clips.last();
                if (prior.key == clip.key) {
                    prior.end = clip.end;
                    continue;
                }
                prior.end = std::min(prior.end, clip.start);
            }
            clip.firstClock = first;
            clip.lastClock = last;
            result.clips.append(clip);
        }
        for (auto i = base; i < result.clips.size(); ++i) {
            auto &clip = result.clips[i];
            clip.lower = i > base ? result.clips[i - 1].end : begin;
            clip.upper = i + 1 < result.clips.size() ? result.clips[i + 1].start : end;
            if (clip.edit.suppressesPicture() || clip.start >= clip.end)
                continue;
            if (i > base && !result.windows.isEmpty() && result.windows.last().activity == clip.activity &&
                (clip.activity.isTyping() || (!clip.group.isEmpty() && result.clips[i-1].group == clip.group)) &&
                std::abs(result.windows.last().endTime - clip.start) < 1e-7)
                result.windows.last().endTime = clip.end;
            else
                result.windows.append(KeyboardMarker{{}, 0, clip.activity, clip.start, clip.end});
        }
    }
    m_last = edits;
    m_snapshot = result;
    return result;
}

void KeyboardHintTiming::setEdit(KeyboardHintEdits &edits, const QVector<PointerGroup> &groups,
                                  const KeyboardHintClip &clip, const KeyboardHintEdit &edit) {
    if (clip.part.isEmpty()) {
        for (const auto &key : clip.markers)
            edits.setEditByKey(key, edit);
        return;
    }
    for (auto i = clip.firstClock; i <= clip.lastClock; ++i) {
        const auto &segment = groups[i].segmentId;
        auto pieces = edits.parts.value(segment).toArray();
        for (qsizetype j = 0; j < pieces.size(); ++j) {
            auto obj = pieces.at(j).toObject();
            if (obj["id"].toString() != clip.part)
                continue;
            obj["edit"] = edit.encode();
            pieces[j] = obj;
        }
        if (!pieces.isEmpty())
            edits.parts[segment] = pieces;
    }
}

bool KeyboardHintTiming::adjust(KeyboardHintEdits &edits, const QVector<PointerGroup> &groups,
                                 const KeyboardHintClip &clip, double start, double end,
                                 std::optional<double> splitAt) {
    constexpr double minimum = .05;
    if (!std::isfinite(start) || !std::isfinite(end) || start < clip.lower || end > clip.upper ||
        end <= start || end - start + 1e-9 < std::min(minimum, clip.end - clip.start))
        return false;
    if (splitAt) {
        if (!std::isfinite(*splitAt) || start != clip.start || end != clip.end ||
            *splitAt - start < minimum || end - *splitAt < minimum)
            return false;
    } else if (start == clip.start && end == clip.end) {
        return false;
    }
    const auto group = clip.group.isEmpty() ? uuid() : clip.group;
    const auto first = clip.part.isEmpty() ? uuid() : clip.part;
    const auto second = splitAt ? uuid() : QString{};
    for (const auto &key : clip.markers)
        edits.setEditByKey(key, KeyboardHintEdit{false, false, false, group});
    for (auto i = clip.firstClock; i <= clip.lastClock; ++i) {
        const auto &clock = groups[i];
        const auto existing = edits.parts.value(clock.segmentId).toArray();
        QJsonArray parts;
        for (const auto &item : existing)
            if (item.toObject()["id"].toString() != first)
                parts.append(item);
        const auto append = [&](const QString &id, double a, double b) {
            a = std::max(a, clock.outputStart);
            b = std::min(b, clock.outputStart + clock.outputDuration);
            if (a < b)
                parts.append(QJsonObject{{"id",id}, {"group",group}, {"activity",clip.activity.projectName()},
                    {"start",clock.sourceTime(a)}, {"end",clock.sourceTime(b)}, {"edit",clip.edit.encode()}});
        };
        append(first, start, splitAt.value_or(end));
        if (splitAt) append(second, *splitAt, end);
        if (parts.isEmpty()) edits.parts.remove(clock.segmentId);
        else edits.parts[clock.segmentId] = parts;
    }
    return true;
}
} // namespace dogsc
