// Same pump room, seven minutes later. The crossing uses the spatial log
// collected on the outbound leg. Direct chapter starts have a short backup.
void AUndertow::BuildRecall()
{
    using namespace Motor07;
    BuildMotorHall(true);
    RunWave=.32f; SpanUT=0; MemoryTime=RelayLift=0;
    Hero.P=Exit+FVector(0,205,0); Hero.Pitch=-13; Hero.Yaw=90;
    RouteGoal=FVector(465,0,680);
    RouteName=TEXT("分洪机房   /   七分钟后");
    DamClock=12240;
    bReverse=true; bEcho=true; Echo=Hero;
    SaveRouteCheckpoint(Hero.P);
    if(TraceUT.Num()<20)
    {
        TraceUT.Reset();
        for(int I=0;I<101;++I)
        {
            FTimePose Sample;
            Sample.P=I<73?FVector(4080-56*I,0,680):FVector(0,-(I-73)*45,680);
            Sample.Direction=I<73?FVector(-1,0,0):FVector(0,-1,0);
            Sample.Yaw=Sample.Direction.Rotation().Yaw;
            Sample.Step=I*.12f;
            Sample.Moving=true; TraceUT.Add(Sample);
        }
    }
    LegUT=TraceUT.Num()-1;
    while(LegUT>0 && !(TraceUT[LegUT].P.X>=3390 && TraceUT[LegUT].P.Z>=667 && FMath::Abs(TraceUT[LegUT].P.Y)<460)) --LegUT;
    if(LegUT==0 && TraceUT[0].P.X<3200)
    {
        // If a long crossing exhausted the spatial buffer, replay only
        // the bridge end, never an unrelated part of the lower floor.
        LegUT=TraceUT.Num()-1;
        while(LegUT>0 && TraceUT[LegUT].P.X<3190 && TraceUT[LegUT-1].P.Z>=667) --LegUT;
        FTimePose Rescue; Rescue.P=Stop; TraceUT.Insert(Rescue,LegUT);
    }
    UE_LOG(LogTemp,Display,TEXT("UT_RECALL motor-hall samples=%d anchor=%d"),TraceUT.Num(),LegUT);
    // North-side counterweight cage descends into the turbine's service bore.
    for(int S:{-1,1})
    {
        for(int T:{-1,1}) Box(FVector(769+548*S,-2390+424*T,340),FVector(43,42,2930),Steel);
        Box(FVector(-786,-2380+356*S,7),FVector(79,74,529),Steel);
        Box(FVector(-741,-2380+317*S,7),FVector(14,23,514),IceBlue,Flat,2);
    }
    Box(FVector(-832,-2380,0),FVector(95,812,596),0x204559,Flat,1.35f);
    Box(FVector(110,-2380,-339),FVector(1960,934,140),Steel);
}

