// The motor house is revisited from the opposite door in chapter V.
// A lower service landing, a rising cableway and the gantry above the
// entrance are all in the same coordinate system. Units are centimetres.
namespace Motor07
{
    constexpr uint32 Ink=0x112733, Steel=0x294455, Tile=0x5E7680, Rail=0xE4A147, Lamp=0xEBF8EF;
    // Four missing treads, on the same survey as the playable ramp.
    constexpr int32 FirstMissing=24, NextTread=28;
    constexpr double Takeoff=650.+2740.*FirstMissing/48., Landing=650.+2740.*NextTread/48.;
    const FVector Jack(4040,-1210,890), Turn(4070,2250,680), Stop(4020,0,680), Exit(-160,-1460,680);
    const FVector U(0,0,1);
    const FRotator Flat(0,0,0);
    double Road(double X) { return 680.*FMath::Clamp((X-650)/2740.,0.,1.); }
    bool Inside(double V,double A,double B) { return V>=A && V<=B; }
    void Walk(FVector& P,FVector From,float& Ground,float Air,bool Pass)
    {
        // Resolve X and Y independently so brushing a wall still slides.
        auto Fit=[&](double X,double Y)
        {
            if(Ground<44 && Inside(X,-556,650) && Inside(Y,-436,2740)) return 0.;
            if(Inside(X,650,3390) && Inside(Y,1850,2740) && FMath::Abs(Ground-Road(X))<55) return Road(X);
            if(Ground>634 && Inside(X,3390,4610) && Inside(Y,-895,2740)) return 680.;
            if(Ground>634 && Inside(X,-625,640) && Inside(Y,-1590,460)) return 680.;
            if(Ground>634 && Pass && Inside(X,610,3390) && Inside(Y,-386,386)) return 680.;
            return -1.;
        };
        const double XZ=Fit(P.X,From.Y);
        if(XZ<0) P.X=From.X; else Ground=XZ;
        const double YZ=Fit(P.X,P.Y);
        if(YZ<0) P.Y=From.Y; else Ground=YZ;
        P.Z=Ground+Air;
    }
    void LookWalk(FTimeKeys& K,const FTimePose& Pose,FVector To,double Pitch=-10)
    {
        const float Yaw=(To-Pose.P).Rotation().Yaw;
        K.Look=FVector2D(FRotator::NormalizeAxis(Yaw-Pose.Yaw),Pitch-Pose.Pitch).GetClampedToMaxSize(2.45);
        if(FMath::Abs(FRotator::NormalizeAxis(Yaw-Pose.Yaw))<53)
            K.Axis=FRotator(0,Pose.Yaw+K.Look.X,0).UnrotateVector((To-Pose.P).GetSafeNormal2D());
    }
}

