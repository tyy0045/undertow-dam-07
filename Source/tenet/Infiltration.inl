// One bonded warehouse seen from three floors. Heights, stairs and both
// moving structures share their construction survey with the walk solver.
namespace UTPier
{
    constexpr uint32 Ink=0x0B1927,Hull=0x233847,Steel=0x496175,Top=0x657680;
    constexpr uint32 Bone=0xD4D8CC,Rust=0xA94B2B,Gold=0xECAA44,Mint=0x57FFCA;
    constexpr uint32 Dusk=0x483A47,Ember=0xF84A32,Sea=0x1B5266;
    constexpr int32 Lane=900, HalfLane=390, Inner=Lane-HalfLane, Outer=Lane+HalfLane;
    constexpr int32 Apron=Outer+110, Balcony=Outer+240, PumpY=-2220;
    enum EKind : uint8 { Slab,Stair,Crate,Hoist,Repair };
    struct FDeck
    {
        int32 A,B,L,R,H,T;
        EKind Kind=Slab;
        float MidY() const { return .5f*(L+R); }
        float MidX() const { return .5f*(A+B); }
        float FloorAt(float X) const { return H+(T-H)*FMath::Clamp((X-A)/(B-A),0.f,1.f); }
        bool Over(const FVector& P) const { return P.X>=A && P.X<=B && P.Y>=L && P.Y<=R; }
    };
    constexpr FDeck Decks[]={
        // The freight bays and stair both open on the same short apron.
        {-1530,1630,-332,332,0,0},{1630,2380,-Apron,Apron,0,0},
        {2380,5180,-Outer,-Inner,0,0},{5180,6060,-Outer,-Inner,0,0,Hoist},
        {2380,3800,Inner,Outer,0,520,Stair},
        {4030,4930,Inner-50,Outer-60,520,520,Crate},
        {5170,6060,Inner+80,Outer+70,520,520,Crate},
        // South and north meet on the pump control balcony.
        {6060,8430,-Balcony,-Inner,520,520},
        {6290,8430,Inner,Balcony,520,520},
        {7290,8430,-Inner,Inner,520,520},
        {5790,7290,-385,385,1120,520,Stair},
        // Suspended gantry. The last stretch is directly above customs.
        {4600,5790,-385,385,1120,1120,Repair},
        {3740,4600,-385,1435,1120,1120,Repair},
        {3160,3740,665,1435,1120,1120,Repair},
        {2180,2930,665,1435,1120,1120},
        {1320,2180,-385,1435,1120,1120},
        {-1550,1320,-385,385,1120,1120}
    };
    constexpr int32 LipX[]={3800,4930,6060,3160};
    const FVector ConsolePt(7910,0,520), LiftPt(5620,-Lane,0), ExitPt(-1140,0,1120);
    struct FPatrol
    {
        float X,Y,Width;
        float Sweep(float T) const { return X+FMath::Sin(T*1.17f+.017f*X)*.33f*Width; }
    };
    constexpr FPatrol Patrols[]={ {860,0,535}, {3560,-Lane,693} };
    bool OpenWater(const FVector& P)
    {
        if(P.Y>Inner-100 && P.Y<Balcony && P.Z<996)
            for(int I=0;I<3;++I) if(P.X>LipX[I] && P.X<LipX[I]+(I==1?240:230)) return true;
        return P.X>2930 && P.X<3160 && P.Y>590 && P.Y<1530 && P.Z>1000;
    }
    bool Supported(const FVector& P,float Before,const FInfiltrationUT& F,float& OutZ)
    {
        for(const auto& D:Decks)
        {
            if(!D.Over(P)) continue;
            if(D.Kind==Repair && F.Bridge<.999f) continue;
            if(D.Kind==Stair && D.H==1120 && !F.Pump) continue;
            const float Z=D.Kind==Hoist?F.Lift*520:D.FloorAt(P.X);
            if(FMath::Abs(Before-Z)>46.f) continue;
            OutZ=Z; return true;
        }
        return false;
    }
}

