// The cursor is a boundary *between* mono PCM16 frames. Moving it backwards
// plays the preceding frame first, keeping the samples in little-endian order.
// Refill a small lookahead instead of queuing the entire 32-second song.
void AUndertow::FeedScoreUT()
{
    if(!MusicWave || bMuted) return;
    const TArray<uint8>* Samples=Clips.Find(MusicId);
    if(!Samples || Samples->Num()<2) return;
    const int32 Frames=Samples->Num()/2;
    uint8 AudioBlock[4096];
    int32 Available=MusicWave->GetAvailableAudioByteCount();
    while(Available<7680)
    {
        for(int32 I=0;I<4096;I+=2)
        {
            if(bReverse && --ScoreCursorUT<0) ScoreCursorUT=Frames-1;
            AudioBlock[I]=(*Samples)[2*ScoreCursorUT];
            AudioBlock[I+1]=(*Samples)[2*ScoreCursorUT+1];
            if(!bReverse && ++ScoreCursorUT>=Frames) ScoreCursorUT=0;
        }
        MusicWave->QueueAudio(AudioBlock,4096);
        Available+=4096;
    }
}

void AUndertow::UpdateEntropy(float Dt)
{
    if(bPausedUT || bDead || bWin) return;
    const bool Bay=LevelNo==1 && !bRoute;
    if(bTitle || StageTime<=0)
    {
        GlassFault=1;
        EntropySweep=0;
        bLastEntropy=bReverse;
        return;
    }
    EntropySweep=FMath::Max(0.f,EntropySweep-Dt);
    if(bLastEntropy!=bReverse)
    {
        bLastEntropy=bReverse;
        EntropyOrigin=Hero.P;
        EntropySweep=.74f;
        Play(bReverse?TEXT("clock_rise"):TEXT("clock_fall"),.42f);
        if(Bay) Play(bReverse?TEXT("inspection_reseal"):TEXT("inspection_break"),.52f);
    }
    // A saturating local clock lets an interrupted repair resume smoothly.
    GlassFault=Bay?FMath::Clamp(GlassFault+(bReverse?-Dt:Dt)/1.64f,0.f,1.f):1.f;
}

