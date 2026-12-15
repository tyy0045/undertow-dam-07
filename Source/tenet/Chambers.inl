// Walkable deck: -1500..1600 by -1180..1180. The strip outside the deck
// accommodates the shoulder camera. The overhead trim does not cast shadows.
void AUndertow::BuildChamber()
{
    constexpr int32 Flanks[] = {-1,1};
    constexpr uint32 VoidBlue=0x0A131E, Dark=0x14222C, Steel=0x263843, Inox=0x526A78;
    constexpr uint32 Silver=0xA5B5BA, Chalk=0xDDDCD2, Ivory=0xE5DACA, Dove=0xB3BBB9;
    constexpr uint32 Sunshine=0xFFAD4B, Horizon=0x78EEFF, Brass=0xD88B39;
    constexpr uint32 Violet=0xAC83FD, Scarlet=0xFF462A, Rust=0x943D32, Indigo=0x343249;
    const FRotator Flat(0,0,0), AlongX(90,0,0), AlongY(0,0,90);
    const bool Clean=LevelNo==1, Pump=LevelNo==3;
    ArtPart(TEXT("StationGate"),FVector(1530,0,0),Flat);
    for(int32 Side:Flanks)
    {
        const FRotator FaceUT(0,Side*90,0);
        if(Clean)
        {
            ArtPart(TEXT("StationInspection"),FVector(910,Side*638,278),Flat);
            for(int32 K=-1;K<=2;++K)
                ArtPart(TEXT("StationGauge"),FVector(459*K,Side*1548,0),FaceUT,FVector(1.09));
            ArtPart(TEXT("StationTransformer"),FVector(1580,Side*1356,0),Flat);
        }
        else
        {
            for(int32 K=-2;K<=2;++K)
                ArtPart(TEXT("StationPenstock"),FVector(523*K,Side*(Pump?2110:1820),460),FaceUT);
        }
    }
    const uint32 Strip=Clean ? Sunshine : Pump ? Violet : Horizon;
    const uint32 Mark=Clean ? Inox : Pump ? 0x958CA0 : 0x6994A0;
    const uint32 TileA=Clean ? 0xA6B2B3 : Pump ? 0x444254 : 0x385560;
    const uint32 TileB=Clean ? 0xB4BDBC : Pump ? 0x4A4858 : 0x405E6B;
    const FVector Up(0,0,1);

    // Stencil figures in the wall cladding, facing the centre of the hall.
    const auto StationNumber=[&](FVector Origin,FVector Horizontal,float HeightUT,uint32 Tint)
    {
        constexpr int32 Masks[]={63,6,91,79,102};
        for(int32 N=0;N<2;++N)
        {
            const int32 Mask=Masks[N ? (Clean ? 1 : Pump ? 3 : 4) : 0];
            const FVector Centre=Origin+Horizontal*((N ? .32f : -.32f)*HeightUT);
            const auto MarkBar=[&](int32 Bit,float Y0,float Z0,float Y1,float Z1)
            {
                if((Mask & (1<<Bit))==0) return;
                Bar(Centre+(Horizontal*Y0+Up*Z0)*HeightUT,Centre+(Horizontal*Y1+Up*Z1)*HeightUT,
                    HeightUT*.092f,Tint,.43f);
            };
            MarkBar(0,-.169f,.455f,.169f,.455f);
            MarkBar(1,.22f,.416f,.22f,.028f);
            MarkBar(2,.22f,-.028f,.22f,-.416f);
            MarkBar(3,-.169f,-.455f,.169f,-.455f);
            MarkBar(4,-.22f,-.416f,-.22f,-.028f);
            MarkBar(5,-.22f,.028f,-.22f,.416f);
            MarkBar(6,-.169f,0,.169f,0);
        }
    };
    const auto FloorLine=[&](FVector A,FVector B,float Width,uint32 Tint,float Z=.47f,float Glow=0.f)
    {
        const FVector Delta=B-A;
        Box((A+B)*.5+Z*Up,FVector(Delta.Size(),Width,.42f),Tint,Delta.Rotation(),Glow);
    };
    const auto Arrow=[&](float X,float Y,float Size,uint32 Tint)
    {
        for(int32 S:Flanks)
            FloorLine(FVector(X-Size*.55f,Y+S*Size,0),FVector(X,Y,0),Size*.14f,Tint,1.1f,.25f);
    };
    const auto Sweep=[&](float X,float Y,float R,int32 Count,float AngularStart,float Span,float Width,uint32 Tint)
    {
        const float Step=Span/Count;
        for(int32 J=0;J<Count;++J)
        {
            const float Degrees=AngularStart+(J+.5f)*Step;
            const float Theta=FMath::DegreesToRadians(Degrees);
            Box(FVector(X+R*FMath::Cos(Theta),Y+R*FMath::Sin(Theta),.61f),
                FVector(Width,R*FMath::DegreesToRadians(Step),.42f),Tint,FRotator(0,Degrees,0));
        }
    };

    // Narrow seams and edge channels give the player a ground speed reference.
    Box(FVector(0,0,-108),FVector(4800,4000,160),VoidBlue);
    Box(FVector(50,0,-23),FVector(3240,2520,41),Steel);
    for(int32 U=0;U<10;++U)
    {
        const float X=-1345+U*310.f;
        for(int32 V=0;V<8;++V)
        {
            const float Y=-1032.5f+V*295.f;
            const uint32 FloorHue=((U*7+V*5)%11<4)?TileB:TileA;
            if(!ArtPart(Clean?TEXT("StationQuartz"):TEXT("StationDeck"),FVector(X,Y,0),Flat,FVector(1),FloorHue))
                Box(FVector(X,Y,-6),FVector(308,293,12),FloorHue);
            if(V==0 || V==7 || U==0 || U==9)
                for(int32 S:Flanks)
                    Drum(FVector(X+S*136,Y+S*129,.1f),3,.45f,Steel);
        }
        for(int32 S:Flanks)
        {
            Box(FVector(X,S*1220,-1),FVector(308,76,16),Dark);
            Box(FVector(X,S*1255,10),FVector(309,11,30),Inox);
            Box(FVector(X,S*1188,7),FVector(238,7,3),Strip,Flat,1.25f);
            Box(FVector(X,S*1142,.23f),FVector(306,7,.44f),Mark);
            for(int32 J=-4;J<=4;++J)
                Box(FVector(X+J*32,S*1222,9),FVector(18,41,5),Inox,FRotator(0,18,0));
            for(int32 J=0;J<4;++J)
                Box(FVector(X-112+J*77,S*1108,.3f),FVector(7,J ? 19 : 34,.5f),Mark);
        }
    }
    for(int32 S:Flanks)
    {
        const float X=50+1570*S;
        Box(FVector(X,0,0),FVector(35,2490,20),Steel);
        Box(FVector(X+S*21,0,8),FVector(10,2490,28),Inox);
        for(int32 V=-6;V<=6;++V)
            Box(FVector(X,180*V,11),FVector(9,117,3),Strip,Flat,1.25f);
    }

    if(Clean)
    {
        // 01 — Optical calibration. White booths sit inside a warm light box.
        Box(FVector(0,0,1175),FVector(4850,3950,90),Inox,Flat,.4f);
        for(int32 S:Flanks)
        {
            Box(FVector(0,S*1900,490),FVector(4780,180,1470),Dark);
            Box(FVector(S*2370,0,490),FVector(200,4050,1470),Dark);
            Box(FVector(0,S*1710,39),FVector(4520,180,115),Inox);
            Box(FVector(0,S*1616,85),FVector(4510,8,6),Sunshine,Flat,1.5f);
            Box(FVector(0,S*1648,622),FVector(4510,83,73),Steel);
            Box(FVector(0,S*1603,618),FVector(4500,8,12),Chalk,Flat,2.f);
            for(int32 I=-4;I<=4;++I)
            {
                const float X=I*490.f;
                Box(FVector(X,S*1755,300),FVector(482,131,567),Ivory);
                Box(FVector(X,S*1743,874),FVector(482,128,495),Dove);
                Box(FVector(X,S*1680,305),FVector(421,19,331),Dove);
                Box(FVector(X,S*1665,331),FVector(398,14,241),Steel);
                Box(FVector(X,S*1654,332),FVector(380,10,227),VoidBlue);
                for(int32 K=-1;K<=1;++K)
                {
                    Box(FVector(X+K*126,S*1645,332),FVector(5,10,223),Inox);
                    Box(FVector(X+K*126-32,S*1648,382),FVector(48,4,6),0x75979D,Flat,.42f);
                }
                Box(FVector(X,S*1642,206),FVector(400,29,11),Chalk);
                Box(FVector(X,S*1669,563),FVector(387,54,18),Brass);
                Box(FVector(X+228,S*1658,568),FVector(25,78,1094),Inox);
                Box(FVector(X+228,S*1616,830),FVector(10,9,284),Chalk,Flat,1.8f);
                Box(FVector(X,S*1416,1010),FVector(482,610,43),Ivory,FRotator(0,0,23*S),.42f);
                Box(FVector(X,S*1118,1095),FVector(485,109,60),Steel,Flat,.4f);
                Box(FVector(X,S*1118,1061),FVector(423,46,10),Chalk,Flat,1.8f);
                if(I%2==0)
                    for(int32 J=-3;J<=3;++J)
                        Box(FVector(X+J*40,S*1675,809),FVector(13,15,117),Steel);
            }
            for(int32 J=-3;J<=3;++J)
            {
                const float Y=J*504.f;
                Box(FVector(S*2235,Y,542),FVector(115,493,1111),Dove);
                Box(FVector(S*2162,Y,355),FVector(38,474,678),Ivory);
                Box(FVector(S*2141,Y,142),FVector(12,477,43),Brass);
                Box(FVector(S*2154,Y,939),FVector(60,475,301),Ivory);
                Box(FVector(S*2128,Y,744),FVector(104,493,77),Dark);
                Box(FVector(S*2072,Y,744),FVector(12,394,14),Chalk,Flat,2.f);
                Box(FVector(S*2123,Y-239,386),FVector(47,12,640),Steel);
            }
            // Recessed instrument bulkhead, with a sector stencil above it.
            Box(FVector(S*2103,0,276),FVector(95,762,550),Steel);
            Box(FVector(S*2049,0,280),FVector(25,584,530),Dark);
            for(int32 J:Flanks)
            {
                Box(FVector(S*2031,J*135,263),FVector(24,259,511),Inox);
                Box(FVector(S*2016,J*252,313),FVector(10,8,315),Sunshine,Flat,1.6f);
                Box(FVector(S*2080,J*411,295),FVector(98,75,592),Ivory);
                for(int32 K=0;K<5;++K)
                    Box(FVector(S*2014,J*151,39+K*14),FVector(8,126,6),Dark);
                for(int32 K=-1;K<=1;++K)
                {
                    Box(FVector(S*2090,J*(1180+K*74),385),FVector(97,39,360),Dark);
                    Box(FVector(S*2037,J*(1180+K*74),385),FVector(12,16,286),Chalk,Flat,2.f);
                }
            }
            Box(FVector(S*2107,0,617),FVector(88,758,121),Dark);
            StationNumber(FVector(S*2058,0,618),FVector(0,S,0),85,Chalk);
            for(int32 J:Flanks)
                Box(FVector(S*2055,J*230,616),FVector(16,176,7),Sunshine,Flat,1.55f);

            // Edge rails on the deck lead from the spawn to the two nodes.
            const uint32 Trail=S<0 ? 0xBB6A20 : 0x13718A;
            FloorLine(FVector(-1250,S*184,0),FVector(-640,S*184,0),9,Trail);
            FloorLine(FVector(-640,S*184,0),FVector(-360,S*460,0),9,Trail);
            FloorLine(FVector(-360,S*460,0),FVector(235,S*460,0),9,Trail);
            for(int32 J=0;J<3;++J)
            {
                Arrow(-232+J*116,S*460,49,Trail);
            }
            for(int32 J=0;J<4;++J)
                Sweep(420,S*460,176,13,7+J*90,76,8,Trail);
            for(int32 J=-3;J<=3;++J)
                Box(FVector(J*278,S*889,.3f),FVector(209,7,.45f),Mark);
        }
        for(int32 J=0;J<3;++J) Arrow(872+J*93,0,96,Inox);
        for(int32 I=-3;I<=3;++I)
            Box(FVector(I*637,0,1118),FVector(626,2060,38),Dove,Flat,.5f);
        // Suspended double circular task light, seen from below in shoulder view.
        for(int32 I=0;I<64;++I)
        {
            const float Angle=I*5.625f, T=FMath::DegreesToRadians(Angle);
            const FVector N(FMath::Cos(T),FMath::Sin(T),0), P(360,0,855);
            Box(P+N*836,FVector(146,83,65),Steel,FRotator(0,Angle,0),.4f);
            Box(P+N*782-Up*33,FVector(18,76,10),Sunshine,FRotator(0,Angle,0),2);
            Box(P+N*855-Up*34,FVector(88,78,13),Chalk,FRotator(0,Angle,0),1.85f);
            if(I%8==0)
            {
                Bar(P+N*820,P+N*820+Up*252,13,Inox,.4f);
                Box(P+N*839-Up*28,FVector(166,17,22),Inox,FRotator(0,Angle,0),.42f);
            }
        }
        return;
    }

    if(Pump)
    {
        // 03 — The pressure hall. The fighting platform sits over a service
        // well surrounded by violet-lit jacketed tanks and pipe galleries.
        Box(FVector(0,0,-1380),FVector(7200,5900,230),VoidBlue);
        Box(FVector(0,0,4180),FVector(7100,5900,188),VoidBlue,Flat,.4f);
        for(int32 S:Flanks)
        {
            Box(FVector(S*3410,0,1390),FVector(230,5930,5480),Indigo);
            Box(FVector(0,S*2860,1390),FVector(6930,204,5480),Indigo);
            for(int32 J=-4;J<=4;++J)
            {
                const float X=J*715.f;
                Box(FVector(X,S*2700,1410),FVector(113,190,5360),Steel);
                Box(FVector(X,S*2593,1702),FVector(27,31,2895),Violet,Flat,.8f);
                Box(FVector(X+339,S*2550,3307),FVector(621,492,821),Dark);
                for(int32 T=0;T<3;++T)
                    Box(FVector(X+339,S*2288,3119+T*101),FVector(439,46,31),Violet,Flat,.8f);
            }
            // Tall fins and high galleries behind the controls.
            for(int32 J=-3;J<=3;++J)
            {
                const float Y=J*756.f;
                Box(FVector(S*3200,Y,1300),FVector(320,192,4850),VoidBlue);
                Box(FVector(S*3040,Y,1990),FVector(87,62,2840),Rust);
                Box(FVector(S*2989,Y,2180),FVector(25,16,1570),Scarlet,Flat,1.4f);
                for(int32 T=0;T<8;++T)
                    Box(FVector(S*3065,Y+380,1220+T*173),FVector(73,563,36),Inox);
            }
            for(int32 I=0;I<3;++I)
            {
                const float Z=842.f+I*127;
                Drum(FVector(0,S*1904,Z),46,5720,I==1 ? Rust : Steel,AlongX);
                for(int32 J=-5;J<=5;++J)
                    Drum(FVector(J*490,S*1904,Z),58,41,Inox,AlongX);
                Drum(FVector(S*2730,0,1740+I*183),71,5080,I==0 ? Rust : Steel,AlongY);
                for(int32 J=-4;J<=4;++J)
                    Drum(FVector(S*2730,J*528,1740+I*183),85,45,Inox,AlongY);
            }
            // The platform ends above the void. A guard stripe in the deck
            // marks the boundary without crossing the rotating camera.
            Box(FVector(0,S*1800,-310),FVector(4850,413,116),Steel);
            for(int32 J=-6;J<=6;++J)
            {
                Box(FVector(J*320,S*1626,-117),FVector(39,35,276),Inox);
                Box(FVector(J*320,S*1626,29),FVector(45,41,17),Scarlet,Flat,1.4f);
                Box(FVector(J*255,S*1038,.4f),FVector(132,16,.76f),Brass,FRotator(0,26*S,0));
            }
            Box(FVector(0,S*1626,-31),FVector(4070,15,17),Rust);
            for(int32 J=-2;J<=2;++J)
            {
                const float X=J*948.f;
                // Narrow condensers. The light column remains visible
                // between the ribs when looking obliquely down the side.
                const FVector Base(X,S*2267,0);
                Drum(Base+Up*527,288,3350,Dark);
                Drum(Base+Up*503,313,1290,Indigo);
                for(int32 T=-1;T<=1;++T)
                {
                    Box(Base+FVector(76*T,-325*S,384),FVector(63,78,776),Steel);
                    Box(Base+FVector(76*T,-367*S,384),FVector(25,9,728),Violet,Flat,1.38f);
                }
                for(int32 K=-1;K<=4;++K)
                {
                    Drum(Base+Up*(K*412.f-69),351,96,Steel);
                    Drum(Base+Up*(K*412.f-69),355,22,Inox);
                }
                Drum(Base+Up*2210,286,71,Rust);
                Drum(Base+Up*2231,290,14,Scarlet,Flat,1.55f);
                Drum(Base+Up*2480,115,520,Steel);
                Drum(Base+Up*2730,178,42,Inox);
            }
            // A pair of large cylinders frame each end of the hall.
            for(int32 T:Flanks)
            {
                const FVector Base(S*2573,T*1014,0);
                Drum(Base+Up*684,474,3340,Steel);
                Drum(Base+Up*768,492,2728,Indigo);
                Drum(Base+Up*2348,451,476,Rust);
                Drum(Base+Up*2770,242,424,Steel);
                for(int32 J=0;J<4;++J)
                {
                    const float Z=140+J*664.f;
                    Drum(Base+Up*Z,548,172,Dark);
                    Drum(Base+Up*(Z-68),551,16,Inox);
                    Drum(Base+Up*(Z+82),554,28,J==0 ? Rust : Violet,Flat,J==0 ? 0.f : 1.12f);
                }
                for(int32 J=-3;J<=3;++J)
                {
                    const float R=FMath::DegreesToRadians(J*23.f);
                    const FVector N(-S*FMath::Cos(R),FMath::Sin(R),0);
                    const FRotator PanelYaw=N.Rotation();
                    Box(Base+N*501+Up*1151,FVector(76,103,2048),Dark,PanelYaw);
                    Box(Base+N*540+Up*1151,FVector(13,47,1872),Inox,PanelYaw);
                    for(int32 K=0;K<3;++K)
                    {
                        const float Z=473.f+K*664;
                        Box(Base+N*550+Up*Z,FVector(19,36,360),J==0 ? Scarlet : Violet,PanelYaw,J==0 ? 1.65f : .91f);
                    }
                }
                Drum(Base+Up*2576,485,67,Inox);
                Drum(Base+Up*2886,301,167,Dark);
                Drum(Base+Up*3316,138,710,Steel);
                // Copper risers and mounting collars.
                for(int32 J=0;J<2;++J)
                {
                    const FVector Riser=Base+FVector(-S*(189+J*133),T*625,0);
                    Drum(Riser+Up*692,48,3310,Rust);
                    for(int32 K=0;K<6;++K)
                        Drum(Riser+Up*(K*384.f),61,32,Inox);
                }
            }
            // Numbered overhead crane crosshead.
            Box(FVector(S*2330,0,889),FVector(241,1540,454),Steel);
            Box(FVector(S*2206,0,891),FVector(38,1164,391),Dark);
            Box(FVector(S*2183,0,892),FVector(17,501,326),Indigo);
            StationNumber(FVector(S*2171,0,892),FVector(0,S,0),243,Silver);
            for(int32 J:Flanks)
            {
                Box(FVector(S*2180,J*439,886),FVector(33,211,289),Rust);
                for(int32 K=0;K<4;++K)
                    Box(FVector(S*2158,J*439,804+K*51),FVector(14,153,18),Scarlet,Flat,1.28f);
            }
            Box(FVector(S*2201,0,668),FVector(40,1017,21),Violet,Flat,1.3f);
            for(int32 J=-3;J<=3;++J)
                Box(FVector(S*2671,J*138,302),FVector(333,117,790),Dark);
            for(int32 J=0;J<4;++J)
                Arrow((J*326-112)*S,S*878,49,Mark);
        }
        for(int32 J=0;J<8;++J)
        {
            Sweep(0,0,881,14,45*J+2,41,7,Mark);
            Sweep(0,0,902,10,45*J+4,23,17,Indigo);
            const float A=J*45.f;
            const float T=FMath::DegreesToRadians(A);
            const FVector N(FMath::Cos(T),FMath::Sin(T),0);
            for(int32 K=0;K<4;++K)
                Box(N*(819-K*23)+Up*.57,FVector(10,48-K*8,.45f),Mark,FRotator(0,A,0));
        }
        for(int32 J=0;J<3;++J) Arrow(1090+J*95,0,81,Silver);
        return;
    }

    // 04 — The lock. A graduated series of chamfered ribs converges on the
    // seal. Paired lines in the deck lead to the record pad and then the gate.
    Box(FVector(0,0,1250),FVector(4950,4160,190),Dark,Flat,.4f);
    for(int32 S:Flanks)
    {
        Box(FVector(0,S*1960,485),FVector(4840,235,1460),VoidBlue);
        Box(FVector(S*2330,0,511),FVector(165,4060,1450),Steel);
        for(int32 J=0;J<4;++J)
        {
            const float Z=184+J*117.f;
            Drum(FVector(0,S*1759,Z),31,4550,J==1 ? Inox : Steel,AlongX);
            for(int32 K=-4;K<=4;++K)
                Drum(FVector(K*492,S*1759,Z),44,39,Dark,AlongX);
        }
        Box(FVector(0,S*1708,84),FVector(4430,188,45),Dark);
        Box(FVector(0,S*1610,87),FVector(4410,14,11),Horizon,Flat,1.28f);
        for(int32 I=-4;I<=4;++I)
        {
            const float X=I*481.f;
            const uint32 Accent=I==2 ? Brass : Inox;
            Box(FVector(X,S*1740,345),FVector(133,228,919),Steel);
            Box(FVector(X,S*1619,342),FVector(166,49,675),Dark);
            Box(FVector(X,S*1591,341),FVector(108,14,586),Accent);
            Box(FVector(X,S*1582,409),FVector(17,4,353),Horizon,Flat,1.3f);
            Box(FVector(X,S*1652,113),FVector(192,118,163),Steel);
            for(int32 J=0;J<5;++J)
                Box(FVector(X,S*1590,69+J*24),FVector(142,6,9),VoidBlue);
            for(int32 J:Flanks)
            {
                Box(FVector(X+J*88,S*1641,430),FVector(12,95,427),Inox);
                Box(FVector(X+J*109,S*1687,307),FVector(20,45,320),Steel);
            }
            const FVector Foot(X,S*1668,671), Crown(X,S*1190,1010);
            Bar(Foot,Crown,152,Steel,.4f);
            Bar(Foot-Up*48,Crown-Up*48,112,Accent,.4f);
            Bar(Foot-Up*118,Crown-Up*118,19,Horizon,1.57f);
            Box(FVector(X,S*599,1021),FVector(152,1230,171),Steel,Flat,.4f);
            Box(FVector(X,S*592,924),FVector(98,1162,35),Inox,Flat,.4f);
            Box(FVector(X,S*833,896),FVector(35,700,23),Horizon,Flat,1.62f);
            Box(FVector(X,S*362,904),FVector(109,119,74),Dark,Flat,.4f);
            if(I<4)
            {
                Box(FVector(X+240,S*1675,695),FVector(326,118,189),Inox);
                Box(FVector(X+240,S*1612,692),FVector(293,21,164),Dark);
                for(int32 J=-3;J<=3;++J)
                    Box(FVector(X+240+J*36,S*1598,697),FVector(12,10,139),Accent);
                Box(FVector(X+240,S*102,1100),FVector(446,203,118),VoidBlue,Flat,.4f);
                Box(FVector(X+240,S*115,1030),FVector(241,23,26),Horizon,Flat,1.25f);
                Box(FVector(X+240,S*911,.3f),FVector(344,48,.44f),Steel);
                Box(FVector(X+240,S*911,.72f),FVector(287,9,.41f),Horizon,Flat,.85f);
            }
        }
        // Stacked regulator vanes around the inner chamber door.
        Box(FVector(S*2206,0,421),FVector(106,1370,879),VoidBlue);
        Box(FVector(S*2143,0,779),FVector(53,982,298),Steel);
        StationNumber(FVector(S*2111,0,780),FVector(0,S,0),167,Silver);
        for(int32 T:Flanks)
        {
            for(int32 K=0;K<3;++K)
            {
                const float Y=T*(560+K*372.f);
                Box(FVector(S*2140,Y,431),FVector(168,306,842),Dark);
                Box(FVector(S*2047,Y,448),FVector(55,263,720),Inox);
                Box(FVector(S*2011,Y,441),FVector(27,226,685),VoidBlue);
                for(int32 I=0;I<13;++I)
                    Box(FVector(S*2001,Y,149+I*49),FVector(49,213,14),Steel,FRotator(19*S,0,0));
                Box(FVector(S*2024,Y+T*144,442),FVector(12,17,726),Horizon,Flat,1.25f);
                Box(FVector(S*2055,Y,884),FVector(117,298,99),Dark);
                Box(FVector(S*1991,Y,884),FVector(20,182,11),Horizon,Flat,1.25f);
            }
            Box(FVector(S*2080,T*331,332),FVector(98,112,666),Inox);
            Box(FVector(S*2024,T*331,320),FVector(25,31,518),Dark);
            Box(FVector(S*2009,T*331,319),FVector(14,13,461),Horizon,Flat,1.28f);
            Box(FVector(S*2174,T*125,284),FVector(95,239,581),Dark);
            Box(FVector(S*2021,T*290,775),FVector(13,227,7),Inox);
        }
        for(int32 I=0;I<4;++I)
            Box(FVector(S*2108,0,552+I*12),FVector(20,519,4),Inox);
        FloorLine(FVector(-1450,S*779,0),FVector(1410,S*779,0),11,Inox);
        FloorLine(FVector(11,S*197,0),FVector(482,S*197,0),6,Mark);
        FloorLine(FVector(925,S*197,0),FVector(1450,S*197,0),6,Mark);
        for(int32 J=0;J<19;++J)
            FloorLine(FVector(-1420+J*152,S*733,0),FVector(-1380+J*152,S*733,0),14,Mark);
    }
    for(int32 I=0;I<2;++I)
    {
        const float D=I*27.f;
        FloorLine(FVector(-1320,-127-D,0),FVector(-1174,-127-D,0),9,Brass);
        FloorLine(FVector(-1174,-127-D,0),FVector(-887,-414-D,0),9,Brass);
        FloorLine(FVector(-887,-414-D,0),FVector(-791,-414-D,0),9,Brass);
        FloorLine(FVector(-289,-414-D,0),FVector(64,-61-D,0),8,Horizon,.52f,.44f);
    }
    for(int32 J=0;J<3;++J)
    {
        Arrow(166+J*121,0,92,Silver);
        Arrow(1010+J*112,0,89,Silver);
    }
}
