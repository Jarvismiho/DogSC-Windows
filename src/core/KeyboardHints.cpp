// Privacy-first keyboard hints model, timeline edits, and frame evaluation.
// Copyright (c) 2026 神烦老狗. MIT; see LICENSE.
#include "KeyboardHints.h"
#include <QJsonValue>
#include <QJsonArray>
#include <algorithm>
#include <cmath>

namespace dogsc {
namespace {

double clampFinite(double v, double lo, double hi, double fallback) {
    return std::isfinite(v) ? std::clamp(v, lo, hi) : fallback;
}

double smoothEase(double t) {
    const double u = std::clamp(t, 0.0, 1.0);
    return u * u * (3.0 - 2.0 * u);
}

KeyboardActivity activityFromPointerEvent(const PointerEvent &ev) {
    if (ev.kind == QLatin1String("key_typing"))
        return KeyboardActivity::typing();
    if (ev.kind == QLatin1String("key_shortcut") && !ev.keyboardShortcut.trimmed().isEmpty())
        return KeyboardActivity::fromShortcut(ev.keyboardShortcut);
    return {};
}

} // namespace

namespace {
// Mac event files carry a closed set of actions. Never serialize typed characters.
const QHash<QString, QString> shortcuts{
    {"copy","Ctrl+C"}, {"cut","Ctrl+X"}, {"paste","Ctrl+V"}, {"undo","Ctrl+Z"},
    {"redo","Ctrl+Shift+Z"}, {"selectAll","Ctrl+A"}, {"find","Ctrl+F"}, {"save","Ctrl+S"},
    {"command","Ctrl"}};
}
KeyboardActivity KeyboardActivity::fromProjectName(const QString &name) {
    return name == "typing" ? typing() : fromShortcut(shortcuts.value(name));
}
QString KeyboardActivity::projectName() const {
    if (isTyping())
        return "typing";
    auto key = shortcut;
    key.remove(' ');
    if (key.compare("Ctrl+Y", Qt::CaseInsensitive) == 0)
        return "redo";
    for (auto it = shortcuts.cbegin(); it != shortcuts.cend(); ++it)
        if (key.compare(it.value(), Qt::CaseInsensitive) == 0)
            return it.key();
    return isShortcut() ? "command" : QString{};
}

bool KeyboardHintStyle::isDefault() const {
    return isVisible && std::abs(scale - 1.0) < 1e-4 && std::abs(opacity - 1.0) < 1e-4 &&
           std::abs(backgroundOpacity - defaultBackgroundOpacity) < 1e-4 &&
           std::abs(position.x - 0.96) < 1e-4 && std::abs(position.y - 0.95) < 1e-4;
}

bool KeyboardHintStyle::isValid() const {
    return std::isfinite(scale) && scale >= minScale && scale <= maxScale &&
           std::isfinite(opacity) && opacity >= 0.0 && opacity <= 1.0 &&
           std::isfinite(backgroundOpacity) && backgroundOpacity >= 0.0 &&
           backgroundOpacity <= 1.0 && std::isfinite(position.x) && std::isfinite(position.y);
}

KeyboardHintStyle KeyboardHintStyle::clamped() const {
    KeyboardHintStyle out = *this;
    out.scale = clampFinite(scale, minScale, maxScale, 1.0);
    out.opacity = clampFinite(opacity, 0.0, 1.0, 1.0);
    out.backgroundOpacity = clampFinite(backgroundOpacity, 0.0, 1.0, defaultBackgroundOpacity);
    out.position.x = clampFinite(position.x, 0.0, 1.0, 0.96);
    out.position.y = clampFinite(position.y, 0.0, 1.0, 0.95);
    return out;
}

KeyboardHintStyle KeyboardHintStyle::decode(const QJsonObject &object) {
    KeyboardHintStyle s;
    if (object.contains(QLatin1String("isVisible")))
        s.isVisible = object.value(QLatin1String("isVisible")).toBool(true);
    if (object.contains(QLatin1String("scale")))
        s.scale = object.value(QLatin1String("scale")).toDouble(1.0);
    if (object.contains(QLatin1String("opacity")))
        s.opacity = object.value(QLatin1String("opacity")).toDouble(1.0);
    if (object.contains(QLatin1String("backgroundOpacity")))
        s.backgroundOpacity =
            object.value(QLatin1String("backgroundOpacity")).toDouble(defaultBackgroundOpacity);
    if (object.contains(QLatin1String("position"))) {
        const QJsonObject pos = object.value(QLatin1String("position")).toObject();
        s.position.x = pos.value(QLatin1String("x")).toDouble(0.96);
        s.position.y = pos.value(QLatin1String("y")).toDouble(0.95);
    }
    return s.clamped();
}

QJsonObject KeyboardHintStyle::encode() const {
    const KeyboardHintStyle c = clamped();
    if (c.isDefault())
        return {};
    QJsonObject o;
    o.insert(QStringLiteral("isVisible"), c.isVisible);
    o.insert(QStringLiteral("scale"), c.scale);
    o.insert(QStringLiteral("opacity"), c.opacity);
    o.insert(QStringLiteral("backgroundOpacity"), c.backgroundOpacity);
    o.insert(QStringLiteral("position"),
             QJsonObject{{QStringLiteral("x"), c.position.x}, {QStringLiteral("y"), c.position.y}});
    return o;
}

qint64 KeyboardMarker::makeTick(double sourceTime) {
    if (!std::isfinite(sourceTime) || sourceTime < 0.0)
        return 0;
    return static_cast<qint64>(std::llround(sourceTime * 1'000'000.0));
}

QString KeyboardMarker::makeKey(const QString &segmentId, qint64 tick) {
    return segmentId + QLatin1Char(':') + QString::number(tick);
}

KeyboardHintEdit KeyboardHintEdit::decode(const QJsonObject &object) {
    KeyboardHintEdit e;
    e.hidden = object.value(QLatin1String("hidden")).toBool(false);
    e.muted = object.value(QLatin1String("muted")).toBool(false);
    e.removed = object.value(QLatin1String("removed")).toBool(false);
    e.timingGroup = object.value("timingGroup").toString();
    return e;
}

QJsonObject KeyboardHintEdit::encode() const {
    QJsonObject o{{"hidden", hidden}, {"muted", muted}, {"removed", removed}};
    if (!timingGroup.isEmpty())
        o["timingGroup"] = timingGroup;
    return o;
}

std::optional<std::pair<QString, qint64>> KeyboardHintEdits::parseKey(const QString &markerKey) {
    const int sep = markerKey.lastIndexOf(QLatin1Char(':'));
    if (sep <= 0 || sep + 1 >= markerKey.size())
        return std::nullopt;
    bool ok = false;
    const qint64 tick = markerKey.mid(sep + 1).toLongLong(&ok);
    if (!ok)
        return std::nullopt;
    return std::make_pair(markerKey.left(sep), tick);
}

KeyboardHintEdit KeyboardHintEdits::editFor(const QString &segmentId, qint64 tick) const {
    const auto segIt = segments.constFind(segmentId);
    if (segIt == segments.constEnd())
        return {};
    return segIt->value(tick, KeyboardHintEdit{});
}

KeyboardHintEdit KeyboardHintEdits::editForKey(const QString &markerKey) const {
    const auto parsed = parseKey(markerKey);
    if (!parsed)
        return {};
    return editFor(parsed->first, parsed->second);
}

void KeyboardHintEdits::setEdit(const QString &segmentId, qint64 tick,
                                const KeyboardHintEdit &edit) {
    if (edit.isEmpty()) {
        auto segIt = segments.find(segmentId);
        if (segIt != segments.end()) {
            segIt->remove(tick);
            if (segIt->isEmpty())
                segments.erase(segIt);
        }
    } else {
        segments[segmentId][tick] = edit;
    }
}

void KeyboardHintEdits::setEditByKey(const QString &markerKey, const KeyboardHintEdit &edit) {
    const auto parsed = parseKey(markerKey);
    if (parsed)
        setEdit(parsed->first, parsed->second, edit);
}

bool KeyboardHintEdits::suppressesSound(const QString &segmentId, qint64 tick) const {
    const auto edit = editFor(segmentId, tick);
    if (edit.timingGroup.isEmpty())
        return edit.suppressesSound();
    const auto pieces = parts.value(segmentId).toArray();
    for (const auto &item : pieces) {
        const auto piece = item.toObject();
        if (piece["group"].toString() == edit.timingGroup &&
            KeyboardMarker::makeTick(piece["start"].toDouble()) <= tick &&
            tick < KeyboardMarker::makeTick(piece["end"].toDouble()) &&
            !KeyboardHintEdit::decode(piece["edit"].toObject()).suppressesSound())
            return false;
    }
    return true;
}

QSet<QString> KeyboardHintEdits::silentMarkerKeys() const {
    QSet<QString> ids;
    for (auto segIt = segments.constBegin(); segIt != segments.constEnd(); ++segIt) {
        for (auto tickIt = segIt->constBegin(); tickIt != segIt->constEnd(); ++tickIt) {
            if (suppressesSound(segIt.key(), tickIt.key()))
                ids.insert(KeyboardMarker::makeKey(segIt.key(), tickIt.key()));
        }
    }
    return ids;
}

void KeyboardHintEdits::split(const QString &originalSegmentId, double sourceTime,
                              const QString &rightSegmentId) {
    const auto pieces = parts.take(originalSegmentId).toArray();
    QJsonArray before, after;
    for (const auto &value : pieces) {
        const auto part = value.toObject();
        const double a = part["start"].toDouble(), b = part["end"].toDouble();
        if (a < sourceTime) {
            auto head = part;
            head["end"] = std::min(sourceTime, b);
            before.append(head);
        }
        if (b > sourceTime) {
            auto tail = part;
            tail["start"] = std::max(a, sourceTime);
            after.append(tail);
        }
    }
    if (!before.isEmpty()) parts[originalSegmentId] = before;
    if (!after.isEmpty()) parts[rightSegmentId] = after;
    auto it = segments.find(originalSegmentId);
    if (it == segments.end())
        return;
    const qint64 cut = KeyboardMarker::makeTick(sourceTime);
    QHash<qint64, KeyboardHintEdit> left, right;
    for (auto tickIt = it->constBegin(); tickIt != it->constEnd(); ++tickIt) {
        if (tickIt.key() < cut)
            left.insert(tickIt.key(), tickIt.value());
        else
            right.insert(tickIt.key(), tickIt.value());
    }
    if (left.isEmpty())
        segments.erase(it);
    else
        *it = std::move(left);
    if (!right.isEmpty())
        segments.insert(rightSegmentId, std::move(right));
}

void KeyboardHintEdits::merge(const QString &nextSegmentId, const QString &previousSegmentId) {
    if (nextSegmentId == previousSegmentId)
        return;
    auto previous = parts.value(previousSegmentId).toArray();
    const auto tail = parts.take(nextSegmentId).toArray();
    for (const auto &value : tail) {
        const auto piece = value.toObject();
        bool joined = false;
        for (qsizetype i = 0; i < previous.size(); ++i) {
            auto head = previous.at(i).toObject();
            if (head["id"] != piece["id"] || head["edit"] != piece["edit"] ||
                std::abs(head["end"].toDouble() - piece["start"].toDouble()) >= 1e-7)
                continue;
            head["end"] = piece["end"];
            previous[i] = head;
            joined = true;
            break;
        }
        if (!joined) previous.append(piece);
    }
    if (!previous.isEmpty()) parts[previousSegmentId] = previous;
    auto nextIt = segments.find(nextSegmentId);
    if (nextIt == segments.end())
        return;
    const auto next = segments.take(nextSegmentId);
    auto &prevMap = segments[previousSegmentId];
    for (auto tickIt = next.constBegin(); tickIt != next.constEnd(); ++tickIt)
        prevMap.insert(tickIt.key(), tickIt.value());
}

KeyboardHintEdits KeyboardHintEdits::decode(const QJsonObject &object) {
    KeyboardHintEdits edits;
    edits.parts = object.value("parts").toObject();
    const QJsonObject segs = object.value(QLatin1String("segments")).toObject();
    for (auto segIt = segs.constBegin(); segIt != segs.constEnd(); ++segIt) {
        const QJsonObject tickMap = segIt.value().toObject();
        for (auto tickIt = tickMap.constBegin(); tickIt != tickMap.constEnd(); ++tickIt) {
            bool ok = false;
            const qint64 tick = tickIt.key().toLongLong(&ok);
            if (!ok)
                continue;
            const KeyboardHintEdit e = KeyboardHintEdit::decode(tickIt.value().toObject());
            if (!e.isEmpty())
                edits.segments[segIt.key()][tick] = e;
        }
    }
    return edits;
}

QJsonObject KeyboardHintEdits::encode() const {
    if (isEmpty())
        return {};
    QJsonObject segs;
    QStringList segKeys = segments.keys();
    segKeys.sort();
    for (const QString &segId : segKeys) {
        const auto &tickMap = segments.value(segId);
        if (tickMap.isEmpty())
            continue;
        QVector<qint64> ticks = tickMap.keys().toVector();
        std::sort(ticks.begin(), ticks.end());
        QJsonObject tickObj;
        for (qint64 tick : ticks) {
            const QJsonObject encoded = tickMap.value(tick).encode();
            if (!encoded.isEmpty())
                tickObj.insert(QString::number(tick), encoded);
        }
        if (!tickObj.isEmpty())
            segs.insert(segId, tickObj);
    }
    QJsonObject result{{"segments", segs}};
    if (!parts.isEmpty())
        result["parts"] = parts;
    return result;
}

QVector<KeyboardMarker> buildKeyboardMarkers(const QVector<PointerGroup> &groups) {
    QVector<KeyboardMarker> result;
    for (const auto &group : groups) {
        const qsizetype segStartIdx = result.size();
        const double groupEnd = group.outputStart + group.outputDuration;
        for (const auto &ev : group.events) {
            const KeyboardActivity act = activityFromPointerEvent(ev);
            if (!act.isValid())
                continue;
            if (ev.time < group.outputStart - 1e-6 || ev.time >= groupEnd)
                continue;
            const double hold = act.isTyping() ? 1.25 : 1.05;
            KeyboardMarker marker;
            marker.segmentId = group.segmentId;
            marker.tick = KeyboardMarker::makeTick(group.sourceTime(ev.time));
            marker.activity = act;
            marker.startTime = ev.time;
            marker.endTime = std::min(ev.time + hold, groupEnd);
            if (result.size() > segStartIdx) {
                auto &prev = result.last();
                const bool joins =
                    act.isTyping() && prev.activity.isTyping() && (ev.time - prev.startTime) <= 1.8;
                if (joins) {
                    prev.endTime = ev.time;
                } else {
                    prev.endTime = std::min(prev.endTime, ev.time);
                }
                marker.joinsPrevious = joins;
            }
            result.push_back(std::move(marker));
        }
    }
    return result;
}

std::optional<FrameKeyboardHintScene> evaluateKeyboardHint(const QVector<KeyboardMarker> &markers,
                                                           const KeyboardHintEdits &edits,
                                                           const KeyboardHintStyle &style,
                                                           double outputTime) {
    const KeyboardHintStyle norm = style.clamped();
    if (!norm.isVisible || norm.opacity <= 1e-4 || markers.isEmpty() || !std::isfinite(outputTime))
        return std::nullopt;

    QVector<KeyboardMarker> windows;
    windows.reserve(markers.size());
    for (const auto &m : markers) {
        if (edits.editFor(m.segmentId, m.tick).suppressesPicture())
            continue;
        if (m.endTime <= m.startTime + 1e-4)
            continue;
        if (!windows.isEmpty() && m.joinsPrevious && windows.last().activity.isTyping() &&
            m.activity.isTyping() && std::abs(windows.last().endTime - m.startTime) < 1e-3) {
            windows.last().endTime = m.endTime;
        } else {
            windows.push_back(m);
        }
    }
    return evaluateKeyboardWindows(windows, style, outputTime);
}

std::optional<FrameKeyboardHintScene> evaluateKeyboardWindows(const QVector<KeyboardMarker> &windows,
                                                             const KeyboardHintStyle &style,
                                                             double outputTime) {
    const auto norm = style.clamped();
    if (!norm.isVisible || norm.opacity <= 1e-4 || !std::isfinite(outputTime) || windows.isEmpty())
        return std::nullopt;

    // Binary search for the last window with startTime <= outputTime.
    qsizetype lo = 0, hi = windows.size();
    while (lo < hi) {
        const qsizetype mid = (lo + hi) / 2;
        if (windows[mid].startTime <= outputTime)
            lo = mid + 1;
        else
            hi = mid;
    }
    if (lo == 0)
        return std::nullopt;
    const auto &w = windows[lo - 1];
    if (outputTime >= w.endTime)
        return std::nullopt;

    const double span = std::max(w.endTime - w.startTime, 1e-4);
    const double enter = (outputTime - w.startTime) / std::min(0.39, span * 0.62);
    const double leave = (w.endTime - outputTime) / std::min(0.205, span * 0.32);
    const double eased = std::min(smoothEase(enter), 1.0 - smoothEase(1.0 - leave));
    const double phase = w.activity.isTyping() ? std::fmod(std::max(0.0, outputTime - w.startTime), 1.0) : 0.0;

    FrameKeyboardHintScene scene;
    scene.activity = w.activity;
    scene.visibility = eased;
    scene.typingPhase = phase;
    scene.style = norm;
    return scene;
}

} // namespace dogsc