void AUndertow::BuildInfiltration()
{
    using namespace UTPier;
    Infil=FInfiltrationUT(); Infil.Resets=Falls;
    Hero.P=FVector(-1090,0,0); GroundZ=0; Hero.Pitch=-8;
    RouteName=TEXT("雾港   /   联运仓库");
    RouteHint=TEXT("按住 Ctrl 蹲过巡灯");
    RouteGoal=FVector(860,0,155);
    SaveRouteCheckpoint(Hero.P);
    const FRotator Flat=FRotator::ZeroRotator;
    const FVector Up(0,0,1);
    const auto Lit=[&](FVector P,FVector Size,uint32 Dye,float Bright=1.55f)
    {
        Box(P,Size,Dye,Flat,Bright);
    };
    auto Solid=[&](FVector P,FVector Size,uint32 Dye)
    {
        Box(P,Size,Dye);
        CameraSolid(P,Size);
    };
    // Weathered container skins with pressed ribs, end locking bars and ID plates.
    auto Container=[&](FVector P,FVector Size,uint32 Dye)
    {
        if(ArtPart(TEXT("StationFreight"),P,Flat,Size/FVector(839,463,300),Dye))
        {
            CameraSolid(P,Size);
            return;
        }
        Solid(P,Size,Dye);
        const int32 Count=FMath::Max(3,FMath::RoundToInt(Size.X/86));
        for(int S:{-1,1})
        {
            const FVector Side=P+FVector(0,S*(Size.Y*.5+3),0);
            for(int I=1;I<Count;++I)
                Box(Side+FVector(Size.X*(float(I)/Count-.5f),0,0),FVector(13,9,Size.Z-46),Hull);
            for(int J:{-1,1})
            {
                Box(Side+Up*(J*(Size.Z*.5-13)),FVector(Size.X,27,22),Ink);
                const FVector End=P+FVector(S*(Size.X*.5+6),Size.Y*J*.25,0);
                Box(End,FVector(13,Size.Y*.46,Size.Z-28),Dye);
                for(int K:{-1,1})
                    Box(End+FVector(S*9,K*Size.Y*.15,0),FVector(11,9,Size.Z-19),Steel);
            }
            Box(Side+FVector(-Size.X*.28,S*8,Size.Z*.23),FVector(107,8,38),Bone);
            Box(Side+FVector(-Size.X*.28,S*14,Size.Z*.23),FVector(84,8,12),Dye);
        }
    };
    auto Railing=[&](FVector A,FVector B,uint32 Tint=Gold)
    {
        const int32 Count=FMath::Max(1,FMath::CeilToInt((B-A).Size()/230.));
        for(int I=0;I<=Count;++I)
        {
            const FVector P=FMath::Lerp(A,B,double(I)/Count);
            Bar(P,P+Up*102,11,Steel);
        }
        Bar(A+Up*52,B+Up*52,8,Steel);
        Bar(A+Up*102,B+Up*102,12,Tint);
        Bar(A-Up*9,B-Up*9,28,Ink);
    };
    Form(0,FVector(3300,0,-587),FVector(27000,34000,116),Flat,Sea,.24f,1);
    // Concrete quay, paired crane silhouettes and shipping lanes visible
    // beyond the open bays of the shed.
    FRandomStream FogPort(1642);
    for(int S:{-1,1})
    {
        for(int J=-4;J<9;++J)
        {
            const int X=J*1530;
            const int Y=FogPort.RandRange(8750,11920)*S;
            const int H=FogPort.RandRange(600,2900);
            Box(FVector(X,Y,H*.5-400),FVector(1490,2210,H+800),J%3?Hull:Steel);
            Box(FVector(X,Y,H+62),FVector(1560,2260,125),Ink);
            for(int K=-2;K<=2;++K)
                Lit(FVector(X+K*261,Y-1112*S,H-251),FVector(167,12,147),J%2?Gold:Bone,.81f);
            if(J%3==0)
            {
                Drum(FVector(X-411,Y,H+687),116,1390,Hull);
                Drum(FVector(X-411,Y,H+1280),122,92,Rust);
                Lit(FVector(X-411,Y,H+1430),FVector(42),Ember,2.4f);
            }
        }
        for(int J=0;J<2;++J)
        {
            const FVector C(960+J*5140+S*314,6830*S,0);
            const uint32 PaintUT=J?Rust:Steel;
            Box(C-Up*475,FVector(4200,1520,720),Ink);
            for(int K:{-1,1})
            {
                for(int L:{-1,1})
                    Bar(C+FVector(K*486,L*535,-116),C+FVector(K*196,0,3070),109,PaintUT);
                Bar(C+FVector(K*196,0,3070),C+FVector(0,0,3880),66,PaintUT);
                Bar(C+FVector(0,0,3880),C+FVector(0,K*1680,3040),14,Bone);
                Bar(C+FVector(99*K,-1390*S,2970),C+FVector(99*K,-1390*S,1850),11,Ink);
            }
            Box(C+Up*3040,FVector(410,3520,176),PaintUT);
            Box(C+FVector(0,-1390*S,1800),FVector(292,250,140),Gold);
            Lit(C+Up*3890,FVector(46),Ember,2);
            Box(C+FVector(0,1150*S,2720),FVector(485,625,491),Ink);
            Lit(C+FVector(0,828*S,2733),FVector(302,15,182),Bone,.9f);
        }
    }
    // Riveted steel portal frames and sawtooth skylights. The tower frame
    // carries the stair and the high bridge so both can be read from below.
    for(int I=0;I<=7;++I)
    {
        const int X=-1620+I*1490;
        for(int S:{-1,1})
        {
            const int Y=S*3600;
            Solid(FVector(X,Y,842),FVector(128,142,2894),Hull);
            Box(FVector(X,Y-78*S,1205),FVector(91,14,2060),Rust);
            Box(FVector(X,Y-95*S,1630),FVector(61,14,321),Bone);
            Box(FVector(X,Y,32),FVector(213,214,330),Steel);
            Bar(FVector(X,Y,1450),FVector(X,Y-806*S,2250),88,Hull);
            Bar(FVector(X,Y,2240),FVector(X,0,2750),74,Steel);
            Bar(FVector(X,Y,2035),FVector(X,0,2035),75,Hull);
            for(int K=0;K<5;++K)
            {
                Bar(FVector(X,Y-720*K*S,2040),FVector(X,Y-(K+1)*720*S,2342+K*102),27,Rust);
                Bar(FVector(X,Y-(K+1)*720*S,2342+K*102),FVector(X,Y-(K+1)*720*S,2040),21,Steel);
            }
            if(I==7) continue;
            Box(FVector(X+745,Y,1906),FVector(1490,145,313),Hull);
            Box(FVector(X+745,Y,560),FVector(1490,72,1410),Steel);
            for(int K=0;K<9;++K)
                Box(FVector(X+82+K*166,Y-44*S,560),FVector(25,24,1400),Hull);
            Box(FVector(X+745,Y-32*S,1230),FVector(1490,72,86),Rust);
            for(int K=0;K<3;++K)
                Box(FVector(X+362+K*364,Y,1515),FVector(19,74,520),Ink);
            Box(FVector(X+574,1785*S,2528),FVector(1160,3720,79),Ink,FRotator(0,0,S*8));
            Lit(FVector(X+1323,1785*S,2514),FVector(301,3715,14),0x90B8C2,.77f);
            for(int K=1;K<5;++K)
                Box(FVector(X+1323,K*745*S,2448+(2-K)*104),FVector(330,32,75),Hull);
            Bar(FVector(X,1810*S,2035),FVector(X,1810*S,1914),8,Steel);
            Lit(FVector(X,1810*S,1906),FVector(164,423,22),Bone);
        }
    }
    for(int S:{-1,1})
    {
        const int X=S>0?8850:-1730;
        Solid(FVector(X,0,953),FVector(154,7490,3148),Ink);
        for(int I=-6;I<=6;++I)
        {
            Box(FVector(X-138*S,I*555,1334),FVector(101,74,2043),Hull);
            Lit(FVector(X-190*S,I*555,1697),FVector(9,32,477),I%2?Gold:Bone,.92f);
        }
        for(int J:{-1,1})
        {
            for(int I=0;I<3;++I)
            {
                const FVector Q(X-285*S,J*(1080+I*337),744);
                Drum(Q,118,2710,I%2?Rust:Steel);
                for(int K=-3;K<=3;++K) Drum(Q+Up*(K*398),129,49,Ink);
            }
        }
    }

    for(const auto& D:Decks)
    {
        const float W=D.R-D.L,L=D.B-D.A;
        if(D.Kind==Repair || D.Kind==Hoist) continue;
        if(D.Kind==Stair)
        {
            for(int I=0;I<30;++I)
            {
                const float X=D.A+L*(I+.5f)/30;
                const FVector Step(X,D.MidY(),D.FloorAt(X));
                Box(Step-Up*32,FVector(L/30+1,W,64),I%2?Hull:Steel);
                Box(Step,FVector(7,W-20,4),I%5?Bone:Gold);
            }
            for(int S:{D.L,D.R})
            {
                Railing(FVector(D.A,S,D.H),FVector(D.B,S,D.T));
                Bar(FVector(D.A,S,D.H-77),FVector(D.B,S,D.T-77),88,Ink);
            }
            continue;
        }
        const FVector P(D.MidX(),D.MidY(),D.H);
        if(D.Kind==Crate)
        {
            Box(P-Up*798,FVector(L-28,W-41,711),Ink);
            for(int J=0;J<2;++J) Container(P-Up*(149+J*298),FVector(L,W,298),J?Hull:Rust);
        }
        else if(D.H==1120 && D.A<0)
        {
            // Open steel grating: the first patrol can be seen through your
            // feet on the way out, making the overlap legible without a map.
            for(int J:{-1,1}) Box(P+FVector(0,J*343,-31),FVector(L,90,62),Hull);
            for(int J=-3;J<=3;++J) Box(P+FVector(0,J*84,-23),FVector(L,14,33),Steel);
            for(int J=0;J<66;++J)
                Box(FVector(D.A+20+J*43,D.MidY(),D.H-8),FVector(23,W-45,16),J%6?Top:Hull);
            for(int S:{-1,1})
                Lit(FVector(D.MidX(),S*307,1123),FVector(L-18,8,5),IceBlue,.94f);
        }
        else
        {
            Solid(P-Up*45,FVector(L,W,89),Hull);
            for(int S:{-1,1})
            {
                const float Y=D.MidY()+S*(W*.5f-62);
                Box(FVector(D.MidX(),Y,D.H-101),FVector(L,96,89),Ink);
                for(int J:{-1,1})
                {
                    const float X=D.MidX()+J*(L*.5f-82);
                    if(D.H==1120)
                    {
                        // The upper platform hangs from the roof to leave the fork clear.
                        Bar(FVector(X,Y,D.H-68),FVector(X,Y,2070),26,Hull);
                        Drum(FVector(X,Y,D.H+103),26,66,Gold);
                    }
                    else
                    {
                        Drum(FVector(X,Y,D.H*.5f-344),65,D.H+515,Hull);
                        Drum(FVector(X,Y,D.H-167),78,89,Steel);
                    }
                }
            }
            Box(P-Up*4,FVector(L-8,W-9,8),D.H?Top:Steel);
            for(int J=1;J<L/283;++J) Box(FVector(D.A+J*283,D.MidY(),D.H),FVector(5,W,2),Hull);
        }
        for(int S:{-1,1})
        {
            const float Y=D.MidY()+S*(W*.5f-43);
            Lit(FVector(D.MidX(),Y,D.H+1),FVector(L-21,8,2),D.Kind==Crate?Gold:Bone,.6f);
        }
    }
    // Keep the view from customs open. The low cargo racks, moving patrol
    // and stair risers identify the two bays directly from the approach.
    for(int S:{-1,1})
    {
        for(int J=0;J<3;++J)
        {
            const FVector A(-1001+J*948,1580*S,0);
            for(int K=0;K<2;++K)
                Container(A+Up*(187+K*376),FVector(916,769,375),(J+K)%2?Rust:Dusk);
            Box(A-Up*162,FVector(965,1116,331),Hull);
        }
        const int YardY=S<0?-2960:2150;
        Box(FVector(3960,YardY,-273),FVector(3220,875,544),Hull);
        for(int J=0;J<3;++J)
            Container(FVector(2930+J*1050,YardY,290),FVector(1021,650,580),J%2?Dusk:Hull);
        Railing(FVector(1630,370*S,0),FVector(1630,Apron*S,0));
        Railing(FVector(1630,Apron*S,0),FVector(2380,Apron*S,0));
        Railing(FVector(2380,0,0),FVector(2380,Inner*S,0));
        for(const auto& H:Patrols)
        {
            const bool Entry=H.Y==0;
            const int N=Entry?5:8;
            const double L=Entry?1510:2450, Y=H.Y+S*(Entry?395:452);
            if(Entry) Lit(FVector(H.X,Y-S*160,3),FVector(L,13,5),Mint);
            for(int I=0;I<N;++I)
            {
                const FVector V(H.X+((I+.5)/N-.5)*L,Y,66);
                Box(V,FVector(L/N-7,128,132),Ink);
                Box(V+Up*37,FVector(L/N-20,144,47),Steel);
                Lit(V+FVector(0,-S*74,50),FVector(L/N-39,8,8),Entry?Mint:Bone,Entry?1.34f:.74f);
            }
        }
    }
    // The paired takeoff stripes and blue landing edges match the motor
    // house. Each one sits on the actual tread, even on the rising stair.
    for(int I=0;I<3;++I)
    {
        const int X=LipX[I],Y=I==1?Lane-55:I==2?Lane+75:Lane;
        for(int Offset:{11,157})
        {
            const float Tread=I?520.f:520.f*(29.5f-FMath::FloorToInt(Offset*30.f/1420.f))/30.f;
            Lit(FVector(X-Offset,Y,Tread+5),FVector(18,664,7),0xFF8B35,1.65f);
        }
        const FVector Arrival(X+(I==1?240:230)+16,I==0?Lane-55:I==1?Lane+75:Lane,520);
        Box(Arrival-Up*42,FVector(32,700,82),Ink);
        Lit(Arrival-Up*9,FVector(34,667,20),IceBlue,1.26f);
    }
    Box(FVector(2914,1050,1078),FVector(32,747,82),Ink);
    Lit(FVector(2914,1050,1111),FVector(34,705,20),IceBlue,1.26f);
    // Lift rig, upper control booth, and the return gallery above your head.
    for(int S:{-1,1})
    {
        for(int X:{5180,6060})
        {
            const FVector Mast(X,-Lane+S*425,682);
            Box(Mast,FVector(75,62,1940),Ink);
            Lit(Mast+FVector(-43,0,0),FVector(18,18,1860),IceBlue);
        }
        Box(FVector(5620,-Lane+S*425,1630),FVector(1010,103,115),Rust);
        Railing(FVector(S<0?6070:6290,S*Balcony,520),FVector(8430,S*Balcony,520));
        Railing(FVector(S<0?6070:6290,S*Inner,520),FVector(7290,S*Inner,520));
        Railing(FVector(7290,S*Inner,520),FVector(7290,S*425,520));
        Railing(FVector(1280,S*385,1120),FVector(-1520,S*385,1120));
        Box(FVector(8000,S*1420,1030),FVector(1380,87,109),Hull);
        Box(FVector(7350,S*1420,808),FVector(88,88,613),Steel);
        Box(FVector(8470,S*1420,808),FVector(88,88,613),Steel);
        Lit(FVector(7960,S*1392,964),FVector(1040,56,13),Bone);
        Box(FVector(8390,S*715,615),FVector(226,1209,163),Hull);
        for(int J=0;J<6;++J)
            Lit(FVector(8252,S*(239+169*J),728),FVector(27,125,46),J%3?Gold:Mint,.95f);
    }
    Box(FVector(7960,0,1181),FVector(1570,3030,146),Hull);
    Solid(FVector(8570,0,847),FVector(95,2570,701),Steel);
    for(int I=-3;I<=3;++I)
    {
        const FVector C(8470,I*331,886);
        Box(C,FVector(98,312,266),Ink);
        for(int K=-2;K<=2;++K)
            Lit(C+FVector(-52,K*46,FMath::Sin(.9f*I+K)*49),FVector(12,36,13),K<0?IceBlue:Gold);
    }
    Railing(FVector(2180,670,1120),FVector(2930,670,1120));
    Railing(FVector(1320,1435,1120),FVector(2930,1435,1120));
    Railing(FVector(1320,385,1120),FVector(1320,1435,1120));
    Railing(FVector(2180,-385,1120),FVector(2180,665,1120));
    Railing(FVector(1320,-385,1120),FVector(2180,-385,1120));
    for(int S:{-1,1}) Box(FVector(-1340,S*373,1400),FVector(236,118,578),Steel);
    Box(FVector(-1340,0,1690),FVector(252,874,91),Hull);
    Lit(FVector(-1330,0,1390),FVector(35,642,540),0x256C89,1.7f);
    // Low light in the curb follows the change of direction at the corner.
    Lit(FVector(1350,905,1124),FVector(9,1040,6),IceBlue,.94f);
    Lit(FVector(1990,691,1124),FVector(360,9,6),IceBlue,.94f);
    // Intake elbow and the pair of pressure manifolds under the gallery.
    for(int J=0;J<4;++J)
    {
        const FVector P(3010+J*834,PumpY,0);
        Drum(P-Up*158,267,969,Hull);
        Drum(P+Up*334,293,97,Steel);
        Drum(P+Up*414,170,67,Rust);
        for(int I=0;I<8;++I)
            Drum(P+FVector(216*FMath::Cos(I*PI/4),216*FMath::Sin(I*PI/4),391),13,23,Bone);
        Drum(P+Up*511,91,158,Steel);
        Drum(P+Up*634,118,157,Dusk,FRotator(90,0,0));
    }
    Drum(FVector(4560,PumpY,634),87,4240,Rust,FRotator(90,0,0));
    for(int J=0;J<12;++J) Drum(FVector(2590+J*340,PumpY,634),99,32,Hull,FRotator(90,0,0));
}