void AUndertow::BuildMotorHall(bool Revisit)
{
    using namespace Motor07;
    auto Surface=[&](FVector C,FVector Size,uint32 Col)
    {
        Box(C,Size,Col); CameraSolid(C,Size);
    };
    auto Deck=[&](double X,double Y,double Z,double W,double L)
    {
        const FVector C(X,Y,Z-52);
        Surface(C,FVector(W,L,102),Steel);
        int NX=FMath::Max(1,FMath::RoundToInt(W/330)),NY=FMath::Max(1,FMath::RoundToInt(L/345));
        for(int I=0;I<NX;++I) for(int J=0;J<NY;++J)
        {
            const FVector P=C+FVector(((I+.5)/NX-.5)*W,((J+.5)/NY-.5)*L,50);
            if(!ArtPart(TEXT("StationDeck"),P+U*2,Flat,FVector((W/NX)/310.,(L/NY)/295.,1),Tile))
                Box(P,FVector(W/NX-5,L/NY-4,5),Tile);
        }
    };
    auto Fence=[&](FVector A,FVector B)
    {
        const int32 N=FMath::Max(1,FMath::RoundToInt((B-A).Size()/173));
        Bar(A+U*104,B+U*104,11,Rail); Bar(A+U*63,B+U*63,6,Rail);
        Bar(A+U*9,B+U*9,16,Steel);
        for(int I=0;I<=N;++I)
        {
            const FVector C=FMath::Lerp(A,B,double(I)/N);
            Box(C+U*53,FVector(9,9,106),Rail);
        }
    };
    Deck(25,1150,0,1370,3400);
    Deck(4055,120,680,1330,5480);
    Deck(-35,-595,680,1420,2310);
    if(Revisit) Deck(2340,-2390,680,2140,850);
    else Deck(1700,-2390,680,3410,850);
    Fence(FVector(658,-480,0),FVector(658,1760,0));
    Fence(FVector(-628,120,0),FVector(-628,2780,0));
    Fence(FVector(610,-410,680),FVector(610,-1740,680));
    Fence(FVector(3390,450,680),FVector(3390,1760,680));
    Fence(FVector(3390,-450,680),FVector(3390,-1940,680));
    Fence(FVector(-20,-1970,680),FVector(3320,-1970,680));
    Fence(FVector(-20,-2800,680),FVector(3320,-2800,680));
    const FVector D(2740,0,680);
    for(int32 S:{-1,1})
    {
        const FVector A(650,2295+S*517,0);
        Fence(A,A+D); Bar(A-U*127,A+D-U*127,97,Steel);
        Bar(A-U*28,A+D-U*28,21,IceBlue,1.3f);
    }
    for(int I=0;I<48;++I)
    {
        if(I>=FirstMissing && I<NextTread) continue;
        const FVector P=FVector(650,2295,-19)+D*((I+.5)/48.);
        const bool Grip=I>=FirstMissing-3 && I<FirstMissing;
        Box(P,FVector(59,1050,38),Grip?Ink:I%5?Tile:Steel,D.Rotation());
        if(!Grip) Box(P+U*20,FVector(6,936,4),0x95A4A5,D.Rotation());
    }
    // Warm double stripe at launch, cool steel nosing on the landing.
    // These colours and spacing recur on the warehouse catwalks.
    for(double Offset:{11.,157.})
        Box(FVector(Takeoff-Offset,2295,Road(Takeoff-Offset)+5),FVector(18,950,7),0xFF8B35,D.Rotation(),1.65f);
    const FVector Edge(Landing+16,2295,Road(Landing+16));
    Box(Edge-U*42,FVector(32,1030,82),Ink);
    Box(Edge-U*9,FVector(34,955,20),IceBlue,D.Rotation(),1.26f);
    for(int S:{-1,1})
    {
        const FVector C(Takeoff-68,2295+S*511,Road(Takeoff-68));
        Box(C+U*49,FVector(19,21,96),Ink);
        Box(C+U*86,FVector(22,23,22),0xFF8B35,Flat,1.6f);
    }
    for(int S:{-1,1})
    {
        for(int I=-3;I<=3;++I)
            ArtPart(TEXT("StationPenstock"),FVector(1930+S*2760,790*I,1120),FRotator(0,S>0?0:180,0),FVector(1.48));
        for(int I=0;I<3;++I)
            ArtPart(TEXT("StationTruss"),FVector(250+1690*I,S*488,1365),Flat,FVector(1.24,1.04,1.32));
    }
    ArtPart(TEXT("StationFan"),FVector(-2,3050,560),FRotator(0,90,0),FVector(1.65));
    // Floor level is flooded beneath the turbine. Switchgear cabinets and
    // skylights establish which side of the hall you are looking at.
    Form(0,FVector(1960,0,-624),FVector(8810,8400,75),Flat,0x2B7185,.29f,1);
    for(int S:{-1,1})
    {
        Surface(FVector(1930,S*3420,668),FVector(7930,152,4240),Ink);
        Surface(FVector(1930+S*3570,0,668),FVector(171,6840,4240),Steel);
        for(int I=-4;I<=4;++I)
        {
            const FVector P(1980+741*I,S*3250,1060);
            Box(P,FVector(711,145,3220),I%3?Steel:Tile);
            Box(P+FVector(0,-115*S,732),FVector(675,106,873),0x86AEB5,Flat,.77f);
            for(int J=-1;J<=1;++J)
            {
                Box(P+FVector(J*193,-176*S,732),FVector(16,26,951),Steel);
                Box(P+FVector(0,-170*S,732+J*257),FVector(673,34,18),Steel);
            }
            Box(P+FVector(340,-178*S,67),FVector(77,128,3020),Ink);
            Box(P+FVector(0,-219*S,273),FVector(615,57,16),Lamp,Flat,1.7f);
            if(S>0 && I%2==0)
            {
                Box(P+FVector(0,-3250,1450),FVector(138,6820,159),Steel);
                for(int T:{-1,1})
                    Bar(P+FVector(0,-3240+2250*T,1460),P+FVector(0,-3250+3000*T,845),91,Ink);
            }
        }
        const double Side=1930+3180*S;
        for(int I=-5;I<=5;++I)
        {
            const FVector Q(Side,I*564,635);
            Box(Q,FVector(347,531,2670),Ink);
            for(int J=-1;J<=1;++J)
            {
                const FVector Pipe=Q+FVector(-198*S,J*155,73);
                Drum(Pipe,71,2580,J==0?0x9B6038:0x536977);
                for(int K=-3;K<=3;++K) Drum(Pipe+U*(K*387),84,26,Ink);
            }
        }
        for(int I=0;I<3;++I)
        {
            const FVector P(2055,S*1025,1635+I*134);
            Drum(P,59,6100,I==1?0xBF6536:0x365263,FRotator(90,0,0));
            for(int J=-3;J<=3;++J) Drum(P+FVector(J*787,0,0),71,43,Ink,FRotator(90,0,0));
        }
    }
    Box(FVector(2020,0,2650),FVector(7300,7280,102),Ink);
    for(int J=0;J<2;++J)
    {
        const FVector P(1940,J?-1080:882,-265);
        if(ArtPart(TEXT("StationHeadworks"),P+U*627,Flat))
        {
            Drum(P-U*230,759,619,Steel);
            Drum(P+U*707,215,294,0xA3B0AF);
            continue;
        }
        Drum(P,783,1110,Steel);
        for(int I=0;I<6;++I) Drum(P+U*(I*128),815,36,I%2?Ink:Rail);
        Drum(P+U*627,734,83,Ink);
        Drum(P+U*707,215,294,0xA3B0AF);
        for(int I=0;I<24;++I)
        {
            const double A=I*PI/12;
            Box(P+FVector(768*FMath::Cos(A),768*FMath::Sin(A),254),FVector(129,52,654),0x486171,FRotator(0,I*15,0));
        }
    }
    for(int I=0;I<7;++I)
    {
        const FVector A(-1100+I*1040,0,2294);
        Bar(A+FVector(0,-3100,0),A+FVector(0,3100,0),61,Steel);
        for(int S:{-1,1}) Box(A+FVector(0,1580*S,-39),FVector(69,947,22),Lamp,Flat,2.f);
    }
    // An overhead maintenance crane, passage into the east gate and a
    // separate access hatch on the north maintenance ledge.
    Box(FVector(2890,0,1950),FVector(360,6200,209),Rail);
    Box(FVector(2890,-200,1764),FVector(431,561,213),Steel);
    for(int S:{-1,1})
    {
        Bar(FVector(2850+77*S,-200,1725),FVector(2850+77*S,-200,1244),9,Ink);
        Box(Exit+FVector(S*339,-234,197),FVector(74,144,446),Steel);
        Box(Exit+FVector(S*301,-159,203),FVector(18,13,408),IceBlue,Flat,2.2f);
    }
    Box(Exit+FVector(0,-263,212),FVector(623,55,432),0x154558,Flat,1.26f);
    Box(Exit+FVector(0,-218,433),FVector(740,189,82),Tile);
    const FVector Cabinet=Revisit?Jack-FVector(0,1310,0):Jack;
    Box(Cabinet+FVector(0,-116,118),FVector(840,140,648),Steel);
    for(int I=-3;I<=3;++I)
        Box(Cabinet+FVector(I*119,-19,266),FVector(97,55,156),Revisit?IceBlue:Rail,Flat,1.26f);
    for(int S:{-1,1})
    {
        const FVector Steam(573*S,1100,0);
        ArtPart(TEXT("StationGauge"),Cabinet+FVector(S*309,12,-204),FRotator(0,-90,0),FVector(1.15));
        if(ArtPart(TEXT("StationSteam"),Steam,FRotator(0,S>0?90:-90,0))) continue;
        Drum(Steam+U*102,79,282,Ink);
        for(int J=0;J<3;++J) Drum(Steam+U*(40+J*81),84,13,Rail);
        Box(FVector(S*318,680,4),FVector(9,490,4),Lamp,Flat,1.1f);
    }
}

