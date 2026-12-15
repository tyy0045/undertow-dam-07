// The same reservoir is traversed at the waterline and on the operating
// gallery above it. Both routes to the lockhouse are physically connected.
namespace SpillUT
{
    constexpr float Gallery=740, IceRadius=289, Flight=.29f;
    constexpr int FloatY=1490;
    constexpr uint32 Iron=0x122939, Bulk=0x435966, Concrete=0x859091;
    constexpr uint32 Rust=0xAC5339, Brass=0xD78438, White=0xDEEEE8;
    const FVector Z(0,0,1), Wheel(5355,0,163);
    const FVector Hinge(4230,-785,Gallery), Door(265,200,Gallery), ConsolePad(265,1230,Gallery);
    const FRotator Flat(0,0,0), Axial(90,0,0), Across(0,0,90);
    bool Rect(FVector P,double X1,double X2,double Y1,double Y2)
    {
        return P.X>=X1 && P.X<=X2 && P.Y>=Y1 && P.Y<=Y2;
    }
    bool Pontoon(FVector P) { return Rect(P,2180,3130,984,2016); }
    bool Basin(FVector P) { return P.X>805 && P.X<4530 && !Pontoon(P); }
    bool HighWalk(FVector P,bool Open)
    {
        // Both landings open onto the same wide apron. No detour to either wing.
        if(Rect(P,4620,5780,-2410,FloatY+295)) return true;
        if(Rect(P,4630,6690,-2410,-2050)) return true;
        if(Rect(P,4630,6690,FloatY-350,FloatY+295)) return true;
        if(Rect(P,-213,4840,-1115,-455))
            return Open || P.X<1309 || P.X>4241;
        if(Rect(P,-213,735,-1115,1320))
            return P.Y<86 || P.Y>398 || FMath::Abs(P.X-Door.X)<239;
        return false;
    }
    bool Walk(FVector P,const FRapidsUT& S)
    {
        if(S.OnFloat) return Rect(P,5940,6690,FloatY-350,FloatY+295);
        if(S.Upstairs)
        {
            if(HighWalk(P,S.Bridge>=.997f)) return true;
            return Rect(P,5960,6680,-2060,-1990);
        }
        if(Rect(P,-835,5360,-2880,2880))
            return FVector::DistSquared2D(P,FVector(2610,0,0))>FMath::Square(754.);
        if(S.Shutter<.65f) return false;
        if(Rect(P,5330,6050,-331,331)) return true;
        if(Rect(P,5830,6680,-450,FloatY-580)) return true;
        return Rect(P,5960,6680,-2410,FloatY+320);
    }
    bool CanThaw(const FRapidsUT& S,FVector P)
    {
        return !S.Thawed && P.X>=4530 && FVector::Dist2D(P,Wheel)<790;
    }
    FVector Landing(const FRapidsUT& S,const FTimePose& Pose,bool Cold)
    {
        const FVector D=FRotator(0,Pose.Yaw,0).Vector();
        const FVector V=Wheel-Pose.P;
        if(!Cold && CanThaw(S,Pose.P) && (V.Size2D()<212 || (V.GetSafeNormal2D()|D)>.37)) return Wheel;
        const FVector End=Pose.P+D*FMath::Clamp(371.f+5.f*(Pose.Pitch+16),285.f,461.f);
        return FVector(End.X,End.Y,0);
    }
    bool OnRiver(FVector End)
    {
        return Basin(End) && FMath::Abs(End.Y)<=3110 && FVector::Dist2D(End,FVector(2610,0,0))>667;
    }
    float Frac(float V) { return V-FMath::FloorToFloat(V); }
    float StairZ(double Y) { return FMath::Clamp(float((-Y-450.)/1600.),0.f,1.f)*Gallery; }
}

