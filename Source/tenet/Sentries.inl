// One pump regulator is a small, safe encounter with two of the Warden's
// systems. The coil has to ground its own strike before the two irises open.
namespace
{
    constexpr int32 PumpGroundUT=1, PumpBlueUT=2, PumpGoldUT=3;
    constexpr float SentinelChargeUT=1.52f; // longer than the final encounter
    constexpr float SentinelRadiusUT=205.f;
    const FVector PumpWellUT(-435,0,0);
}

FVector AUndertow::SentryGoal() const
{
    if(bCleared) return ExitPoint+FVector(0,0,170);
    if(Sentries.IsEmpty()) return PumpWellUT+FVector(0,0,90);
    const auto& Unit=Sentries[0];
    if(Swarm==PumpGroundUT)
        return (Unit.Wind>0?Unit.Lock:PumpWellUT)+FVector(0,0,90);
    return Unit.P;
}

FString AUndertow::SentryObjective() const
{
    if(bCleared) return TEXT("排水泵已启动，进入检修门");
    if(Swarm<=PumpGroundUT)
    {
        if(!Sentries.IsEmpty())
        {
            const float Wind=Sentries[0].Wind;
            if(Wind>0) return Threat()?TEXT("Shift   冲出红圈"):TEXT("落点固定，保持距离");
            if(Wind<0) return TEXT("再试一次，红圈出现就冲刺");
        }
        return SwarmTime>0?TEXT("站稳，等红圈锁定"):TEXT("站进金圈，引雷击破地锁");
    }
    for(const auto& Wave:Waves)
    {
        const double Gap=FVector::Dist2D(Hero.P,Warden)-Wave.R;
        if(!Wave.Hit && Gap>0 && Gap<655 && DashCool<=0) return TEXT("Shift   迎着红波冲过去");
    }
    if((Swarm==PumpBlueUT)!=bReverse)
        return bReverse?TEXT("F   切回正行，匹配橙色光瓣"):TEXT("F   切到逆行，匹配蓝色光瓣");
    return SwarmTime<FFinaleUT::BloomTime?TEXT("瞄准光瓣，等它展开"):TEXT("按住左键，击碎光瓣");
}