void AUndertow::DrawMotorHall(bool Revisit)
{
    using namespace Motor07;
    if(WaterMat) WaterMat->SetScalarParameterValue(TEXT("StreamTime"),FlowTime);
    const bool Done=RunNode>=2 || Revisit;
    const FRotator Face(0,0,90);
    const FVector Cabinet=Revisit?Jack-FVector(0,1310,0):Jack;
    Drum(Cabinet,154,91,Ink,Face);
    Drum(Cabinet+FVector(0,59,0),111,32,Done?IceBlue:AmberUT,Face,2.1f);
    for(int J=0;J<2;++J)
    {
        const FVector P(1940,J?-1080:882,432);
        for(int I=0;I<12;++I)
        {
            const float A=I*30+(J?1:-1)*FlowTime*(Done?78:12);
            const FRotator R(0,A,0);
            Box(P+R.Vector()*432,FVector(472,91,107),I%3?Tile:Rail,FRotator(0,A,-29));
            Box(P+R.Vector()*635+U*79,FVector(31,65,16),Done?IceBlue:AmberUT,R,1.55f);
        }
    }
    if(!Revisit && BridgeFilm<=0 && RunNode>=1)
    {
        // Recessed lamps turn the corner onto the incline and into the exit.
        const bool Out=RunNode>=2 && RunWave>.96f;
        if(!Out)
        {
            // The supply line first feeds the motor. Once powered, blue
            // pulses leave the cabinet and turn into the missing bridge.
            const FVector Elbow(4040,Done?0:2295,687);
            const FVector Lead=Done?FVector(4040,-1120,687):FVector(3392,2295,687);
            const FVector End=Done?FVector(3394,0,687):FVector(4040,-1120,687);
            int32 LampIndex=0;
            auto Cable=[&](FVector A,FVector B)
            {
                const int32 Count=FMath::RoundToInt((B-A).Size()/91);
                const FRotator Facing=(B-A).Rotation();
                Bar(A-U*3,B-U*3,15,Ink);
                for(int32 I=0;I<Count;++I)
                {
                    const float Phase=FMath::Frac(64.f+WorldTick*1.36f-.108f*LampIndex++);
                    const FVector Pin=FMath::Lerp(A,B,(I+.5)/Count);
                    Box(Pin+U*4,FVector(63,9,4),Done?IceBlue:Rail,Facing,Phase<.16f?2.1f:Phase<.31f?.94f:.36f);
                }
            };
            Cable(Lead,Elbow);
            Cable(Elbow,End);
        }
        if(RunNode==1 || Out)
        {
            for(int I=0;I<19;++I)
            {
                const float T=I/18.f;
                const FVector A=Out?FVector(758,0,687):FVector(-35,1140,7);
                const FVector B=Out?FVector(-160,0,687):FVector(-35,2290,7);
                const FVector D=Out?FVector(-160,-1430,687):FVector(680,2290,7);
                const FVector V=FMath::Lerp(FMath::Lerp(A,B,T),FMath::Lerp(B,D,T),T);
                const float Power=.4f+2.5f*FMath::Square(FMath::Frac(WorldTick*1.34f-I*.105f+64));
                Box(V,FVector(42,10,4),Out?IceBlue:Rail,FMath::Lerp(B-A,D-B,T).Rotation(),Power);
            }
        }
    }
    if(!Revisit && RunNode==0)
        for(int S:{-1,1})
        {
            for(int J=0;J<4;++J)
            {
                const FVector Valve(503*S,1100,54+J*57);
                Drum(Valve,18,110,Ink,FRotator(90,0,0));
                Drum(Valve-FVector(55*S,0,0),22,17,Rail,FRotator(90,0,0));
                for(int I=0;I<36;++I)
                {
                    const float A=FMath::Frac(5000.f+I*.617f+J*.17f+FlowTime*1.25f);
                    const float Y=FMath::Sin(17*I+3*J+8*A), Z=FMath::Cos(11*I+J*53+.7f*A);
                    const FVector Mist=Valve+FVector(-S*(72+A*484),Y*49*A,94*A*A+52*Z*A);
                    const float Radius=2.8f+6.5f*A;
                    Form(2,Mist,FVector(58-31*A,Radius,Radius),FRotator(-S*A*22,3*Y,0),0xC9F4FF,.88f);
                }
            }
        }
    for(int I=0;I<16;++I)
    {
        const float Step=FMath::SmoothStep(0.f,1.f,RunWave*1.7f-(7.5f-FMath::Abs(I-7.5f))*.087f);
        const FVector P(738+I*171,0,642-(1-Step)*(940+193*FMath::Sin(7.f*I)));
        const FRotator TurnPlate((1-Step)*(I%2?46:-67),0,0);
        if(!ArtPart(TEXT("StationBridge"),P,TurnPlate))
            Box(P,FVector(167,896,73),I%3?Tile:Steel,TurnPlate);
        for(int S:{-1,1})
        {
            Box(P+TurnPlate.RotateVector(FVector(0,421*S,48)),FVector(167,22,9),BridgeFilm>0?AmberUT:IceBlue,TurnPlate,2.f);
            Bar(P+TurnPlate.RotateVector(FVector(-86,439*S,136)),P+TurnPlate.RotateVector(FVector(86,439*S,136)),11,Rail);
            if(I%2==0) Box(P+TurnPlate.RotateVector(FVector(0,438*S,88)),FVector(11,11,105),Rail,TurnPlate);
        }
    }
}

