# DogSC for Windows

[查看 R8 发布页](https://github.com/Jarvismiho/DogSC-Windows/releases/tag/v0.4.3-r8) · [历史版本](https://github.com/Jarvismiho/DogSC-Windows/releases)

## DogSC Windows v0.4.3 R8 社区测试版

[下载 Windows x64 程序包](https://github.com/Jarvismiho/DogSC-Windows/releases/download/v0.4.3-r8/DogSC-Windows-v0.4.3-R8-x64.zip) · [源码包](https://github.com/Jarvismiho/DogSC-Windows/releases/download/v0.4.3-r8/DogSC-Windows-v0.4.3-R8-source.zip) · [SHA-256 校验值](https://github.com/Jarvismiho/DogSC-Windows/releases/download/v0.4.3-r8/SHA256-R8.txt)

完整解压，退出旧版及托盘录制条，运行文件夹内的 **dogsc.exe**。已在 Windows 11 x64 验证。程序未签名，首次使用建议备份整个 .dogscproject 文件夹。内置更新检查仍指向 document97 的发布渠道，请从本仓库的 Releases 获取此分支版本。

### R8 更新

- 编辑器的 **AI 助手 → Codex** 支持直接用中文要求批量剪辑。本次在 48 秒测试副本上实际执行了 11 个动作，验证整批撤销、重做、重开和 44 秒视频导出。需要已安装并登录的 Codex，调用会消耗账号额度，模型可能收到工程信息。请先备份工程，导出前检查字幕、缩放和标题的位置。
- 修复自定义命令等待输入不结束的问题。自定义 Codex 使用指定模型时，聊天只保存正式回复。模型权限和额度会影响操作结果。
- 修复 Windows 预览占用图片时标题二次编辑失败的问题。不同标题版本使用独立图片，支持撤销和重做。
- 26 组常规测试通过，另测了实际摄像头录制、麦克风、离线 Whisper 和 Swift 工程读写。测试时镜头被物理遮挡，真人美颜效果未验收。未测试所有计费服务。SenseVoice 在线结果沿用 R7 的短音频验证。

**隐私与限制**　[SenseVoice 公开服务](https://huggingface.co/spaces/FunAudioLLM/SenseVoice) 只支持 1 至 30 秒，确认后会上传剪辑后的混合音频，服务方可能保存内容。私人素材建议使用本地 Whisper。压缩包不含语音模型、FFmpeg 命令行工具、个人配置或内置配乐。苹果 USB 直连录制尚未支持。

[使用说明](https://github.com/Jarvismiho/DogSC-Windows/blob/v0.4.3-r8/使用说明.txt) · [验收记录](https://github.com/Jarvismiho/DogSC-Windows/blob/v0.4.3-r8/验收记录.txt) · [测试明细](https://github.com/Jarvismiho/DogSC-Windows/blob/v0.4.3-r8/R8-tests.txt)

### 来源和许可

原作者为 **神烦老狗**，Copyright (c) 2026 神烦老狗。基于 [laogou717/dogsc macOS v0.4.3](https://github.com/laogou717/dogsc/tree/v0.4.3) 和 [document97 的 Windows v0.4.0](https://github.com/document97/DogSC-Windows/tree/v0.4.0)，后续合入 [document97 Windows v0.4.3](https://github.com/document97/DogSC-Windows/tree/v0.4.3) 的部分改动。由 Jarvismiho 独立发布社区测试版。

项目沿用 [MIT 许可](https://github.com/Jarvismiho/DogSC-Windows/blob/v0.4.3-r8/LICENSE)。字体授权见 [字体许可](https://github.com/Jarvismiho/DogSC-Windows/blob/v0.4.3-r8/resources/Fonts/LICENSE.txt)。Qt、FFmpeg 等第三方组件适用各自的许可条款。

## 开发资料

[上游移植与构建说明](README-upstream.md) · [跨平台工程读写测试](tools/interop/Swift往返测试.md)

本分支基于 Windows 083cbea，对照 macOS f57b469，选择性合入 Windows 2f31afd。保留上游工作流的 .disabled 后缀，防止自动发布。