void AUndertow::StepRecall(const FTimeKeys& K)
{
    using namespace Motor07;
    FVector& P=Hero.P;
    RouteStatus=TEXT("回声定位    /    1F");
    if(SpanUT==0)
    {
        P.X=FMath::Clamp(P.X,-620.,553.);
        P.Y=FMath::Clamp(P.Y,-1530.,408.);
        GroundZ=P.Z=680;
        // Play back the actual last crossing, not an X-monotonic path.
        MemoryTime=FMath::Min(MemoryTime+DT,4.6f);
        const float Sample=(TraceUT.Num()-1)+(LegUT-TraceUT.Num()+1)*FMath::SmoothStep(0.f,4.6f,MemoryTime);
        const int32 I=FMath::Clamp(FMath::FloorToInt(Sample),0,TraceUT.Num()-1);
        Echo=TraceUT[I]; bEcho=true;
        if(I+1<TraceUT.Num()) Echo.P=FMath::Lerp(Echo.P,TraceUT[I+1].P,Sample-I);
        RouteGoal=FVector(438,0,680);
        const bool Near=FVector::Dist2D(P,RouteGoal)<392;
        RouteHint=!Near?TEXT("走到断桥边，认出七分钟前的自己"):
            MemoryTime<4.6f?TEXT("这是你第一次过桥的记录"):TEXT("按 F，借回声的位置跨过断桥");
        if(K.Flip && Near && MemoryTime>=4.6f)
        {
            const FVector Origin=P;
            P=Echo.P; Echo.P=Origin; GroundZ=P.Z=680;
            Hero.Yaw=-90; Hero.Pitch=-10;
            Burst(P,IceBlue,58); Play(TEXT("rift")); Invert(); Shake=.21f;
            SaveRouteCheckpoint(P); SpanUT=1; MemoryTime=0;
        }
        return;
    }
    MemoryTime+=DT; bEcho=MemoryTime<1.2f;
    if(SpanUT==1)
    {
        P.X=FMath::Clamp(P.X,3481.,4555.);
        P.Y=FMath::Clamp(P.Y,-2640.,1542.);
        RouteGoal=FVector(3610,-2390,680);
        RouteHint=TEXT("沿机房北墙，找到涡轮井的升降笼");
        if(P.Y<-2120) SpanUT=2;
    }
    else if(SpanUT==2)
    {
        P.Y=FMath::Clamp(P.Y,-2730.,-2030.);
        P.X=FMath::Clamp(P.X,535.,4430.);
        RouteGoal=FVector(790,-2390,680);
        RouteHint=TEXT("走入黄色升降笼，下到涡轮井");
        if(P.X<1055) { SpanUT=3; Play(TEXT("slam"),.45f); }
    }
    else if(SpanUT==3)
    {
        RouteStatus=TEXT("升降笼    /    1F → B2");
        RelayLift=FMath::Min(1.f,RelayLift+DT*.343f);
        P.X=FMath::Clamp(P.X,446.,1120.);
        P.Y=FMath::Clamp(P.Y,-2670.,-2100.);
        GroundZ=P.Z=680-950*FMath::SmoothStep(0.f,1.f,RelayLift);
        RouteGoal=FVector(-598,-2380,-270);
        RouteHint=TEXT("涡轮正在超速，守闸者拒绝分洪");
        if(RelayLift>=1) { SpanUT=4; Shake=.16f; Play(TEXT("gate")); }
    }
    else
    {
        RouteStatus=TEXT("涡轮井    /    B2");
        GroundZ=P.Z=-270;
        P.X=FMath::Clamp(P.X,-677.,1100.);
        P.Y=FMath::Clamp(P.Y,-2640.,-2130.);
        RouteGoal=FVector(-598,-2380,-270);
        RouteHint=TEXT("进入涡轮大厅，让泄洪闸保持开启");
        if(P.X<-447) CompleteRoute();
    }
}

FTimeKeys AUndertow::PilotRecall()
{
    FTimeKeys K;
    if(!SpanUT)
    {
        if(FVector::Dist2D(Hero.P,FVector(407,0,680))>63)
            Motor07::LookWalk(K,Hero,FVector(407,0,680));
        else K.Look=FVector2D(-Hero.Yaw,-7-Hero.Pitch).GetClampedToMaxSize(2.9);
        if(MemoryTime>3.76f) RoutePhoto(1);
        K.Flip=MemoryTime>=4.6f;
    }
    else
    {
        Motor07::LookWalk(K,Hero,SpanUT==1?FVector(3630,-2390,680):FVector(-569,-2380,-270));
        if(SpanUT==2 && Hero.P.X<2870) RoutePhoto(2);
        if(SpanUT==3 && GroundZ<252) RoutePhoto(3);
    }
    return K;
}

void AUndertow::DrawRecall()
{
    using namespace Motor07;
    DrawMotorHall(true);
    const FVector C(775,-2380,680-950*FMath::SmoothStep(0.f,1.f,RelayLift));
    Box(C-U*33,FVector(1010,847,70),Steel);
    for(int S:{-1,1})
    {
        for(int T:{-1,1})
        {
            const FVector P=C+FVector(471*S,385*T,0);
            Box(P+U*216,FVector(37,31,431),Rail);
            Bar(P+U*445,FVector(P.X,P.Y,1900),12,Ink);
            Box(P+U*268,FVector(42,39,109),Lamp,Flat,2.1f);
        }
        Box(C+FVector(0,385*S,103),FVector(953,16,13),Rail);
        Box(C+FVector(0,385*S,409),FVector(990,52,56),Rail);
        Box(C+FVector(0,360*S,382),FVector(817,23,14),IceBlue,Flat,2.05f);
    }
    if(!SpanUT)
    {
        for(int32 I=LegUT;I<TraceUT.Num();I+=2)
            Box(TraceUT[I].P+U*16,FVector(29,17,9),AmberUT,FRotator(0,TraceUT[I].Yaw,0),2.3f);
        Ring(Echo.P+U*7,149,11,AmberUT,2.6f,34,.84f,FlowTime*2);
    }
}