void AUndertow::BuildRapids()
{
    using namespace SpillUT;
    Rapids=FRapidsUT(); Rapids.LastFalls=Falls;
    Hero.P=FVector(0,0,0); Hero.Pitch=-10; GroundZ=0;
    SaveRouteCheckpoint(Hero.P);
    RouteGoal=Wheel; RouteName=TEXT("分洪站  ·  消力池");
    RouteHint=TEXT("按住左键铺冰，绕过水轮");
    Notice(TEXT("医院还在进水。先解冻对岸的手轮，给楼上的调度室送电。"),4.2f);

    auto Solid=[&](FVector P,FVector Size,uint32 Hue)
    {
        Box(P,Size,Hue); CameraSolid(P,Size);
    };
    auto Slab=[&](float X1,float X2,float Y1,float Y2,float Height)
    {
        const float W=X2-X1,L=Y2-Y1;
        const FVector C((X1+X2)*.5,(Y1+Y2)*.5,Height);
        Box(C-Z*58,FVector(W,L,84),Iron);
        if(Height>0) CameraSolid(C-Z*50,FVector(W,L,100));
        const int Nx=FMath::Max(1,FMath::RoundToInt(W/270)), Ny=FMath::Max(1,FMath::RoundToInt(L/270));
        const float DX=W/Nx,DY=L/Ny;
        for(int I=0;I<Nx;++I) for(int J=0;J<Ny;++J)
        {
            const FVector P(X1+(I+.5)*DX,Y1+(J+.5)*DY,Height-8);
            const uint32 PanelTint=(I*5+J*3)%7?0x4D646E:0x59707A;
            if(ArtPart(TEXT("StationDeck"),P+Z*8,Flat,FVector(DX/310.f,DY/295.f,1.42),PanelTint)) continue;
            Box(P,FVector(DX-3,DY-3,16),PanelTint);
            if(Height==0) Box(P+FVector(DX*.43,DY*.43,8),FVector(8,8,1),Iron);
        }
        for(int Side:{-1,1})
        {
            Box(C+FVector(Side*(W*.5-27),0,1),FVector(9,L-43,2),White);
            Box(C+FVector(0,Side*(L*.5-27),1),FVector(W-43,9,2),White);
        }
    };
    auto Rail=[&](FVector A,FVector B)
    {
        int Posts=FMath::Max(1,FMath::CeilToInt(FVector::Dist2D(A,B)/166.));
        for(int J=0;J<=Posts;++J)
        {
            const FVector P=FMath::Lerp(A,B,float(J)/Posts);
            Box(P+Z*52,FVector(9,9,104),Iron);
            Box(P+Z*8,FVector(24,24,16),Bulk);
        }
        Bar(A+Z*47,B+Z*47,7,Iron);
        Bar(A+Z*107,B+Z*107,12,0xF5AE42,.28f);
    };
    // Approach docks and the maintenance pontoon sit below the return route.
    Form(0,FVector(2665,0,-65),FVector(3740,7240,98),Flat,0x3FAFC1,.24f,1);
    Slab(-1080,805,-3120,3120,0);
    Slab(4530,5470,-3120,3120,0);
    Slab(5470,6870,-554,FloatY-450,0);
    Slab(2180,3130,984,2016,0);
    for(int X:{805,4530})
    {
        const int S=X==805?-1:1;
        Box(FVector(X+S*81,0,-340),FVector(160,6210,613),Concrete);
        for(int J=-15;J<=15;++J)
        {
            const FVector P(X+S*21,J*196,0);
            Box(P,FVector(29,166,5),J%2?Brass:Iron);
            if(J%5==0)
            {
                Drum(P+FVector(S*100,0,32),23,64,Iron);
                Drum(P+FVector(S*100,0,66),29,7,IceBlue,Flat,1.5f);
            }
        }
    }
    for(int S:{-1,1})
    {
        Drum(FVector(2655,1500+S*433,-112),123,1000,Rust,Axial);
        for(int J:{-1,1})
        {
            const FVector P(2655+S*412,1500+J*454,0);
            Drum(P+Z*32,29,64,Iron);
            Drum(P+Z*67,31,10,IceBlue,Flat,2);
            Bar(P+Z*48,P+FVector(S*430,J*295,-100),7,Brass);
        }
    }
    // Central water turbine with exposed rotating buckets and a warning rim.
    const FVector Rotor(2610,0,0);
    Drum(Rotor+Z*172,216,560,Bulk);
    Drum(Rotor+Z*423,710,24,Iron);
    Drum(Rotor+Z*437,637,15,Brass);
    Drum(Rotor+Z*452,620,25,Bulk);
    Drum(Rotor+Z*482,225,48,Iron);
    ArtPart(TEXT("StationHeadworks"),Rotor+Z*425,Flat,FVector(.81,.81,.75));
    CameraSolid(Rotor+Z*227,FVector(1020,1020,450));
    for(int J=0;J<32;++J)
    {
        const FVector D=FRotator(0,11.25f*J,0).Vector();
        Box(Rotor+D*701+Z*404,FVector(27,109,12),J%2?White:Brass,FRotator(0,11.25f*J,0),1.55f);
        if(J%4==0) Drum(Rotor+D*698+Z*171,13,500,Iron);
    }
    // The shutter below the observation gallery is a single shared valve.
    for(int S:{-1,1})
    {
        const FVector Wall(5560,S*1775,370);
        Solid(Wall,FVector(228,2704,740),Concrete);
        for(int J=0;J<5;++J)
        {
            const FVector P(5420,S*(735+J*506),302);
            if(ArtPart(TEXT("StationFan"),P,Flat,FVector(1,1.07,1.27))) continue;
            Box(P,FVector(59,446,608),Bulk);
            Box(P-FVector(35,0,0),FVector(32,385,513),Iron);
            for(int K=-3;K<=3;++K) Box(P+FVector(-63,0,K*61),FVector(32,357,16),Bulk,FRotator(18,0,0));
        }
        Box(FVector(5420,S*419,350),FVector(142,96,700),Iron);
        Box(FVector(5335,S*419,312),FVector(29,23,605),AmberUT,Flat,1.8f);
    }
    Box(FVector(5535,0,636),FVector(305,886,125),Iron);
    Box(FVector(5368,0,569),FVector(26,733,19),White,Flat,1.8f);
    // Two ways up. Left: thirty-two actual steel treads. Right: a float
    // well open to the spillway, with a conspicuous high-water mark.
    for(int I=0;I<32;++I)
    {
        const FVector P(6320,-475-50*I,Gallery*(I+1)/32.-11.6);
        Box(P,FVector(836,50,23),Bulk);
        Box(P+FVector(0,17,11),FVector(809,11,3),I%4?Concrete:Brass,Flat,.49f);
    }
    for(int S:{-1,1})
    {
        const FVector Bottom(6320+S*402,-450,0),Top(6320+S*402,-2050,Gallery);
        Rail(Bottom,Top); Bar(Bottom-Z*34,Top-Z*34,54,Iron);
        const FVector F(6320+S*478,FloatY,610);
        // The west lip is flush with the upper landing.
        if(S<0) Box(F-Z*502,FVector(112,1060,1240),Concrete);
        else Solid(F,FVector(112,1060,1780),Concrete);
        for(int I=0;I<=(S<0?13:14);++I)
            Box(F+FVector(-S*60,-250,50*I-610),FVector(9,I%5==0?261:110,9),I%5?White:AmberUT,Flat,1.4f);
        Drum(F+FVector(-S*19,361,54),55,1670,Iron);
        for(int I=0;I<6;++I) Drum(F+FVector(-S*19,361,-526+I*215),66,28,Brass);
        Box(FVector(6320+S*502,FloatY-850,561),FVector(133,100,1434),Iron);
    }
    Box(FVector(6320,FloatY+510,485),FVector(1066,131,1665),Bulk);
    for(int J=-3;J<=3;++J)
    {
        Box(FVector(6320+J*124,FloatY+428,459),FVector(85,23,987),Iron);
        Box(FVector(6320+J*124,FloatY+409,470),FVector(22,13,931),IceBlue,Flat,1.5f);
    }
    // Upper landing, secondary bridge deck, and a genuine 90-degree bend
    // at the near abutment into the dispatcher's cabin.
    Slab(4550,5840,-2500,FloatY+380,Gallery);
    Slab(5840,6800,-2500,-2050,Gallery);
    Slab(4200,4550,-1180,-390,Gallery);
    Slab(800,1350,-1180,-390,Gallery);
    Slab(-285,800,-1180,1690,Gallery);
    auto Fence=[&](int A,int B,int C,int D){Rail(FVector(A,B,Gallery),FVector(C,D,Gallery));};
    Fence(4540,-2490,6730,-2490); Fence(4540,FloatY+370,5800,FloatY+370);
    Fence(4550,-2480,4550,-1180); Fence(4550,-390,4550,FloatY+370);
    Fence(5830,-2050,5830,FloatY-440);
    Fence(-273,-1170,-273,110); Fence(791,-390,791,110);
    Fence(-273,-1170,1350,-1170); Fence(791,-390,1350,-390);
    for(int X:{1350,4200})
    for(int Y:{-1170,-394})
    {
        const FVector P(X,Y,740);
        Drum(P-Z*365,63,1090,Iron);
        Drum(P,129,84,Brass,Across);
        Drum(P,69,111,Iron,Across);
    }
    // A recessed strip follows the actual turn into the doorway. Its two
    // moving sections are part of the drawbridge, not floating waypoint arrows.
    auto Inlay=[&](FVector A,FVector B)
    {
        const auto R=(B-A).Rotation();
        const auto L=FVector::Dist(A,B);
        Box((A+B)*.5+Z*2,FVector(L+3,28,3),Iron,R);
        Box((A+B)*.5+Z*4,FVector(L+1,10,2),IceBlue,R,1.68f);
    };
    Inlay(FVector(5540,-785,Gallery),FVector(4200,-785,Gallery));
    FVector Last(1095,-785,Gallery);
    Inlay(FVector(1350,-785,Gallery),Last);
    for(int J=1;J<=20;++J)
    {
        const double A=J*PI/40.;
        const FVector Point(1095-830*FMath::Sin(A),45-830*FMath::Cos(A),Gallery);
        Inlay(Last,Point);
        Last=Point;
    }
    Inlay(Last,ConsolePad-FVector(0,164,0));
    for(int S:{-1,1})
    {
        for(int Y:{-1070,860,1640}) Box(FVector(Door.X+S*416,Y,342),FVector(142,142,690),Bulk);
        const FVector W=Door+FVector(557*S,720,0);
        Solid(W+Z*297,FVector(72,1620,583),Iron);
        Box(W+FVector(-44*S,0,311),FVector(28,1475,344),0x2E808F,Flat,.49f);
        for(int J=-2;J<=2;++J)
            Box(W+FVector(-64*S,J*303,319),FVector(27,17,363),Bulk);
        Solid(Door+FVector(424*S,27,264),FVector(296,146,529),Bulk);
        Box(Door+FVector(292*S,-62,251),FVector(24,24,480),IceBlue,Flat,2.2f);
        Box(Door+FVector(405*S,-59,240),FVector(182,23,87),Brass);
        Box(Door+FVector(604*S,736,524),FVector(18,1650,32),IceBlue,Flat,1.8f);
    }
    Solid(Door+FVector(0,1504,343),FVector(1115,67,694),Bulk);
    Solid(Door+FVector(0,720,647),FVector(1340,1980,121),Bulk);
    Box(Door+FVector(0,0,538),FVector(1101,189,144),Iron);
    Box(Door+FVector(0,-101,490),FVector(605,14,23),IceBlue,Flat,2.1f);
    for(int Y:{170,1060}) Box(Door+FVector(0,Y,574),FVector(753,67,19),White,Flat,2.2f);
    Box(Door+FVector(0,1320,60),FVector(913,233,121),Iron);
    for(int I=-1;I<=1;++I)
    {
        const FVector M=Door+FVector(284*I,1440,244);
        Box(M,FVector(264,61,196),Iron);
        Box(M-FVector(0,33,0),FVector(242,11,171),0x0C4559,Flat,.9f);
        for(int J=0;J<9;++J)
        {
            const float H=66+39*FMath::Sin(I*2.4f+J*.75f);
            Box(M+FVector(22*J-88,-45,H*.5-62),FVector(13,7,H),I?IceBlue:AmberUT,Flat,1.7f);
            Drum(M+FVector(22*J-87,-136,-118),5,8,J%2?AmberUT:IceBlue,Flat,1.7f);
        }
    }
    // Pressure mains, cascade outlets and sluice gantries enclose the basin.
    for(int S:{-1,1})
    {
        const FVector Back(S<0?-1360:7220,0,734);
        Solid(Back,FVector(429,7770,2340),Concrete);
        for(int I=-4;I<=4;++I)
        {
            const FVector T=Back+FVector(-S*239,I*754,0);
            Box(T,FVector(114,712,2130),Iron);
            for(int J=-1;J<=1;++J)
            {
                const FVector P=T+FVector(-S*134,177*J,145);
                Drum(P,74,2410,J==0?Rust:Bulk);
                for(int K=-2;K<=2;++K) Drum(P+Z*(436*K),85,42,Iron);
            }
        }
        const FVector Mouth(2640,S*3580,594);
        Solid(Mouth,FVector(9220,522,2120),Concrete);
        for(int I=-4;I<=4;++I)
        {
            const FVector P=Mouth+FVector(I*963,-296*S,0);
            Box(P,FVector(882,135,1700),Bulk);
            Box(P+FVector(0,-119*S,202),FVector(849,163,1158),Iron);
            Box(P+FVector(0,-212*S,801),FVector(664,27,20),White,Flat,1.6f);
            for(int J=-4;J<=4;++J)
                Box(P+FVector(87*J,-212*S,219),FVector(26,37,984),Concrete);
            const FVector Tower=P+FVector(471,-100*S,147);
            Box(Tower,FVector(116,494,2300),Concrete);
            Box(Tower+Z*1090,FVector(198,515,158),Rust);
            Box(Tower+Z*1186,FVector(122,334,19),AmberUT,Flat,1.5f);
        }
        for(int X:{1460,3700})
        {
            const FVector Q(X,3020*S,570);
            Box(Q,FVector(1180,117,1410),Iron);
            for(int D:{-1,1}) Box(Q+FVector(D*591,-124*S,69),FVector(137,413,1762),Bulk);
            Box(Q+FVector(0,-133*S,432),FVector(1120,247,164),Rust);
            Box(Q+FVector(0,-269*S,441),FVector(907,27,15),AmberUT,Flat,1.86f);
            if(S<0)
                Form(0,Q+FVector(0,114,-156),FVector(1030,183,958),FRotator(0,0,-7),0x3FAFC1,.24f,1);
            else for(int J=-4;J<=4;++J) Box(Q+FVector(119*J,-96,-155),FVector(41,135,941),Concrete);
        }
        for(int X:{1650,3890})
        {
            Box(FVector(X,0,2060+S*131),FVector(86,7350,61),Rust);
            for(int J=-6;J<6;++J)
                Bar(FVector(X,J*556,2060-S*131),FVector(X,(J+1)*556,2060+S*131),29,Rust);
        }
    }
}

