// Contextual cues for the four acts. Shared with E through SceneTip().
    const auto& F=Finale;
    const int32 Here=PadAt(P);
    if(F.Act==1)
    {
        if(bReverse)
        {
            const int32 Open=Echo.Guard?PadAt(Echo.P):-1;
            if(Open>=0 && Armor[Open]>0 && Protected())
                return Cue(LensPoint,TEXT("盾已展开，击中光核"),IceBlue,TEXT("按住 左键"),1-Armor[Open]/8.f,true);
            if(Threat() && !Protected() && DashCool<=0) return Cue(P+H,TEXT("冲出红圈"),DangerUT,TEXT("Shift"));
            const FVector Cover=Echo.P+(Echo.P-Warden).GetSafeNormal2D()*180;
            if(Open>=0 && Armor[Open]>0)
                return Cue(Cover+H,TEXT("进入金盾后的蓝圈"),IceBlue);
            const int32 Other=Armor[0]>0?0:1;
            const FVector NextCover=Pads[Other]+(Pads[Other]-Warden).GetSafeNormal2D()*180;
            if(Charged[Other]>0) return Cue(NextCover+H,TEXT("跟上移动的金盾"),IceBlue);
            return Cue(Cover+H,TEXT("本次录制即将结束"),AmberUT);
        }
        auto Need=[&](int32 I){return I>=0 && Armor[I]>0 && Charged[I]<FFinaleUT::Hold;};
        if(!Need(0) && !Need(1))
            return Cue(LensPoint,TEXT("倒放，在盾后攻击光核"),IceBlue,TEXT("F"),-1,true);
        if(Need(Here))
            return Cue(Pads[Here]+H,TEXT("举盾经过金环"),AmberUT,TEXT("按住 空格"),-1);
        const int32 I=Need(0)?0:1;
        return Cue(Pads[I]+H,Need(1-I)?TEXT("举盾走过两枚金环"):TEXT("举盾走到另一端"),AmberUT);
    }
    if(F.Act==2)
    {
        if(!Marks.IsEmpty())
            return Threat()?Cue(Marks[0].P+H,TEXT("冲出红圈"),DangerUT,TEXT("Shift"),1-Marks[0].Age/1.04f):
                Cue(Marks[0].P+H,TEXT("落点已锁定"),IceBlue);
        return F.Charge>0?Cue(F.Well(F.Fault)+H,TEXT("站稳，等红圈锁定"),AmberUT,{},F.Charge/FFinaleUT::Windup):
            Cue(F.Well(F.Fault)+H,TEXT("站进金圈，引雷击破地锁"),AmberUT);
    }
    if(F.Act==3)
    {
        const FVector Petal=F.Halo(F.Index());
        const uint32 Hue=F.Cold()?IceBlue:AmberUT;
        for(const auto& Wave:Waves)
        {
            const double Gap=FVector::Dist2D(P,Warden)-Wave.R;
            if(!Wave.Hit && Gap>0 && Gap<565 && DashCool<=0)
                return Cue(Petal,TEXT("迎着红波冲过去"),DangerUT,TEXT("Shift"),-1,true);
        }
        if(F.Cold()!=bReverse)
            return Cue(Petal,F.Cold()?TEXT("逆行，匹配蓝色光瓣"):TEXT("正行，匹配橙色光瓣"),Hue,TEXT("F"),-1,true);
        return F.Bloom<FFinaleUT::BloomTime?
            Cue(Petal,TEXT("瞄准光瓣，等它展开"),Hue,{},F.Bloom/FFinaleUT::BloomTime,true):
            Cue(Petal,TEXT("击碎光瓣"),Hue,TEXT("按住 左键"),F.Hits/6.f,true);
    }
    if(F.Act==4)
    {
        const int32 Gold=F.CoreSide()?1:0;
        const int32 Needed=9-F.Hits%9;
        if(!bReverse && RecordedPulses<Needed)
        {
            if(Here!=Gold) return Cue(Pads[Gold]+H,TEXT("站进金圈，录制金核脉冲"),AmberUT);
            return Cue(F.Heart(false),TEXT("录制金核脉冲"),AmberUT,TEXT("按住 左键"),float(RecordedPulses)/Needed,true);
        }
        if(Here!=1-Gold) return Cue(Pads[1-Gold]+H,TEXT("移到蓝圈，让回声接手"));
        if(!bReverse) return Cue(F.Heart(true),TEXT("倒放金核脉冲"),IceBlue,TEXT("F"),-1,true);
        return Cue(F.Heart(true),TEXT("与回声同步，击中蓝核"),IceBlue,TEXT("按住 左键"),(F.Hits%9)/9.f,true);
    }
    return {};
