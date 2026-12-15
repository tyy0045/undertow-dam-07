# 逆潮：七号坝

凌晨三点十七分，儿童医院的急诊入口开始进水。调度台只派了一名检修员，两条行动轨迹却同时出现在七号坝。

![七号坝标题画面](Saved/Retail/Saved/Screenshots/00_Title.png)

## 先试玩，或先看设计

| 内容 | 入口 |
| --- | --- |
| Windows 五章试玩、45 秒实机视频、Blender 资料包 | [下载首个归档版本](https://github.com/tyy0045/undertow-dam-07/releases/tag/v1.0.0) |
| 当前版本的操作和流程 | [试玩说明](试玩说明.md) · [制作与验收](制作与验收.md) |
| 重构提案 2.0 | [支援未来 · 可编辑 Excel 策划案](策划/outputs/undertow-20261216-future/逆潮七号坝_支援未来_重构策划案.xlsx) |
| 现有玩法基线 1.0 | [在线阅读](策划/逆潮七号坝_游戏策划案.md) · [Word 文档](策划/逆潮七号坝_游戏策划案.docx) |
| 工程与模型 | [Unreal 工程](tenet.uproject) · [Blender 装配与模型](Art/README.md) · [十间场景](Art/Layouts/README.md) |

**试玩包**包含当前可运行的五章。下载 `Undertow-Win64.zip`，完整解压后运行其中的 `tenet.exe`。在标题画面按 Enter 开始，按 P 查看操作。文档里的 `Dist/` 链接指向本机打包目录，独立下载请使用上方发行页。

**重构策划案**围绕“支援未来”展开。第一次，过去的自己无意中替你停下蒸汽。后来，你会在弯道主动多举一秒盾。打开工作簿，先读「核心体验」和「版本取舍」，再去「时间推演」改一次试泵选择。新方案和首玩预算尚待实机验证。

## 从源码运行

1. 在 Windows 上准备工程指定的 Unreal Engine 5.9 和 C++ 编译环境。若引擎安装在自定义目录，先将环境变量 `UE59` 指向该目录。
2. 运行 [BuildGame.bat](BuildGame.bat) 编译编辑器目标，再用 [Play.bat](Play.bat) 启动。也可以打开 `tenet.uproject`。
3. 运行 [PackageGame.bat](PackageGame.bat) 生成开发版，运行 `PackageGame.bat shipping` 生成发布版。[WatchDemo.bat](WatchDemo.bat) 依赖开发版。

工程保留 `Source/`、`Config/`、`Content/`、`Art/`、`Tools/` 和制作资料。文档配图沿用原路径。两份日志只保留游戏自己的 `UT_` 验收事件，完整日志、个人存档和中间构建文件留在本地。

提交配置前请检查 Android File Server 的 `SecurityToken`。新克隆的仓库可以使用下面两条 Git for Windows 命令启用本地提交过滤，避免把该字段或完整的引擎日志带入版本库。

```powershell
git config --local filter.undertow-engine.clean "sed '/^[[:space:]]*SecurityToken=/d'"
git config --local filter.undertow-events.clean "sed -n '/LogTemp: Display: UT_/p'"
```
