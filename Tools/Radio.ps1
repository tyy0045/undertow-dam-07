param([int] $First=0)
$ErrorActionPreference = "Stop"
$channel = New-Object -ComObject SAPI.SpVoice
$channel.Voice = $channel.GetVoices('Language=804').Item(0)
$channel.Rate=1
$lines = @(
"七号坝呼叫检修员。洪水已经漫过医院的急诊入口。",
"孩子们还在楼里。把水引去东侧的旧船坞。",
"检修门断电了。用脉冲，接通左边的橙色继电器。",
"右边的电路被水冲断了。把时间倒回事故之前。",
"电力恢复。去楼上，重新接通分洪电机。",
"桥被冲走了。让火焰吸热，在水面结一条路。",
"绕过货仓，去楼上启动排水泵。医院那边撑不了多久了。",
"这道闸得两个人开。可我只派了你一个人。",
"等一下。这段录音，来自七分钟以后。",
"七分钟前的你，在桥对面。试试和他交换位置。",
"水已经引到旧船坞了。医院楼下通车了。全员安全。",
"别关掉频道。七分钟前的你，还在门外。",
"跟着我。两道冲击，都得躲在盾后。",
"两台得同时发报。先录下金台的信号，再去蓝台。",
"两翼连着地上的金环。像在闸门那样，举盾走一遍。",
"到我盾后，打中间露出的光核。",
"把雷引到地锁上。红圈一亮就闪开。",
"和泵站一样。蓝瓣用逆行，橙瓣用正行。",
"还记得电台吗？先录金核，再去蓝圈跟我同步。",
"电梯要有人一直供电。把盾留给过去的你。"
)
$folder = Join-Path $PSScriptRoot '..\Intermediate\Radio'
New-Item -Path $folder -ItemType Directory -Force | Out-Null
for($j=$First;$j -lt $lines.Count;$j++) {
    $file = New-Object -ComObject SAPI.SpFileStream
    $file.Format.Type=30
    $file.Open((Join-Path $folder ("radio{0:D2}.wav" -f $j)),3,$false)
    $channel.AudioOutputStream=$file
    $channel.Speak($lines[$j]) | Out-Null
    $file.Close()
}
python (Join-Path $PSScriptRoot 'RadioMix.py') $First
