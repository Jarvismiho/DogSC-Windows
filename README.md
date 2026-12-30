# DogSC for Windows

[下载 R4 Windows x64 测试版](https://github.com/Jarvismiho/DogSC-Windows/releases/tag/v0.4.3-r4) · [使用说明](使用说明.txt) · [验收记录](验收记录.txt)

## DogSC Windows v0.4.3 R4 社区测试版

基于 [神烦老狗 laogou717 的 DogSC v0.4.3](https://github.com/laogou717/dogsc/tree/v0.4.3) 和 [document97 的 Windows v0.4.0 移植版](https://github.com/document97/DogSC-Windows/tree/v0.4.0) 继续开发。由 Jarvismiho 发布，独立社区移植，未经上游官方发布。

原作 Copyright (c) 2026 神烦老狗。项目遵循 [MIT License](https://github.com/Jarvismiho/DogSC-Windows/blob/main/LICENSE)。Qt、FFmpeg、字体等第三方组件各自遵循随附的授权条款。

### 使用方法

在 Windows x64 上下载 DogSC-Windows-v0.4.3-R4-x64.zip，完整解压，退出旧版后启动 dogsc.exe。此构建未签名。首次使用请备份完整的 .dogscproject 文件夹。更新检查仍指向 document97 的发布渠道。

### R4 变更与限制

- 修复画中画比例、蒙版、取景和变速，支持逐条字幕样式。
- 增加 HTML 动效时间定位与片段参数编辑，支持按键提示分割、修剪、隐藏及静音。
- 在 Windows 上通过原版 Swift 工程模型往返验证。尚未完成 Mac 真机全功能验收。
- 未支持苹果设备 USB 直连录屏，未附带内置配乐、原版交互采样和语音模型。真实摄像头、麦克风、长录制和在线服务尚未全面验证。

## 开发资料

[Windows 移植版历史构建说明](README-upstream.md) · [工程互通测试](tools/interop/Swift往返测试.md)

对照版本为 macOS f57b469 和 Windows 083cbea。保留上游自动发布脚本为 .disabled 文件，避免打标签时重复构建和发布。
