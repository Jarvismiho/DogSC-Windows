#pragma once
#include "editor/EditorExport.h"
#include <atomic>
#include <functional>

namespace dogsc::SpeechInput {
struct Result {
    QVector<SubtitleCue> cues;
    QString error;
};
using Recognizer = std::function<QVector<SubtitleCue>(const QString &audio, QString *error)>;

// The recognizer is only given an audio-only render of the edited program.
Result run(const EditorExportRequest &, const Recognizer &, const std::atomic_bool &cancelled);
QByteArray identity(const RecorderProject &, quint64 generation);
} // namespace dogsc::SpeechInput
