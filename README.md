# 逆潮：七号坝

**一道闸需要两个人。调度台只派了你一个。**

[下载 Windows 试玩版](https://github.com/tyy0045/undertow-dam-07/releases/download/v1.0.0/Undertow-Win64.zip)　·　[45 秒实机视频](https://github.com/tyy0045/undertow-dam-07/releases/download/v1.0.0/Undertow-Gameplay.mp4)　·　[在线阅读策划案](策划/逆潮七号坝_游戏策划案.md)　·　[下载重构策划表](https://github.com/tyy0045/undertow-dam-07/releases/download/v1.0.0/Undertow-Design-v2.xlsx)

[![逆潮：七号坝。点击下载实机视频](Saved/Retail/Saved/Screenshots/00_Title.png)](https://github.com/tyy0045/undertow-dam-07/releases/download/v1.0.0/Undertow-Gameplay.mp4)

凌晨三点十七分，洪水漫进儿童医院。你是七号坝唯一到场的检修员，必须把水引向东侧废弃的船坞。穿过双频闸门时，几秒前的你正举着盾走来。

这是一款 **Windows 单人越肩动作解谜游戏**。五章试玩版以 Unreal Engine 5.9 制作，角色、机械和场景模块在 Blender 中建模。

## 开始试玩

1. 下载上方的 Windows 试玩包，约 394 MB。完整解压到可写目录，双击 `Undertow/tenet.exe`。直接试玩无需安装开发工具。
2. 按 **Enter** 从第一章开始。用 **WASD** 和鼠标移动视角与角色，**F** 切换时间方向，**Shift** 冲刺。
3. **P** 查看操作，**E** 查看目标，**R** 重试。需要解法时再看[五章攻略](试玩说明.md)，其中含剧情和结局。

## 五章现场

| 章节 | 你会遇到什么 |
| --- | --- |
| 01　分洪机房 | 一扇向室内喷水的破窗。让水和碎片倒退回去，再把坠落的桥面接回原处。 |
| 02　溢洪道 | 逆行时火焰吸热。踩上冰面，在身后的冰碎裂前抵达对岸。 |
| 03　联运仓库 | 从巡灯下潜行，或跃上货箱。返程经过高架时，能从上方看见刚走过的路。 |
| 04　双频调度站 | 沿两个接点走出一段举盾路线。逆行回来，跟着刚才的自己躲过两道冲击。 |
| 05　涡轮大厅 | 回到最初的断桥，在涡轮井面对守闸者。过去的动作和现在的信号必须对上。 |

| 逆行渡河 | 跟随过去的自己 |
| --- | --- |
| ![溢洪道的冰路](Saved/Retail/Saved/Screenshots/02_Ice.png) | ![与持盾回声穿过闸门](Saved/Retail/Saved/Screenshots/04_Follow.png) |

## 设计手记 · 支援未来

第一次玩，玩家只想给门通电，随手试了一台泵。等他下到被蒸汽封死的管沟，抬头看见上层那只手按下开关，眼前的蒸汽恰好停了。到了第四章，我们希望他在转弯前主动把盾多举一秒，给稍后赶来的自己留出时间。

这是 **2.0 重构提案**。当前的 **1.0 可玩版** 已有冰路、举盾回放和双频协作。双泵选边、护送闸芯和空环同步仍待原型验证。

| 想做什么 | 从这里开始 |
| --- | --- |
| 对照当前游戏 | [策划案网页版](策划/逆潮七号坝_游戏策划案.md) · [Word 版](策划/逆潮七号坝_游戏策划案.docx) |
| 修改下一版 | [Excel 工作簿](策划/outputs/undertow-20261216-future/逆潮七号坝_支援未来_重构策划案.xlsx)　先读「核心体验」「版本取舍」，再去「时间推演」改一次泵号。 |
| 找到具体玩法的代码 | [程序导览](Source/README.md)　从启动流程找到五章入口、回声、首领、存档与测试。 |
| 调整房间与角色 | [十间场景](Art/Layouts/README.md) · [人物与首领装配](Art/README.md) · [下载 Blender 源文件](https://github.com/tyy0045/undertow-dam-07/releases/download/v1.0.0/Undertow-Blender.zip) |
| 制作素材或复核效果 | [制作工具](Tools/README.md) · [制作与验收](制作与验收.md) · [归档和文件校验值](https://github.com/tyy0045/undertow-dam-07/releases/tag/v1.0.0) |

![七号坝厂房模块与检修设施](Art/Station/Powerhouse.png)

<details>
<summary><strong>在 Windows 上编译和打包</strong></summary>

1. 准备 Unreal Engine 5.9 和 C++ 编译环境。如果引擎装在自定义目录，将环境变量 `UE59` 指向该目录。
2. 运行 [BuildGame.bat](BuildGame.bat) 编译编辑器目标，再用 [Play.bat](Play.bat) 启动。也可以打开 [tenet.uproject](tenet.uproject)。
3. 运行 [PackageGame.bat](PackageGame.bat) 生成开发版，运行 `PackageGame.bat shipping` 生成发布版。[WatchDemo.bat](WatchDemo.bat) 依赖开发版。

</details>

<details>
<summary><strong>项目目录与本机配置</strong></summary>

- [Source](Source/) 是 C++ 源码，[Config](Config/) 是工程配置，[Content](Content/) 是运行资源。
- [Art](Art/) 是美术源文件，[Tools](Tools/) 是制作脚本，[策划](策划/) 保存设计文档。
- `Saved` 只收录文档配图、通关摘要和两份提取了 `UT_` 事件的验收日志。个人存档、编译缓存与独立发行包不进入源码历史。

提交配置前请检查 Android File Server 的 `SecurityToken`。新克隆的仓库可以用下面两条 Git for Windows 命令启用本地提交过滤，避免把该字段或完整的引擎日志带入版本库。

```powershell
git config --local filter.undertow-engine.clean "sed '/^[[:space:]]*SecurityToken=/d'"
git config --local filter.undertow-events.clean "sed -n '/LogTemp: Display: UT_/p'"
```

</details>
