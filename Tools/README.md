# 制作工具

只想试玩请看[启动说明](../README.md)。发行版已经带有游戏所用的网格、材质、布局和音频，运行时无需安装 Blender、Python 或 FFmpeg。

从源码打包时保留完整的 [Content](../Content/) 目录。[打包配置](../Config/DefaultGame.ini) 会将网格和材质烹制进游戏，并把 [10 份布局 CSV](../Content/Undertow/Layouts/) 与 [44 个 WAV](../Content/Undertow/Audio/) 随包分发。下面的工具仅在修改对应素材时使用。命令均从项目根目录执行。

## 改模型、材质或房间

| 目标 | 工具与输入 | 写入位置及覆盖范围 |
| --- | --- | --- |
| 修改零件形状 | 用 Blender 5.3 运行 [forge.py](forge.py)。默认读取 [Art](../Art/) 下的 `*/*.blend`，可在 `--` 后指定单个部件文件 | 每个顶层集合导出到 `Saved/Forge/<集合名>.utb`，内容变更才重写。每次都会覆盖源文件旁的同名 JSON 清单 |
| 把零件导入 UE | 编译编辑器目标后运行 [UndertowBake](../Source/tenet/UndertowBakeCommandlet.cpp)。读取目录中全部 UTB 与 `M_Metal` | 在 [Forge](../Content/Undertow/Forge/) 保存网格，复用或新建材质实例。默认跳过比 UTB 更新的网格，`-ForceBake` 会重烘全部网格 |
| 重建基础材质 | 在启用 Python 脚本支持的 UE 编辑器环境中，以 PythonScript 命令行工具运行 [materials.py](materials.py) | **清空并重建** [M_Metal、M_Flow、M_Rime](../Content/Undertow/) 的材质节点并保存，手工修改会被覆盖 |
| 移动房间里的实例 | 在 Blender 修改[场景文件](../Art/Layouts/Scenes/)，用 [export_layouts.py](../Art/Layouts/export_layouts.py) 发布 | 写入对应房间的布局 CSV。已有文件默认跳过，`--force` 才覆盖。碰撞、机关范围和镜头仍由 UE 逻辑控制 |
| 补建缺失的场景 | [import_layouts.py](../Art/Layouts/import_layouts.py) 读取 `Saved/Stages` 的初始测量 CSV、[Stock](../Art/Hardware/Stock.blend) 和[场站模型](../Art/Station/) | 写回场景目录的 `.blend`。使用 `--force` 会替换手工布置。初始测量由 `-UndertowTest -UTDumpStages` 生成 |

**只改仓库摆放**时，先按[单关导出说明](../Art/Layouts/README.md)指定 `--stage C3B` 发布，省略该参数会处理全部房间。再用 [test_layouts.py](../Art/Layouts/test_layouts.py) 核对场景和已发布的 CSV。校验还会读取本地测量文件 `Saved/Stages/C3B.csv`，新克隆的工程需要先生成它。重新进房后检查日志中的 `UT_LAYOUT C3B.csv installed`，再实际走一遍通道。

**改了网格**时，依次执行导出、烘焙和完整打包，具体命令见[从 Blender 回到游戏](../制作与验收.md#从-blender-回到游戏)。即使只导出一个源文件，烘焙仍会检查暂存目录中的其他 UTB。

## 改音效和无线电

合成脚本用 Python 3.9 及以上版本的标准库。下表列出运行各脚本时会覆盖的 WAV 文件名，省略扩展名。只需选择对应的一行，例如改钟声时运行 `python Tools/EntropyAudio.py`，同组的玻璃音也会重写。

| 脚本 | 对应素材 |
| --- | --- |
| [synthesize.py](synthesize.py) | flow、rotor、invert、cast、frost、steam、hit、pulse、gate、slam、block、end |
| [EntropyAudio.py](EntropyAudio.py) | clock_fall、clock_rise、inspection_break、inspection_reseal |
| [PassageAudio.py](PassageAudio.py) | step、accelerator、palindrome |
| [FinaleAudio.py](FinaleAudio.py) | wake、trace、rift、helix、fracture |

[Radio.ps1](Radio.ps1) 需要 Windows SAPI 中文语音和可用的 `python` 命令。它将脚本内的台词合成到 `Intermediate/Radio`，随后自动调用 [RadioMix.py](RadioMix.py)，把电台效果写入游戏的音频目录。默认重做 `radio00` 至 `radio19`。指定 `-First 15` 会处理第 15 号及以后的全部录音。

换用真人录音时，按原文件名放入 `Intermediate/Radio`，只运行混音脚本。保留 **32 kHz、单声道、16 位 PCM** 格式。[游戏加载器](../Source/tenet/Undertow.cpp) 固定跳过 44 字节 WAV 头。改词或换声后还要核对 [Radio.inl](../Source/tenet/Radio.inl) 的字幕和每句时长。

## 重做实机预览

1. 准备 [Windows 开发版](../PackageGame.bat)。在可正常渲染的环境下启动下方命令，等采集结束。若已有旧素材，先另存原来的 `Cut` 目录，避免新旧帧混在一起。

   ```powershell
   .\Dist\Windows\tenet.exe -windowed -ResX=1920 -ResY=1080 -UndertowTest -UTReel "-UserDir=$PWD\Saved\Rushes"
   ```

2. [采集代码](../Source/tenet/Playtest.inl) 按游戏事件输出 14 组 PNG。确认 `Saved/Rushes/Saved/Cut` 中有 `01_` 到 `14_` 的全部片段。普通自动演示没有启用 `-UTReel`。
3. 准备可用的 NVIDIA NVENC 编码环境和支持 `h264_nvenc` 的 FFmpeg。运行 `python Tools/preview.py ffmpeg`，或将末尾的 `ffmpeg` 替换为程序路径。[preview.py](preview.py) 以 30 帧每秒拼接画面，用游戏内 WAV 重新混音，覆盖 `Saved/Rushes/Saved/Sequence.wav` 和 `Dist/Undertow-Gameplay.mp4`。