void AUndertow::BuildRun()
{
    RunNode=0; RunWave=1; TraceUT.Reset(); BridgeFilm=4.65f;
    bTrainingJump=false;
    Hero.P=FVector(0,472,0);
    Hero.Yaw=90; Hero.Pitch=-10; bReverse=false;
    RouteName=TEXT("分洪机房"); RouteGoal=FVector(0,1100,0);
    BuildMotorHall(false); SaveRouteCheckpoint(Hero.P);
}

// Live scene, not a second bridge. The same deck transforms play in reverse
// when the restored pump powers the time circuit.
void AUndertow::BridgeStep(float Dt,bool Skip)
{
    const float T=4.65f-BridgeFilm;
    if(T<.82f && T+Dt>=.82f) { Play(TEXT("fracture"),.92f); Shake=.33f; }
    if(T<1.62f && T+Dt>=1.62f) Play(TEXT("slam"),.85f);
    if(T>.82f && T<1.95f)
        for(int S:{-1,1})
            Burst(FVector(2017+S*FMath::Min(1300.f,(T-.82f)*1180),-427,702),AmberUT,3,480);
    RunWave=1-FMath::Clamp((T-.81f)/1.43f,0.f,1.f);
    if((BridgeFilm-=Dt)<=0 || Skip)
    {
        RunWave=BridgeFilm=Shake=0;
        Sparks.Reset(); FlipFX=.18f;
        UE_LOG(LogTemp,Display,TEXT("UT_BRIDGE broken skip=%d"),Skip);
    }
}

