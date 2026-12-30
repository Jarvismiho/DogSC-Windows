import Foundation

let decoder = JSONDecoder()
decoder.dateDecodingStrategy = .iso8601
let encoder = JSONEncoder()
encoder.dateEncodingStrategy = .iso8601
encoder.outputFormatting = [.prettyPrinted, .sortedKeys, .withoutEscapingSlashes]
do {
    let input = URL(fileURLWithPath: CommandLine.arguments[1])
    let target = URL(fileURLWithPath: CommandLine.arguments[2])
    var project = try decoder.decode(RecorderProject.self, from: Data(contentsOf: input))
    if CommandLine.arguments.contains("--edit") {
        project.title += "（Swift 回读）"
        project.recordingMarkers.append(RecordingMarker(sourceTime: 0.5, number: 456, name: "Swift 复核"))
    }
    let data = try encoder.encode(project)
    let decoded = try decoder.decode(RecorderProject.self, from: data)
    try data.write(to: target)
    print("RecorderCore OK, schema \(decoded.version), markers \(decoded.recordingMarkers.count), sources \(decoded.additionalSources.count), media \(decoded.timeline.mediaAssets.count)")
} catch {
    print("RecorderCore FAIL \(error)")
    exit(1)
}

