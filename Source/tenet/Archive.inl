// Dispatch 07. The shield energises the relay while the operator boards
// the car. The upper booth then needs two transmission keys at once.
namespace UTDispatch
{
    const FVector Relay(450,-1210,0), Car(1070,462,0);
    const FVector Booth(-1990,465,750), Second(-1990,1650,750);
    const FVector Door(-3240,0,750), Leave(-3240,-2640,750);
    const FVector Lens[2]={{-3930,465,974},{-3930,1650,974}};
    constexpr uint32 Coal=0x132025, Copper=0x854526, Face=0xB4B4A5, Jade=0x395955;
    constexpr int32 ShieldTime=72, Beats=9;
}

void AUndertow::ResetArchive()
{
    auto& A=ArchiveUT;
    A.Sync=RecordedPulses=LockFrames=0;
    RewindDelay=0;
    if(A.Part==1) A.Part=0;
    A.Car=A.Part>=2?1:0;
    A.Door=A.Part==3?1:0;
    Hero.Yaw=A.Part==3?-90:A.Part==2?180:0;
    Hero.Pitch=-9;
}

void AUndertow::BuildArchive()
{
    using namespace UTDispatch;
    ArchiveUT=FArchiveUT(); ResetArchive();
    Hero.P=FVector(-2245,-1230,0); GroundZ=0;
    SaveRouteCheckpoint(Hero.P);
    RouteName=TEXT("分洪调度台");
    RouteGoal=Relay;
    RouteHint=TEXT("给检修梯供电，前往楼上电台");

    const FVector Up(0,0,1);
    const FRotator Flat=FRotator::ZeroRotator, Wall(90,0,0);
    auto Solid=[&](FVector P,FVector Size,uint32 Dye)
    { Box(P,Size,Dye); CameraSolid(P,Size); };
    // A concrete radio bunker with acoustic timber panels and cable chases.
    Solid(FVector(-1245,-280,1770),FVector(6820,5890,123),Coal);
    Solid(FVector(-1060,-994,-74),FVector(6270,2100,148),Jade);
    Solid(FVector(-1780,1070,674),FVector(4660,2390,152),Jade);
    Solid(FVector(-3230,-1604,674),FVector(1740,2958,152),Coal);
    Solid(FVector(1880,-275,810),FVector(175,5870,2280),Jade);
    Solid(FVector(-4370,-270,810),FVector(193,5830,2280),Coal);
    for(int Y:{-3130,2440}) Solid(FVector(-1200,Y,706),FVector(6240,121,2220),Jade);
    for(int I=0;I<20;++I)
    {
        const int X=-4010+293*I;
        Box(FVector(X,960,1680),FVector(244,2810,92),I%2?Copper:Coal);
        Box(FVector(X,340,1650),FVector(144,1160,26),0xFBE7BC,Flat,1.1f);
        Box(FVector(X,2260,1140),FVector(69,148,814),Copper);
        Box(FVector(X,-1950,259),FVector(211,82,790),Coal);
        Box(FVector(X,-1904,381),FVector(93,20,29),I%3?AmberUT:IceBlue,Flat,1.5f);
        for(int J=0;J<4;++J)
        {
            Box(FVector(X,-1740+425*J,0),FVector(286,419,4),I%3?Jade:0x435E58);
            if(X<455) Box(FVector(X,193+556*J,750),FVector(282,546,5),0x536A63);
        }
    }
    for(int S:{-1,1})
    {
        for(int I=0;I<6;++I)
            Drum(FVector(-1740,S*136-339,380+I*51),19,4210,I%2?Copper:Coal,Wall);
        Box(FVector(-1740,S*52-216,164),FVector(4210,84,344),Jade);
        Box(FVector(-1740,S*223-410,551),FVector(4210,12,17),AmberUT,Flat,1.26f);
    }
    for(int I=0;I<4;++I)
    {
        ArtPart(TEXT("StationTransformer"),FVector(-1900+575*I,-1930,0),FRotator(0,-90,0),FVector(.73,.89,.89));
        ArtPart(TEXT("StationTruss"),FVector(-2140+974*I,-1075,764),Flat,FVector(1,1.66,1));
        ArtPart(TEXT("StationFan"),FVector(-4180,200+556*I,1450),FRotator(0,180,0));
    }
    // Switchgear and analog current meters.
    for(int I=0;I<7;++I)
    {
        const FVector V(1530,-1730+230*I,244);
        if(ArtPart(TEXT("StationGauge"),FVector(V.X,V.Y,0),Flat,FVector(1.55,1.26,1.85))) continue;
        Box(V,FVector(205,220,602),Coal);
        Box(V-FVector(106,0,21),FVector(17,204,540),Face);
        Drum(V+FVector(-119,0,111),80,15,Coal,Wall);
        Drum(V+FVector(-131,0,111),64,12,0xF5D593,Wall,.75f);
        Bar(V+FVector(-139,0,62),V+FVector(-139,-46+I*14,151),7,Coal);
        for(int J=0;J<5;++J)
            Box(V+FVector(-124,0,-211+43*J),FVector(24,133,19),J%3?Jade:Copper);
    }
    for(int S:{-1,1})
    {
        const FVector V=Car+FVector(522*S,555,830);
        Box(V,FVector(61,73,1770),Coal);
        Box(V-FVector(0,44,0),FVector(16,21,1720),IceBlue,Flat,2);
        for(int I=0;I<3;++I)
        {
            const float Y=I*180+1130;
            Box(FVector(-3164+S*676,-Y,1167),FVector(309,153,630),Copper);
            for(int J=0;J<5;++J)
                Box(FVector(-3164+S*510,-Y,931+J*111),FVector(56,114,42),Face);
        }
        Solid(Door+FVector(566*S,-116,338),FVector(493,91,687),Jade);
        Box(Door+FVector(318*S,-48,321),FVector(19,12,634),IceBlue,Flat,1.7f);
    }
    Solid(Door+FVector(0,-116,817),FVector(1670,96,341),Coal);
    for(int I=0;I<2;++I)
    {
        const FVector V=Lens[I];
        Solid(V-FVector(141,0,0),FVector(238,992,418),Coal);
        Box(V-FVector(17,0,0),FVector(24,942,360),Jade);
        Box(V+FVector(0,0,41),FVector(14,885,220),0x09161B);
        Box(V+FVector(119,0,-165),FVector(261,998,122),Copper);
        for(int J=-7;J<=7;++J)
        {
            Drum(V+FVector(167,J*58,-82),18,61,Coal);
            Box(V+FVector(68,J*58,-91),FVector(49,22,28),I?IceBlue:AmberUT,Flat,.9f);
        }
    }
    for(int I=0;I<13;++I)
    {
        const FVector V(-3370+282*I,2164,1048);
        Box(V,FVector(273,195,612),Coal);
        for(int J=0;J<8;++J)
        {
            Box(V+FVector(0,-111,244-J*70),FVector(236,22,56),J%2?Jade:0x354540);
            Box(V+FVector(65,-127,244-J*70),FVector(39,11,19),I%3?AmberUT:IceBlue,Flat,1.4f);
        }
    }
    Box(Leave+FVector(0,-214,312),FVector(641,54,612),0x266572,Flat,1.9f);
}