void AUndertow::BridgeShot(FMinimalViewInfo& View) const
{
    const float T=4.65f-BridgeFilm;
    if(T<2.65f)
    {
        const float Q=FMath::SmoothStep(.72f,2.65f,T);
        View.Location=FVector(2650-375*T,-2540+91*T,1450+170*Q);
        View.Rotation=(FVector(2020,0,664-458*Q)-View.Location).Rotation();
        View.FOV=78+8*Q;
        if(Shake>0 && !bPausedUT) View.Location+=FMath::VRand()*Shake*32;
    }
    else if(T<3.61f)
    {
        const float A=FMath::SmoothStep(2.65f,3.61f,T);
        View.Location=FVector(3650-260*A,-18,1080+114*A);
        View.Rotation=(FVector(210,-670-490*A,556+257*A)-View.Location).Rotation();
        View.FOV=69-9*A;
    }
    else
    {
        const float A=FMath::SmoothStep(3.61f,4.65f,T);
        View.Location=FVector(3590+88*A,496-215*A,1160-60*A);
        View.Rotation=(Motor07::Jack-View.Location).Rotation();
        View.FOV=56-7*A;
    }
}

void AUndertow::StepRun(const FTimeKeys&)
{
    using namespace Motor07;
    auto& P=Hero.P;
    Walk(P,LastFoot,GroundZ,AirZ,RunWave>=.995f);
    if(P.Y>=1850 && AirZ<=0 && P.X>Takeoff && P.X<Landing)
    {
        // A safety catch on the training ramp. Walking or dashing stops
        // at the edge. A short jump returns here without consuming a life.
        const bool FromTop=bTrainingJump && (LastFoot.X>=Landing || P.X>(Takeoff+Landing)*.5);
        P.X=FromTop?Landing:Takeoff;
        GroundZ=Road(P.X); P.Z=GroundZ;
        DashLeft=0;
    }
    if(!bTrainingJump && RunNode==1 && P.Y>=1850 && P.X>=Landing && AirZ<=0)
    {
        bTrainingJump=true;
        Play(TEXT("block"),.31f);
        UE_LOG(LogTemp,Display,TEXT("UT_RULES motor ramp jump landed x=%.1f"),P.X);
    }
    // Keep real, spatially sampled poses even if the player pauses to look around.
    if(TraceUT.IsEmpty() || FVector::Dist(TraceUT.Last().P,P)>41)
    {
        if(TraceUT.Num()>2100) TraceUT.RemoveAt(0,420,EAllowShrinking::No);
        TraceUT.Add(Hero);
    }
    RouteStatus=GroundZ<10?TEXT("B1    /    冷却水管"):GroundZ<679?TEXT("检修梯"):TEXT("1F    /    分洪机组");
    if(!RunNode)
    {
        RouteGoal=FVector(0,1100,0);
        RouteHint=DashCool>.05f && DashLeft<=0?TEXT("等冲刺恢复，再穿过蒸汽"):TEXT("按住 Shift 向前冲过蒸汽");
        if(P.Y>1000)
        {
            if(DashLeft>0) { RunNode=1; Play(TEXT("steam"),.43f); RouteGoal=FVector(725,2295,30); RouteHint=TEXT("沿黄栏杆上检修梯"); }
            else P.Y=1000;
        }
        return;
    }
    if(RunNode==1 && P.X>3390 && GroundZ>670 && CheckpointNo==1)
        SaveRouteCheckpoint(FVector(3890,2260,680));
    if(RunNode==1)
    {
        if(!bTrainingJump && P.X>=Takeoff-430 && P.X<=Takeoff && AirZ<=0)
        {
            RouteGoal=FVector(Landing+105,2295,Road(Landing+105));
            RouteHint=TEXT("按空格 越过橙线缺口");
        }
        else if(GroundZ<678)
        {
            RouteGoal=(P.X<540 || P.Y<1850)?FVector(725,2295,30):Turn;
            RouteHint=(P.X<540 || P.Y<1850)?TEXT("沿黄栏杆上检修梯"):TEXT("上层分洪电机");
        }
        else
        {
            RouteGoal=Jack;
            RouteHint=bReverse?TEXT("按 F 正行，给橙色电机送电"):FVector::Dist2D(P,Jack)>3850?
                TEXT("沿楼上平台靠近橙色电机"):TEXT("左键 启动橙色电机");
            if(!bReverse && Hero.Fire && FVector::Dist2D(P,Jack)<3860 && PulseHit(Jack,142))
            {
                RunNode=2; Hero.Aim=Jack; HitFlash=.23f; Shake=.36f;
                Burst(Jack,AmberUT,61); Play(TEXT("slam")); SaveRouteCheckpoint(Stop);
                RouteGoal=Stop; RouteHint=TEXT("前往断桥边");
                Notice(TEXT("电机已启动，检修桥可以逆行复原了"),1.8f);
            }
        }
        return;
    }
    if(GroundZ<655)
    {
        RouteGoal=(P.X<540 || P.Y<1850)?FVector(725,2295,30):Turn;
        RouteHint=TEXT("沿黄色栏杆回到机房上层");
        return;
    }
    RunWave=FMath::Clamp(RunWave+(bReverse || (P.X<3389 && GroundZ>652 && P.Y<460)?DT:-DT)*.79f,0.f,1.f);
    if(P.X>3220 && GroundZ>674 && FMath::Abs(P.Y)>375)
    {
        RouteGoal=Stop; RouteHint=TEXT("前往断桥边");
    }
    else if(P.X>980 || GroundZ<666)
    {
        RouteGoal=FVector(RunWave>.99f?58:2060,0,680);
        RouteHint=RunWave>.99f?TEXT("穿过检修桥"):bReverse?TEXT("桥面正在合拢"):TEXT("按 F 逆行复原断桥");
    }
    else
    {
        RouteGoal=Exit; RouteHint=TEXT("进入蓝光检修门");
        if(FMath::Abs(P.X-Exit.X)<272 && P.Y<Exit.Y+65 && GroundZ>640) CompleteRoute();
    }
}

