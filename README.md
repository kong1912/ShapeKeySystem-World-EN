# 怪物猎人：世界／冰原 - 形态键系统

让外观 MOD 自带的形态键跟随猎人的表情。角色眨眼、说话、转动视线时，插件会把游戏里的面部动作映射到模型上。你也可以单独调一个键，打开表情镜，从正面看效果。

**正式版 1.0.3**　[下载安装包](https://github.com/moon135246/ShapeKeySystem-World/releases/download/v1.0.3/ShapeKeySystem-World-v1.0.3.zip) · [发布页与校验文件](https://github.com/moon135246/ShapeKeySystem-World/releases/latest) · [详细使用说明](发布/使用说明.md)

> **主分支开发中**　已获原作者许可，内置 [RE 形态键项目的中文译名库](THIRD_PARTY_NOTICES.md)，支持中文、原名和双语显示，无需另装 REFramework。新增表情、捏脸、键组、条件规则、动画、驱动、面捕和预设管理分页，以及可选的插件联动接口。「编辑角色」按中文名列出 NPC，并显示带形态键的装备和键数。已发布的 1.0.3 安装包不含这些功能。详见 [面板用法和预设示例](sdk/组合编辑.md) 与 [插件接入说明](sdk/接入说明.md)。

适用环境为 Windows x64、《怪物猎人：世界／冰原》Steam 15.23.00（build 421810）、Stracker's Loader 和 DirectX 12。

> **1.0.3 修复了换装后表情镜「自由」模式意外切回「经典」的问题。** 如果某件外观只有部分材质无法识别，镜窗会单独预览这些网格，其他部分继续按原来的材质绘制。

> **需要配套的外观 MOD。** 正式版 1.0.3 使用带 MHWKEYS v1 的 `.mod3` 文件。当前主分支同时支持 v1 和带动态法线的 [MHWKEYS v2](docs/MHWKEYS.md)。安装包只提供游戏插件，不含截图中的外观、角色模型或模型制作工具。

<p align="center">
  <img src="docs/images/panel.png" width="69%" alt="形态键面板中选中眼部和左眼闭合键">
  <img src="docs/images/mirror.png" width="28%" alt="独立表情镜的面部取景与镜头工具">
</p>

<p align="center"><sub>浴场套适配示例 · 左图演示手动调节，右图演示自动跟随。两张图分别取自独立测试画面。</sub></p>

## 使用方法（MOD 用户）

### 1. 安装和打开

1. 安装适用于当前游戏版本的 Stracker's Loader 及其前置，在游戏选项中开启 DX12。
2. 退出游戏，下载并解压 **ShapeKeySystem-World-v1.0.3.zip**。将其中的 `nativePC` 合并到 `MonsterHunterWorld.exe` 所在的游戏根目录。最终应能找到 `nativePC/plugins/WorldShapeKeys.dll`。
3. 按外观作者的说明安装带形态键的 MOD。在游戏里穿上对应外观，选档预览或进入据点后观察表情。使用内置方案时通常无需打开面板或保存设置。

| 安装情况 | 打开面板 |
| --- | --- |
| 单独使用本插件 | 在游戏前台按 **PgDn（Page Down）** 打开或收起 |
| 已接入 [World Plugin Hub](https://github.com/moon135246/WorldPluginHub) | 按 **Home** 或 **F9**，选择「形态键系统」。改过快捷键时以平台设置为准 |

Hub 为可选项。接入后只由平台管理开关，形态键插件不会额外监听 PgDn 或 F8。GitHub 自动生成的 **Source code** 附件提供源码，安装游戏插件请选上面带版本号的 ZIP。

### 2. 看一次眨眼

- 核对「当前装备」显示的套装、网格和编号。方案不合适时，点「自动识别角色」或手动选择角色方案。
- 点「打开表情镜」，选择「面部」。左键拖动旋转，右键拖动平移，滚轮缩放，双击复位。也可以看半身、全身，或点右上角的上箭头只保留镜面。
- 在左侧线稿上点眼睛，搜索目标键。以 Shinano（信浓）为例，选中 `eye_close_L`，向右拖动权重滑块，观察角色的左眼。
- 点 **恢复跟随**，这个键就会交回原有驱动。再点一次眼部可取消分类。想保留自定义绑定或手动值时，点「展开高级设置 → 保存方案」。

### 3. 常见问题

**面板有了，为什么看不到形态键？**

先确认穿的是作者标明支持形态键的那一版外观，并检查安装目录有无多套一层 `nativePC`。如果文件被其他 MOD 覆盖、带脸的部位没有装备或网格被隐藏，也要检查最终加载的模型。示例中浴场套的脸位于手臂模型的 `Fox_2_Face` 网格。

**为什么显示 501 个键，却只绑定 42 项？**

前者是示例模型的键数，后者是 Shinano 方案可对应的驱动项。作者也可以留出仅供手动预览或特定动作使用的键。不同模型的数量会变。

**队友和 NPC 也能用吗？**

可以在本机分别显示同场猎人的表情。使用外观管理器（World Makeover）给 NPC 换上兼容外观后，插件会分别读取常规 NPC 和过场演员自己的原生脸。即使两者编号相同、猎人也穿着同款外观，表情仍各自独立。无法识别的骨架保持中性。你的手动预览只作用于本机角色，插件不会向其他玩家发送表情或配置。

**自由模式下的「混合材质」是什么意思？**

镜窗会分别处理每个可见网格。部分网格需要通用材质时显示「混合材质」，全部都需要时显示「通用材质」。这两种情况下仍可自由转动和缩放。部分动态效果只能近似显示，实际外观以游戏主画面为准。

**如何升级和卸载？**

退出游戏后更新 DLL 和随附文档。升级包不含 `profiles.txt`、`control.txt` 和 `ui.ini`，可保留自己的设置。卸载时移走 `nativePC/plugins/WorldShapeKeys.dll` 即可停用，配置目录可另行备份。详见[配置、镜窗与故障排查](发布/使用说明.md)。

## 使用方法（MOD 作者）

- 准备带 MHWKEYS v1 或 v2 的 MOD3 v237，核对最终网格顺序、顶点数、索引和键名。插件支持相对键、绝对键、遮罩和稀疏顶点位移。详见[模型数据格式与验证](docs/MHWKEYS.md)。
- 先在游戏里测试单键，再选角色方案检查左右眼、口型和视线。共内置 17 组方案，含 Shinano、Airi、Manuka、Maya、ARKit 52、MMD 等。完整列表和按时间或动作驱动的方法见[角色适配与控制文件](发布/使用说明.md#角色适配与控制文件)。
- 外观和插件可分别更新。建议在自己的 MOD 说明里注明适用的套装、必需部位、推荐方案和插件[正式发布页](https://github.com/moon135246/ShapeKeySystem-World/releases/latest)，避免覆盖玩家已有的个人设置。

## 更新日志

**1.0.3 · 2026-12-15**　修复更换外观后自由模式整体回退的问题，扩展原生材质和纹理支持，增加镜窗材质状态提示。

**1.0.2 · 2026-12-14**　修复部分过场 NPC 换装后表情不动的问题。同场诊断可区分常规 NPC 和同编号的过场演员。

**1.0.1 · 2026-12-14**　调整 16 套角色方案的自动上视幅度，保留左右眼独立控制和手动预览的完整范围。

**1.0.0 · 2026-12-13**　首次公开发布，同日将独立面板快捷键改为 **PgDn**。包含原生表情跟随、单键预览、角色方案、独立表情镜、同场角色支持和可选的 Hub 面板。

[查看完整更新日志](CHANGELOG.md)

## 致谢

感谢 [Dimcirui / ShapeKeySystem](https://github.com/Dimcirui/ShapeKeySystem) 团队提供的 RE 引擎角色方案参考，以及 [ArmorVariantManager](https://github.com/Monkeysama/ArmorVariantManager) 的全身预览设计。世界版针对 MT Framework 实现。配套项目见[世界版差分管理器](https://github.com/moon135246/ArmorVariantManager-World)和 [World Plugin Hub](https://github.com/moon135246/WorldPluginHub)。

## 开发与反馈

- [构建与打包](docs/BUILD.md) · [代码导览](docs/ARCHITECTURE.md) · [验证范围](docs/VALIDATION.md) · [逐文件 SHA-256](发布/SHA256.txt)
- [提交问题](https://github.com/moon135246/ShapeKeySystem-World/issues)时请提供游戏版本、插件版本、套装编号、网格名和复现步骤。附日志前请遮掉本机路径、角色名和账号信息。
- 作者为 **明月别枝(moon)**。原创代码和文档采用 [MIT 许可](LICENSE)。美术、兼容数据及第三方组件的范围见[许可说明](LICENSE_STATUS.md)和[第三方署名](THIRD_PARTY_NOTICES.md)。