void AUndertow::StepArchive(const FTimeKeys& K)
{
    using namespace UTDispatch;
    auto& A=ArchiveUT;
    auto& P=Hero.P;
    auto On=[&](const FVector& V){ return FVector::Dist2D(P,V)<222; };
    auto ClearTape=[&]()
    {
        BeginRecording(); RewindDelay=0; A.Sync=0;
    };
    if(A.Part==1)
    {
        A.Car=FMath::Min(1.f,A.Car+DT*.41f);
        GroundZ=750*FMath::SmoothStep(0.f,1.f,A.Car);
        P=FVector(LastFoot.X,LastFoot.Y,GroundZ);
        Hero.Yaw=FRotator::NormalizeAxis(Hero.Yaw+FMath::Clamp(FRotator::NormalizeAxis(180.f-Hero.Yaw),-1.7f,1.7f));
        RouteHint=TEXT("前往楼上电台"); RouteGoal=Booth;
        RouteStatus=TEXT("检修梯    1F → 2F");
        if(A.Car>=1)
        {
            A.Part=2; ClearTape(); Shake=.18f; Play(TEXT("block"));
            SaveRouteCheckpoint(P); Hero.Yaw=180;
            FirstRadio(13);
        }
        return;
    }
    if(A.Part==0)
    {
        P.X=FMath::Clamp(P.X,-3830.,1340.);
        if(LastFoot.Y>-701) P.X=FMath::Max(640.,P.X);
        P.Y=FMath::Clamp(P.Y,-1810.,P.X>=640?816.:-701.);
        RouteName=TEXT("调度站   /   配电室");
        RouteGoal=Relay;
        RouteHint=On(Relay)?TEXT("橙圈内按住空格，录制供电"):TEXT("到配电柜前的橙圈举盾");
        RouteStatus=FString::Printf(TEXT("供电    %.1f / 1.2 s"),LockFrames/60.f);
        if(!bReverse && LockFrames>=ShieldTime) RouteHint=TEXT("按 F 回放，赶往升降梯");
    }
    else
    {
        P.X=FMath::Clamp(P.X,-3490.,1340.);
        const bool Pass=A.Part==3 && A.Door>.47f && P.X<-2990;
        if(LastFoot.Y<-80) P.X=FMath::Clamp(P.X,-3488.,-2992.);
        P.Y=FMath::Clamp(P.Y,Pass || LastFoot.Y<-80?-2680.:62.,P.X>480?855.:1900.);
        if(A.Part==3)
        {
            A.Door=FMath::Min(1.f,A.Door+DT*.91f);
            RouteStatus=TEXT("停机指令已发送");
            RouteHint=TEXT("穿过侧门，抄近路去涡轮机房");
            RouteGoal=P.Y<120?Leave:Door+FVector(0,166,90);
            if(On(Leave)) CompleteRoute();
            return;
        }
        RouteName=TEXT("调度站   /   双频电台");
        RouteHint=TEXT("站上橙圈，瞄准橙色波形屏");
        RouteGoal=Booth;
        RouteStatus=FString::Printf(TEXT("发报    %02d / 9"),RecordedPulses);
        if(On(Booth))
        {
            RouteHint=TEXT("按住左键 录制金色信号");
            RouteGoal=Lens[0];
        }
        if(RecordedPulses>=Beats)
        {
            RouteGoal=Second;
            RouteHint=On(Second)?TEXT("按 F 回放，朝蓝屏持续发报"):TEXT("金色信号已录好，移到蓝圈");
        }
        if(K.Center && On(bReverse?Second:Booth) && (bReverse || RecordedPulses<Beats))
        {
            const auto AimUT=Facing(Lens[bReverse?1:0]);
            Hero.Yaw=AimUT.X; Hero.Pitch=AimUT.Y;
        }
        if(Hero.Fire && On(bReverse?Second:Booth) && PulseHit(Lens[bReverse?1:0],191))
        {
            Hero.OnTarget=true; HitFlash=.14f; Hero.Aim=Lens[bReverse?1:0];
            Burst(Hero.Aim,bReverse?IceBlue:AmberUT,7);
        }
    }
    if(!bReverse)
    {
        const auto Tally=[&](const FTimePose& Sample,int Delta)
        {
            if(Sample.Guard && FVector::Dist2D(Sample.P,Relay)<222) LockFrames+=Delta;
            if(Sample.Fire && Sample.OnTarget) RecordedPulses+=Delta;
        };
        if(History.Num()>=LifeFrames) { Tally(History[0],-1); History.RemoveAt(0,1,EAllowShrinking::No); }
        Tally(Hero,1); History.Add(Hero);
        if(K.Flip && (A.Part==0?LockFrames>=ShieldTime:RecordedPulses>=Beats && On(Second)))
        {
            Echo=Hero; Hero.Guard=false; bEcho=true; Invert();
            if(A.Part==0)
            {
                // A recorded grip on the relay holds the contact until
                // the lift takes the live operator, just like the gate.
                while(History.Num()>1 && !(History.Last().Guard &&
                    FVector::Dist2D(History.Last().P,Relay)<222)) History.Pop(EAllowShrinking::No);
                Echo=History.Last(); Echo.Moving=false;
                Hero.Yaw=70;
            }
            else { const auto AimUT=Facing(Lens[1]); Hero.Yaw=AimUT.X; Hero.Pitch=AimUT.Y; }
        }
        return;
    }
    if(History.IsEmpty() || K.Flip)
    {
        ClearTape(); Play(TEXT("invert")); Notice(TEXT("录制已重置，再试一次")); return;
    }
    if(A.Part!=0) Echo=History.Pop(EAllowShrinking::No);
    if(Echo.Fire) EchoBeam=.1f;
    if(A.Part==0)
    {
        const FVector Pad=Car;
        RouteGoal=Pad;
        RouteHint=TEXT("进入货梯蓝圈，回声替你供电");
        const bool Powered=Echo.Guard && FVector::Dist2D(Echo.P,Relay)<222;

        if(Powered && On(Pad))
        {
            A.Part=1; Play(TEXT("gate")); Shake=.17f;
            Hero.Moving=false;
        }
    }
    else
    {
        RouteGoal=Lens[1]; RouteHint=TEXT("按住左键 同步发送蓝色信号");
        RouteStatus=FString::Printf(TEXT("同步发报     %d / 6"),A.Sync);
        if(Echo.Fire && Echo.OnTarget && On(Second) && K.Fire && PulseHit(Lens[1],191))
        {
            if(++A.Sync>=6)
            {
                A.Part=3; ClearTape(); Play(TEXT("gate")); Shake=.2f;
                SaveRouteCheckpoint(Second); Burst(Door+FVector(0,0,281),IceBlue,41);
            }
        }
    }
}