void AUndertow::StepInfiltration(float Dt,const FTimeKeys&)
{
    using namespace UTPier;
    FVector& P=Hero.P;
    auto& V=Infil;
    if(V.Resets!=Falls)
    {
        V.Resets=Falls; V.Exposed=V.Concealed=V.Riding=false; V.Alert=0;
        V.Lift=V.Saved>=2?1:0;
        if(V.Saved>=4) { bReverse=true; V.Bridge=1; }
        Hero.Yaw=V.Saved>=3?180:0;
        Hero.Pitch=-13;
    }
    const auto Rejoin=[&](const TCHAR* Hint)
    {
        Play(TEXT("hit"),.6f); Burst(P+FVector(0,0,69),IceBlue,32);
        RouteGoal=FVector::ZeroVector; RouteHint.Reset();
        ResetRoute();
        if(V.Saved!=1 && Hint) Notice(Hint,2.8f);
    };
    const auto Save=[&](int Id,FVector Point)
    {
        if(V.Saved>=Id) return;
        SaveRouteCheckpoint(Point); V.Saved=Id; Play(TEXT("cast"),.4f);
    };
    const double LiftDist=FVector::Dist2D(P,LiftPt);
    if(!V.Riding && LiftDist<249 && AirZ<=0 && GroundZ<590)
    {
        V.Riding=true; Play(TEXT("block"),.33f);
    }
    if(V.Riding)
    {
        const float Old=V.Lift;
        V.Lift=FMath::Clamp(Old+(bReverse?1.f:-1.f)*Dt*.61f,0.f,1.f);
        GroundZ=V.Lift*520;
        if(Old<1 && V.Lift==1) { Play(TEXT("block")); Shake=.14f; }
        if(V.Lift>0 && V.Lift<1)
        {
            P.X=FMath::Clamp(P.X,5270.,5975.);
            P.Y=FMath::Clamp(P.Y,double(-Lane-330),double(-Lane+330));
        }
        if(P.X<5179 || P.X>6061) V.Riding=false;
    }
    if(V.Pump)
    {
        const float Old=V.Bridge;
        V.Bridge=FMath::Clamp(Old+(bReverse?1.f:-1.f)*Dt*.76f,0.f,1.f);
        if(Old<1 && V.Bridge==1)
        {
            Play(TEXT("gate"),.56f); Shake=.21f;
            Burst(FVector(5700,0,1132),IceBlue,26);
        }
        if(V.Bridge<.999f && GroundZ>1095 && P.X<5790 && P.X>3120)
        {
            Rejoin(TEXT("连廊在正行时已坠毁   /   逆行通过")); return;
        }
    }

    // A reachable deck wins over an overlapping lower one. Side contacts
    // slide along the rail. Only a real break in the deck allows a fall.
    float Z=GroundZ;
    if(!Supported(P,GroundZ,V,Z))
    {
        if(OpenWater(P))
        {
            if(AirZ<=0)
            {
                Rejoin(nullptr); return;
            }
        }
        else
        {
            const FVector Front(P.X,LastFoot.Y,LastFoot.Z);
            const FVector Side(LastFoot.X,P.Y,LastFoot.Z);
            if(Supported(Front,GroundZ,V,Z)) P.Y=LastFoot.Y;
            else if(Supported(Side,GroundZ,V,Z)) P.X=LastFoot.X;
            else
            {
                if(OpenWater(LastFoot) && AirZ<=0)
                {
                    Rejoin(nullptr); return;
                }
                P.X=LastFoot.X; P.Y=LastFoot.Y;
            }
        }
    }
    GroundZ=Z; P.Z=Z+AirZ;
    bool Hidden=false, LitNow=false;
    if(Z<140) for(const auto& H:Patrols)
    {
        const bool InLane=FMath::Abs(P.Y-H.Y)<435 && FMath::Abs(P.X-H.X)<1.53*H.Width;
        if(!InLane) continue;
        Hidden|=Hero.Crouch && DashLeft<=0;
        LitNow|=!Hidden && FMath::Abs(P.X-H.Sweep(FlowTime))<H.Width;
    }
    if(LitNow && !V.Exposed && V.Alert<.15f) Play(TEXT("pulse"),.44f);
    V.Concealed=Hidden; V.Exposed=LitNow;
    V.Alert=FMath::Clamp(V.Alert+(LitNow?1.f:-1.4f)*Dt,0.f,1.f);
    if(V.Alert>=1.f)
    {
        Rejoin(TEXT("巡灯锁定")); return;
    }
    if(P.X>1730 && Z==0) Save(1,FVector(1970,0,0));
    if(P.X>6740 && Z==520 && AirZ<=0)
        Save(2,FVector(7020,P.Y<0?-Lane:Lane,520));

    const double Reach=FVector::Dist2D(P,ConsolePt);
    if(!V.Pump && Reach<232 && !bReverse && Z==520)
    {
        V.Pump=true;
        Play(TEXT("gate")); Burst(ConsolePt+FVector(0,0,82),Mint,57);
        Save(3,ConsolePt);
        Notice(TEXT("分洪泵恢复供电。医院水位开始下降。"),3.2f);
    }
    if(V.Pump && Z==1120 && AirZ<=0 && P.X<5660 && V.Bridge>=.999f)
        Save(4,FVector(5600,0,1120));
    if(V.Pump && Z==1120 && AirZ<=0 && P.X<2760)
        Save(5,FVector(2510,1050,1120));
    if(V.Pump && Z==1120 && FVector::Dist2D(P,ExitPt)<183)
    {
        CompleteRoute(); return;
    }

    RouteName=TEXT("雾港   /   联运仓库");
    RouteStatus=TEXT("1F    进货口");
    RouteHint.Reset();
    RouteGoal=FVector::ZeroVector;
    if(Z==0 && P.X<1630)
    {
        if(!Hero.Crouch && P.X<1572)
        {
            RouteHint=TEXT("按住 Ctrl 蹲过巡灯");
            RouteGoal=FVector(FMath::Max(860.,P.X+245.),0,155);
        }
    }
    else if(P.X<=2380 && Z<100)
    {
        // No suggested side, including on an E press or a checkpoint retry.
        RouteStatus=TEXT("1F    分拣区");
    }
    else if(Z<=520 && P.Y<=-Inner && P.X<=6060)
    {
        RouteStatus=TEXT("1F    仓储货梯");
        RouteGoal=LiftPt+FVector(0,0,22);
        if(V.Riding)
        {
            if(!bReverse) RouteHint=TEXT("按 F 让货梯回升");
            RouteGoal.Z=Z+22;
            if(V.Lift>=1) RouteGoal=ConsolePt;
        }
        else if(P.X>=4620) RouteHint=TEXT("站进货梯蓝圈");
    }
    else if(Z<=520 && P.Y>=Inner-50 && P.X<6290)
    {
        RouteStatus=Z<520?TEXT("1F    维护梯"):TEXT("2F    维护栈道");
        const int32 I=P.X<4030?0:P.X<5170?1:2;
        // Keep the look target on the next landing through takeoff.
        RouteGoal=FVector(LipX[I]+470,I==0?Lane-55:I==1?Lane+75:Lane,535);
    }
    else if(!V.Pump)
    {
        RouteName=TEXT("联运仓库   /   泵控室");
        RouteStatus=TEXT("2F    分洪泵断电");
        RouteHint=Reach<420 && bReverse?TEXT("按 F 正行供电"):TEXT("站进泵控台光圈");
        RouteGoal=ConsolePt+FVector(0,0,24);
    }
    else if(Z<1118 || P.X>5790)
    {
        RouteName=TEXT("泵控室   /   高架检修梯");
        RouteStatus=TEXT("2F    医院水位下降");
        if(!bReverse) RouteHint=TEXT("按 F 还原高架连廊");
        RouteGoal=FVector(5500,0,1120);
    }
    else
    {
        RouteName=TEXT("联运仓库   /   高架连廊");
        RouteStatus=TEXT("3F    货检区上方");
        if(P.X>4600) RouteGoal=FVector(4180,0,1120);
        else if(P.X>3740 && P.Y<720) RouteGoal=FVector(4180,1050,1120);
        else if(P.X>2930)
        {
            RouteGoal=FVector(2550,1050,1135);
        }
        else if(P.X>2180) RouteGoal=FVector(1700,1050,1120);
        else if(P.Y>385) RouteGoal=FVector(1700,0,1120);
        else RouteGoal=ExitPt+FVector(0,0,130);
    }
    if(V.Concealed) RouteStatus=TEXT("1F    隐蔽中");
    if(V.Alert>.01f) RouteStatus=FString::Printf(TEXT("暴露   %d%%"),int32(V.Alert*100));
}

