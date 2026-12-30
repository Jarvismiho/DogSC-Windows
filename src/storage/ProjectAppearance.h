#pragma once
#include <QJsonObject>

namespace dogsc {
struct RecordingSession;

// Windows-specific styling is optional. A package must remain readable without it.
namespace ProjectAppearance {
QJsonObject prepare(QJsonObject document, const RecordingSession &session);
QJsonObject restore(QJsonObject document, const RecordingSession &session);
}
} // namespace dogsc
