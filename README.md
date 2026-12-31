# DogSC for Windows

[查看 R7 发布页](https://github.com/Jarvismiho/DogSC-Windows/releases/tag/v0.4.3-r7) · [历史版本](https://github.com/Jarvismiho/DogSC-Windows/releases)

## DogSC Windows v0.4.3 R7 社区测试版

[下载 Windows x64 程序包](https://github.com/Jarvismiho/DogSC-Windows/releases/download/v0.4.3-r7/DogSC-Windows-v0.4.3-R7-x64.zip) · [源码包](https://github.com/Jarvismiho/DogSC-Windows/releases/download/v0.4.3-r7/DogSC-Windows-v0.4.3-R7-source.zip) · [SHA-256 校验值](https://github.com/Jarvismiho/DogSC-Windows/releases/download/v0.4.3-r7/SHA256-R7.txt)

完整解压，退出旧版及托盘录制条，运行文件夹内的 **dogsc.exe**。已在 Windows 11 x64 验证。程序未签名，首次使用建议备份整个 .dogscproject 文件夹。内置更新检查仍指向 document97 的发布渠道，请从本仓库的 Releases 获取此分支版本。

### 从 R4 升级

- 在编辑器的 AI 助手里选 **Codex**，使用本机已安装并登录的 Codex CLI。对话会消耗账号额度，已验证两轮真实联网问答和上下文记忆。复杂自动剪辑尚未完整验证。
- 在 **设置 → AI** 里选 **SenseVoice 在线**，再进入 **AI 助手 → 口播精剪 → 转写字幕**。已用约 7.53 秒的合成中文旁白验证在线转写、三条带时间的字幕和撤销。
- 增加离线 Whisper 模型与术语设置，支持聊天和转写分别配置密钥。修复变速与运镜衔接、显卡预览回退，增加标记待办和范围调整，随包提供 11 组交互音效。
- R6 已在本机验证摄像头和麦克风同步短录制、暂停与恢复。R7 通过 24 组常规测试，未覆盖所有设备、长录制、Mac 真机和其他付费接口。

**隐私与限制**　[SenseVoice 公开服务](https://huggingface.co/spaces/FunAudioLLM/SenseVoice) 只支持 1 至 30 秒，确认后会上传剪辑后的混合音频，服务方可能保存内容。私人素材建议使用本地 Whisper。压缩包不含语音模型、FFmpeg 命令行工具、个人配置或内置配乐。苹果 USB 直连录制尚未支持。

[使用说明](https://github.com/Jarvismiho/DogSC-Windows/blob/v0.4.3-r7/使用说明.txt) · [验收记录](https://github.com/Jarvismiho/DogSC-Windows/blob/v0.4.3-r7/验收记录.txt) · [测试明细](https://github.com/Jarvismiho/DogSC-Windows/blob/v0.4.3-r7/R7-tests.txt)

### 来源和许可

原作者为 **神烦老狗**，Copyright (c) 2026 神烦老狗。基于 [laogou717/dogsc macOS v0.4.3](https://github.com/laogou717/dogsc/tree/v0.4.3) 和 [document97 的 Windows v0.4.0](https://github.com/document97/DogSC-Windows/tree/v0.4.0)，后续合入 [document97 Windows v0.4.3](https://github.com/document97/DogSC-Windows/tree/v0.4.3) 的部分改动。由 Jarvismiho 独立发布社区测试版。

项目沿用 [MIT 许可](https://github.com/Jarvismiho/DogSC-Windows/blob/v0.4.3-r7/LICENSE)。字体授权见 [字体许可](https://github.com/Jarvismiho/DogSC-Windows/blob/v0.4.3-r7/resources/Fonts/LICENSE.txt)。Qt、FFmpeg 等第三方组件适用各自的许可条款。

## 开发资料

[上游移植与构建说明](README-upstream.md) · [跨平台工程读写测试](tools/interop/Swift往返测试.md)

本分支基于 Windows 083cbea，对照 macOS f57b469，选择性合入 Windows 2f31afd。保留上游工作流的 .disabled 后缀，防止自动发布。
