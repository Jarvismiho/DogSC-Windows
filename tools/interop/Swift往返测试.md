# 在 Windows 与 macOS 之间复查工程

本次使用 laogou717/dogsc 的 v0.4.3 源代码（f57b469）和 Swift 6.3.3。Windows 侧运行 dogsc_interchange_tests.exe。这里的 oracle 是把原版的工程读写模块 RecorderCore 与测试入口编译在一起得到的小程序，能验证文件格式和字段值。它不包含 macOS 桌面编辑器。

## 搭建对照环境

1. 用 Windows 项目的 CMake 构建 dogsc_interchange_tests。把该程序和 Qt 运行库所在目录加入本次终端的 PATH。
2. 在 macOS 上用 Swift 6 将原版 Sources/RecorderCore 下的 Swift 文件与这里的 main.swift 编译进同一模块 RecorderCore。示例命令为 `swiftc -swift-version 6 -module-name RecorderCore Sources/RecorderCore/*.swift tools/interop/main.swift -o oracle`。此命令假定你已将测试入口复制到对应位置。
3. 若在 Windows 上作同样的模型验证，在临时目录复制 VideoAudioAttachment.swift，仅在副本中去掉 import CryptoKit。将副本、其余原版文件、WinHash.swift、main.swift 一同编译并链接 bcrypt.lib。WinHash.swift 调用 Windows 自带的 SHA-256 实现。原版数据模型、解码和编码逻辑保持原样。
4. 新建专门的空测试目录，不要指向个人工程。将 DOGSC_SWIFT_TEST_DIR 指向这个目录。测试数据会使用固定名称，重复测试请换新目录。附带的 interchange.py 是本机自动化入口，依赖 RTK、工作区的 work/bin64、Qt 运行库与独立的 oracle 子目录。其他机器可直接按下面的五步执行，不需要 RTK。

## 测试顺序

- Windows 设置 DOGSC_SWIFT_TEST_STEP 为 write，运行 `dogsc_interchange_tests.exe swiftInterchange`。会写入 windows-write.json、HTML 和附加外观文件。
- 在测试目录运行 `oracle windows-write.json swift-read.json --edit`。Swift 改标题并添加编号为 456 的标记。
- Windows 改用 read 阶段，运行同一测试。验证标记、媒体库、来源、字幕、标题、动效和样式，并写入 windows-read.json。
- 在测试目录运行 `oracle windows-read.json swift-verify.json`。
- Windows 改用 verify 阶段运行同一测试。把 swift-read.json 和 swift-verify.json 解析为 JSON 后，除预期修改的 title 外所有字段必须相等。两台电脑分开执行时，复制整个测试目录。

## 还需在真实 Mac 上验收的内容

用副本继续编辑，核对字体、动效时序、音效和多次暂停后的音画同步。移动整个工程目录再回到 Windows，检查 Mac 修改是否保留。测试目录不包含私人视频和对照程序二进制。