FTimeKeys AUndertow::PilotInfiltration()
{
    using namespace UTPier;
    FTimeKeys K;
    static const bool High=FParse::Param(FCommandLine::Get(),TEXT("UTParkour"));
    const FVector P=Hero.P;
    auto& V=Infil;
    const float Y=High?Lane:-Lane;
    const FVector Way[]={
        {1970,0,0},{1970,Y,0},{5620,Y,0},{7880,Y,520},ConsolePt,
        {4190,0,1120},{4190,1050,1120},{1740,1050,1120},{1740,0,1120},ExitPt
    };
    auto& W=V.Pilot;
    if(W<9 && FVector::Dist2D(P,Way[W])<41)
    {
        if(W==2 && !High && Infil.Lift<1) K.Flip=!bReverse;
        else if(W==4 && !V.Pump) K.Flip=bReverse;
        else ++W;
    }
    const FVector Dest=Way[W];
    if(W==0 && P.X>-81 && P.X<1620) K.Crouch=true;
    if(!High && W==2 && P.X>2430 && P.X<4730) K.Crouch=true;
    if(High && (W==2 || W==3))
        for(int I=0;I<3;++I)
            if(P.X>LipX[I]-99 && P.X<LipX[I] && AirZ<=0) K.Jump=true;
    if(W>=5) K.Flip=!bReverse;
    if(W==7 && P.X<3268 && P.X>3160 && AirZ<=0) K.Jump=true;
    if(W==0 && P.X>1640) RoutePhoto(1);
    if(W==2 && P.X>2770) RoutePhoto(2);
    if(W==3 && P.X>6420) RoutePhoto(3);
    if(W==5 && P.X<6750) RoutePhoto(4);
    if(W==7 && P.X<2990) RoutePhoto(5);
    if(W==9 && P.X<990) RoutePhoto(6);
    const float Heading=(Dest-P).Rotation().Yaw;
    K.Look=FVector2D(FRotator::NormalizeAxis(Heading-Hero.Yaw),
        (W==5?-4:W==7 || (High && W==2)?-17:-11)-Hero.Pitch).GetClampedToMaxSize(3.2);
    Steer(K,Dest);
    return K;
}

