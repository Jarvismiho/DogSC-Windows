// Windows-only test adapter for the single CryptoKit call in VideoAudioAttachment.
// Calls the built-in Windows implementation, never edits the source project.
import Foundation

@_silgen_name("BCryptOpenAlgorithmProvider")
private func openProvider(_ handle: UnsafeMutablePointer<OpaquePointer?>, _ alg: UnsafePointer<UInt16>,
                          _ provider: UnsafePointer<UInt16>?, _ flags: UInt32) -> Int32
@_silgen_name("BCryptCloseAlgorithmProvider")
private func closeProvider(_ handle: OpaquePointer, _ flags: UInt32) -> Int32
@_silgen_name("BCryptHash")
private func hashWithProvider(_ handle: OpaquePointer, _ secret: UnsafePointer<UInt8>?, _ secretLen: UInt32,
                              _ input: UnsafePointer<UInt8>?, _ count: UInt32,
                              _ output: UnsafeMutablePointer<UInt8>, _ length: UInt32) -> Int32

enum SHA256 {
    static func hash(data: Data) -> [UInt8] {
        var provider: OpaquePointer?
        let name = Array("SHA256".utf16) + [0]
        precondition(openProvider(&provider, name, nil, 0) == 0)
        defer { _ = closeProvider(provider!, 0) }
        var output = [UInt8](repeating: 0, count: 32)
        let result = data.withUnsafeBytes { bytes in
            hashWithProvider(provider!, nil, 0, bytes.bindMemory(to: UInt8.self).baseAddress,
                             UInt32(data.count), &output, 32)
        }
        precondition(result == 0)
        return output
    }
}

