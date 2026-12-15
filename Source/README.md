# 七号坝程序导览

先在 [Undertow.cpp](tenet/Undertow.cpp) 的 `StepGame` 打断点，看 `LevelNo` 和 `bRoute`。这两个值能定位正在运行的房间。到了涡轮大厅，再看 `Finale.Act`。

本文对应现有可玩版。首关双泵选边、推闸芯走盾路和空环连续同步属于 [Excel 2.0 重构提案](../策划/outputs/undertow-20261216-future/逆潮七号坝_支援未来_重构策划案.xlsx)。对照提案改代码时，请先确认下文所列的现行判定。

## 从启动到一帧

1. [tenet.cpp](tenet/tenet.cpp) 注册游戏模块。[DefaultEngine.ini](../Config/DefaultEngine.ini) 指定引擎入口地图 `Entry`、游戏模式 `UndertowMode` 和视口 `StationViewport`。游戏模式创建玩家 `AUndertow` 和界面 `AUndertowHUD`。
2. `BeginPlay` 调用 `SetupWorld`。标题画面借用 `Stage(2)` 的溢洪道，默认选中第一章。玩家开始后才执行 `Stage(Selected)`。在标题页看到 `LevelNo == 2` 是正常现象。
3. `Tick` 调用 `Mix` 和 `ReadInput`，把输入累积到 `Pending`。每个模拟步长为 1/60 秒，依次执行 `StepGame` 和 `UpdateEntropy`。自动测试用 `TestInput` 替代玩家输入。单帧最多累积 0.1 秒。
4. `StepGame` 先处理暂停、过场、重试与转场，再更新移动并按房间分派玩法。模拟结束后，有图形输出时调用 `UpdateLights` 和 `DrawScene`。

[Undertow.h](tenet/Undertow.h) 声明玩家状态、输入 `FTimeKeys` 和姿态 `FTimePose`。多数玩法函数在 `Undertow.cpp` 末尾包含的 `.inl` 文件中实现，共用同一个玩家对象。修改单次按键时，同时检查 `ReadInput`、`Pending` 的保留与清空，以及 `TestInput`。

## 五章实际游玩顺序

每章有两个房间。布局名末尾的 A 表示 `bRoute == false`，B 表示 `bRoute == true`。**第三、五章先进入 B**。下表按主线顺序排列。

| 章节 | 先进入 | 再进入 |
| --- | --- | --- |
| 1 | C1A 配电室的 [`Tutorial`](tenet/Campaign.inl) 检查两次校验 | C1B 分洪机房的 [`StepRun` 与 `BridgeStep`](tenet/Run.inl) 处理冲刺、跳跃和断桥 |
| 2 | C2A 溢洪道的 [`RiverStep`](tenet/Undertow.cpp) 处理投瓶、冰面与落水 | C2B 消力池的 [`StepRapids`](tenet/Rapids.inl) 处理急流、水轮与高架廊桥 |
| 3 | C3B 联运仓库的 [`StepInfiltration`](tenet/Infiltration.inl) 处理潜行、巡灯和货箱路线 | C3A 离心泵站的 [`SentryStep`](tenet/Sentries.inl) 处理引雷与光瓣 |
| 4 | C4A 回声闸门的 [`EchoLock`](tenet/Campaign.inl) 检查两次掩护 | C4B 调度站的 [`StepArchive`](tenet/Archive.inl) 处理举盾供电、升降梯和双频发报 |
| 5 | C5B 分洪机房的 [`StepRecall`](tenet/Recall.inl) 回放首章过桥轨迹并换位 | C5A 涡轮大厅的 [`HallStep`](tenet/Finale.inl) 控制守闸者各幕与结局 |

换房走错时，先查 `StepGame` 的 `Transition` 分支，再查 [Routes.inl](tenet/Routes.inl) 中的 `EnterRoute` 和 `CompleteRoute`。第三章的 `Stage(3, true)` 会跳过仓库，直接进入泵站。

## 回声和首领排错