FTimeKeys AUndertow::PilotArchive()
{
    using namespace UTDispatch;
    const auto& A=ArchiveUT;
    const FVector P=Hero.P;
    FTimeKeys K;
    auto Walk=[&](FVector Goal)
    {
        const float D=(Goal-P).Rotation().Yaw;
        K.Look=FVector2D(FRotator::NormalizeAxis(D-Hero.Yaw),-10-Hero.Pitch).GetClampedToMaxSize(3);
        Steer(K,Goal); K.Sprint=true;
    };
    if(A.Part==0)
    {
        if(P.X>-1660) RoutePhoto(1);
        if(bReverse) { Walk(P.X<743?FVector(910,-968,0):Car); RoutePhoto(2); }
        else if(FVector::Dist2D(P,Relay)>56) Walk(Relay);
        else if(LockFrames<ShieldTime+32) K.Guard=true;
        else K.Flip=true;
    }
    if(A.Part==1 && A.Car>.53f) RoutePhoto(3);
    if(A.Part==2)
    {
        if(P.X<-1290) RoutePhoto(4);
        if(bReverse) { TrackAim(K,Lens[1]); K.Fire=true; if(A.Sync>1) RoutePhoto(5); }
        else if(RecordedPulses>=Beats)
        {
            if(FVector::Dist2D(P,Second)>55) Walk(Second);
            else K.Flip=true;
        }
        else if(FVector::Dist2D(P,Booth)>47) Walk(Booth);
        else { TrackAim(K,Lens[0]); K.Fire=PulseHit(Lens[0],134); }
    }
    if(A.Part==3)
    {
        if(P.Y<340) RoutePhoto(6);
        Walk(P.X>-3070?Door+FVector(0,126,0):Leave);
    }
    return K;
}

