#include "SpeechInput.h"
#include "export/VideoExporter.h"
#include "platform/windows/MediaAnalyzer.h"
#include <QCryptographicHash>
#include <QJsonDocument>

namespace dogsc::SpeechInput {
QByteArray identity(const RecorderProject &project, quint64 generation) {
    const auto json = project.encode();
    auto tracks = json.value("timeline").toObject();
    // Captions and visual styling may change while recognition runs.
    for (const auto &key : tracks.keys()) {
        if (key != "sourceSequence" && key != "audioClips" && key != "videoClips" &&
            key != "animationClips" && key != "primarySegmentAudioOverrides" && key != "segmentTransitions")
            tracks.remove(key);
    }
    const QJsonObject audio{{"generation", qint64(generation)}, {"timeline", tracks},
                            {"media", json.value("media")}, {"sources", json.value("additionalSources")},
                            {"audio", json.value("audio")}, {"opening", json.value("openingSequence")}};
    return QCryptographicHash::hash(QJsonDocument(audio).toJson(QJsonDocument::Compact),
                                    QCryptographicHash::Sha256);
}

Result run(const EditorExportRequest &request, const Recognizer &recognize, const std::atomic_bool &cancelled) {
    Result result;
    if (request.outputKind != ExportOutputKind::audio || cancelled.load())
        return {{}, QStringLiteral("已取消音频准备。")};
    try {
        ExportCallbacks callbacks;
        callbacks.cancelled = [&cancelled] { return cancelled.load(); };
        VideoExporter::performExport(request, {}, callbacks);
        const auto file = MediaAnalyzer::probe(request.outputPath);
        if (file.video || !file.audio)
            return {{}, QStringLiteral("未能生成纯音频，已停止转写。")};
        if (!cancelled.load())
            result.cues = recognize(request.outputPath, &result.error);
    } catch (const std::exception &e) {
        result.error = QString::fromUtf8(e.what());
    }
    return result;
}
} // namespace dogsc::SpeechInput
