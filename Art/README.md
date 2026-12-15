# 逆潮 · 七号坝　/　Blender 美术源文件

建议先用 Blender 5.3 打开三份装配文件，按空格播放。它们用于预览，直接修改预览不会改变游戏模型。

- [检修员转台](Suit/Review/Assembly.blend)　6 秒循环。对应 [头盔、背包、护甲和工具](Suit/Diver.blend)、[防水内衬](Suit/Liner.blend)。
- [护盾展开](Suit/Review/Deployment.blend)　查看伸缩梁、转环和翼板。对应 [盾牌部件](Suit/TideWall.blend)。
- [守闸者装配](Warden/Review/Leviathan_Rig.blend)　8 秒循环。对应 [机械鳍、快门、轮组和碎片](Warden/Leviathan.blend)。
- [关卡索引](Layouts/README.md)　10 个场景分开保存，双击目录里的文件即可单独看每间房。另有 [厂房设备](Station/Dam07.blend)、[医院街景](Station/District.blend)、[涡轮外环和冰晶](Hardware/Annulus.blend)、[型材](Hardware/Stock.blend)。

建模采用厘米。网格文件中每个一级集合对应一个独立的 UE 部件，collection.instance_offset 是装配原点。Blender 和 UE 的坐标系手性不同，导出时保留坐标，以 UE 镜头下的文字方向为准。每份源文件旁的 JSON 给出三角面与材质表。

压缩包中的场景、模型、装配文件均可独立打开。若要重新导入 UE，请在完整项目根目录运行 Tools/forge.py 和 UndertowBake。场景物件的变换使用单独的布局导出脚本。UE 工程负责光照、交互、动画采样、材质效果和运行时的组装。预览渲染与实时画面会有差别。