void AUndertow::SentryStep(float Dt,const FTimeKeys&)
{
    if(bCleared) return;
    if(Sentries.IsEmpty())
    {
        Swarm=PumpGroundUT;
        auto& NewUnit=Sentries.AddDefaulted_GetRef();
        NewUnit.P=Warden+FVector(0,0,285);
        NewUnit.Cold=true;
    }
    auto& Unit=Sentries[0];
    Unit.Blink=FMath::FInterpConstantTo(Unit.Blink,0.f,Dt,1.f);
    if(Unit.Wind<0) Unit.Wind=FMath::Min(0.f,Unit.Wind+Dt);
    if(Swarm==PumpGroundUT)
    {
        Unit.P=Warden+FVector(0,0,293+FMath::Sin(StageTime*1.8f)*27);
        if(Unit.Wind>0)
        {
            if((Unit.Wind-=Dt)>0) return;
            const bool Outside=FVector::Dist2D(Hero.P,Unit.Lock)>=SentinelRadiusUT || DashLeft>0;
            Unit.Wind=Outside?-.24f:-.85f;
            Burst(Unit.Lock+FVector(0,0,10),Outside?IceBlue:DangerUT,43,484);
            Play(TEXT("slam"),.64f);
            Shake=.17f;
            SwarmTime=0;
            // A missed dodge discharges the coil harmlessly, then re-arms it.
            if(!Outside) return;
            Swarm=PumpBlueUT;
            Burst(Unit.P,IceBlue,21,210);
            return;
        }
        if(Unit.Wind<0) return;
        if(FVector::Dist2D(Hero.P,PumpWellUT)<212)
        {
            if(SwarmTime<=0) Play(TEXT("cast"),.55f);
            SwarmTime+=Dt;
            if(SwarmTime>=FFinaleUT::Windup)
            {
                Unit.Lock=Hero.P;
                Unit.Wind=SentinelChargeUT;
                DashCool=0;
                Play(TEXT("trace"),.87f);
            }
        }
        else SwarmTime=0;
        return;
    }

    // The second aperture sends out one low-energy wave like the crown.
    for(int32 I=Waves.Num()-1;I>=0;--I)
    {
        auto& Wave=Waves[I];
        Wave.R+=Dt*560;
        if(!Wave.Hit && FMath::Abs(Wave.R-FVector::Dist2D(Warden,Hero.P))<40)
        {
            Wave.Hit=true;
            Damage(8);
        }
        if(Wave.R>2450) Waves.RemoveAtSwap(I);
    }
    SwarmTime+=Dt;
    const float Sweep=FMath::SmoothStep(0.f,1.42f,SwarmTime);
    const float Depth=Unit.Cold?Sweep:1.f;
    const float Side=Unit.Cold?-Sweep:2*Sweep-1;
    Unit.P=Warden+FVector(-68*Depth,Side*(297+FMath::Sin(StageTime*1.23f)*79),
        293+53*Depth+FMath::Lerp(FMath::Sin(StageTime*1.8f)*27,FMath::Cos(StageTime*1.31f)*43,Depth));
    const uint32 Hue=Unit.Cold?IceBlue:AmberUT;
    const bool Open=SwarmTime>=FFinaleUT::BloomTime;
    if(Open && SwarmTime-Dt<FFinaleUT::BloomTime)
    {
        Play(TEXT("cast"),.69f);
        Burst(Unit.P,Hue,16,260);
    }
    if(!Hero.Fire || !PulseHit(Unit.P,114)) return;
    Hero.Aim=Unit.P;
    const FVector Impact=Unit.P+(Hero.P+FVector(0,0,136)-Unit.P).GetSafeNormal()*57;
    if(!Open || Unit.Cold!=bReverse)
    {
        if(Unit.Blink>=0) Play(TEXT("block"),.36f);
        Unit.Blink=-.30f;
        Burst(Impact,Hue,8,146);
        return;
    }
    HitFlash=.14f;
    Unit.Blink=.15f;
    Burst(Impact,0xFFF0CD,10,217);
    if(--Unit.HP>0) return;
    Burst(Unit.P,Hue,46,550);
    Burst(Unit.P,0xF7F4DF,18,325);
    Play(TEXT("slam"),.58f);
    if(Swarm==PumpBlueUT)
    {
        Swarm=PumpGoldUT;
        SwarmTime=0;
        Unit.Cold=false;
        Unit.HP=5;
        DashCool=0;
        Waves.Add(FWaveFront{150,false});
        return;
    }
    Sentries.Reset();
    Waves.Reset();
    OpenDoor();
}

