// Schema 28 interchange and media handoff regression tests.
#include "core/FrameScene.h"
#include "storage/ProjectStore.h"
#include "storage/ProjectAppearance.h"
#include "core/ProjectValidator.h"
#include "core/ProjectEditing.h"
#include "core/ProjectPointerTrack.h"
#include "core/RecorderProject.h"
#include <QJsonDocument>
#include <QPainter>
#include <QtTest>
using namespace dogsc;
namespace {
QString id(int i) {
    return QString("12345678-3456-4567-890A-%1").arg(i, 12, 10, QChar('0'));
}
RecorderProject sample() {
    RecorderProject p;
    p.title = "跨端验收";
    p.createdAt = QDateTime::fromString("2026-10-08T12:34:56Z", Qt::ISODate);
    p.media.emplace();
    p.media->screen.relativePath = "recordings/screen.mp4";
    p.canvas.crop = {.1, .1, .8, .8};
    p.canvas.keyboardHints.scale = 1.3;
    RecordingSource source;
    source.id = id(3);
    source.title = "第二段录屏";
    source.media.screen.relativePath = "Sources/other/screen.mp4";
    source.crop = {.2, .2, .6, .6};
    source.cameraContentCrop = NormalizedCrop{.1, .1, .7, .7};
    source.cameraAppearance = CameraStyle{};
    source.cameraAppearance->size = .23;
    source.screenAppearance = ScreenCardAppearance{};
    source.screenAppearance->borderWidth = 5;
    p.additionalSources.append(source);
    Segment first{id(1), 0, 2, 1}, second{id(2), 1, 1, 1}, third{id(4), 0, 2, 1};
    second.crop = NormalizedCrop{.25, .25, .5, .5};
    third.sourceId = source.id;
    Segment movie{id(5), 2, 2, 1};
    movie.mediaPath = "媒体/插入.mp4";
    movie.mediaName = "插入.mp4";
    movie.mediaFileDuration = 7;
    movie.mediaOptions = {{"markerOriginID", id(5)}, {"usesFrameStyle", true},
                          {"sourceAspectRatio", 1.77}};
    p.timeline.sourceSequence.segments = QVector<Segment>{first, movie, second, third};
    auto style = SegmentSceneStyle::capture(p.canvas, p.camera, p.cursorStyle, p.motion, "圆角");
    style.presetId = id(21);
    style.canvas.cornerRadius = 55;
    p.timeline.segmentSceneStyles.insert(second.id, style);
    p.timeline.keyboardHintEdits.setEdit(first.id, 410000, {false, true, false});
    p.timeline.shotCreationLens = RecordingLens{};
    p.timeline.shotCreationLens->usesDiagonalFocus = true;
    p.timeline.shotCreationLens->depth = .46;
    p.timeline.shotCreationLens->focusDirection = 1;
    p.timeline.shotCreationLens->vignette = .3;
    p.timeline.mediaFolders.append(MediaFolder{id(6), "分组", "video"});
    ProjectMediaAsset asset;
    asset.id = id(7);
    asset.name = movie.mediaName;
    asset.relativePath = movie.mediaPath;
    asset.folderId = id(6);
    p.timeline.mediaAssets.append(asset);
    RecordingMarker marker{id(8), 2.5, 1};
    marker.insertedSourceId = movie.id;
    marker.label = "插入片段标记";
    marker.duration = .75;
    p.recordingMarkers.append(marker);
    SubtitleCue cue;
    cue.id = id(9);
    cue.text = "第一行";
    cue.secondaryText = "Line 1";
    cue.styleOverride = SubtitleStyle{};
    cue.styleOverride->fontFamily = "Arial";
    p.timeline.subtitleCues.append(cue);
    StickerClip sticker;
    sticker.id = id(10);
    sticker.timing = {0., 1.};
    sticker.relativePath = "媒体/标题.png";
    sticker.titleSpec = EditableTitleSpec{};
    sticker.titleSpec->text = "章节一";
    p.timeline.stickerClips.append(sticker);
    AnimationClip animation;
    animation.id = id(11);
    animation.timing = {1., 1.};
    animation.sourcePath = "媒体/动效.html";
    animation.templateKind = AnimationTemplate::customHtml;
    animation.motion = {{"properties", QJsonObject{}}, {"elementEdits", QJsonObject{}},
                        {"artboard", "Main"}};
    p.timeline.animationClips.append(animation);
    VideoClip overlay;
    overlay.id = id(12);
    overlay.sourcePath = movie.mediaPath;
    overlay.timing = {2., 1.};
    overlay.framing = {{"maskShape", "圆形"}, {"cameraMode", "pictureInPicture"}};
    p.timeline.videoClips.append(overlay);
    AudioClip audio;
    audio.id = id(13);
    audio.timing = {1., 2.};
    audio.sourcePath = "媒体/旁白.m4a";
    audio.role = "voiceover";
    p.timeline.audioClips.append(audio);
    return p;
}
void check(const RecorderProject &p) {
    validateProject(p);
    QCOMPARE(p.version, 28);
    QCOMPARE(p.additionalSources.size(), 1);
    QCOMPARE(p.additionalSources[0].title, "第二段录屏");
    QCOMPARE(p.additionalSources[0].cameraContentCrop->width, .7);
    QVERIFY(p.timeline.sourceSequence.segments.has_value());
    const auto &parts = *p.timeline.sourceSequence.segments;
    QCOMPARE(parts.size(), 4);
    QCOMPARE(parts.at(1).mediaName, "插入.mp4");
    QCOMPARE(parts.at(1).mediaOptions["markerOriginID"].toString(), id(5));
    QCOMPARE(p.resolvedSceneAt(1).project.canvas.crop.width, .8);
    QCOMPARE(p.resolvedSceneAt(3).project.canvas.crop.width, 1.);
    QCOMPARE(p.resolvedSceneAt(4.8).project.canvas.crop.width, .5);
    QCOMPARE(p.resolvedSceneAt(4.8).project.canvas.cornerRadius, 55.);
    QCOMPARE(p.resolvedSceneAt(6).project.canvas.crop.width, .6);
    QCOMPARE(p.resolvedSceneAt(6).project.camera.size, .23);
    QCOMPARE(p.resolvedSceneAt(6).project.canvas.borderWidth, 5.);
    QCOMPARE(p.timeline.mediaAssets.size(), 1);
    QCOMPARE(p.timeline.mediaAssets.at(0).folderId.value_or(""), id(6));
    QCOMPARE(p.timeline.mediaFolders[0].generatedKind, "video");
    QCOMPARE(p.timeline.stickerClips[0].titleSpec->text, "章节一");
    QCOMPARE(p.timeline.animationClips[0].motion["artboard"].toString(), "Main");
    QCOMPARE(p.timeline.videoClips[0].framing["maskShape"].toString(), "圆形");
    QCOMPARE(p.timeline.audioClips[0].role, "voiceover");
    QCOMPARE(p.timeline.subtitleCues[0].styleOverride->fontFamily, "Arial");
    QCOMPARE(p.recordingMarkers[0].insertedSourceId, id(5));
    QCOMPARE(p.recordingMarkers[0].label, "插入片段标记");
    QCOMPARE(p.timeline.shotCreationLens->depth, .46);
    QCOMPARE(p.timeline.shotCreationLens->focusDirection, 1.);
    QCOMPARE(p.canvas.keyboardHints.scale, 1.3);
    QVERIFY(p.timeline.keyboardHintEdits.editFor(id(1), 410000).muted);
}
} // namespace