FTimeKeys AUndertow::PilotRun()
{
    using namespace Motor07;
    FTimeKeys K;
    const FVector P=Hero.P;
    K.Sprint=RunNode!=0;
    if(!RunNode)
    {
        LookWalk(K,Hero,FVector(0,2270,0));
        K.Sprint=true; K.Dash=P.Y>796; if(P.Y>657) RoutePhoto(1);
    }
    else if(RunNode==1)
    {
        if(P.Y<2200 && P.X<640) LookWalk(K,Hero,FVector(0,2270,0));
        else if(P.X<3940)
        {
            K.Sprint=P.X<1270 || bTrainingJump;
            LookWalk(K,Hero,Turn,3);
            if(P.X>Takeoff-215) RoutePhoto(2);
            if(P.X>Takeoff-115 && P.X<=Takeoff && AirZ<=0) K.Jump=true;
        }
        else { TrackAim(K,Jack); K.Flip=bReverse; K.Fire=PulseHit(Jack,91); RoutePhoto(3); }
    }
    else if(P.X>3300 && FMath::Abs(P.Y)>64) LookWalk(K,Hero,Stop);
    else if(P.X>93)
    {
        LookWalk(K,Hero,FVector(0,0,680),-14);
        if(!bReverse) K.Flip=true;
        if(P.X<3110) RoutePhoto(4);
    }
    else { LookWalk(K,Hero,Exit); if(P.Y<-315) RoutePhoto(5); }
    return K;
}

void AUndertow::DrawRun() { DrawMotorHall(false); }
