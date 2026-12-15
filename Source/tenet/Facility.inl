// All measurements are in centimetres. Keep the raised machinery outside the
// walkable area. Small positive offsets distinguish painted marks from steel.
void AUndertow::BuildFacility()
{
    constexpr int32 Sides[] = {-1,1};
    constexpr uint32 Deep    = 0x0C1720;
    constexpr uint32 Recess  = 0x14222C;
    constexpr uint32 Iron    = 0x22333D;
    constexpr uint32 Plate   = 0x354853;
    constexpr uint32 Alloy   = 0x516570;
    constexpr uint32 Zinc    = 0x83959A;
    constexpr uint32 Stone   = 0x65747A;
    constexpr uint32 FogGrey = 0x9AA4A3;
    constexpr uint32 White   = 0xD1D8CC;
    constexpr uint32 Ochre   = 0xE89B3A;
    constexpr uint32 Oxide   = 0xA14C2B;
    constexpr uint32 LampBlue = 0x72E2F1;
    constexpr uint32 LampGold = 0xFF9A36;
    const FRotator Flat(0,0,0), Across(0,0,90), Axial(90,0,0);

    if(bRiverScene) ArtPart(TEXT("StationGate"),FVector(1530,0,0),Flat);
    else
    {
        for(int32 I=0;I<24;++I)
            ArtPart(TEXT("StationPier"),FVector(0,0,.19),FRotator(0,15*I,0));
    }
    for(int32 S:Sides)
    {
        for(int32 I=-2;I<=4;++I)
            ArtPart(TEXT("StationPenstock"),FVector(658*I,3650*S,693),FRotator(0,S*90,0),FVector(1.9));
        for(int32 I=0;I<4;++I)
            ArtPart(TEXT("StationTruss"),FVector(1796,S*(497+982*I),1410),Flat,FVector(1.5,1.06,1.5));
    }
    // A dry service trench under the deck, then an outer retaining wall.
    Box(FVector(0,0,-877),FVector(16000,16000,120),Deep);
    Box(FVector(2790,0,300),FVector(690,13000,2300),Iron);
    for (int32 S : Sides)
    {
        Box(FVector(0,S*5050,320),FVector(12000,950,2400),Iron);
        for (int32 J=0; J<13; ++J)
        {
            const float X = -4100 + J*690.0f;
            Box(FVector(X,S*4540,360),FVector(126,220,2500),Stone);
            Box(FVector(X,S*4420,335),FVector(64,24,1870),Recess);
            Box(FVector(X,S*4406,76),FVector(13,8,532),LampBlue,Flat,1.6f);
        }
        // Distant pipe galleries, staggered in height along both sides.
        for (int32 I=0; I<5; ++I)
        {
            const float X = 960 + I*284.0f;
            const float H = 1250 + ((I*7+S+3)%5)*290.0f;
            const float Y = S*(3090.0f+260*(I%2));
            Drum(FVector(X,Y,H/2-770),126,H+100,Plate);
            Drum(FVector(X,Y,H-760),145,145,Oxide);
            Drum(FVector(X,Y,H-680),138,18,LampGold,Flat,2);
            Drum(FVector(X,Y,H-650),142,38,Iron);
            Drum(FVector(X,Y,H-630),116,5,Deep);
            for (int32 K=0; K<6; ++K)
                Drum(FVector(X,Y,230*K-550),135,21,Alloy);
        }
    }

    // Raised generator hall. Fan disks face back towards the players.
    for (int32 N=-7; N<=7; ++N)
    {
        const float Y=N*730.0f;
        const float H=1670+(N*N%4)*130.0f;
        Box(FVector(2520,Y,200),FVector(320,718,1980),Stone);
        Box(FVector(2480,Y,1470),FVector(350,718,528),Recess);
        Box(FVector(2390,Y,1400),FVector(50,674,245),Alloy);
        for (int32 I=-3; I<=3; ++I)
        {
            Box(FVector(2350,Y+I*91,1400),FVector(85,8,259),Iron);
            Box(FVector(2354,Y+I*91+44,1432),FVector(26,66,132),I%3 ? Iron : White,Flat,I%3 ? 0.0f : 1.3f);
        }
        Box(FVector(2460,Y,H),FVector(398,720,124),Plate);
        Box(FVector(2330,Y+365,460),FVector(310,135,2440),FogGrey);
        Box(FVector(2170,Y+365,495),FVector(38,64,2180),Iron);
        Box(FVector(2145,Y+365,921),FVector(17,18,456),White,Flat,2);
        for (int32 I=0; I<5; ++I)
            Box(FVector(2160,Y+365,I*380-330),FVector(90,140,24),Alloy);
    }
    for (int32 S : Sides)
    {
        const float Y = S*1015.0f;
        Box(FVector(2150,Y,280),FVector(440,320,2020),Stone);
        Box(FVector(1920,Y,400),FVector(40,248,1320),Plate);
        Box(FVector(1896,Y,404),FVector(12,178,1248),Deep);
        for (int32 I=0; I<20; ++I)
            Box(FVector(1870,Y,I*60-160),FVector(55,186,17),Alloy,FRotator(-20,0,0));
        Box(FVector(1896,Y,1130),FVector(40,250,50),LampGold,Flat,2.4f);
        Box(FVector(1950,Y,20),FVector(280,320,245),Iron);
        for(int32 I=0; I<3; ++I)
        {
            const float Z = 320+I*135.0f;
            const float X = 2110-I*17.0f;
            Drum(FVector(X,S*3030,Z),46,3660,I==1 ? Oxide : Alloy,Across);
            for(int32 J=0; J<8; ++J)
                Drum(FVector(X,S*(1270+J*432),Z),55,28,Iron,Across);
        }
    }

    const auto Turbine = [&](float X,float Y,float Z,float Scale)
    {
        if(ArtPart(TEXT("StationStator"),FVector(X,Y,Z),Flat,FVector(Scale))) return;
        auto Disk = [&](float Offset,float Radius,float Thick,uint32 Tint,float Glow=0.0f)
        {
            Drum(FVector(X+Scale*Offset,Y,Z),Scale*Radius,Scale*Thick,Tint,Axial,Glow);
        };
        Disk(126,740,215,Iron);
        Disk(20,673,50,Alloy);
        Disk(-8,650,13,Recess);
        Disk(-19,604,12,Deep);
        for (int32 I=0; I<48; ++I)
        {
            const float Degrees = I*7.5f;
            const float CosA=FMath::Cos(FMath::DegreesToRadians(Degrees));
            const float SinA=FMath::Sin(FMath::DegreesToRadians(Degrees));
            auto Vane = [&](float DX,float Radius,float Span,float Length,float Thick,uint32 Tint,float Rake=0.0f,float Glow=0.0f)
            {
                Box(FVector(X+Scale*DX,Y+Scale*Radius*CosA,Z+Scale*Radius*SinA),
                    FVector(Span,Length,Thick)*Scale,Tint,FRotator(0,0,-Degrees-Rake),Glow);
            };
            Vane(-12,706,124,84,83,I%6 ? Plate : Zinc);
            Vane(-80,700,15,28,10,Recess);
            if (I%12<9)
                Vane(-43,629,12,11,77,bRiverScene ? LampBlue : LampGold,0,2.0f);
            if (I%2==0)
            {
                Vane(-72,388,69,405,61,Plate,22);
                Vane(-107,388,7,405,10,Alloy,22);
            }
            if (I%6==0)
                Vane(-138,400,77,592,30,Iron);
        }
        Disk(-112,263,128,Iron);
        Disk(-176,235,22,Alloy);
        Disk(-195,193,40,Recess);
        Disk(-220,140,32,Plate);
        Disk(-240,86,35,Iron);
        Disk(-259,48,15,Deep);
    };
    Turbine(2140,0,490,1.0f);
    for (int32 S : Sides)
        Turbine(1900,1820.0f*S,420,0.74f);

    // Modular handrails. A and B lie on top of the plinth.
    auto Rail = [&](FVector A,FVector B,int32 Count)
    {
        const FVector Low(0,0,47), High(0,0,99);
        Bar(A+Low,B+Low,5,Alloy);
        Bar(A+High,B+High,8,Ochre);
        for (int32 I=0; I<=Count; ++I)
        {
            const FVector P=A+(B-A)*(double(I)/Count);
            Bar(P,P+High,8,Iron);
            Box(P+FVector(0,0,8),FVector(21,21,16),Plate);
        }
    };
    if (bRiverScene)
    {
        // Exposed spillway. The broken white lines on either bank visually
        // connect the arrival lane to the doorway beyond the current.
        for (int32 S : Sides)
        {
            const float Depth = S<0 ? 1200.0f : 1100.0f;
            const float CentreX = S*(650+Depth/2);
            const float RearX = S*(650+Depth);
            Box(FVector(CentreX,0,-383),FVector(Depth,2670,751),Recess);
            for (int32 U=0; U<4; ++U)
            {
                const float X = S*(700+(U+0.5f)*(Depth-100)*0.25f);
                for (int32 V=-4; V<4; ++V)
                {
                    const float Y = 330.0f*V+165;
                    const uint32 Tone = ((U*3+V+5)%7==0) ? 0x465C65 : 0x41555F;
                    Box(FVector(X,Y,-10),FVector((Depth-100)/4-3,327,20),Tone);
                    if (V==-1 || V==0)
                        Box(FVector(X,Y,-0.35f),FVector((Depth-100)/4-9,318,1),Alloy);
                    for (int32 P : Sides)
                        Drum(FVector(X+P*((Depth-100)/8-12),Y+P*150,0.25f),3,0.7f,Iron);
                }
            }
            Box(FVector(S*675,0,-29),FVector(50,2660,58),Iron);
            Box(FVector(S*699,0,0.4f),FVector(7,2590,1),White);
            Box(FVector(RearX-S*25,0,-15),FVector(49,2650,30),Plate);

            // Split-stencil bay numbers, 01 and 02, painted on the steel.
            const float MarkX = S*(700+(Depth-100)*0.375f);
            auto Paint = [&](float DX,float Y,float L,float W)
            {
                Box(FVector(MarkX+DX,Y,0.6f),FVector(L,W,0.8f),FogGrey);
            };
            for (int32 Half : Sides)
            {
                Paint(Half*73.0f,-870,16,74);
                Paint(Half*33.0f,-902,58,16);
                Paint(Half*33.0f,-838,58,16);
            }
            if (S<0)
            {
                Paint(0,-763,162,16);
                Paint(73,-789,16,31);
            }
            else
            {
                Paint(73,-767,16,74);
                Paint(36,-735,52,16);
                Paint(0,-767,16,74);
                Paint(-36,-799,52,16);
                Paint(-73,-767,16,74);
            }
            for (int32 K=0; K<6; ++K)
                Box(FVector(MarkX,727+K*36,0.6f),FVector(158,15,0.8f),Zinc,FRotator(0,21,0));

            for (int32 V=-8; V<=8; ++V)
            {
                const float Y=V*151.0f;
                Box(FVector(S*676,Y,0.4f),FVector(31,105,1),V%4==0 ? Ochre : Alloy);
                Box(FVector(S*710,Y,0.4f),FVector(12,V%4==0 ? 15 : 5,1),Ochre);
                Box(FVector(S*661,Y,-364),FVector(35,140,678),V%2 ? Plate : Stone);
                Box(FVector(S*645,Y,-40),FVector(16,94,16),V%4 ? Zinc : LampBlue,Flat,V%4 ? 0.0f : 2.3f);
                if (V%2==0)
                    Box(FVector(S*673,Y,1.2f),FVector(16,72,1.2f),LampBlue,Flat,2);
            }
            for (int32 Side : Sides)
            {
                const float Y=Side*1335.0f;
                Box(FVector(CentreX,Y,-65),FVector(Depth+15,45,158),Plate);
                Rail(FVector(S*670,Y,14),FVector(RearX,Y,14),8);
                Box(FVector(CentreX,Side*1265,0.4f),FVector(Depth-100,10,1),Ochre);
                for (int32 I=0; I<7; ++I)
                {
                    const float X=S*(775.0f+I*138);
                    Box(FVector(X,Side*320,0.8f),FVector(92,6,1),FogGrey);
                    Box(FVector(X,Side*1200,0.5f),FVector(46,82,1),Iron);
                    for (int32 J=0; J<4; ++J)
                        Box(FVector(X+J*10-15,Side*1200,1.2f),FVector(4,74,0.8f),Plate);
                }
                // Stepped wing walls, drainage bays and channel lights.
                for (int32 I=0; I<5; ++I)
                {
                    const float BayY=Side*(1635.0f+I*557);
                    const float BayZ=(S<0 ? -150.0f : 65.0f)+I*76;
                    Box(FVector(S*1330,BayY,BayZ-590),FVector(1180,542,1150),Stone);
                    Box(FVector(S*974,BayY,BayZ-10),FVector(445,395,24),Iron);
                    for (int32 J=0; J<8; ++J)
                        Box(FVector(S*976,BayY+J*46-161,BayZ+6),FVector(428,12,14),Alloy);
                    Box(FVector(S*1000,BayY+Side*235,BayZ-305),FVector(642,85,814),FogGrey);
                    Box(FVector(S*710,BayY+Side*235,BayZ+10),FVector(77,93,96),Recess);
                    Box(FVector(S*670,BayY+Side*235,BayZ+10),FVector(12,58,48),LampGold,Flat,2);
                    Drum(FVector(S*1460,BayY,BayZ+134),69,555,Oxide,Across);
                    Drum(FVector(S*1460,BayY+Side*235,BayZ+134),84,34,Iron,Across);
                }
            }
        }
        for (int32 S : Sides)
        {
            Box(FVector(1740,S*810,15),FVector(113,966,130),Iron);
            Rail(FVector(1740,S*339,80),FVector(1740,S*1295,80),6);
            Box(FVector(-2000,S*785,-326),FVector(320,1480,620),Plate);
            for(int32 J=0; J<8; ++J)
                Box(FVector(-1970,S*(113+173*J),-8),FVector(220,16,20),Alloy);
        }
        for (int32 I=0; I<3; ++I)
        {
            const float X=-2280.0f-I*210;
            Drum(FVector(X,0,-233),85,5800,I==1 ? Oxide : Iron,Across);
            for (int32 J=-5; J<=5; ++J)
                Drum(FVector(X,J*524,-233),98,35,Alloy,Across);
        }
        return;
    }

    // Generator deck. The centre is unbroken steel, with raised seam lines
    // kept low and quiet so that the recorded path and combat cues stand out.
    Drum(FVector(0,0,-418),1380,788,Deep);
    Drum(FVector(0,0,-155),1465,230,Plate);
    Drum(FVector(0,0,-55),1475,60,Iron);
    Drum(FVector(0,0,-21),1456,34,Recess);
    Drum(FVector(0,0,-9),1310,17,0x40525C);
    Drum(FVector(0,0,-4),984,7.6f,0x485B64);
    Drum(FVector(0,0,-2),560,4,0x455861);
    for (int32 I=0; I<96; ++I)
    {
        const float A=I*3.75f;
        const float C=FMath::Cos(FMath::DegreesToRadians(A));
        const float D=FMath::Sin(FMath::DegreesToRadians(A));
        auto At = [&](float R,float H,float Offset=0.0f)
        {
            return FVector(R*C-Offset*D,R*D+Offset*C,H);
        };
        auto Tile = [&](float R,float H,float Len,float Width,float Thick,uint32 Tint,float Glow=0.0f)
        {
            Box(At(R,H),FVector(Len,Width,Thick),Tint,FRotator(0,A,0),Glow);
        };
        Tile(1396,-6,125,89,12,I%8 ? Plate : Alloy);
        Tile(1434,0.4f,9,78,1,I%12<9 ? LampBlue : Zinc,I%12<9 ? 1.6f : 0.0f);
        Tile(1312,-0.5f,16,83,2,Iron);
        Tile(1291,0,5,84,1,Ochre);
        Tile(1256,0,I%4==0 ? 39.0f : 14.0f,5,1,I%4==0 ? White : Zinc);
        Tile(983,0.2f,4,65,0.9f,Iron);
        Tile(560,0.3f,4,37,1,Plate);
        if (I%2==0)
        {
            Tile(1385,0.6f,22,48,1,Recess);
            Tile(1385,1.4f,5,34,0.8f,Alloy);
        }
        if (I%4==0)
        {
            Tile(1131,0,287,3,0.8f,Plate);
            Tile(773,0.3f,415,2,0.8f,Plate);
            Tile(1480,-118,106,123,238,Iron);
            Tile(1492,8,76,114,22,Alloy);
            Tile(1501,21,29,76,5,Recess);
            Tile(1501,24,13,56,2,LampGold,1.6f);
        }
        if (I%12==0)
        {
            Tile(1105,0.3f,132,37,0.9f,Plate);
            Tile(1105,0.9f,89,11,0.6f,FogGrey);
            // Heavy radial supports under the deck, above a dark well.
            Tile(1880,-352,1030,330,432,Iron);
            Tile(1860,-140,728,288,20,Plate);
            Tile(1860,-121,714,7,22,Alloy);
            Tile(2110,-316,114,558,581,Stone);
        }
    }
    // Secondary service ring lower than the playable surface.
    for (int32 I=0; I<40; ++I)
    {
        const float A=I*9.0f;
        auto Rim = [&](float Radius,float Height,float Angle)
        {
            return FVector(Radius*FMath::Cos(FMath::DegreesToRadians(Angle)),
                           Radius*FMath::Sin(FMath::DegreesToRadians(Angle)),Height);
        };
        Box(Rim(1890,-462,A),FVector(432,281,446),Plate,FRotator(0,A,0));
        Box(Rim(1890,-231,A),FVector(418,270,16),Alloy,FRotator(0,A,0));
        Box(Rim(1720,-220,A),FVector(16,209,7),LampBlue,FRotator(0,A,0),1.6f);
        if (I%5)
            Rail(Rim(2030,-223,A-4.5f),Rim(2030,-223,A+4.5f),2);
        if (I%5==2 || I%5==3)
        {
            const float Z=I<10 || I>30 ? 240.0f : -430.0f;
            Box(Rim(2330,Z-442,A),FVector(311,333,892),Stone,FRotator(0,A,0));
            Box(Rim(2163,Z-293,A),FVector(25,197,543),Plate,FRotator(0,A,0));
            Box(Rim(2148,Z-240,A),FVector(12,21,320),LampGold,FRotator(0,A,0),1.8f);
        }
    }
}
