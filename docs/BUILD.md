# 从源码构建和打包

## 环境

Windows x64，Visual Studio 2022 或 Build Tools（带 MSVC x64、桌面 C++ 和 Windows SDK）。需要 `vswhere.exe`、`cl.exe`、`rc.exe`、`fxc.exe` 以及 Windows PowerShell 5.1。正式版使用 MSVC 14.43。请在 UTF-8 和中文文件名可正常使用的目录中操作。

SafetyHook、Zydis 合并源码及 Hub SDK 头文件已随仓库提供。常规构建和下列测试无需联网、游戏目录、用户配置或管理员权限。构建脚本不会安装插件。

## 构建正式版

从仓库根目录的命令提示符逐行运行。某一步失败时请先检查输出。

```bat
build.cmd
tools\test-offline.cmd
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File tools\package.ps1
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File tools\package.ps1 -VerifyOnly
```

| 位置 | 内容 |
| --- | --- |
| `build/WorldShapeKeys.dll` | x64 插件和内嵌界面资源 |
| `build/tests/` | 合成网格测试程序与临时方案 |
| `发布/nativePC/plugins/` | 合并安装用的文件树，DLL 由本地构建产生 |
| `发布/SHA256.txt` | 安装文件逐项摘要 |
| `dist/ShapeKeySystem-World-v1.0.9.zip` | 正式下载包，顶层只有 `nativePC` |
| `dist/SHA256SUMS-v1.0.9.txt` | 整个 ZIP 的 SHA-256 |

`build.cmd --dll-only` 仅编译，不刷新发布目录。正常构建会调用 `tools/package.ps1 -StageOnly`。打包默认使用 `dist`，也可以用 `-OutputDirectory` 指定绝对路径。`-VerifyOnly` 不会重新打包。

脚本会核对依赖摘要、DLL 架构和版本，按明确的文件清单复制产物，并重新打开 ZIP 逐一校验路径和内容。构建使用 `/Brepro`，归档顺序和时间固定。不同编译器、SDK 或压缩实现可能生成不同的二进制和压缩结果。请先用发布页上的校验文件核对下载包，再按同一标签下的 `发布/SHA256.txt` 核对解压内容。

## 核对正式安装包

把两个发布附件放在同一目录，在该目录的 PowerShell 运行以下命令。相等时结果为 `True`。

```powershell
$zip = 'ShapeKeySystem-World-v1.0.9.zip'
$expected = (Get-Content -LiteralPath 'SHA256SUMS-v1.0.9.txt' -Raw).Split(' ')[0]
(Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -eq $expected
```

## 维护发布版本

1. 更新 [版本头](../src/版本.hpp) 里的 `SKS_VERSION`。构建会将它传给 Windows 文件资源、运行日志、界面和打包脚本。同步更新 README、使用说明和更新日志中的版本信息。
2. 从干净的检出目录复跑构建与测试，核对 `发布/` 的说明、许可和摘要。游戏资源、个人配置、二进制和本机回放记录不随 Git 提交。
3. 给通过验证的提交打 `v1.0.9` 形式的标签。在 GitHub Releases 创建草稿，附上同一版本的安装 ZIP 和 SHA-256 文件。核对附件后公开，再从公开链接下载复核。

构建问题请附工具版本和第一条错误消息。测试覆盖范围见[验证说明](VALIDATION.md)。