void AUndertow::StepRapids(float Dt,const FTimeKeys& K)
{
    using namespace SpillUT;
    auto& S=Rapids;
    auto& P=Hero.P;
    if(Falls!=S.LastFalls)
    {
        S.LastFalls=Falls;
        S.WetTime=0; S.OnFloat=false;
        S.Upstairs=RouteSpawn.Z>Gallery-1;
        S.LiftZ=S.Upstairs?Gallery:0;
    }
    if(K.Equip) { bBottle=!bBottle; Play(TEXT("cast"),.41f); }
    if(S.Thawed) S.Shutter=FMath::Min(1.f,S.Shutter+Dt*1.19f);
    // Do not fold either leaf under the player's feet.
    if(S.Thawed)
    {
        const bool Hold=S.Returned || (S.Upstairs && S.Bridge>=.997f && P.X<4260);
        S.Bridge=FMath::Clamp(S.Bridge+Dt*((bReverse || Hold)?.68f:-.58f),0.f,1.f);
    }
    // Axis separation gives gliding contact against door frames and handrails.
    if(!SpillUT::Walk(P,S))
    {
        if(SpillUT::Walk(FVector(P.X,LastFoot.Y,P.Z),S)) P.Y=LastFoot.Y;
        else if(SpillUT::Walk(FVector(LastFoot.X,P.Y,P.Z),S)) P.X=LastFoot.X;
        else P=LastFoot;
    }
    auto Arrive=[&](bool ViaStair)
    {
        S.Upstairs=true; S.OnFloat=false;
        S.LiftZ=Gallery;
        SaveRouteCheckpoint(FVector(6220,ViaStair?-2230:FloatY,Gallery));
        Play(TEXT("gate"),.51f);
    };
    if(S.Upstairs && P.X>=5960 && P.Y>-2050 && P.Y<-1980)
    {
        S.Upstairs=false; S.LiftZ=0;
    }
    if(!S.Upstairs && S.Thawed)
    {
        if(P.Y<=-2050 && P.X>=5960) Arrive(true);
        else if(P.Y>=FloatY-200 && P.X>=5960 && !S.OnFloat && bReverse)
        {
            S.OnFloat=true; Play(TEXT("steam"),.55f);
        }
        if(S.OnFloat)
        {
            S.LiftZ=FMath::Clamp(S.LiftZ+Dt*(bReverse?298.f:-337.f),0.f,Gallery);
            if(S.LiftZ>=Gallery) Arrive(false);
            else if(S.LiftZ<=0) S.OnFloat=false;
        }
    }
    GroundZ=S.Upstairs?Gallery:S.OnFloat?S.LiftZ:P.X>=5960?StairZ(P.Y):0;
    P.Z=GroundZ;
    if(K.Fire && Cool<=0 && !S.Thawed)
    {
        if(!bBottle) { Notice(TEXT("按 Q 装备燃烧瓶")); Cool=.55f; }
        else
        {
            const FVector End=Landing(S,Hero,bReverse);
            if(End.Equals(Wheel,1) || OnRiver(End))
            {
                Flights.Add(FFlight{P+FRotator(0,Hero.Yaw,0).RotateVector(FVector(28,38,136)),End,0,bReverse});
                Cool=.46f; Play(TEXT("cast"),.52f);
            }
        }
    }
    for(int32 I=Flights.Num()-1;I>=0;--I)
    {
        auto& F=Flights[I];
        if((F.Age+=Dt)<Flight) continue;
        if(!F.Cold && F.B.Equals(Wheel,1))
        {
            S.Thawed=true;
            Play(TEXT("steam")); Play(TEXT("gate"),.57f);
            Burst(F.B,AmberUT,58,453); Burst(F.B,IceBlue,32,379);
            Shake=.19f;
            Notice(TEXT("调度室恢复供电。去二层开闸。"),2.4f);
        }
        else
        {
            Tiles.RemoveAll([&](const FPoolTile& T){return FVector::Dist2D(T.P,F.B)<83;});
            Tiles.Add(FPoolTile{F.B,0,F.Cold});
            Burst(F.B,F.Cold?IceBlue:AmberUT,19,245);
            Play(F.Cold?TEXT("frost"):TEXT("steam"),.45f);
        }
        Flights.RemoveAtSwap(I);
    }
    bool Supported=S.Upstairs || !Basin(P);
    for(int32 I=Tiles.Num()-1;I>=0;--I)
    {
        auto& T=Tiles[I];
        T.Age+=Dt*(T.Cold && !bReverse?3.5f:1.f);
        if(T.Age>(T.Cold?IceLife:1.f)) { Tiles.RemoveAtSwap(I); continue; }
        if(T.Cold && FVector::Dist2D(T.P,P)<=IceRadius) Supported=true;
    }
    S.WetTime=Supported?0:S.WetTime+Dt;
    if(S.WetTime>.38f)
    {
        Burst(P,0xD3F8FF,44,555); Play(TEXT("hit")); Hurt=.32f;
        ResetRoute(); Notice(TEXT("水流太急，先在脚下铺冰，等冰面相连再走"),2.4f);
        return;
    }
    if(!S.Upstairs && Pontoon(P) && !S.AtPontoon && !S.Landed)
    {
        SaveRouteCheckpoint(FVector(2640,1500,0)); S.AtPontoon=true;
    }
    if(!S.Upstairs && !S.Landed && P.X>4660)
    {
        S.Landed=true; SaveRouteCheckpoint(FVector(4690,0,0));
    }
    RouteStatus=TEXT("急流池   /   分洪闸停机");
    if(!S.Thawed)
    {
        RouteName=TEXT("分洪站  ·  消力池");
        RouteGoal=Wheel;
        if(!bBottle) RouteHint=TEXT("Q  装备燃烧瓶");
        else if(CanThaw(S,P)) RouteHint=bReverse?TEXT("F  正行融冰"):TEXT("左键  解冻手轮");
        else if(P.X>=4530) RouteHint=TEXT("靠近橙色手轮");
        else if(!bReverse) RouteHint=TEXT("F  逆行制冰");
        else if(P.X<2610 && FMath::Abs(P.Y)<754) RouteHint=TEXT("按住左键铺冰，绕过水轮");
        else RouteHint=TEXT("对岸手轮");
    }
    else if(!S.Upstairs)
    {
        RouteName=TEXT("分洪站  ·  闸井");
        RouteStatus=FString::Printf(TEXT("井内高度   %.1f m"),P.Z*.01);
        if(P.X<5400 && !S.OnFloat)
        {
            RouteGoal=FVector(5470,0,0);
            RouteHint=TEXT("穿过卷闸去二层");
        }
        else if(P.Y< -448)
        {
            RouteGoal=FVector(6320,-2240,Gallery);
            RouteHint=TEXT("二层连廊");
        }
        else if(P.Y>FloatY-650 || S.OnFloat)
        {
            RouteGoal=S.OnFloat && bReverse?Hinge:FVector(6320,FloatY,S.LiftZ);
            RouteHint=!bReverse?TEXT("F  逆行升起浮台"):S.OnFloat?TEXT("二层吊桥"):TEXT("走到浮台中央");
        }
        else
        {
            RouteGoal=FVector::ZeroVector;
            RouteHint.Reset();
        }
    }
    else
    {
        RouteName=TEXT("分洪站  ·  高架廊桥");
        RouteStatus=TEXT("二层   /   医院分洪管线");
        if(P.X<1220 && !S.Returned)
        {
            S.Returned=true;
            SaveRouteCheckpoint(FVector(967,-780,Gallery));
        }
        // Match the actual walking surfaces rather than tracking intermediate
        // positions on the arms of the landing or behind the player.
        if(P.X>5780 && P.Y<=-2050)
        {
            // Looking directly at the hinge from the last stair would send
            // the player down the same flight. Clear the stair lip first.
            RouteGoal=FVector(5420,-2250,Gallery);
            RouteHint=TEXT("二层连廊");
        }
        else if(S.Bridge<.997f)
        {
            RouteGoal=Hinge;
            RouteHint=bReverse?TEXT("吊桥合拢中"):TEXT("F  逆行合拢吊桥");
        }
        else if(P.X>=4620 && FMath::Abs(P.Y-Hinge.Y)>330)
        {
            RouteGoal=Hinge;
            RouteHint=TEXT("二层吊桥");
        }
        else if(P.X>735 || P.Y<86)
        {
            RouteGoal=Door;
            RouteHint=TEXT("分洪调度室");
        }
        else
        {
            RouteName=TEXT("分洪站  ·  调度室");
            RouteGoal=ConsolePad;
            RouteHint=TEXT("踏入光圈开启分洪闸");
            if(FVector::Dist2D(P,ConsolePad)<177)
            {
                Play(TEXT("gate"),.69f); Burst(P+Z*74,IceBlue,37);
                CompleteRoute();
            }
        }
    }
}