void AUndertow::DrawSentries()
{
    constexpr uint32 Shell=0xE3DCC9, Steel=0x445460, Dark=0x101B25, Gold=0xFF8C2F;
    constexpr uint32 Frost=0x44D9FF, Alert=0xFF391A, Hot=0xFFF0CD;
    const FVector Up(0,0,1);
    const FVector Plate=PumpWellUT+Up*7;
    const bool Sealed=Swarm<=PumpGroundUT;
    const uint32 SurfaceColor=Sealed?Gold:Frost;
    // Match the eight spokes and shrinking red reticle used in the turbine hall.
    Drum(Plate-Up*4,216,6,Dark);
    Ring(Plate,208,12,SurfaceColor,Sealed?3.f:1.f,32);
    for(int32 I=0;I<8;++I)
    {
        const float A=I*45;
        const float R=FMath::DegreesToRadians(A);
        const FVector D(FMath::Cos(R),FMath::Sin(R),0);
        Box(Plate+D*125,FVector(115,69,6),Steel,FRotator(0,A,0));
        Box(Plate+D*133+Up*4,FVector(81,12,3),SurfaceColor,FRotator(0,A,0),Sealed?2.f:.5f);
    }
    if(Sealed)
    {
        if(SwarmTime>0) Ring(Plate+Up*5,181,17,Frost,2,48,FMath::Min(1.f,SwarmTime/FFinaleUT::Windup));
        if(SwarmTime<FFinaleUT::Windup) for(int32 I=0;I<18;++I)
        {
            const float R=I*2.47f+WorldTick;
            const float H=FMath::Fmod(WorldTick*137+I*119,210.f);
            Box(Plate+FVector(209*FMath::Cos(R),209*FMath::Sin(R),H),FVector(3,3,31),Gold,FRotator::ZeroRotator,1.62f);
        }
    }
    for(const auto& Wave:Waves)
    {
        Ring(Warden+Up*25,Wave.R,17,Alert,3,92);
        Ring(Warden+Up*15,Wave.R-46,5,Gold,2,92);
    }
    for(const auto& Unit:Sentries)
    {
        const uint32 Hue=Sealed?Alert:Unit.Cold?Frost:Gold;
        const bool Charging=Unit.Wind>0;
        const float Bloom=Sealed?0.f:FMath::Min(1.f,SwarmTime/FFinaleUT::BloomTime);
        const bool Matched=Bloom>=1 && bReverse==Unit.Cold;
        const float T=Charging?Unit.Wind/SentinelChargeUT:0.f;
        const float Spin=StageTime*(Unit.Cold?-1:1);
        const float Recoil=FMath::Max(0.f,Unit.Blink)*70;
        const float Spread=Charging?1.f-T:0.f;
        const FQuat Frame=(Hero.P+FVector(0,0,143)-Unit.P).Rotation().Quaternion();
        const FRotator Disc=(Frame*FRotator(90,0,0).Quaternion()).Rotator();
        auto Point=[&](float X,float Y,float Z)
        {
            return Unit.P+Frame.RotateVector(FVector(X-Recoil,Y,Z));
        };
        auto Piece=[&](float X,float Y,float Z,FVector Size,float Roll,uint32 Tint,float Emit=0.f)
        {
            Box(Point(X,Y,Z),Size,Tint,(Frame*FRotator(0,0,Roll).Quaternion()).Rotator(),Emit);
        };
        auto DiscAt=[&](float X,float R,float D,uint32 Tint,float Emit=0.f)
        {
            Drum(Point(X,0,0),R,D,Tint,Disc,Emit);
        };

        // Armoured pressure vessel, rotating shutters, lens and five
        // ceramic status insets. Light the aperture only when in phase.
        const bool IrisUT=ArtPart(TEXT("StationIris"),Point(0,0,0),
            (Frame*FRotator(0,0,-Spin*53).Quaternion()).Rotator(),FVector(1),Hue);
        if(!IrisUT)
        {
            DiscAt(-21,63,76,Dark);
            DiscAt(-42,67,16,Steel);
            DiscAt(-27,65,7,Hue,2.f);
            DiscAt(6,61,23,Steel);
            DiscAt(21,58,12,Dark);
            DiscAt(28,48,6,Hue,2.f);
            DiscAt(33,42,8,Dark);
        }
        const float Lens=Matched?31.f:16.f;
        Form(2,Point(39,0,0),FVector(34,Lens*2,Lens*2),Frame.Rotator(),
             Unit.Blink>0?Hot:Hue,Matched?3.1f:1.25f);
        DiscAt(54,Matched?14.f:9.f,4,Dark);
        Piece(58,0,0,FVector(4,Unit.Cold?5:19,Unit.Cold?19:5),0,Hot,4);
        for(int32 J=0;J<12;++J)
        {
            const float Angle=30*J+Spin*53;
            const float R=FMath::DegreesToRadians(Angle);
            const float Y=FMath::Cos(R), Z=FMath::Sin(R);
            if(!IrisUT) Piece(13,61*Y,61*Z,FVector(32,16,23),-Angle-12,J%3?Steel:Shell);
            if(!IrisUT && J%3==0)
                Piece(31,63*Y,63*Z,FVector(5,7,17),-Angle,Hue,2);
            if(!Sealed)
            {
                const float Reach=92+34*Bloom;
                const FRotator LeafUT=(Frame*FRotator(0,0,-Angle-23).Quaternion()).Rotator();
                if(!ArtPart(TEXT("StationVane"),Point(4,Reach*Y,Reach*Z),LeafUT))
                    Piece(4,Reach*Y,Reach*Z,FVector(29,50,23),-Angle-23,J%2?Steel:Dark);
                if(J<Unit.HP*2) Piece(23,Reach*Y,Reach*Z,FVector(7,31,13),-Angle-23,Hue,2.6f);
                if(Bloom<1.f)
                {
                    const float Outer=197-49*Bloom;
                    Piece(2,Outer*Y,Outer*Z,FVector(12,12,63),-Angle,Hue,1.8f);
                }
            }
            if(!Matched)
            {
                const float Cap=Unit.Blink<0?45.f:37.f;
                Piece(44,Cap*Y,Cap*Z,FVector(10,26,13),-Angle-15,Unit.Blink<0?Hue:Steel,Unit.Blink<0?2.f:0.f);
            }
        }
        Piece(0,0,77,FVector(24,107,19),0,Dark);
        for(int32 J=0;J<5;++J)
            Piece(14,(J-2)*20,77,FVector(7,15,9),0,J<Unit.HP?Hue:Steel,J<Unit.HP?2.5f:0.f);

        // Orange units carry broad, swept outriggers. Blue units have
        // four narrow vertical vanes for recognition without colour.
        for(int32 S:{-1,1})
        {
            const float Side=float(S);
            const float Y=Side*(93+12*Spread);
            const float Bend=FMath::Sin(Spin*2.5f)*3;
            Bar(Point(-20,47*Side,0),Point(-22,Y,8),21,Steel);
            Drum(Point(-22,Y,8),27,59,Dark,Disc);
            Drum(Point(9,Y,8),23,9,Shell,Disc);
            Drum(Point(15,Y,8),16,7,Dark,Disc);
            Drum(Point(19,Y,8),10,5,Charging?Alert:Hue,Disc,2.5f);
            if(!Unit.Cold)
            {
                const float Angle=Side*(-18-Bend-15*Spread);
                const float Z=21+Bend+12*Spread;
                Piece(-30,Y+Side*18,Z,FVector(70,81,34),Angle,Steel);
                Piece(7,Y+Side*28,Z+4,FVector(20,79,24),Angle,Shell);
                Piece(19,Y+Side*28,Z+4,FVector(6,64,9),Angle,Dark);
                Piece(23,Y+Side*28,Z+4,FVector(5,52,5),Angle,Hue,2.5f);
                Piece(-43,Y+Side*28,Z-31,FVector(37,58,13),Angle,Dark);
            }
            else
            {
                for(int32 N:{-1,1})
                {
                    const float Angle=-Side*N*(19+Bend+10*Spread);
                    const float Z=8+N*(52+6*Spread);
                    Piece(-23,Y-Side*12,Z,FVector(41,30,80),Angle,Steel);
                    Piece(1,Y-Side*11,Z,FVector(18,21,73),Angle,Shell);
                    Piece(12,Y-Side*11,Z,FVector(5,12,59),Angle,Dark);
                    Piece(16,Y-Side*11,Z,FVector(4,6,48),Angle,Hue,2.5f);
                }
            }
        }
        // Target coordinates stay fixed after acquisition. The warning
        // cone collapses toward the ground, ending in a short flare.
        const bool Strike=Unit.Wind<(Sealed?-.65f:-.04f);
        if(Charging || Strike)
        {
            const FVector C=Unit.Lock+FVector(0,0,16);
            const FVector From=Point(4,0,-63);
            Bar(From,C,Strike?19.f:2.8f,Alert,3.f);
            if(Strike)
            {
                FVector Last=C;
                for(int32 J=1;J<=10;++J)
                {
                    const float R=WorldTick*32+J*1.91f;
                    const FVector Pivot=C+FVector(41*FMath::Sin(R),41*FMath::Cos(R*1.2f),J*102);
                    Bar(Last,Pivot,15,Hot,4);
                    Last=Pivot;
                }
                Ring(C,SentinelRadiusUT,15,Hot,3.f,40);
            }
            else
            {
                Ring(C,SentinelRadiusUT,8,Alert,3.f,40);
                Ring(C+FVector(0,0,4),FMath::Max(9.f,SentinelRadiusUT*T),8,Alert,2.f,32);
                Ring(FMath::Lerp(C,From,T),34+T*21,5,Alert,2.f,20);
                for(int32 S:{-1,1}) Bar(C+FVector(46,46*S,0),C-FVector(46,46*S,0),7,Alert,3.f);
            }
        }
    }
}