void AUndertow::DrawInfiltration()
{
    using namespace UTPier;
    if(WaterMat) WaterMat->SetScalarParameterValue(TEXT("StreamTime"),FlowTime);
    const FVector Up(0,0,1);
    const FRotator FlatUT=FRotator::ZeroRotator;
    const double X=Hero.P.X;
    for(const auto& H:Patrols)
    {
        const double T=FlowTime*1.18+H.X*.041;
        const int32 S=H.Y>0?1:-1;
        const double RX=H.Width, RY=395;
        const FVector Pool(H.Sweep(FlowTime),H.Y,7);
        const FVector Pod=Pool+FVector(FMath::Cos(T)*283,S*(140+FMath::Sin(.51*T)*112),505+24*FMath::Cos(2*T));
        const uint32 Hue=Infil.Exposed?Ember:Gold;
        // Bank the carrier around the downward-facing inspection head.
        // The bright cone and patrol volume retain their shared floor centre.
        const FRotator LeanUT(6*FMath::Sin(T),11*FMath::Cos(.79*T),6*FMath::Cos(.51*T));
        if(ArtPart(TEXT("StationScout"),Pod,LeanUT,FVector(1),Hue))
        {
            for(int32 J:{-1,1})
            {
                const FVector RotorUT=Pod+LeanUT.RotateVector(FVector(0,J*106,4));
                const FRotator SpinUT=(LeanUT.Quaternion()*FRotator(0,J*FlowTime*521,0).Quaternion()).Rotator();
                ArtPart(TEXT("StationRotor"),RotorUT,SpinUT);
            }
        }
        else
        {
            Box(Pod,FVector(136,109,56),Ink);
            Box(Pod+Up*23,FVector(116,83,42),Steel);
            Drum(Pod-Up*32,42,33,Hull);
            Drum(Pod-Up*51,31,9,Hue,FlatUT,3);
            for(int32 J:{-1,1})
            {
                const FVector Wing=Pod+FVector(0,J*104,0);
                Bar(Pod,Wing,32,Hull);
                Drum(Wing,46,28,Ink);
                Ring(Wing+Up*12,43,7,Hue,1.6f,16);
                Bar(Wing+Up*14,Wing+Up*27,25,Bone);
                Box(Pod+FVector(-73,33*J,0),FVector(13,32,13),Hue,FlatUT,2.6f);
            }
        }
        FVector LastV=Pool+FVector(RX,0,0);
        for(int32 I=1;I<=40;++I)
        {
            const float A=I*PI/20;
            const FVector V=Pool+FVector(RX*FMath::Cos(A),RY*FMath::Sin(A),0);
            Bar(V,LastV,7,Hue,1.7f);
            if(I%5==0) Bar(V,Pod-Up*60,2.35f,Hue,1.1f);
            LastV=V;
        }
        for(int32 I=-4;I<=4;++I)
        {
            const double V=.2*I;
            const double Radius=RX*FMath::Sqrt(1.-V*V);
            Bar(Pool+FVector(-Radius,V*RY,0),Pool+FVector(Radius,V*RY,0),2.8f,Hue,.85f);
        }
        if(Infil.Exposed && FMath::Abs(X-Pool.X)<RX)
            Bar(Pod-Up*60,Hero.P+Up*109,5,Ember,2.4f);
    }

    const FVector Car=LiftPt+Up*(520*Infil.Lift);
    Box(Car-Up*56,FVector(880,777,112),Steel);
    Ring(Car+Up*6,217,11,IceBlue,1.9f,38);
    for(int S:{-1,1})
    {
        const FVector A=Car+FVector(0,S*372,0);
        for(int J:{-1,1})
        {
            const FVector Corner=A+FVector(J*377,0,0);
            Bar(Corner,Corner+Up*126,21,Gold);
            Bar(Corner+Up*112,FVector(Corner.X,Corner.Y,1634),12,Hull);
        }
        Box(A+Up*126,FVector(775,24,21),Gold);
        Box(A+Up*33,FVector(751,19,11),IceBlue,FlatUT,1.95f);
    }
    for(int J=0;J<4;++J)
    {
        const FVector Pump(3010+J*834,PumpY,417);
        Ring(Pump,193,10,Infil.Pump?Mint:Rust,Infil.Pump?1.8f:.28f,24,.73f,Infil.Pump?FlowTime*3:0);
    }
    const uint32 Hue=Infil.Pump?Mint:Gold;
    Ring(ConsolePt+Up*6,216,12,Hue,2,42);
    for(int J=0;J<2;++J)
        Box(ConsolePt+FVector(331,0,343),J?FVector(14,193,45):FVector(14,45,193),Hue,FlatUT,2);
    if(!Infil.Pump)
    {
        for(int I=-3;I<=3;++I) Box(FVector(7300,0,744+I*64),FVector(22,762,53),I?Rust:Ember);
        for(int J:{-1,1}) Bar(FVector(7322,J*124,844),FVector(7322,-J*124,634),15,Gold,1.8f);
    }
    // The torn-out bridge is rebuilt girder by girder. Vertical cables
    // visibly reel in with the same clock as its collision.
    int32 Order=0;
    for(const auto& D:Decks) if(D.Kind==Repair)
    {
        const float T=FMath::SmoothStep(Order*.16f,.64f+Order*.16f,Infil.Bridge);
        const float H=1120-(1-T)*(1530-70*Order);
        ++Order;
        const FVector At(D.MidX(),D.MidY(),H);
        Box(At-Up*66,FVector(D.B-D.A-3,D.R-D.L,126),Hull);
        Box(At-Up*9,FVector(D.B-D.A-7,D.R-D.L-16,18),Steel);
        if(T<=0) continue;
        for(int I=0;I<6;++I)
            Box(At+FVector((I-2.5)*(D.B-D.A)/6.,0,2),FVector(19,D.R-D.L,5),Top);
        for(int S:{-1,1})
        {
            const FVector Rim=At+FVector(0,S*((D.R-D.L)/2-32),0);
            Box(Rim+Up*6,FVector(D.B-D.A,20,9),IceBlue,FlatUT,1.74f);
            for(int J:{-1,1})
            {
                if((Order==2 && S*J>0) || (Order==1 && J<0 && S>0) || (Order==3 && J>0 && S<0)) continue;
                FVector A=Rim+FVector(J*((D.B-D.A)/2-81),0,0);
                Bar(A,FVector(A.X,A.Y,2170),19,Ink);
                Drum(A+Up*91,34,131,Rust);
                Drum(A+Up*165,34,24,IceBlue,FlatUT,2.f);
            }
        }
        if(Order==3)
        {
            Box(FVector(LipX[3]+86,1050,H+6),FVector(171,730,6),Ink);
            for(int Offset:{11,157})
                Box(FVector(LipX[3]+Offset,1050,H+13),FVector(18,714,7),0xFF8B35,FlatUT,1.65f);
        }
        if(Order==2)
            Box(FVector(4554,520,H+6),FVector(13,1770,9),IceBlue,FlatUT,1.4f);
    }
}