FTimeKeys AUndertow::PilotRapids()
{
    using namespace SpillUT;
    // The alternate playtest chooses the unbroken ice lane and the stairs.
    static const bool Stairs=FParse::Param(FCommandLine::Get(),TEXT("UTParkour"));
    auto& S=Rapids;
    FTimeKeys K;
    K.Equip=!bBottle;
    const float UpperY=Stairs?-2230:FloatY;
    const FVector Path[]={
        {2640,Stairs?-1510.:1500.,0},{4910,0,0},{6320,0,0},
        {6320,UpperY,Gallery},{5630,UpperY,Gallery},{4760,-785,Gallery},
        {1040,-785,Gallery},{Door.X,-320,Gallery},ConsolePad
    };
    if(S.Pilot<8 && FVector::Dist2D(Hero.P,Path[S.Pilot])<42)
    {
        if(S.Pilot==1 && !S.Thawed)
        {
            const double A=FRotator::NormalizeAxis((Wheel-Hero.P).Rotation().Yaw-Hero.Yaw);
            K.Look=FVector2D(A,-4-Hero.Pitch).GetClampedToMaxSize(2.32);
            K.Flip=bReverse; K.Fire=FMath::Abs(A)<18;
            return K;
        }
        if(S.Pilot!=3 || S.Upstairs) ++S.Pilot;
    }
    if(S.Pilot==3 && S.Upstairs && !Stairs) ++S.Pilot;
    const FVector Goal=Path[S.Pilot];
    const bool Rising=S.Pilot==3 && !Stairs && Hero.P.Y>=FloatY-200 && !S.Upstairs;
    const bool Bridge=S.Upstairs && !S.Returned;
    const bool Casting=S.Pilot<2;
    K.Flip=!bReverse && (Casting || Rising || Bridge);
    const float Yaw=Rising?178.f:(Goal-Hero.P).Rotation().Yaw;
    const double Angle=FRotator::NormalizeAxis(Yaw-Hero.Yaw);
    K.Look=FVector2D(Angle,(Casting?-14.:Rising?-10.:S.Pilot==6?-17.:-9.)-Hero.Pitch).GetClampedToMaxSize(2.36);
    if(Hero.P.X>1190) RoutePhoto(1);
    if(S.Pilot==1 && Hero.P.X>3340) RoutePhoto(2);
    if(S.Pilot==3 && Hero.P.Z>340) RoutePhoto(3);
    if(S.Pilot==6 && Hero.P.X<3860) RoutePhoto(4);
    if(S.Pilot==7 && Hero.P.X<965) RoutePhoto(5);
    if(S.Pilot==8 && Hero.P.Y>430) RoutePhoto(6);
    if(S.Pilot==6 && Hero.P.X<4200)
    {
        // Verify the displacement, not just the Shift input, on both routes.
        const double Step=FVector::Dist2D(LastFoot,Hero.P);
        if(DashLeft<=0 && Step>700*DT) S.TestedSprint=true;
        if(DashLeft>0 && Step>1200*DT && !S.TestedDash)
        {
            S.TestedDash=true;
            if(S.TestedSprint && RouteGoal==Door)
                UE_LOG(LogTemp,Display,TEXT("UT_RULES rapids sprint, dash and dispatch door via %s PASS"),Stairs?TEXT("stairs"):TEXT("float"));
        }
        if(Hero.P.X<2800 && (!S.TestedDash || !S.TestedSprint || RouteGoal!=Door))
        {
            UE_LOG(LogTemp,Error,TEXT("UT_TEST FAIL rapids sprint=%d dash=%d goal=%s"),S.TestedSprint,S.TestedDash,*RouteGoal.ToString());
            FPlatformMisc::RequestExit(false);
        }
    }
    if(FMath::Abs(Angle)<9 && !Rising)
    {
        K.Fire=Casting;
        K.Sprint=S.Thawed;
        K.Dash=S.Pilot==6 && S.Bridge>=.997f && Hero.P.X<3800 && !S.TestedDash && DashCool<=0;
        Steer(K,Goal);
    }
    return K;
}