void AUndertow::DrawEntropy()
{
    if(bTitle || bWin || (LevelNo==5 && !bRoute && Finale.Cinema())) return;
    const FVector Up(0,0,1);
    const uint32 Hue=bReverse?IceBlue:AmberUT;
    const FRotator Flat=FRotator::ZeroRotator;
    auto Frac=[](float X){return X-FMath::FloorToFloat(X);};
    auto Radial=[](float T){return FVector(FMath::Cos(T),FMath::Sin(T),0);};

    // A travelling scan crosses the suit. The outer ring goes from the
    // surrounding floor to the operator in reverse, and outwards in forward.
    if(EntropySweep>0)
    {
        const float T=bReverse?EntropySweep/.74f:1-EntropySweep/.74f;
        const float Envelope=FMath::Max(.01f,FMath::Sin(T*PI));
        const FVector Ground=EntropyOrigin+Up*5;
        for(int J=0;J<36;++J)
        {
            const float Angle=J*PI/18+T*.44f;
            const FVector V=Radial(Angle);
            const float R=66+360*T*T;
            const FVector Start=Ground+V*R;
            const bool Major=J%3==0;
            Bar(Start,Start+V*(Major?45:14)*Envelope,Major?3.2f:1.8f,Hue,2.1f);
            if(Major)
            {
                const float Lift=FMath::Square(1-T)*(147+24*FMath::Sin(J*33.f));
                Bar(Start,Start+Up*(Lift+2)*Envelope,1.4f,Hue,1.6f);
            }
        }
        Ring(Hero.P+Up*(7+181*(1-T)),46+26*Envelope,3.7f,Hue,2.1f,31,.79f,T*3);
    }

    // Deterministic water paths. Coordinates and times are world-relative so
    // switching direction midway through a splash actually retraces the arc.
    const bool Rain=LevelNo==2 || (LevelNo==3 && bRoute) || (LevelNo==5 && bRoute);
    const float Floor=bRoute?GroundZ:0.f;
    const FVector EyeDir=FRotator(0,Hero.Yaw,0).Vector();
    const FVector Area=Hero.P+EyeDir*410;
    const int32 Cx=FMath::FloorToInt(Area.X/238), Cy=FMath::FloorToInt(Area.Y/238);
    for(int32 U=Cx-5;U<=Cx+5;++U) for(int32 V=Cy-5;V<=Cy+5;++V)
    {
        const uint32 Key=uint32(U)*73856093u ^ uint32(V)*19349663u;
        if(!Rain && Key%4!=0) continue;
        const FVector Base(U*238+24+int32((Key>>7)%189),V*238+23+int32((Key>>18)%191),Floor+3);
        const FVector Delta=Base-Hero.P;
        if(Delta.SizeSquared2D()>1460.*1460 || Delta.SizeSquared2D()<193.*193 || (Delta|EyeDir)<-51) continue;
        const float Age=Frac(FlowTime*(.635f+.039f*(Key%6))+.0039f*(Key%256));
        const float L=FMath::Min(Age/.83f,1.f);
        const FVector Water=Base+FVector((Rain?68:4)*(1-L),0,(Rain?898:497)*(1-L*L));
        const uint32 Tint=bReverse?0x72ECFF:0xC3E3E9;
        if(Age<.83f)
        {
            Bar(Water,Water+FVector(Rain?2:0,0,(Rain?49:22)*L+3),1.33f,Tint,1.27f);
            Box(Water,FVector(2.7,2.7,4),Tint,Flat,1.27f);
        }
        else if(Rain || Key%3==0)
        {
            const float Splash=(Age-.83f)/.17f;
            for(int32 N=0;N<3;++N)
            {
                const FVector D=Radial(N*2.0944f+Key%17);
                const FVector Pos=Base+D*(Splash*32)+Up*(61*Splash*(1-Splash));
                Bar(Pos,Pos-D*4+Up*(Splash-.5f)*10,1.53f,Tint,1.27f);
            }
        }
    }

    if(LevelNo!=1 || bRoute) return;
    // Inspection windows face the flooded intake behind the two emergency
    // relays. Fragments and jets are computed from the same local event.
    const float Time=1.64f*GlassFault;
    constexpr uint32 Iron=0x19313B, Rim=0x688696, Glass=0x33748A, Foam=0xBDEFF8;
    for(int32 S:{-1,1})
    {
        const FVector Centre(910,S*638,278);
        auto W=[&](float X,float Y,float Z){return Centre+FVector(X,Y*S,Z);};
        const uint32 Relay=S>0?IceBlue:AmberUT;
        // Flanged steel frame, gasket, pressure duct and a level indicator.
        Box(W(125,0,-5),FVector(196,661,516),Iron);
        Box(W(20,0,0),FVector(31,629,438),0x071E29);
        for(int I=-4;I<=4;++I)
            Box(W(2,I*68,0),FVector(6,27,410),0x204458);
        for(int32 D:{-1,1})
        {
            Box(W(-10,320*D,-7),FVector(67,32,524),Rim);
            Box(W(-9,0,233*D),FVector(76,659,37),Iron);
            Box(W(-48,0,232*D),FVector(8,562,8),0xC5D8D7,Flat,.6f);
            Box(W(61,D*276,-252),FVector(163,91,76),Rim);
            for(int J=-3;J<=3;++J)
            {
                Drum(W(-49,320*D,J*66),6,13,Iron,FRotator(90,0,0));
                Drum(W(-53,J*87,235*D),5,12,Rim,FRotator(90,0,0));
            }
        }
        for(int32 N=0;N<17;++N)
        {
            const int32 Tick=FMath::FloorToInt(Frac(FlowTime/1.32f)*17);
            Box(W(-54,320,191-24*N),FVector(9,13,13),N==Tick?Hue:Iron,Flat,N==Tick?2.6f:.38f);
        }
        Box(W(-36,0,269),FVector(54,252,30),Iron);
        Box(W(-65,0,270),FVector(7,204,14),Relay,Flat,1.75f);

        for(int A=-6;A<=6;++A) for(int B=-4;B<=4;++B)
        {
            const int32 Id=(A+6)*9+B+4;
            const float Y=47*A,Z=47*B;
            const float Wave=FMath::Sin(3.85f*Id+S*5);
            const float Dist=FMath::Sqrt(FMath::Square(Y-84)+FMath::Square((Z-35)*1.1f));
            const bool Loose=Dist<165+Wave*24;
            const float Release=.05f+Dist*.0009f;
            const float Duration=.83f+.0009f*Z+.09f*Wave;
            const float T=Loose?FMath::Clamp((Time-Release)/Duration,0.f,1.f):0.f;
            const float Bounce=FMath::Clamp((Time-Release-Duration)/.265f,0.f,1.f);
            const float Vertical=(Z+269)*T*T-44*T*(1-T)-61*Bounce*(1-Bounce);
            const float Scatter=FMath::Sin(26.33f*Id+S);
            const FVector Part=W(-6-T*(257+212*Scatter),Y+T*(88+143*Wave),Z-Vertical);
            const FRotator Spin((Id%2?90:-90)*T,Scatter*T*194,Wave*124*T*(1-T));
            const bool Fractured=Loose && T>.01f;
            Box(Part,FVector(5,46,46),Fractured?(Id%3?0x72C3D4:0x459BAE):Glass,Spin,.49f);
            if(Fractured || FMath::Abs(2*B-A-3)<=1 || A+2*B==-6)
            {
                const float Sign=S>0?-1:1;
                const FVector A0=Part+Spin.RotateVector(FVector(-3.2,Sign*20,-10));
                const FVector B0=Part+Spin.RotateVector(FVector(-3.2,-Sign*20,10));
                Bar(A0,B0,Fractured?2.4f:3.8f,0xBFEAEE,.83f);
            }
        }

        // The leak empties into a shallow drainage channel off the main path.
        // The stream has a head: on rewind, the last water at the far end
        // rejoins it before the fracture closes.
        const float Flow=FMath::Clamp((Time-.11f)/.93f,0.f,1.f);
        if(Flow<=0) continue;
        const FVector Mouth=W(-17,112,78);
        const FVector Landing=Mouth+FVector(-716,S*136,-348);
        for(int32 J=-3;J<=3;++J)
        {
            auto Arc=[&](float T)
            {
                const float Speed=1.f+.056f*J;
                return Mouth+FVector(-716*T*Speed,S*(J*16+136*T+J*T*13),87*T*(1-T)-348*T*T);
            };
            for(int I=0;I<15;++I)
            {
                const float P=I/15.f;
                if(P>=Flow) break;
                Bar(Arc(P),Arc(FMath::Min(P+1/15.f,Flow)),J%2?4:9,0x6CBCD2,.57f);
            }
            for(int I=0;I<9;++I)
            {
                const float P=Frac((I+J*.47f)/9.f+FlowTime*(1.12f+.027f*J));
                if(P>=Flow) continue;
                const FVector Mist=FVector(0,23*P*FMath::Sin(I*12.f+J),31*P*FMath::Cos(I*7.f+J));
                Bar(Arc(P)+Mist,Arc(FMath::Min(1.f,P+.034f))+Mist,I%2?2:4,Foam,1.08f);
            }
        }
        if(Flow>.78f)
        {
            const float Reach=(Flow-.78f)/.22f;
            Form(1,Landing-Up*4,FVector(341,258,5)*Reach,Flat,0x376D80,.4f);
            for(int J=0;J<25;++J)
            {
                const float T=Frac(FlowTime*(1.54f+.07f*(J%5))+J*.347f);
                const FVector Side=Radial(J*2.39f);
                const FVector Spot=Landing+Side*((29+T*129)*Reach)+Up*((143+J%7*13)*T*(1-T)*Reach);
                Bar(Spot,Spot+Side*5-Up*(T-.5f)*19,3.2f,Foam,1.08f);
            }
        }
    }
}
