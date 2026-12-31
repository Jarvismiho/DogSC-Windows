// Explicit, short-clip transcription using the public FunAudioLLM SenseVoice Space.
// Only the audio-only export goes to the service. Never attach chat credentials.
#include "WindowsSpeechTranscriber.h"
#include "core/SubtitleSrt.h"
#include "platform/windows/MediaAnalyzer.h"
#include <QEventLoop>
#include <QFile>
#include <QHttpMultiPart>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QTimer>

namespace dogsc {
namespace {
QNetworkRequest request(const QString &route) {
    QNetworkRequest req(QUrl("https://funaudiollm-sensevoice.hf.space/gradio_api/" + route));
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::SameOriginRedirectPolicy);
    req.setTransferTimeout(60000);
    return req;
}

// Called only on the transcription worker. Queue heartbeats are not results.
QByteArray receive(QNetworkReply *reply, QString *error) {
    QEventLoop loop;
    QTimer deadline;
    deadline.setSingleShot(true);
    QObject::connect(&deadline, &QTimer::timeout, reply, &QNetworkReply::abort);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    deadline.start(120000);
    if (!reply->isFinished())
        loop.exec();
    if (reply->error() != QNetworkReply::NoError) {
        *error = QStringLiteral("SenseVoice 连接失败：%1").arg(reply->errorString());
        return {};
    }
    return reply->readAll();
}

QVector<SubtitleCue> parseResult(const QByteArray &stream) {
    bool complete = false;
    for (const auto &line : stream.split('\n')) {
        if (line.startsWith("event:"))
            complete = line.mid(6).trimmed() == "complete";
        if (!complete || !line.startsWith("data:"))
            continue;
        const auto result = QJsonDocument::fromJson(line.mid(5)).array();
        if (!result.isEmpty()) {
            // The public demo forces a two-speaker model even on single-voice clips.
            // Keep its timings but don't add guessed identities to the user's text.
            auto cues = SubtitleSrt::parse(result.first().toString());
            static const QRegularExpression speaker(R"(^\s*\[Speaker \d+\]\s*)");
            for (auto &cue : cues)
                cue.text.remove(speaker);
            return cues;
        }
    }
    return {};
}
} // namespace

QVector<SubtitleCue> WindowsSpeechTranscriber::transcribeSenseVoice(const QString &path, QString *error) {
    QString reason;
    if (!error)
        error = &reason;
    error->clear();
    const auto media = MediaAnalyzer::probe(path);
    if (media.video || !media.audio || !(media.assetDuration >= 1 && media.assetDuration <= 30)) {
        *error = QStringLiteral("SenseVoice 公开演示仅支持 1 至 30 秒的短音频。较长工程请使用本地 Whisper 或其他语音服务。");
        return {};
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > 8 * 1024 * 1024) {
        *error = QStringLiteral("无法读取转写音频或文件超过 8 MB。");
        return {};
    }
    QNetworkAccessManager net;
    QHttpMultiPart form(QHttpMultiPart::FormDataType);
    QHttpPart audio;
    audio.setHeader(QNetworkRequest::ContentDispositionHeader, "form-data; name=\"files\"; filename=\"audio.m4a\"");
    audio.setHeader(QNetworkRequest::ContentTypeHeader, "audio/mp4");
    audio.setBodyDevice(&file);
    form.append(audio);
    const auto files = QJsonDocument::fromJson(receive(net.post(request("upload"), &form), error)).array();
    if (!error->isEmpty())
        return {};
    if (files.isEmpty() || files.first().toString().isEmpty()) {
        *error = QStringLiteral("SenseVoice 未接收音频。");
        return {};
    }
    const QJsonObject input{{"path", files.first()}, {"orig_name", "audio.m4a"},
                            {"meta", QJsonObject{{"_type", "gradio.FileData"}}}};
    const QString route = "call/speaker_subtitles";
    auto job = request(route);
    job.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    const auto body = QJsonDocument(QJsonObject{{"data", QJsonArray{input}}}).toJson(QJsonDocument::Compact);
    const auto id = QJsonDocument::fromJson(receive(net.post(job, body), error)).object()["event_id"].toString();
    if (!error->isEmpty())
        return {};
    static const QRegularExpression eventId("^[a-fA-F0-9]{1,64}$");
    if (!eventId.match(id).hasMatch()) {
        *error = QStringLiteral("SenseVoice 未成功创建字幕任务。");
        return {};
    }
    const auto cues = parseResult(receive(net.get(request(route + "/" + id)), error));
    if (error->isEmpty() && cues.isEmpty())
        *error = QStringLiteral("SenseVoice 未返回带时间的字幕，请检查语音或稍后重试。");
    return cues;
}
} // namespace dogsc
