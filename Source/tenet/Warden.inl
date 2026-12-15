void AUndertow::DrawWarden()
{
    // A motor inside a pair of counter-rotating gimbals. Local -X looks
    // out of the iris, local +Z runs up the machine in the camera view.
    constexpr uint32 Carbon = 0x0B1017;
    constexpr uint32 Steel  = 0x22333D;
    constexpr uint32 Alloy  = 0x516570;
    constexpr uint32 Pearl  = 0xD1D8CC;
    constexpr uint32 Brass  = 0xBE7135;
    constexpr uint32 Oxide  = 0x8F2B1C;
    constexpr uint32 Gold   = 0xFF9A36;
    constexpr uint32 Aqua   = 0x72E2F1;
    constexpr uint32 Ruby   = 0xFF341E;
    constexpr uint32 Flash  = 0xFFEDD6;

    const auto& F=Finale;
    const int32 Act=F.Act;
    const float Clock=F.Time;
    const float Fracture=Act==5?Clock:0;
    const bool Awake=(bActive || (Act==0 && Clock>3.11f)) && !bWin;
    const int32 LiveWing=Act==1 && bEcho && Echo.Guard?PadAt(Echo.P):-1;
    const bool Exposed=LiveWing>=0 && Armor[LiveWing]>0 && Protected();
    const bool WaitingForBolt=Act==2 && !Marks.IsEmpty();
    const float Impact=Awake ? FMath::Clamp(CoreFX/0.12f,0.0f,1.0f) : 0.0f;
    const float Breath=FMath::Sin(WorldTick*1.86f);
    const float Hover=bWin ? -50.0f : (Awake ? 8.0f : 4.0f)*Breath;
    const float Pitch=8.f+Breath*2.f+(Act==0?27.f*(1-FMath::SmoothStep(.76f,3.12f,Clock)):0.f);
    const FVector Lens=Warden+FVector(-140+14*Impact,0,290+Hover);
    const FQuat Frame=FRotator(Pitch,0,0).Quaternion();
    const FRotator Axle(90+Pitch,0,0);
    const float RPM=bWin ? 0.0f : FlowTime*(Awake ? 26.0f : 6.0f);
    // The central eye is only a live target while a replayed shield is
    // actually conducting. In later stages the outer lenses inherit its light.
    const uint32 Signal=Exposed?Aqua:WaitingForBolt?Ruby:Act==0?Gold:Brass;
    const float Light=Exposed?2.65f:Act==0 && Awake?2.f:WaitingForBolt?1.5f:0.f;


    // A flywheel nearly two storeys tall rises out of the service trench.
    // Rim segments on the two tracks move with opposite signs of time.
    const FVector Up(0,0,1);
    const float OpenRate=Act==0?FMath::SmoothStep(.34f,3.17f,Clock):1.f;
    const float Height=FMath::SmoothStep(1.3f,4.2f,Fracture);
    const float Rise=Act==0?0.f:Act==1?(bActive?.21f:0.f):Act==2?FMath::SmoothStep(0.f,2.1f,Clock):1.f;
    const FVector Rear(994,0,372-916*(1-OpenRate)+125*Rise-1023*Height);
    const bool Quiet=Act>0 && Act<5;
    const uint32 Status=Quiet?Alloy:Act==5?Aqua:Gold;
    const uint32 DarkSignal=0x17232A;
    const uint32 TrackSignal=Quiet?DarkSignal:Status;
    const float WheelRoll=FlowTime*(Act==1?3.f:Act==2?13.f:7.f)+Height*41.f;
    const float WheelScale=(580.f+Rise*166.f)/580.f;
    const FVector FrameSize(1,WheelScale,WheelScale);
    const bool NewWheel=ArtPart(TEXT("WardenTidewheel"),Rear,FRotator(0,0,-WheelRoll),FrameSize,TrackSignal);
    if(NewWheel)
        ArtPart(TEXT("WardenUndertow"),Rear+FVector(20,0,0),FRotator(0,0,FlowTime*11+Height*48.f),FrameSize,TrackSignal);
    else for(int32 I=0;I<60;++I)
    {
        const float A=I*6+FlowTime*(Act==1?3.f:Act==2?13.f:7.f);
        const float Rad=FMath::DegreesToRadians(A);
        auto Shard=[&](float X,float R,FVector Size,uint32 Tint,float Emit=0.f)
        {
            Box(Rear+FVector(X,R*FMath::Cos(Rad),R*FMath::Sin(Rad)),Size,Tint,FRotator(0,0,-A),Emit);
        };
        const float Radius=580+Rise*166;
        Shard(32,Radius,FVector(89,62,Radius*.106f),I%5?Steel:Alloy);
        Shard(-16,Radius-22,FVector(12,16,Radius*.091f),I%5?Status:Pearl,Quiet?.15f:I%5?1.5f:.37f);
        if(I%5==0)
        {
            Shard(4,Radius+5,FVector(107,155,42),Alloy);
            Shard(-54,Radius+5,FVector(12,128,21),Carbon);
            Shard(-61,Radius+13,FVector(5,89,5),Status,Quiet?.42f:2.f);
        }
        if(I%3==1)
        {
            const float B=I*6-FlowTime*11;
            const float Theta=FMath::DegreesToRadians(B);
            Box(Rear+FVector(0,(Radius-96)*FMath::Cos(Theta),(Radius-96)*FMath::Sin(Theta)),
                FVector(24,9,86),I%2 || Quiet?Alloy:Aqua,FRotator(0,0,-B),I%2 || Quiet?.17f:1.26f);
        }
    }
    auto ArcUT=[&](FVector From,FVector To,float Spread,float Width,uint32 Tint)
    {
        FVector Last=From;
        const int32 TickId=FMath::FloorToInt(WorldTick*17);
        for(int32 J=1;J<=11;++J)
        {
            const float T=J/11.f;
            FVector P=FMath::Lerp(From,To,T);
            if(J<11)
                P+=FVector(FMath::Sin(TickId+J*6.73f),FMath::Sin(TickId*.42f-J*1.66f),FMath::Cos(TickId*1.42f+J*7.83f))*Spread;
            Bar(Last,P,Width,Tint,3);
            Last=P;
        }
    };
    // A continuous insulated line links each floor pad to its own contact.
    // Light travels along the cable, then climbs the last vertical section.
    auto ContactUT=[&](FVector Base,FVector Contact,uint32 Hue,bool Lit,bool Inward)
    {
        FVector Foot(Contact.X,Contact.Y,Base.Z);
        const FVector Start=Base+(Foot-Base).GetSafeNormal2D()*221;
        Bar(Start-Up*5,Foot-Up*5,17,Carbon);
        Bar(Foot,Contact,13,Steel);
        Bar(Start,Foot,7,Lit?Hue:Alloy,Lit?1.05f:0.f);
        Bar(Foot-FVector(8,0,0),Contact-FVector(8,0,0),6,Lit?Hue:Alloy,Lit?1.3f:0.f);
        Drum(Foot,25,15,Steel);
        if(!Lit) return;
        const float Travel=FMath::Frac(WorldTick*.94f);
        const float T=Inward?Travel:1.f-Travel;
        for(int32 J=0;J<4;++J)
        {
            const float X=T+(Inward?-1.f:1.f)*J*.036f;
            if(X<0 || X>1) continue;
            const FVector Spark=X<.61f?FMath::Lerp(Start,Foot,X/.61f):
                FMath::Lerp(Foot,Contact,(X-.61f)/.39f)-FVector(8,0,0);
            Form(2,Spark,FVector(24-3*J),FRotator::ZeroRotator,J?Hue:Flash,J?2.f:3.f);
        }
    };

    auto CylinderUT=[&](FVector Root,FVector End,float Width)
    {
        const FVector Rod=End-Root;
        if(!ArtPart(TEXT("WardenActuator"),Root,Rod.Rotation(),FVector(Rod.Size()*.01,Width,Width)))
            Bar(Root,End,Width*17,Steel);
    };

    // The auxiliary conductors lock onto the current, then ground the strike.
    if(Act>=2 && Act<5)
    {
        for(int32 I=0;I<28;++I)
        {
            const float A=I*360.f/28.f;
            const float R=FMath::DegreesToRadians(A);
            const FVector Arm(FMath::Cos(R),FMath::Sin(R),0);
            const float RiseAt=I%7*.086f;
            const float Lift=Act==2?FMath::SmoothStep(RiseAt,RiseAt+.93f,Clock):1.f;
            const float Z=(I%7==0?483.f:177.f)*Lift;
            const FVector P=Arm*1816+Up*(Z-180);
            Box(P,FVector(135,166,475),Steel,FRotator(0,A,0));
            Box(P-Arm*71,FVector(16,90,408),Carbon,FRotator(0,A,0));
            const bool LiveRelay=I%7==0 && WaitingForBolt;
            Box(P-Arm*81,FVector(6,12,314),LiveRelay?Ruby:Alloy,FRotator(0,A,0),LiveRelay?1.65f:.15f);
            Box(P+Up*230,FVector(153,193,16),Alloy,FRotator(0,A,0));
            if(LiveRelay) ArcUT(P+Up*247,Rear+Up*246,19,3,Ruby);
        }
    }
    // The final plate breaks on the same tick the crown starts to open.
    // Keep its fragments visible during that handoff.
    const bool LastBolt=Act==3 && F.Fault>=FFinaleUT::FaultCount && Clock<.46f;
    if(Act==2 || LastBolt)
    {
        const float Shock=LastBolt?.46f-Clock:F.Flash;
        for(int32 J=0;J<FFinaleUT::FaultCount;++J)
        {
            const bool Lit=J==F.Fault;
            const bool Sealed=J>=F.Fault;
            const FVector P=F.Well(J)+Up*7;
            const uint32 Color=Lit?(WaitingForBolt?Ruby:Gold):Alloy;
            Drum(P-Up*4,216,6,Carbon);
            if(!Sealed)
            {
                // The eight copper shoes break free in a staggered radial
                // arc and settle as dark, disconnected pieces on the deck.
                const float T=J==F.Fault-1?FMath::Clamp(1-Shock/.46f,0.f,1.f):1.f;
                Drum(P,154,7,Steel);
                Drum(P+Up*4,143,6,Carbon);
                for(int32 I=0;I<8;++I)
                {
                    const float K=FMath::Clamp(T*(I%2?1.17f:1.f),0.f,1.f);
                    const float A=I*45+K*(I%2?11:-9);
                    const FVector D=FRotator(0,A,0).Vector();
                    const FVector Debris=P+D*(124+K*(86+I%3*23))+Up*(4+K*(1-K)*(144+23*I));
                    Box(Debris,FVector(83,56,10),I%2?Alloy:Steel,FRotator(360*K,A,180*K));
                    const FVector Split=P+Up*8+D*83;
                    Bar(Split,Split+D*(45+12*(I%2)),6,K<.74f?Aqua:Alloy,K<.74f?2.3f:0.f);
                }
                continue;
            }
            Ring(P,208,12,Color,Lit?3.f:.15f,32);
            for(int32 I=0;I<8;++I)
            {
                const float A=I*45;
                const float R=FMath::DegreesToRadians(A);
                const FVector D(FMath::Cos(R),FMath::Sin(R),0);
                Box(P+D*125,FVector(115,69,6),Steel,FRotator(0,A,0));
                Box(P+D*133+Up*4,FVector(81,12,3),Color,FRotator(0,A,0),Lit?2.f:0.f);
            }
            if(!Lit) continue;
            if(F.Charge>0)
            {
                Ring(P+Up*5,181,17,Aqua,2,48,F.Charge/FFinaleUT::Windup);
                Bar(Lens,P+Up*12,3,Ruby,2.4f);
            }
            if(Marks.IsEmpty())
            {
                // Follow the powered copper strip from the motor's base.
                const FVector D=(P-Warden).GetSafeNormal2D();
                const FVector Source=Warden+D*170+Up*6;
                const FVector End=P-D*210;
                const float T=FMath::Frac(WorldTick*.8f);
                Bar(Source,End,11,Brass,.31f);
                Bar(FMath::Lerp(Source,End,.88f*T),FMath::Lerp(Source,End,.88f*T+.12f),13,Gold,2.7f);
                for(int32 I=0;I<18;++I)
                {
                    const float R=I*2.47f+WorldTick;
                    const float H=FMath::Fmod(WorldTick*137+I*119,210.f);
                    Box(P+FVector(209*FMath::Cos(R),209*FMath::Sin(R),H),FVector(3,3,31),Gold,FRotator::ZeroRotator,1.62f);
                }
            }
        }
        if(Marks.Num())
        {
            const FVector Point=Marks[0].P;
            const FVector Apex=Point+Up*(1280*(1-Marks[0].Age/1.05f)+32);
            ArcUT(Point+Up*1510,Apex,43,13,Flash);
            Bar(Lens,Point+Up*15,4,Ruby,3.f);
            Ring(FMath::Lerp(Point+Up*15,Lens,Marks[0].Age/1.05f),39,5,Ruby,2.f,20);
            Form(2,Apex,FVector(68),FRotator::ZeroRotator,Gold,3);
        }
        if(Shock>0 && F.Fault>0)
        {
            const FVector P=F.FaultPoint;
            for(int32 Side:{-1,1}) ArcUT(P+FVector(Side*327,0,1520),P,46,Shock*51,Aqua);
            Ring(P+Up*25,51+(.49f-Shock)*877,7,Flash,2,36);
        }
        // Torn-off wing tiles drift in the time field before the crown opens.
        if(!LastBolt) for(int32 I=0;I<16;++I)
        {
            const float R=I*PI/8+FlowTime*.41f;
            const float Track=410+62*FMath::Sin(I*3.52f);
            const FVector P=Lens+FVector(140,Track*FMath::Cos(R),135+Track*FMath::Sin(R));
            const FRotator DebrisPose(R*80,I*13,R*32);
            if(!ArtPart(TEXT("WardenSplinter"),P,DebrisPose,FVector(1.4)))
                Box(P,FVector(49,85,62),I%2?Alloy:Steel,DebrisPose);
        }
    }
    // The same orange dash and blue vertical slit appear on the smaller
    // pump lenses. The aperture stays physically shuttered out of phase.
    auto JointUT=[&](FVector P,uint32 Hue,bool Active,float Progress,int32 Integrity)
    {
        const FRotator Face(90,0,0);
        const FVector RearPin=P+FVector(119,0,0);
        const FVector Elbow=FMath::Lerp(Lens,RearPin,.59)+FVector(132,0,94);
        CylinderUT(Lens+FVector(141,0,0),Elbow,3.8f);
        CylinderUT(Elbow,RearPin,2.8f);
        CylinderUT(Elbow-Up*35,RearPin-Up*35,1.2f);
        Drum(Elbow,49,74,Steel,Face);
        Drum(Elbow-FVector(38,0,0),27,8,Hue,Face,Active?1.6f:0);
        const bool Matched=Act!=3 || F.Cold()==bReverse;
        const bool Ready=Active && Progress>=1.f && Matched;
        const float Gain=Ready?2.9f:Active?1.8f:.16f;
        const bool Rosette=ArtPart(TEXT("WardenRosette"),P,FRotator(0,0,-FlowTime*7));
        if(!Rosette)
        {
            Drum(P+FVector(69,0,0),101,114,Steel,Face);
            Drum(P+FVector(13,0,0),106,15,Alloy,Face);
            Drum(P+FVector(3,0,0),92,13,Carbon,Face);
        }
        Drum(P-FVector(5,0,0),73,9,Hue,Face,Gain);
        Drum(P-FVector(12,0,0),56,9,Carbon,Face);
        const float Reveal=Ready?1.f:Active?.57f:0.f;
        if(Active)
        {
            Form(2,P-FVector(14,0,0),FVector(68,98*Reveal,98*Reveal),FRotator::ZeroRotator,Hue,Gain);
            Drum(P-FVector(46,0,0),Ready?26:18,6,Carbon,Face);
            Box(P-FVector(51,0,0),Hue==Aqua?FVector(8,11,43):FVector(8,43,11),Ready?Flash:Hue,FRotator::ZeroRotator,3);
        }
        for(int32 J=0;J<12;++J)
        {
            const float A=J*30-FlowTime*16;
            const float R=FMath::DegreesToRadians(A);
            const float Reach=Active?105+34*Progress:105;
            const FVector D(0,FMath::Cos(R),FMath::Sin(R));
            const FRotator Flap(0,0,-A-23+(Active?22.f*Progress:0.f));
            if(!Rosette || !ArtPart(TEXT("WardenQuill"),P+D*Reach,Flap))
                Box(P+D*Reach,FVector(42,57,37),J%2?Alloy:Steel,Flap);
            if(!Ready)
            {
                // Smaller irises share the main machine's curved copper lips.
                // Their gaps widen as phase builds, preserving the slit icon.
                const float Cover=Active?50.f+16*Progress:48.f;
                const FRotator LeafPose(0,0,-A+(Active?17.f*Progress:0.f));
                if(!Rosette || !ArtPart(TEXT("WardenShutter"),P+D*Cover,LeafPose,FVector(.56f)))
                    Box(P+D*Cover-FVector(34,0,0),FVector(12,42,22),J%3?Alloy:Steel,FRotator(0,0,-A-15));
            }
            if(Active && J<Integrity*2)
                Box(P+D*Reach-FVector(39,0,0),FVector(8,32,15),Hue,Flap,2.5f);
            if(Active && Progress<1.f)
                Box(P+D*(213-55*Progress),FVector(12,11,74),Hue,FRotator(0,0,-A),1.8f);
        }
    };
    if(Act==3)
    {
        for(int32 I=F.Petal;I<FFinaleUT::PetalCount;++I)
        {
            const bool Active=I==F.Petal;
            const uint32 Hue=Active?(F.Cold()?Aqua:Gold):Alloy;
            const float Progress=Active?FMath::Min(1.f,F.Bloom/FFinaleUT::BloomTime):0;
            const FVector Tip=F.Halo(F.IndexAt(I));
            JointUT(Tip,Hue,Active,Progress,6-F.Hits);
            if(Active)
            {
                const FVector Pin=Tip+FVector(142,0,0);
                const float Fraction=FMath::Frac(Clock*1.72f);
                Bar(Lens,Pin,9,Hue,1.6f);
                Form(2,FMath::Lerp(Lens,Pin,Fraction),FVector(34),FRotator::ZeroRotator,Flash,2.f);
            }
        }
    }
    if(Act==4)
    {
        const int32 Needed=9-F.Hits%9;
        const bool Loaded=RecordedPulses>=Needed;
        // A dormant contact is a bare socket. When the gold train is
        // complete the blue cable lights and guides the operator across.
        for(int32 I=0;I<2;++I)
        {
            const int32 Side=F.CoreSide()!=bool(I)?1:0;
            const FVector P=Pads[Side]+Up*6;
            const FVector Heart=F.Heart(I!=0);
            const uint32 Hue=I?Aqua:Gold;
            const bool Current=I?(bReverse || Loaded):!Loaded && !bReverse;
            const bool Driven=Current || (bEcho && !I);
            Drum(P-Up*4,226,5,Carbon);
            Ring(P,225,Current?14.f:8.f,Hue,Current?2.65f:.41f);
            const float Meter=bReverse?(F.Hits%9)/9.f:I?0.f:FMath::Min(1.f,float(RecordedPulses)/Needed);
            Ring(P,199,9,Steel,.33f);
            if(Meter>0) Ring(P+Up*2,199,11,Hue,2.5f,54,Meter,-PI*.5f);
            ContactUT(P+Up*4,Heart+FVector(58,0,0),Hue,Driven,PadAt(Hero.P)==Side || (bEcho && I==0));
            JointUT(Heart,Hue,Driven,1.f,6);
            if(Driven) ArcUT(Lens,Heart+FVector(86,0,0),7,4,Hue);
            if(F.Flash>0 && CoreFX>0) ArcUT(P+Up*25,Heart,16,6,Hue);
        }
        if(!bReverse && Loaded)
        {
            const FVector Start=Pads[F.CoreSide()?1:0]+Up*9;
            const FVector End=Pads[F.CoreSide()?0:1]+Up*9;
            const FVector D=(End-Start).GetSafeNormal2D();
            const FVector A=Start+D*225,B=End-D*225;
            Bar(A,B,7,Aqua,.63f);
            const float U=FMath::Frac(WorldTick*.81f);
            Bar(FMath::Lerp(A,B,U*.87f),FMath::Lerp(A,B,U*.87f+.13f),10,Aqua,2.6f);
        }
    }
    if(Act==5)
    {
        if(Clock<1.3f)
        {
            for(int32 I=0;I<8;++I)
            {
                const float A=I*PI/4.f+Clock*.76f;
                ArcUT(Lens+FVector(-40,0,0),Lens+FVector(40,741*FMath::Cos(A),741*FMath::Sin(A)),18,6,I%2?Gold:Aqua);
            }
        }
        else
        {
            const float T=Clock-1.3f;
            // Break the moving assembly at its actual joints. Each axis is
            // centred on its centre of mass, with a damped recoil on landing.
            // Sample closed-form paths so pausing never re-launches a part.
            const TCHAR* Parts[]={TEXT("WardenIris"),TEXT("WardenRatchet"),
                TEXT("WardenShutter"),TEXT("WardenActuator"),TEXT("WardenQuill"),
                TEXT("WardenSplinter"),TEXT("WardenQuill"),TEXT("WardenSplinter")};
            const float Offsets[]={-24,0,-51,50,7,0,7,0};
            const float ContactZ[]={22,38,6,12,30,22,30,22};
            for(int32 I=0;I<64;++I)
            {
                const int32 Piece=I<2?I:2+(I-2)%6;
                const bool RingPiece=Piece<2;
                const float Size=RingPiece?1.f:.76f+.33f*FMath::Sin(I*17.31f);
                const float A=I==0?-.58f:I==1?3.76f:I*2.39996f;
                const FVector Axis(FMath::Cos(A),FMath::Sin(A),0);
                const float DeckZ=2+ContactZ[Piece]*Size;
                const float LiftOff=RingPiece?282.f:107.f+332.f*FMath::Square(FMath::Cos(2.3f*I));
                const float Throw=RingPiece?102.f:166.f+339.f*FMath::Cos(A*1.3f);
                const float CrashSpeed=FMath::Sqrt(Throw*Throw+1960*(LiftOff-DeckZ));
                const float FlightEnd=(Throw+CrashSpeed)/980;
                const float After=FMath::Max(0.f,T-FlightEnd);
                const float Travel=FMath::Min(T,FlightEnd);
                const float Restitution=RingPiece?.14f:.23f;
                const float Bounce=FMath::Max(0.f,After*(CrashSpeed*Restitution-490*After));
                const float H=LiftOff+Travel*(Throw-490*Travel)+Bounce;
                const float LaunchSpeed=RingPiece?318.f:369.f+199.f*FMath::Sin(I*19.4f);
                const float Skid=LaunchSpeed*(Travel+.15f*(1-FMath::Exp(-After*5)));
                const FVector P=LensPoint+Axis*(Skid+(RingPiece?0:111))+Up*(H-290);
                const float Turn=FMath::SmoothStep(0.f,FlightEnd,T);
                const float Spin=Travel*(I%2?249.f:-189.f)+58*(1-FMath::Exp(-After*4));
                const float Flat=RingPiece || Piece==2?90.f:0.f;
                const FRotator Tilt(Flat*Turn+47*FMath::Sin(Turn*PI*2)+Bounce*.46f,A*57.3f+Spin,Spin*(1-Turn));
                const FVector Origin=P-Tilt.RotateVector(FVector(Offsets[Piece]*Size,0,0));
                if(!ArtPart(Parts[Piece],Origin,Tilt,FVector(Size),RingPiece && After<.16f?(I?Aqua:Gold):DarkSignal))
                    Box(P,FVector(71,54,41)*Size,I%4?Steel:Alloy,Tilt);
                if(After>0 && After<.24f && I%3==0)
                {
                    const FVector Spark=P-Up*(H-10)+Up*(After*(124-490*After));
                    Bar(Spark,Spark-Axis*(29*(1-After/.24f)),3,Gold,2.3f);
                }
            }
            if(T<1.f)
            {
                Ring(Warden+Up*18,187+T*1820,19,Aqua,3,72);
                Ring(Warden+Up*15,162+T*1440,14,Gold,2,60);
            }
            return;
        }
    }

    auto LocalUT = [&](float X,float Y,float Z)
    {
        return Lens+Frame.RotateVector(FVector(X,Y,Z));
    };
    auto DiscUT = [&](float X,float R,float Depth,uint32 Tint,float Glow=0.0f)
    {
        Drum(LocalUT(X,0,0),R,Depth,Tint,Axle,Glow);
    };
    auto BladeUT = [&](float X,float Y,float Z,FVector Extent,float Roll,uint32 Tint,float Glow=0.0f)
    {
        Box(LocalUT(X,Y,Z),Extent,Tint,(Frame*FRotator(0,0,Roll).Quaternion()).Rotator(),Glow);
    };
    auto RadialUT = [&](float X,float R,float Angle,FVector Extent,uint32 Tint,float Glow=0.0f,float Skew=0.0f)
    {
        const float Rad=FMath::DegreesToRadians(Angle);
        BladeUT(X,R*FMath::Cos(Rad),R*FMath::Sin(Rad),Extent,Skew-Angle,Tint,Glow);
    };

    // Hover exhaust and floor contact. Leave the deck readable for waves.
    Drum(Warden+FVector(0,0,1.4f),176,2,Carbon);
    Drum(Warden+FVector(0,0,3),152,2,Steel);
    Drum(Warden+FVector(0,0,4.5f),128,2,Carbon);
    for (int32 I=0; I<20; ++I)
    {
        const float A=18.0f*I-RPM;
        const float R=FMath::DegreesToRadians(A);
        Box(Warden+FVector(143*FMath::Cos(R),143*FMath::Sin(R),6),
            FVector(8,29,2),I%5 ? Alloy : Signal,FRotator(0,A,0),I%5 ? 0.0f : Light);
    }
    Drum(Warden+FVector(0,0,124+Hover),83,92,Steel);
    Drum(Warden+FVector(0,0,84+Hover),89,24,Carbon);
    Drum(Warden+FVector(0,0,68+Hover),73,12,Signal,FRotator::ZeroRotator,Light);
    Drum(Warden+FVector(0,0,58+Hover),65,11,Alloy);

    // The face tracks the player without moving the vulnerable point.
    // The mantle, the bevel gear and the shutters have different inertia.
    const bool NewShell=ArtPart(TEXT("WardenMantle"),Lens,Frame.Rotator());
    if(NewShell)
    {
        const uint32 Beacon=Exposed || WaitingForBolt || !Quiet?Signal:DarkSignal;
        const float YawBias=FMath::Sin(FlowTime*.81f)*3.2f;
        const float Stress=Act==5?FMath::Square(Clock)*33.f:0.f;
        const float Spin=RPM*(Act==0?.79f:1.2f)+Stress;
        ArtPart(TEXT("WardenRatchet"),Lens,(Frame*FRotator(0,YawBias,Spin).Quaternion()).Rotator(),
            FVector(1),Exposed?Aqua:Act==0?Gold:DarkSignal);
        ArtPart(TEXT("WardenIris"),Lens,Frame.Rotator(),FVector(1),Beacon);
        const float Spread=Exposed?65.f:Act==0?12.f*OpenRate:WaitingForBolt?14.f:0.f;
        for(int32 I=0;I<9;++I)
        {
            const float A=I*40.f+RPM*.52f-Spread*.42f;
            const float R=FMath::DegreesToRadians(A);
            const float Aperture=84.f+Spread+Impact*5.f;
            const FVector Mount=LocalUT(0,Aperture*FMath::Cos(R),Aperture*FMath::Sin(R));
            const FQuat Leaf=Frame*FRotator(0,0,-A+Spread*.44f).Quaternion();
            ArtPart(TEXT("WardenShutter"),Mount,Leaf.Rotator());
        }
    }
    else
    {
        // Outer split halo. The two sets of vanes are coupled to world time,
        // so the direction of the mechanism changes visibly at each inversion.
        DiscUT(151,122,107,Carbon);
        DiscUT(120,145,55,Alloy);
        DiscUT(73,166,84,Steel);
        DiscUT(60,172,37,Carbon);
        for (int32 I=0; I<40; ++I)
        {
            const float A=I*9.0f+RPM;
            RadialUT(87,211,A,FVector(26,14,34),Brass);
            if (I%10<7)
                RadialUT(70,212,A,FVector(9,7,31),Signal,Light);
            if (I%5==0)
            {
                RadialUT(83,188,A,FVector(50,86,25),Alloy);
                RadialUT(56,220,A,FVector(8,44,27),Carbon);
                RadialUT(49,228,A,FVector(9,13,18),Signal,Light);
            }
        }

        // Porcelain armour around a black iris. Unsealing the core retracts
        // eight shutters, exposing a much larger, pulsing aperture.
        DiscUT(28,157,48,Brass);
        DiscUT(17,147,36,Carbon);
        DiscUT(4,125,18,Alloy);
        DiscUT(-5,112,15,Carbon);
        DiscUT(-12,91,9,Exposed ? Aqua : Oxide,Exposed ? 2.0f : 0.0f);
        DiscUT(-17,82,8,Carbon);
        for (int32 I=0; I<24; ++I)
        {
            const float A=I*15.0f-RPM*1.56f;
            RadialUT(0,143,A,FVector(41,53,30),I%3 ? Steel : Alloy,0,14);
            if (I%3==0)
            {
                RadialUT(-18,137,A,FVector(34,37,56),Pearl,0,14);
                RadialUT(-38,137,A,FVector(9,24,11),Carbon,0,14);
                RadialUT(-39,144,A,FVector(10,7,9),Signal,Light,14);
            }
        }
        for (int32 I=0; I<8; ++I)
        {
            const float A=I*45.0f+22.5f+RPM*0.41f;
            const float Radius=(Exposed ? 113.0f : (Awake ? 82.0f : 67.0f))+6*Impact;
            RadialUT(-28,Radius,A,FVector(22,66,39),Steel,0,25);
            RadialUT(-40,Radius-11,A,FVector(6,38,5),Brass,0,25);
        }
    }
    const float Pulse=FMath::Sin(WorldTick*(Core<7 ? 12.0f : 5.4f));
    const float Iris=Exposed ? 78.0f+4*Pulse : (Quiet ? 26.0f : 42.0f);
    DiscUT(NewShell?-40:-29,Iris,18,Signal,Light);
    DiscUT(NewShell?-51:-41,Iris*0.78f,11,Carbon);
    if (!bWin && (!Quiet || Exposed || WaitingForBolt))
    {
        const float Gaze=Awake ? 6*FMath::Sin(WorldTick*1.34f) : 0.0f;
        const uint32 Tint=Impact>.55f ? Flash : Exposed ? Aqua : Awake ? Ruby : Gold;
        Form(2,LocalUT(NewShell?-60:-47,Gaze,0),FVector(36,Iris*1.25f,Iris*1.25f),
             Frame.Rotator(),Tint,Awake ? 3.0f : 1.0f);
        BladeUT(NewShell?-78:-65,Gaze,0,FVector(9,10,Iris*1.11f),0,Flash,3.0f);
    }

    // Each of the two articulated fins is a physical shield gauge. A
    // recorded guard unlocks one vane. A destroyed vane leaves a spent hub.
    for (int32 Id=0; Id<2; ++Id)
    {
        const float Side=Id ? 1.0f : -1.0f;
        const bool Intact=Armor[Id]>0 && !bWin;
        const bool Open=Intact && LiveWing==Id;
        const bool Saved=Charged[Id]>=FFinaleUT::Hold;
        const bool Record=Act==1 && !bReverse;
        const uint32 Trace=Open || (Record && Saved)?Aqua:Record?Gold:Signal;
        const float Glow=Open?3.f:Record?(Saved?1.4f:1.08f):Light;
        const float Damage=1.f-Armor[Id]/8.f;
        const float Tension=Intact && Open?FMath::Min(1.f,Damage*1.28f+.14f):0.f;
        const float PivotY=Side*(NewShell?Intact?298.f+57.f*Tension:232.f:Open?339.f:264.f);
        const float PivotZ=Intact ? 32+17*FMath::Sin(FlowTime*1.83f+Side)+14*Tension : -65.f;
        const FVector Hinge=LocalUT(62,PivotY,PivotZ);
        CylinderUT(LocalUT(127,Side*109,64),Hinge,2.6f);
        CylinderUT(LocalUT(115,Side*126,-90),Hinge-Up*21,1.65f);
        if(!ArtPart(TEXT("WardenBearing"),Hinge,Frame.Rotator(),FVector(1),
            Intact && (Act==0 || Act==1)?Trace:DarkSignal))
        {
            Drum(Hinge,64,125,Carbon,Axle);
            Drum(LocalUT(-2,PivotY,PivotZ),56,14,Alloy,Axle);
            Drum(LocalUT(-12,PivotY,PivotZ),43,11,Intact ? Trace : Oxide,Axle,Intact ? Glow : 0.0f);
            Drum(LocalUT(-19,PivotY,PivotZ),31,10,Carbon,Axle);
            Drum(LocalUT(-26,PivotY,PivotZ),15,9,Intact ? Pearl : Brass,Axle);
        }
        // Once torn loose, the mantle stays on its own trajectory through
        // the first part of the next act. The kinematics never affect aim.
        if(NewShell)
        {
            const float Drop=Intact?0.f:WorldTick-F.LostWingAt[Id];
            if(Intact || (Drop>=0 && Drop<1.66f))
            {
                const float Lift=Act==0?FMath::SmoothStep(.34f+Id*.20f,2.83f+Id*.20f,Clock):1.f;
                const float Wind=FMath::Sin(FlowTime*1.21f+Side*.6f);
                const float Unfold=Intact?Lift*(6.f+41.f*Tension)+46.f*(1-Lift)+3.8f*Wind+5.f*Impact*Tension:
                    47.f+67.f*Drop;
                const FQuat WingPose=Frame*FRotator(-13.f*Drop,Side*8.f*Drop,Side*Unfold).Quaternion();
                const FVector Joint=Intact?Hinge:LocalUT(62+184*Drop,Side*(355+291*Drop),35+380*Drop-760*Drop*Drop);
                const FVector FanRoot=Joint+WingPose.RotateVector(FVector(31,66*Side,52));
                const float FanSwing=Side*(10*Wind+16*(Lift-1)+11*Tension+64*Drop);
                const FQuat FanPose=WingPose*FRotator(-4*Wind,0,FanSwing).Quaternion();
                const uint32 WingTint=Intact?Trace:DarkSignal;
                ArtPart(Id?TEXT("WardenWingR"):TEXT("WardenWingL"),Joint,WingPose.Rotator(),FVector(1),WingTint);
                ArtPart(Id?TEXT("WardenFanR"):TEXT("WardenFanL"),FanRoot,FanPose.Rotator(),FVector(1),WingTint);
                if(Intact)
                {
                    const FVector Pin=Joint+WingPose.RotateVector(FVector(72,0,201));
                    CylinderUT(LocalUT(176,Side*131,133),Pin,1.66f);
                    CylinderUT(FanRoot+FanPose.RotateVector(FVector(54,Side*169,105)),Pin,1.2f);
                    for(int32 J=0;J<8;++J)
                    {
                        const bool Lit=J<Armor[Id];
                        const FVector Strip=Joint+WingPose.RotateVector(FVector(-81,0,88+24*J));
                        Box(Strip,FVector(6,38,14),Lit?Trace:Steel,WingPose.Rotator(),Lit?Glow:0.f);
                    }
                }
            }
        }
        if(Act==1 || (Act==0 && Clock>3.11f))
        {
            const FVector P=Pads[Id]+Up*7;
            Drum(P-Up*4,226,5,Carbon);
            if(!Intact)
            {
                Ring(P,224,6,Alloy,.08f);
                continue;
            }
            const bool NeedsShield=!bReverse && !Saved;
            const bool RelayPending=bReverse && Charged[Id]>0;
            const uint32 Hue=NeedsShield?Gold:Saved || Open?Aqua:Alloy;
            const float Meter=FMath::Min(1.f,float(Charged[Id])/FFinaleUT::Hold);
            Ring(P,225,NeedsShield?13.f:7.f,Hue,NeedsShield?2.35f:.45f);
            if(!bReverse || Open) ShieldInlay(P+Up*7,Id,Hue);
            if(!bReverse && Meter>0)
                Ring(P+Up*2,202,14,Aqua,Saved?1.42f:2.5f,48,Meter,-PI*.5f);
            ContactUT(P+Up*4,Hinge,Hue,NeedsShield || Open || (Record && Saved),Saved || Open);
            if(NeedsShield)
            {
                // A pair of inset terminals cast a compact, clipped-corner
                // shield frame. The actual recorded barrier replaces it.
                const FVector Axis=(Warden-P).GetSafeNormal2D();
                const FVector Across=Up^Axis;
                const FVector Center=P+Axis*101;
                const bool Casting=Hero.Guard && PadAt(Hero.P)==Id;
                for(int32 Sign:{-1,1})
                {
                    const FVector Edge=Center+Across*(Sign*146);
                    Drum(Edge,20,15,Alloy);
                    Drum(Edge+Up*8,14,5,Gold,FRotator::ZeroRotator,2.f);
                    if(Casting) continue;
                    const FVector Stop=Edge+Up*(116+6*Breath);
                    const FVector Cap=Stop+Up*19-Across*(Sign*19);
                    Bar(Edge,Stop,4,Gold,1.55f);
                    Bar(Stop,Cap,4,Gold,1.55f);
                    Bar(Cap,Cap-Across*(Sign*69),4,Gold,1.55f);
                }
                if(!Casting) Bar(Center-Across*146,Center+Across*146,6,Gold,1.67f);
            }
            if(RelayPending || Open)
            {
                const FVector Origin=Open?Echo.P:Pads[Id];
                const FVector Refuge=Origin+(Origin-Warden).GetSafeNormal2D()*180+Up*14;
                Ring(Refuge,167,Open?12.f:7.f,Aqua,Open?2.55f:1.13f,40);
                if(Open && Protected())
                {
                    Ring(Refuge,145,5,Flash,1.5f,36,.68f,FlowTime);
                    ArcUT(Hinge,Lens,7,6,Aqua);
                }
            }
        }
        if (!Intact || NewShell)
            continue;

        // All pieces of an armour vane pivot on the same pin.
        const float Swing=Side*((Open ? 56.0f : 18.0f)+3*Breath);
        const float Sine=FMath::Sin(FMath::DegreesToRadians(Swing));
        const float Cosine=FMath::Cos(FMath::DegreesToRadians(Swing));
        auto FeatherUT = [&](float X,float Y,float Z,FVector Size,uint32 Tint,float Emit=0.0f)
        {
            BladeUT(X,PivotY+Side*Y*Cosine+Z*Sine,PivotZ+Z*Cosine-Side*Y*Sine,
                Size,Swing,Tint,Emit);
        };
        FeatherUT(78,0,130,FVector(76,77,385),Carbon);
        FeatherUT(89,0,313,FVector(51,42,113),Alloy);
        FeatherUT(88,0,362,FVector(38,33,26),Trace,Glow);
        FeatherUT(32,0,190,FVector(47,71,260),Pearl);
        FeatherUT(8,0,176,FVector(12,49,216),Steel);
        FeatherUT(2,0,178,FVector(10,42,203),Carbon);
        FeatherUT(37,44,136,FVector(35,12,198),Brass);
        FeatherUT(48,73,93,FVector(82,46,217),Steel);
        FeatherUT(8,73,109,FVector(31,42,185),Alloy);
        FeatherUT(-9,73,93,FVector(8,13,142),Trace,Glow);
        FeatherUT(42,-35,-84,FVector(57,53,128),Carbon);
        FeatherUT(9,-35,-91,FVector(32,51,102),Pearl);
        FeatherUT(8,-35,-149,FVector(20,38,12),Trace,Glow);
        for (int32 J=0; J<8; ++J)
        {
            const bool Lit=J<Armor[Id];
            FeatherUT(-6,0,94+24.0f*J,FVector(9,33,15),Lit ? Trace : Steel,Lit ? Glow : 0.0f);
        }
    }
}
