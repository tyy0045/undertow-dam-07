// A tip describes one interaction in the scene. The optional E action uses
// the exact same point as the callout, including after a turn or a floor change.
FSceneTipUT AUndertow::SceneTip() const
{
    const FVector H(0,0,112);
    const FVector P=Hero.P;
    auto Cue=[](FVector At,FString Body,uint32 Hue=IceBlue,FString Key={},float Progress=-1,bool Aim=false)
    {
        if(Key.IsEmpty())
        {
            for(const TCHAR* Token:{TEXT("Shift"),TEXT("Ctrl"),TEXT("左键"),TEXT("空格"),TEXT("F"),TEXT("Q"),TEXT("E")})
            {
                const FString Button(Token);
                const bool Hold=Body.StartsWith(TEXT("按住")+Button) || Body.StartsWith(TEXT("按住 ")+Button);
                if(Hold || Body.StartsWith(TEXT("按")+Button) || Body.StartsWith(TEXT("按 ")+Button) || Body.StartsWith(Button))
                {
                    Key=Hold?TEXT("按住 ")+Button:Button;
                    Body.RightChopInline(Body.Find(Button)+Button.Len());
                    Body.TrimStartInline();
                    if(Body.StartsWith(TEXT("，"))) Body.RightChopInline(1);
                    break;
                }
            }
        }
        return FSceneTipUT{At,Body,Key,Hue,Progress,Aim};
    };
    if(bRoute)
    {
        if(RouteGoal.IsNearlyZero() || RouteHint.IsEmpty()) return {};
        if(LevelNo==1)
        {
            if(RunNode==1 && !bTrainingJump && RouteHint.Contains(TEXT("空格")))
                return Cue(FVector(Motor07::Takeoff-11,2450,Motor07::Road(Motor07::Takeoff-11)+8),
                    TEXT("在橙线处起跳"),AmberUT,TEXT("空格"));
            if(RunNode==1 && RouteGoal.Equals(Motor07::Jack))
                return Cue(RouteGoal,RouteHint,AmberUT,{},-1,true);
            if(!RunNode) return Cue(RouteGoal+H,RouteHint,AmberUT);
            if(RunNode==1 && (P.X<540 || P.Y<1850) && GroundZ<30) return Cue(RouteGoal+H,RouteHint,AmberUT);
            if(RunNode==2 && RouteGoal.Equals(Motor07::Exit))
                return Cue(RouteGoal+FVector(0,-150,238),RouteHint);
            return Cue(RouteGoal+H,RouteHint);
        }
        if(LevelNo==2)
        {
            const bool Wheel=!Rapids.Thawed && RouteGoal.Equals(SpillUT::Wheel);
            if(Rapids.Upstairs && RouteGoal.Equals(SpillUT::Door) && P.X<1520)
                return Cue(RouteGoal+FVector(0,0,154),TEXT("进入调度室开启分洪闸"));
            const bool Hot=Wheel && P.X>=4170;
            return Cue(Wheel?RouteGoal:RouteGoal+H,RouteHint,Hot?AmberUT:IceBlue);
        }
        if(LevelNo==4)
        {
            using namespace UTDispatch;
            const bool Screen=RouteGoal.Equals(Lens[0]) || RouteGoal.Equals(Lens[1]);
            const bool Warm=RouteGoal.Equals(Relay) || RouteGoal.Equals(Booth) || RouteGoal.Equals(Lens[0]);
            if(ArchiveUT.Part==0 && !bReverse && FVector::Dist2D(P,Relay)<222 && LockFrames<ShieldTime)
                return Cue(Relay+H,TEXT("给升降梯供电"),AmberUT,TEXT("按住 空格"),float(LockFrames)/ShieldTime);
            if(Screen) return Cue(RouteGoal,RouteHint,Warm?AmberUT:IceBlue,{},bReverse?ArchiveUT.Sync/6.f:float(RecordedPulses)/Beats,true);
            return Cue(RouteGoal+H,RouteHint,Warm?AmberUT:IceBlue);
        }
        if(LevelNo==5 && SpanUT==0 && MemoryTime>=4.6f && FVector::Dist2D(P,RouteGoal)<392)
            return Cue(Echo.P+H,TEXT("与回声换位"),AmberUT,TEXT("F"));
        return Cue(RouteGoal+H,RouteHint);
    }
    if(LevelNo==1 && Calibrated<2)
    {
        const bool Cold=Calibrated==1;
        if(Cold!=bReverse)
            return Cue(Calibrators[Calibrated],Cold?TEXT("逆行，恢复备用回路"):TEXT("切回正行"),Cold?IceBlue:AmberUT,TEXT("F"),-1,true);
        return Cue(Calibrators[Calibrated],Cold?TEXT("接通备用回路"):TEXT("瞄准主继电器送电"),Cold?IceBlue:AmberUT,TEXT("左键"),-1,true);
    }
    if(LevelNo==2 && P.X<650)
    {
        const FVector Launch(-514,0,70);
        if(!bBottle) return Cue(Launch,TEXT("装备燃烧瓶"),AmberUT,TEXT("Q"));
        if(!bReverse) return Cue(Launch,TEXT("逆行，让火焰吸热"),IceBlue,TEXT("F"));
        if(P.X<-1030) return Cue(Launch,TEXT("靠近岸边"));
        const bool Ice=Tiles.ContainsByPredicate([](const FPoolTile& T){return T.Cold;});
        return Cue(FVector(FMath::Max(-436.,P.X+414.),P.Y,34),Ice?TEXT("边铺冰边前进"):TEXT("等冰面形成再走"),IceBlue,TEXT("按住 左键"));
    }
    if(bCleared) return Cue(ExitPoint+FVector(0,0,210),TEXT("穿过检修门"));
    if(LevelNo==3)
    {
        const FString Hint=SentryObjective();
        const bool Alert=Threat() || Hint.StartsWith(TEXT("Shift"));
        const float Fill=Swarm==1 && SwarmTime>0 && !Alert?SwarmTime/FFinaleUT::Windup:-1.f;
        return Cue(SentryGoal(),Hint,Alert?DangerUT:Swarm==2?IceBlue:AmberUT,{},Fill,Swarm>1);
    }
    if(LevelNo==4)
    {
        if(bReverse)
        {
            if(bGateBlocked) return Cue(FVector(700,0,212),TEXT("穿过已解锁的闸门"),IceBlue);
            const auto Refuge=GatePractice.Cover(Echo.P);
            if(!Protected()) return Cue(Refuge+H,TEXT("跟进金盾后的蓝圈"));
            return Cue(Echo.P+H,TEXT("跟紧回声，挡住冲击"),AmberUT);
        }
        const auto& Plan=GatePractice;
        if(Plan.Contacts==2) return Cue(Plan.Target()+H,TEXT("倒放举盾路线"),IceBlue,TEXT("F"));
        return Cue(Plan.Target()+H,Plan.Contacts?TEXT("举盾走到另一端"):TEXT("举盾走过两枚金环"),AmberUT,TEXT("按住 空格"));
    }
#include "FinaleMarkers.inl"
}