void AUndertow::DrawRapids()
{
    using namespace SpillUT;
    const auto& S=Rapids;
    const uint32 Color=bReverse?IceBlue:AmberUT;
    const uint32 Spray=bReverse?0xA2F4FF:0xFFE8C2;
    if(WaterMat) WaterMat->SetScalarParameterValue(TEXT("StreamTime"),FlowTime);
    // Time, not a direction-dependent respawn, drives each water parcel.
    // The same curls climb the wall when time reverses.
    for(int X:{1460,3700})
    {
        for(int J=0;J<92;++J)
        {
            const float T=Frac(FlowTime*1.11f+J*.62831f);
            const double H=924-936*T*T;
            const FVector P(X+FMath::Sin(J*13.71f)*505,-2786+T*171,H);
            Box(P,FVector(16+J%5*6,17,32+T*117),J%3?Spray:0x338EA4,FRotator(0,0,-8),.86f);
            const float U=Frac(FlowTime*1.79f+J*.2607f);
            if(J%2==0)
            {
                const FVector Drop(P.X,-2708+U*429,U*(1-U)*(350+J%9*60));
                Form(2,Drop,FVector(46+J%7*8,89,27+J%5*9)*(1-U*.57f),Flat,Spray,.85f);
            }
        }
    }
    for(int I=0;I<205;++I)
    {
        const float X=857+(I*2467)%3617;
        const float Y=Frac((FlowTime*(608+I%5*43)+I*2393)/5730.f)*5730-2865;
        const FVector P(X,Y,-9+FMath::Sin(I*123+FlowTime*5)*3);
        if(!OnRiver(P)) continue;
        Box(P,FVector(I%3+4,84+21*(I%6),3),I%6?Spray:Color,Flat,.73f);
        if(I%9==0)
            for(int J:{-1,1}) Bar(P,P+FVector(J*32,bReverse?49:-49,0),7,Color,1.76f);
    }
    // Copper vanes and bright white leading edges reverse together.
    for(int J=0;J<20;++J)
    {
        const float A=18.f*J+FlowTime*49;
        const FVector V=FRotator(0,A,0).Vector();
        const FVector P=FVector(2610,0,185)+V*462;
        Box(P,FVector(464,62,403),J%2?Rust:Bulk,FRotator(0,A+22,0));
        Box(P+V*191,FVector(32,158,341),J%2?Color:White,FRotator(0,A,0),1.62f);
        Box(P+Z*282,FVector(336,47,13),J%3?Brass:White,FRotator(0,A,0),1.4f);
    }
    // The frozen wheel travels with the shutter into the slot under the floor.
    if(S.Shutter<.999f)
    {
        const FVector V=Wheel+Z*(S.Shutter*606.f);
        ArtPart(TEXT("StationRelay"),V,FRotator(0,0,S.Shutter*180.f),FVector(1.35,1.32,1.32));
        for(int J=0;J<10;++J)
        {
            const FVector P=V+FVector(109,0,27+J*56-163);
            Box(P,FVector(106,804,55),J%2?Bulk:Iron);
            Box(P-FVector(57,0,16),FVector(9,741,7),Brass);
        }
        Drum(V,157,68,Iron,Axial);
        Drum(V-FVector(37,0,0),138,17,AmberUT,Axial,1.79f);
        Drum(V-FVector(49,0,0),116,13,Iron,Axial);
        for(int J=0;J<8;++J)
        {
            const float A=2*PI*J/8+S.Shutter*PI;
            const FVector D(0,FMath::Cos(A),FMath::Sin(A));
            Bar(V-FVector(63,0,0),V+D*134-FVector(63,0,0),12,Brass,1.3f);
            if(!S.Thawed)
                Form(0,V+D*92-FVector(68,0,0),FVector(52,48,113+J%3*39),FRotator(J*12,0,-45*J),0xBCEFFC,.6f,2);
        }
        Drum(V-FVector(92,0,0),47,46,AmberUT,Axial,2.35f);
    }
    // The blue tank rises bodily with the raft; the stairwell stays usable.
    const FVector Buoy(6320,FloatY,S.LiftZ);
    const float Depth=145+S.LiftZ;
    Form(0,Buoy-Z*(66+Depth*.5),FVector(872,901,Depth),Flat,0x3FAFC1,.24f,1);
    Box(Buoy-Z*28,FVector(894,861,54),Bulk);
    for(int J=-4;J<=4;++J) Box(Buoy+FVector(96*J,0,0),FVector(86,830,3),J%2?0x487781:0x376069);
    Ring(Buoy+Z*4,244,17,IceBlue,2,37);
    for(int D:{-1,1})
    {
        Bar(Buoy+FVector(0,99,4),Buoy+FVector(103*D,6,4),16,IceBlue,2);
        Box(Buoy+FVector(D*417,0,3),FVector(34,849,9),Brass);
        for(int J=0;J<21;++J)
        {
            const float T=Frac(FlowTime*1.45f+J*.179f);
            const FVector Bubble=Buoy+FVector(D*398,380*FMath::Cos(J*31.5),(1-T)*207);
            Form(2,Bubble,FVector(12,12,36),Flat,IceBlue,1.52f);
        }
    }
    for(int Sign:{-1,1})
    {
        const float Tilt=(1-FMath::SmoothStep(0.f,1.f,S.Bridge))*67;
        const FVector Pivot(Sign>0?1350:4200,-785,Gallery);
        const FRotator R(Tilt,Sign>0?0:180,0);
        const FVector F=R.Vector(),U=R.RotateVector(Z);
        const FVector CenterUT=Pivot+F*712.5;
        Box(CenterUT-U*57,FVector(1425,771,96),Iron,R);
        Box(CenterUT+U*2,FVector(1424,28,3),Iron,R);
        Box(CenterUT+U*4,FVector(1424,10,2),IceBlue,R,1.68f);
        for(int I=0;I<18;++I)
        {
            const FVector Q=Pivot+F*(79.15*I+39.5);
            Box(Q-U*5,FVector(76,766,10),I%3?Bulk:0x536B73,R);
        }
        for(int D:{-1,1})
        {
            const FVector RailBase=Pivot+FVector(0,D*378,0);
            for(int I=0;I<10;++I)
                Box(RailBase+F*(I*155)+U*48,FVector(9,9,101),Iron,R);
            for(int H:{39,99}) Box(RailBase+F*712+U*H,FVector(1420,11,11),H==99?Brass:Iron,R,.39f);
            Box(RailBase+F*712-U*44,FVector(1421,27,36),IceBlue,R,1.95f);
        }
    }
    if(S.Returned) Ring(ConsolePad+Z*7,171,11,IceBlue,2,42,.86f,WorldTick);
    auto Arc=[](FVector A,FVector B,float T){ return FMath::Lerp(A,B,T)+Z*(520*T*(1-T)); };
    if(bBottle && !S.Thawed)
    {
        const FVector A=Hero.P+FRotator(0,Hero.Yaw,0).RotateVector(FVector(28,38,136));
        const FVector B=Landing(S,Hero,bReverse);
        const bool Snap=B.Equals(Wheel,1);
        if(Snap || OnRiver(B))
        {
            const FVector Mark=Snap?B-Z*152:B+Z*11;
            Ring(Mark,Snap?131:88,7,Color,2,26,.82f,FlowTime*2);
            Ring(Mark,19,6,Color,2,12);
            for(int32 I=1;I<14;++I)
                Box(Arc(A,B,I/14.f),FVector(5),Color,Flat,3);
        }
    }
    for(const FFlight& F:Flights)
    {
        const float T=F.Age/Flight;
        ArtPart(TEXT("SuitBottle"),Arc(F.A,F.B,T),FRotator(T*520,0,0),FVector(1.45),F.Cold?IceBlue:AmberUT);
    }
    int32 N=0;
    for(const auto& T:Tiles)
    {
        if(FVector::Dist2D(T.P,Hero.P)>3400) continue;
        if(T.Cold)
        {
            const float Radius=IceRadius*FMath::Min(1.f,.54f+T.Age*4);
            const FVector Q=T.P-Z*(4+.42f*(N++));
              Form(1,Q-Z*16,FVector(2*Radius,2*Radius,32),Flat,0x60A6B6,.14f,2);
              Ring(Q,Radius,4,T.Age>7?DangerUT:IceBlue,T.Age>7?1.6f:.48f,36);
            for(int32 J=0;J<9;++J)
            {
                const float A=J*PI*2/9.f+T.P.X*.013f;
                const FVector V(FMath::Cos(A),FMath::Sin(A),0);
                  ArtPart(TEXT("IceShelf"),Q+V*Radius,FRotator(11,FMath::RadiansToDegrees(A),5));
            }
        }
        if(T.Age<.77f)
            for(int32 J=0;J<12;++J)
            {
                const float A=J*8.31f,H=FMath::Fmod(T.Age*3+J*.347f,1.f);
                const FVector V(FMath::Cos(A)*69,FMath::Sin(A)*69,H*137);
                  if(T.Cold) ArtPart(TEXT("IceSplint"),T.P+V,FRotator(26+410*T.Age,49*J,0),FVector(.84f-T.Age));
                  else Form(2,T.P+V,FVector(19,19,64)*(.8f-T.Age),FRotator(26,49*J,0),AmberUT,2);
            }
    }
}
