# 七号坝 · Blender 静态场景

使用 Blender 5.3 打开 `Scenes` 中的场景。每个文件内嵌所用模型、材质和布局，采用厘米和 UE 世界坐标。同一个模块可以反复放置。场景里能单独选择每一次放置的实例。

| 章节 | A | B | 实际游玩顺序 |
|---|---|---|---|
| 01 | [配电室](Scenes/C1A.blend) | [断桥机房](Scenes/C1B.blend) | A → B |
| 02 | [分洪站](Scenes/C2A.blend) | [消力池](Scenes/C2B.blend) | A → B |
| 03 | [泵站](Scenes/C3A.blend) | [联运仓库](Scenes/C3B.blend) | B → A |
| 04 | [回声闸门](Scenes/C4A.blend) | [调度室](Scenes/C4B.blend) | A → B |
| 05 | [涡轮井](Scenes/C5A.blend) | [重返机房](Scenes/C5B.blend) | B → A |

配电室和涡轮井里都有医院外景，位于 `09 医院外景` 集合中。选中一个物件按小键盘 `.` 可快速定位，按 `/` 可以单独检查。Blender 和 UE 手性不同，场景使用 UE 的原始数值，文字以游戏镜头为准。

## 修改与交付

1. 在物体模式移动、旋转、缩放，或复制已有的道具。删除实例会从下一次导出中移除它。临时隐藏只影响 Blender 工作视图。
2. 布局只存实例的变换和参数。已有物体可在自定义属性中编辑十进制 `RGB`、`Glow`、`Surface`。基础件的表面 0、1、2 分别对应金属、水和冰。组合件使用原模型材质，只有标为 `signal` 的部分可以通过 `RGB` 变色，0 即保留原色。属性调整在 UE 加载导出的文件后生效。请保留 `SourceRow`、`Row` 和 `Part` 以便导出时找回初始数值。
3. 保存工作文件。下面命令在项目根目录执行，`blender` 可以替换为本机 Blender 可执行文件路径。此例只重发仓库布局，显式传入 `--force` 会覆盖已有的仓库 CSV。

```powershell
blender --background --factory-startup --python-exit-code 1 --python Art/Layouts/export_layouts.py -- --stage C3B --force
blender --background --factory-startup --python-exit-code 1 --python Art/Layouts/test_layouts.py -- --stage C3B
```

4. 导出的布局位于 [Content/Undertow/Layouts](../../Content/Undertow/Layouts)。编辑器重新进入该房间时会读取文件，独立版需要重新打包。检查 UE 里玩家的通行、互动距离和镜头。改变走道、碰撞、交互范围或剧情镜头时还需同步更新 UE 逻辑。

## 源模型与初始测量

[厂房设备](../Station/Dam07.blend)、[医院与街道](../Station/District.blend) 和 [基础件](../Hardware/Stock.blend) 提供几何源文件。顶点、材质或模型拓扑改动需要走模型烘焙流程。场景内的角色、回放、巡逻、活动桥板、波浪以及战斗效果仍由 UE 驱动。

首次建场所用的测量文件位于 `Saved/Stages`，由工程的 `-UndertowTest -UTDumpStages` 产生。若要补建缺失的场景，可执行以下命令。默认保留已存在的文件。重新测量会丢失手工摆放的修改，确认要以测量数据覆盖时才对指定关使用 `--force`。

```powershell
blender --background --factory-startup --python-exit-code 1 --python Art/Layouts/import_layouts.py
```

导入和导出脚本都支持 `-- --stage C1A C2B` 指定文件。省略 `--stage` 处理所有关。校验脚本在内存中试改实例及基础件的位置、旋转、缩放和表面参数，检查导出后数据，既不写回场景，也不发布结果。