| 现象 | 先查哪里 |
| --- | --- |
| 第五章没有复现第一章的走法 | [Run.inl](tenet/Run.inl) 按移动距离写入 `TraceUT`。[BuildRecall](tenet/Recall.inl) 在少于 20 个样本时生成备用轨迹。要验证真实记录，请从第一章连续游玩。 |
| 多站一秒，盾却没有多停一秒 | [RecordPose](tenet/Campaign.inl) 对闸门和断翼共用一套采样。举盾进入首个接点才开始记录。位置和盾姿都不变时跳过重复帧。查看 [EchoPractice.h](tenet/EchoPractice.h) 的接点参数和 `GatePractice.Contacts`。 |
| 看见盾却没挡住冲击 | [Protected](tenet/Undertow.cpp) 检查回声存在、举盾状态，以及玩家相对回声和守闸者的平面位置。闸门查 `GateWave` 和 `GatePractice.Catches`，断翼查 `Armor` 和 `Echo.Guard`。 |
| 调度站与终局回放表现不同 | [StepArchive](tenet/Archive.inl) 自行维护 `History`，供电时锁定有效姿态，发报时逆序取样。终局双心由 `HallStep` 判断同步，主线有 0.72 秒宽限，双向夹击要求回放当帧同时命中。 |

[FinaleData.h](tenet/FinaleData.h) 定义幕次、时长和目标坐标。幕次依次是 0 入场、1 断翼、2 引雷、3 光冕、4 双心、5 崩解。[Finale.inl](tenet/Finale.inl) 的 `StartAct` 负责切幕，`RetryFinale` 负责重试，`FinaleCamera` 控制镜头。首领外形与机械动作在 [DrawWarden](tenet/Warden.inl)。

## 存档、画面与声音

- **重试与续读**　[SaveRouteCheckpoint 和 ResetRoute](tenet/Routes.inl) 管当前房间内的复位。[SaveShift 和 ReadShift](tenet/Shift.inl) 保存房间或首领幕次、过桥轨迹等数据。正式档为 `Saved/SaveGames/Dam07.sav`，测试档为 `ReplayCheck.sav`。改存档字段时同步检查版本号、读写顺序和校验值。
- **场景和镜头**　[StageArt.inl](tenet/StageArt.inl) 的 `Flush` 在建场时调用 [PlaceLayout](tenet/Layouts.inl)，加载 [布局 CSV](../Content/Undertow/Layouts)。移动静态物体后，另查房间内的通行判定和 `CameraBoxes`。越肩镜头查 [Eye 和 Gaze](tenet/Campaign.inl)，角色姿态查 [DrawOperative](tenet/Operative.inl)。
- **提示与界面**　场景提示的触发条件在 [SceneTip.inl](tenet/SceneTip.inl)，投影绘制在 [DrawInteraction](tenet/StationViewport.cpp)。常驻时钟、生命和章节信息在 [DrawHUD](tenet/Overlay.cpp)。
- **音频与字幕**　[Play](tenet/Undertow.cpp) 按资源名读取 [WAV](../Content/Undertow/Audio)，跳过 44 字节文件头，按 32 kHz 单声道播放。更换无线电时一起核对 [Radio.inl](tenet/Radio.inl) 中的 `Broadcast` 时长表、`Transmission` 文本和 `FirstRadio` 去重。

## 复现与自动检查

首次从仓库构建时，请先准备 UE 5.9、C++ 工具链和 Windows SDK。若引擎安装在其他目录，可用环境变量 `UE59` 指定引擎根目录。在项目根目录的 PowerShell 中逐行执行，先编译编辑器模块，再打包 Development 版本。每步成功后再继续。

```powershell
.\BuildGame.bat
.\PackageGame.bat
& .\Dist\Windows\tenet.exe -UndertowTest -UTReport -unattended "-UserDir=$PWD\Saved\Smoke"
```

[Playtest.inl](tenet/Playtest.inl) 的 `CheckRules` 先检查关键规则，`TestInput` 再驱动主线和双向夹击。默认从第一章跑完后还会尝试续读终局第四幕。附加 `-UTParkour` 可检查楼梯和货箱路线。附加 `-UTStart=4` 可从第四章定位问题，但会跳过完整主线的续读验证。

测试进程退出后，核对本次运行时间和 `Saved/Smoke/Saved/Playthrough.txt` 内的 `test` 字段。若报告缺失或仍是旧文件，在同目录的 `Logs` 中搜索 `UT_RULES`、`UT_TEST FAIL`、`UT_SAVE` 和 `UT_RESUME`。提前失败可能来不及写报告。