void AUndertow::DrawArchive()
{
    using namespace UTDispatch;
    const auto& A=ArchiveUT;
    const FVector Up(0,0,1);
    const FRotator Flat=FRotator::ZeroRotator;
    const FVector Lift=Car+Up*(750*FMath::SmoothStep(0.f,1.f,A.Car));
    Box(Lift-Up*67,FVector(1040,1158,132),Coal);
    Box(Lift-Up*8,FVector(1019,1142,16),Face);
    Box(Car+FVector(0,-819,-56),FVector(1040,535,111),Coal);
    Ring(Lift+Up*6,223,13,IceBlue,2);
    Ring(Relay+Up*6,223,13,AmberUT,2);
    if(A.Part==0 && LockFrames>0) Ring(Relay+Up*9,188,17,IceBlue,2,48,FMath::Min(1.f,float(LockFrames)/ShieldTime));
    for(int S:{-1,1})
    {
        FVector Anchor=Lift+FVector(S*476,540,0);
        Bar(Anchor,FVector(Anchor.X,Anchor.Y,1690),18,Coal);
        Drum(Anchor+Up*65,36,131,Copper);
    }
    if(A.Part<=1)
    {
        // The cable follows the edge of the real floor and turns toward
        // the lift. Blue pulses travel along it when the relay is live.
        const FVector Cable[]={Relay+FVector(0,0,10),FVector(1000,-1210,10),Car+Up*10};
        for(int Segment=0;Segment<2;++Segment)
        {
            Bar(Cable[Segment],Cable[Segment+1],16,Coal);
            for(int I=0;I<24;++I)
            {
                const FVector Bit=FMath::Lerp(Cable[Segment],Cable[Segment+1],(I+.5)/24.);
                const bool Pulse=bReverse && FMath::Frac(200.f+WorldTick*1.65f-I/8.f)<.29f;
                Box(Bit+Up*9,Segment?FVector(8,45,4):FVector(17,8,4),bReverse?IceBlue:AmberUT,Flat,Pulse?3.f:bReverse?.6f:.14f);
            }
        }
        if(LockFrames>=ShieldTime) Ring(Relay+Up*14,182,10,IceBlue,2.3f,44,.68f,FlowTime*2.7f);
    }
    for(int I=0;I<2;++I)
    {
        const uint32 Hue=I?IceBlue:AmberUT;
        const bool BlueReady=bReverse || RecordedPulses>=Beats;
        const bool Live=BlueReady==(I==1) && A.Part==2;
        const FVector Seat=(I?Second:Booth)+Up*5;
        Ring(Seat,221,12,Hue,Live?2.5f:.26f);
        if(A.Part==2)
        {
            const float SignalLevel=I?A.Sync/6.f:float(RecordedPulses)/Beats;
            if(SignalLevel>0) Ring(Seat+Up*4,198,13,Hue,2.5f,48,FMath::Min(SignalLevel,1.f));
            const FVector Jack=Lens[I]+FVector(280,0,-215);
            Bar(Seat,Jack,13,Coal);
            for(int J=0;J<18;++J)
            {
                const bool TickOn=Live && FMath::Frac(210.f+WorldTick*1.44f-J*.13f)<.26f;
                Box(FMath::Lerp(Seat,Jack,(J+.5)/18.)+Up*9,FVector(54,8,4),Hue,Flat,TickOn?2.6f:.35f);
            }
        }
        auto Signal=[&](int J)
        {
            const float T=J*.29f+FlowTime*(I?-5.f:5.f);
            return Lens[I]+FVector(26,J*14,41+66*FMath::Sin(T)*FMath::Cos(T*.51f));
        };
        for(int J=-30;J<30;++J) Bar(Signal(J),Signal(J+1),9,Hue,Live?2.35f:.42f);
    }
    Box(Door+FVector(0,-116,331+643*A.Door),FVector(659,77,673),Copper);
    for(int J=0;J<10;++J)
        Box(Door+FVector(0,-66,J*63+41+643*A.Door),FVector(592,32,46),J==5?IceBlue:Jade,Flat,J==5?1.8f:0.f);
}