class ProjectInterchangeTests : public QObject {
    Q_OBJECT
  private slots:
    void preservesEditsAndSourceOwnership() {
        const auto encoded = sample().encode();
        const auto timeline = encoded["timeline"].toObject();
        const auto parts = timeline["sourceSequence"].toObject()["segments"].toArray();
        QVERIFY(parts[1].toObject()["media"].isObject());
        QVERIFY(parts[2].toObject()["sceneStyle"].isObject());
        QVERIFY(timeline["mediaFolders"].toObject()["membership"].toArray().size() == 2);
        QVERIFY(timeline["keyboardEdits"].isObject());
        auto project = RecorderProject::decode(encoded);
        check(project);
        project.title = "编辑后";
        check(RecorderProject::decode(project.encode()));
    }
    void olderWindowsDocumentsMigrate() {
        auto json = sample().encode();
        auto tl = json["timeline"].toObject();
        tl["mediaFolders"] = tl["mediaFolders"].toObject()["folders"];
        tl["mediaAssets"] = QJsonArray{QJsonObject{{"id", id(7)}, {"name", "旧分组"},
            {"relativePath", "媒体/插入.mp4"}, {"folderId", id(6)}}};
        tl["sourceSequence"] = QJsonObject{{"kind", "edited"}, {"segments", QJsonArray{
            QJsonObject{{"id", id(1)}, {"sourceDuration", 2}, {"sourceStart", 1},
                        {"mediaPath", "旧视频.mp4"}, {"mediaFileDuration", 4.}}}}};
        json["timeline"] = tl;
        for (int version = 23; version < 28; ++version) {
            json["version"] = version;
            const auto migrated = RecorderProject::decode(json).encode();
            QCOMPARE(migrated["version"].toInt(), 28);
            const auto result = RecorderProject::decode(migrated);
            QCOMPARE(result.timeline.sourceSequence.segments->first().mediaPath, "旧视频.mp4");
            QCOMPARE(result.timeline.mediaAssets.first().folderId.value_or(""), id(6));
        }
        json["version"] = 29;
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, RecorderProject::decode(json));
    }
    void markersSurviveSplittingAndRepeatedFootage() {
        auto p = sample();
        auto &movie = (*p.timeline.sourceSequence.segments)[1];
        movie.mediaOptions.remove("markerOriginID");
        p.timeline = splitPrimarySegment(p.timeline, 2.5, id(99), 5);
        const TimelineMap map(5, p.timeline.sourceSequence.segments);
        QCOMPARE(map.outputPositions(1.5), QVector<double>({1.5, 4.5}));
        QCOMPARE(map.outputPositions(2.5, {}, id(5)), QVector<double>({2.5}));
        QCOMPARE(map.outputPositions(3.25, {}, id(5)), QVector<double>({3.25}));
        QCOMPARE(map.outputPositions(1.5, id(3)), QVector<double>({6.5}));
    }
    void followsTheCorrectPointerStream() {
        Segment a{id(1), 0, 1, 1}, b{id(2), 0, 1, 1};
        b.sourceId = id(3);
        TimelineMap map({{kPrimaryRecordingSourceId, 2.}, {b.sourceId, 2.}}, QVector<Segment>{a,b});
        ProjectPointerTrack track(map, {{.2,{.1,.1},"move"}},
            {{b.sourceId, {{.3, {.9,.9},"move"}, {.4,{}, "key_shortcut", {}, {}, "Ctrl+C"}}}});
        QCOMPARE(track.mappedGroups().size(), 2);
        const auto &second = track.mappedGroups().at(1);
        QVERIFY(!second.events.isEmpty());
        QCOMPARE(second.events.first().location, QPointF(.9,.9));
        QCOMPARE(track.keyboardMarkers().size(), 1);
        QCOMPARE(track.keyboardMarkers().first().segmentId, b.id);
    }
    void keyboardFilesUseOriginalActivityNames() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const RecordingSession session(dir.path());
        ProjectStore::savePointerEvents({{.1,{.5,.5},"key_typing"}, {.2,{.3,.4},"key_shortcut",{},{},"Ctrl+C"}}, session);
        QFile file(session.pointerEventsPath());
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto typing = QJsonDocument::fromJson(file.readLine()).object();
        QCOMPARE(typing["kind"].toString(), "move");
        QCOMPARE(typing["keyboardActivity"].toString(), "typing");
        QVERIFY(!typing.contains("keyboardShortcut"));
        const auto copy = QJsonDocument::fromJson(file.readLine()).object();
        QCOMPARE(copy["keyboardActivity"].toString(), "copy");
        file.close();
        const auto events = ProjectStore::loadPointerEvents(session);
        QCOMPARE(events.size(), 2);
        QCOMPARE(events[0].kind, "key_typing");
        QCOMPARE(events[1].keyboardShortcut, "Ctrl+C");
    }
    void keyboardTimingSurvivesRateTrimAndPrimaryCuts() {
        Segment segment{id(1), 2, 4, 2};
        TimelineMap map(7., QVector<Segment>{segment});
        const QVector<PointerEvent> events{{2.4, {}, "key_typing"}, {3.4, {}, "key_typing"}};
        ProjectPointerTrack track(map, events);
        KeyboardHintEdits edits;
        auto snap = track.keyboardHints(edits);
        QCOMPARE(track.keyboardMarkers().first().tick, 2400000);
        QCOMPARE(snap.clips.size(), 1);
        QCOMPARE(snap.clips.first().markers.size(), 2);
        const auto &groups = track.mappedGroups();
        const auto &initial = snap.clips.first();
        QVERIFY(!KeyboardHintTiming::adjust(edits, groups, initial, initial.start, initial.end, .21));
        QVERIFY(KeyboardHintTiming::adjust(edits, groups, initial, initial.start, initial.end, .5));
        snap = track.keyboardHints(edits);
        QCOMPARE(snap.clips.size(), 2);
        QCOMPARE(snap.windows.size(), 1);
        auto edit = snap.clips.last().edit;
        edit.muted = true;
        KeyboardHintTiming::setEdit(edits, groups, snap.clips.last(), edit);
        QVERIFY(!edits.suppressesSound(id(1), 2400000));
        QVERIFY(edits.suppressesSound(id(1), 3400000));
        snap = track.keyboardHints(edits);
        QVERIFY(KeyboardHintTiming::adjust(edits, groups, snap.clips.last(), .65, 1.5));
        snap = track.keyboardHints(edits);
        QCOMPARE(snap.windows.size(), 2);
        QVERIFY(!evaluateKeyboardWindows(snap.windows, {}, .55));
        QVERIFY(evaluateKeyboardWindows(snap.windows, {}, .85));
        const auto beforeCut = edits;
        edits.split(id(1), 4., id(2));
        Segment left{id(1),2,2,2}, right{id(2),4,2,2};
        ProjectPointerTrack split(TimelineMap(7., QVector<Segment>{left,right}), events);
        snap = split.keyboardHints(edits);
        QCOMPARE(snap.clips.size(), 2);
        QCOMPARE(snap.clips.last().end, 1.5);
        ProjectPointerTrack tail(TimelineMap(7., QVector<Segment>{right}), {});
        QVERIFY(tail.keyboardMarkers().isEmpty());
        const auto retained = tail.keyboardHints(edits);
        QCOMPARE(retained.windows.size(), 1);
        QCOMPARE(retained.windows.first().endTime, .5);
        edits.merge(id(2), id(1));
        QCOMPARE(edits, beforeCut);
    }
    void matchesOnlyConfidentScreenCrops() {
        QImage full(448, 288, QImage::Format_RGB32);
        full.fill(Qt::white);
        QPainter painter(&full);
        for (int i = 0; i < 70; ++i)
            painter.fillRect((i * 51) % 440, (i * 79) % 280, 22 + i % 50, 12 + i % 41,
                             QColor::fromHsv((i * 71) % 360, 210, 160 + i % 80));
        painter.end();
        const auto crop = ProjectPointerTrack::matchScreen(full.copy(48, 32, 336, 216), full);
        QVERIFY(crop);
        QVERIFY(std::abs(crop->width - .75) < .03);
        QVERIFY(!ProjectPointerTrack::matchScreen(full, full));
        full.fill(Qt::black);
        QVERIFY(!ProjectPointerTrack::matchScreen(full, full));
    }
    void portableEffectsRespectMacEdits() {
        QTemporaryDir dir;
        RecordingSession session(dir.path());
        auto project = sample();
        auto &anim = project.timeline.animationClips[0];
        anim.htmlSource = "<!doctype html><p>动效</p>";
        anim.rotationDegrees = 19;
        QJsonObject doc = ProjectAppearance::prepare(project.encode(), session);
        auto tl = doc["timeline"].toObject();
        auto motion = tl["animationClips"].toArray().first().toObject();
        QVERIFY(motion["sourcePath"].toString().endsWith(".html"));
        motion.remove("htmlSource");
        motion.remove("rotationDegrees");
        tl["animationClips"] = QJsonArray{motion};
        auto sticker = tl["stickerClips"].toArray().first().toObject();
        sticker.remove("titleSpec");
        auto card = sticker["titleCard"].toObject();
        card["text"] = "Mac 修改";
        sticker["titleCard"] = card;
        tl["stickerClips"] = QJsonArray{sticker};
        doc["timeline"] = tl;
        const auto result = RecorderProject::decode(ProjectAppearance::restore(doc, session));
        QCOMPARE(result.timeline.stickerClips.first().titleSpec->text, "Mac 修改");
        QCOMPARE(result.timeline.animationClips.first().htmlSource, anim.htmlSource);
        QCOMPARE(result.timeline.animationClips.first().rotationDegrees, 19.);
        motion["sourcePath"] = "../outside.html";
        tl["animationClips"] = QJsonArray{motion};
        doc["timeline"] = tl;
        const auto changed = RecorderProject::decode(ProjectAppearance::restore(doc, session));
        QVERIFY(changed.timeline.animationClips.first().htmlSource.isEmpty());
        QCOMPARE(changed.timeline.animationClips.first().rotationDegrees, 0.);
    }
    void swiftInterchange() {
        const auto dir = qEnvironmentVariable("DOGSC_SWIFT_TEST_DIR");
        if (dir.isEmpty())
            QSKIP("Optional external RecorderCore round trip requires DOGSC_SWIFT_TEST_DIR");
        auto project = sample();
        const auto stage = qEnvironmentVariable("DOGSC_SWIFT_TEST_STEP");
        RecordingSession package(dir);
        project.recordingMarkers.first().kind = "done";
        project.timeline.animationClips[0].htmlSource = "<!doctype html><p>跨平台</p>";
        project.timeline.animationClips[0].rotationDegrees = 12.5;
        const auto field = [](const QString &kind, const QJsonValue &value) {
            return QJsonObject{{kind, QJsonObject{{"_0", value}}}};
        };
        const QJsonObject params{{"tone", field("color", "#ABCDEF")},
                                 {"count", field("number", 2.5)},
                                 {"show", field("boolean", true)},
                                 {"label", field("string", "续剪")}};
        project.timeline.animationClips[0].motion["properties"] = params;
        AnimationClip card;
        card.id = id(41);
        card.templateKind = AnimationTemplate::stepCounter;
        card.timing = {2.2, .6};
        card.title = "开始 <step> & 说明";
        card.badgeText = "01";
        project.timeline.animationClips.append(card);
        ProjectPointerTrack track(TimelineMap(2., QVector<Segment>{Segment{id(1),0.,2.,1.}}),
                                  {{.1,{}, "key_shortcut", {},{}, "Ctrl+C"}});
        auto &edits = project.timeline.keyboardHintEdits;
        auto hints = track.keyboardHints(edits);
        QVERIFY(KeyboardHintTiming::adjust(edits, track.mappedGroups(), hints.clips.first(), .15, .6));
        if (stage != "write") {
            QFile input(dir + "/swift-" + stage + ".json");
            QVERIFY(input.open(QIODevice::ReadOnly));
            const auto doc = QJsonDocument::fromJson(input.readAll()).object();
            project = RecorderProject::decode(ProjectAppearance::restore(doc, package));
            QCOMPARE(project.timeline.animationClips[0].htmlSource, "<!doctype html><p>跨平台</p>");
            QCOMPARE(project.timeline.animationClips[0].rotationDegrees, 12.5);
            QCOMPARE(project.timeline.animationClips.first().motion["properties"].toObject(), params);
            QCOMPARE(project.timeline.animationClips.size(), 2);
            const auto &restored = project.timeline.animationClips[1];
            QCOMPARE(restored.templateKind, card.templateKind);
            QCOMPARE(restored.title, card.title);
            QVERIFY(restored.htmlSource.isEmpty());
            QVERIFY(restored.sourcePath.endsWith(".html"));
            QFile resource(package.recordingPath(restored.sourcePath));
            QVERIFY(resource.open(QIODevice::ReadOnly));
            QVERIFY(resource.readAll().contains("&lt;step&gt; &amp;"));
            const auto reloaded = track.keyboardHints(project.timeline.keyboardHintEdits);
            QCOMPARE(reloaded.clips.size(), 1);
            QCOMPARE(reloaded.clips.first().start, .15);
            QCOMPARE(reloaded.clips.first().end, .6);
            check(project);
            QCOMPARE(project.recordingMarkers.first().kind, "done");
            QCOMPARE(project.recordingMarkers.last().number, 456);
            if (stage == "verify") {
                QCOMPARE(project.title, "Windows 复核");
                return;
            }
            project.title = "Windows 复核";
        }
        QFile output(dir + "/windows-" + stage + ".json");
        QVERIFY(output.open(QIODevice::WriteOnly));
        const auto bytes = QJsonDocument(ProjectAppearance::prepare(project.encode(), package)).toJson();
        QCOMPARE(output.write(bytes), bytes.size());
    }
};
QTEST_GUILESS_MAIN(ProjectInterchangeTests)
#include "ProjectInterchangeTests.moc"
