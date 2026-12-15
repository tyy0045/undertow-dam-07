// Single optical axis shared by the camera, targeting, shot tests and the demo.
FVector AUndertow::Gaze() const { return FRotator(Hero.Pitch,Hero.Yaw,0).Vector(); }

FVector AUndertow::Eye() const
{
    const FVector Right=FRotator(0,Hero.Yaw,0).RotateVector(FVector::RightVector);
    const bool SplitLens=LevelNo==5 && Finale.Act==4;
    const FVector Pivot=Hero.P+FVector(0,0,SplitLens?298.f:168-36*Duck)+Right*(92-ZoomIn*16);
    // Dolly backwards along the current sightline as the two copies separate.
    // No forced pan while the player is aiming. Focus still opts into a
    // tighter view and the target stays under the reticle across the zoom.
    const float Spread=SplitLens && bEcho?
        FMath::SmoothStep(160.f,1030.f,float(FVector::Dist2D(Hero.P,Echo.P))):0.f;
    const float Reach=SplitLens?FMath::Lerp(565.f+619.f*Spread,403.f,ZoomIn):352-94*ZoomIn;
    const FVector Arm=-Gaze()*Reach;
    // The facility uses render-only instances. Limit the camera boom to its
    // playable room instead of tracing every floor marking and pipe.
    double Scale=1;
    auto Bound=[&](double P,double D,double Low,double High)
    {
        if(D>.01) Scale=FMath::Min(Scale,(High-P)/D);
        else if(D<-.01) Scale=FMath::Min(Scale,(Low-P)/D);
    };
    Bound(Pivot.Z,Arm.Z,GroundZ+58,GroundZ+720);
    if(SplitLens)
    {
        // Shorten the boom against the inside of the rising conductors.
        const double A=Arm.SizeSquared2D();
        const double B=Pivot.X*Arm.X+Pivot.Y*Arm.Y;
        const double Clearance=1610.*1610.-Pivot.SizeSquared2D();
        if(A>1.) Scale=FMath::Min(Scale,(FMath::Sqrt(B*B+A*Clearance)-B)/A);
        if(Pivot.X<210) Bound(Pivot.X,Arm.X,-1610,210);
    }
    if(bRoute)
    {
        // A swept shoulder boom against the authored buildings and decks.
        const FVector Anchor=Hero.P+FVector(0,0,155-34*Duck);
        const FVector Extend=Pivot+Arm*FMath::Clamp(Scale,.12,1.)-Anchor;
        double MaxT=1;
        for(const FBox& Block:CameraBoxes)
        {
            double In=0,Out=MaxT;
            for(int A=0;A<3;++A)
            {
                const double D=Extend[A], V=Anchor[A];
                if(FMath::Abs(D)<.01)
                {
                    if(V<Block.Min[A] || V>Block.Max[A]) { Out=-1; break; }
                    continue;
                }
                const double L=(Block.Min[A]-V)/D,H=(Block.Max[A]-V)/D;
                In=FMath::Max(In,FMath::Min(L,H)); Out=FMath::Min(Out,FMath::Max(L,H));
            }
            if(In<=Out && In>.001) MaxT=FMath::Min(MaxT,FMath::Max(.04,In-.02));
        }
        return Anchor+Extend*MaxT;
    }
    if(LevelNo!=5)
    {
        Bound(Pivot.X,Arm.X,-1840,1770);
        if(FMath::Abs(Hero.P.Y)<570) Bound(Pivot.X,Arm.X,-1840,1400);
        if(LevelNo==4)
        {
            // Keep both the shoulder pivot and camera on this side of the shutter.
            const bool Closed=DoorLift<.46f || FMath::Abs(Pivot.Y) > 259;
            if(Closed && Hero.P.X<640) Bound(Pivot.X,Arm.X,-1840,622);
            if(Closed && Hero.P.X>782) Bound(Pivot.X,Arm.X,797,1770);
        }
        if(LevelNo==1 && !bCleared) Bound(Pivot.X,Arm.X,-1840,325);
        Bound(Pivot.Y,Arm.Y,-1490,1490);
    }
    FVector Result=Pivot+Arm*FMath::Clamp(Scale,.12,1.);
    if(LevelNo==4)
    {
        if(FMath::Abs(Result.Y)>265 || DoorLift<.46f)
        {
            if(Hero.P.X<640) Result.X=FMath::Min(Result.X,616.);
            else if(Hero.P.X>782) Result.X=FMath::Max(Result.X,791.);
        }
        if(Result.X>614 && Result.X<792) Result.Y=FMath::Clamp(Result.Y,-260.,260.);
    }
    if(LevelNo!=5 && FMath::Abs(Result.Y)<304) Result.X=FMath::Min(Result.X,1400.);
    return Result;
}

FVector2D AUndertow::Facing(FVector TargetPoint) const
{
    const FVector V=TargetPoint-Hero.P-FVector(0,0,LevelNo==5 && Finale.Act==4?298.f:168-36*Duck);
    const double Dist=FMath::Max(100.,V.Size2D());
    const double Side=(92-ZoomIn*16)/Dist;
    return FVector2D(V.Rotation().Yaw-FMath::RadiansToDegrees(FMath::Asin(Side)),
        FMath::RadiansToDegrees(FMath::Atan2(V.Z,Dist*FMath::Sqrt(1.-Side*Side))));
}

void AUndertow::ResetLook()
{
    if(bRiverScene && !bRoute) { Hero.Yaw=0; Hero.Pitch=-16; return; }
    if(!bTitle)
    {
        // With no committed destination, including the warehouse fork, E
        // leaves the choice and the camera to the player.
        const FSceneTipUT T=SceneTip();
        if(bRoute && RouteGoal.IsNearlyZero()) return;
        if(!T.Text.IsEmpty() || (bRoute && !RouteGoal.IsNearlyZero()))
        {
            const FVector Point=T.Text.IsEmpty()?RouteGoal:T.At;
            const double Distance=FVector::Dist2D(Point,Hero.P);
            if(T.Aim && Distance>112)
            {
                const FVector2D Angles=Facing(Point);
                Hero.Yaw=Angles.X;
                Hero.Pitch=FMath::Clamp(float(Angles.Y),-48.f,34.f);
            }
            else if(Distance>160)
            {
                Hero.Yaw=(Point-Hero.P).Rotation().Yaw;
                Hero.Pitch=bRiverScene?-16.f:-11.f;
            }
            return;
        }
    }
    Hero.Yaw=0;
    Hero.Pitch=bRiverScene?-16.f:LevelNo==4?-10.f:-3.5f;
}

bool AUndertow::PulseHit(FVector Center,float Radius) const
{
    const FVector To=Center-Eye();
    const double Along=To|Gaze();
    return Along>0 && Along<4400 && (To-Gaze()*Along).SizeSquared()<FMath::Square(Radius);
}

FVector AUndertow::Target() const
{
    // Pitch controls throw distance; the arc shows the exact projected hit.
    const float Reach=FMath::Clamp(415.f+8.2f*(Hero.Pitch+16.f),190.f,520.f);
    const FVector D=FRotator(0,Hero.Yaw,0).Vector();
    FVector P=Hero.P+D*Reach;
    if(D.X>.45 && Hero.P.X<-580) P.X=FMath::Min(P.X,-462.);
    P.X=FMath::Min(570.,P.X);
    return P;
}

void AUndertow::OpenDoor()
{
    if(bCleared) return;
    bCleared=true;
    Play(TEXT("gate"));
    Burst(ExitPoint+FVector(0,0,140),IceBlue,52,400);
    ToastLeft=0;
}

void AUndertow::Tutorial(const FTimeKeys&)
{
    if(bCleared || !Hero.Fire) return;
    const int32 Index=Calibrated;
    if(!PulseHit(Calibrators[Index],108)) return;
    Hero.Aim=Calibrators[Index];
    if(bReverse!=(Index==1))
    {
        if(ToastLeft<=0) Notice(Index==1?TEXT("按 F 逆行，让电路回到断线前"):TEXT("按 F 切回正行，接通橙色继电器"));
        return;
    }
    HitFlash=.18f;
    Burst(Hero.Aim,Index?IceBlue:AmberUT,36,370);
    ++Calibrated;
    if(Calibrated==2) OpenDoor();
    else
    {
        Play(TEXT("gate"),.51f);
        Broadcast(3);
    }
}

void AUndertow::RecordPose()
{
    const bool Wings=LevelNo==5 && Finale.Act==1;
    if(LevelNo==4 || Wings)
    {
        // Both encounters use the same recording. Idle frames neither
        // outlive the first contact nor stretch the return journey.
        // Capture the actual crossing, preserving detours and shield changes.
        // Standing still to look around never consumes the recording.
        auto& G=GatePractice;
        if(G.Contacts==2) return;
        const int32 Side=Hero.P.Y>0?1:0;
        const FVector Contact=Wings?Pads[Side]:G.At(Side);
        const bool OnContact=Hero.Guard && (Wings?PadAt(Hero.P)==Side:FVector::Dist2D(Hero.P,Contact)<=G.Radius);
        if(!G.Contacts)
        {
            if(!OnContact) return;
            G.First=Side; G.Contacts=1;
            History.Reset(); Play(TEXT("cast"),.7f);
            Burst(Contact+FVector(0,0,15),AmberUT,27,285);
        }
        else if(OnContact && Side!=G.First)
        {
            G.Contacts=2;
            Play(TEXT("gate"),.5f);
            Burst(Contact+FVector(0,0,15),IceBlue,27,285);
        }
        else if(!History.IsEmpty() && History.Last().P.Equals(Hero.P,1) &&
            History.Last().Guard==Hero.Guard) return;
        if(Wings && OnContact) Charged[Side]=FFinaleUT::Hold;
        if(History.Num()>=LifeFrames)
        {
            // Keep both ends on long exploratory recordings. Playback can
            // skip alternate steps of a detour but never the starting stance.
            for(int32 I=1;I<LifeFrames/2;++I) History[I]=History[2*I];
            History.SetNum(LifeFrames/2,EAllowShrinking::No);
        }
        History.Add(Hero);
        return;
    }
    auto Tally=[&](const FTimePose& Pose,int32 Delta)
    {
        if(Pose.Fire && Pose.OnTarget) RecordedPulses+=Delta;

    };
    if(History.Num()>=LifeFrames)
    {
        Tally(History[0],-1);
        History.RemoveAt(0,1,EAllowShrinking::No);
    }
    Tally(Hero,1);
    History.Add(Hero);
}

void AUndertow::EchoLock(const FTimeKeys& K)
{
    if(bCleared)
    {
        if(Hero.P.X<795) Hero.P.Y=FMath::Clamp(Hero.P.Y,-272.,272.);
        Hero.P.X=FMath::Max(Hero.P.X,715.);
        return;
    }
    auto& G=GatePractice;
    if(!bDoorOpen || DoorLift<.4f || FMath::Abs(Hero.P.Y)>272)
        Hero.P.X=FMath::Min(612.,Hero.P.X);
    if(!bReverse)
    {
        RecordPose();
        if(!K.Flip || G.Contacts<2 || History.Num()<2) return;
        Echo=History.Last(); Echo.Moving=false;
        Hero.Guard=false; bEcho=true;
        const FVector Back=(Echo.P-Warden).GetSafeNormal2D();
        const FVector Across=FVector(-Back.Y,Back.X,0)*(G.First?-1:1);
        Hero.P=Echo.P+Back*335+Across*337;
        DashLeft=DashCool=0;
        Invert(); Hero.Yaw=(Warden-Hero.P).Rotation().Yaw; Hero.Pitch=-17;
        GateWave=G.PulseTime;
        FirstRadio(12);
        Play(TEXT("trace"),.47f);
        ToastLeft=0;
        UE_LOG(LogTemp,Display,TEXT("UT_GATE contacts recorded first=%d samples=%d"),G.First,History.Num());
    }
    if(bEcho && !bGateBlocked)
    {
        // The first contact absorbs its pulse. The second is on the far
        // side of the shutter, so one stationary shield cannot open both.
        if(G.Catches==1 && History.Num()>1)
        {
            History.Pop(EAllowShrinking::No);
            Echo=History.Last();
            if(Echo.Fire) EchoBeam=.1f;
            if(History.Num()==1) Echo.Moving=false;
        }
        if(GateWave>G.PulseTime && GateWave-DT<=G.PulseTime)
            Play(TEXT("trace"),.55f);
        if((GateWave-=DT)>0) return;
        if(!Protected())
        {
            // The contact retains the final recorded frame. Retrying one
            // pulse does not consume the successful catch or the path.
            ++G.Misses;
            GateWave=G.PulseTime;
            Burst(Hero.P+FVector(0,0,44),DangerUT,22,286);
            Play(TEXT("trace"),.46f);
            UE_LOG(LogTemp,Display,TEXT("UT_GATE outside cover, recording retained catches=%d"),G.Catches);
            return;
        }
        ++G.Catches;
        BlockFX=.56f; Shake=.14f;
        Burst(Echo.P+(Warden-Echo.P).GetSafeNormal2D()*104+FVector(0,0,104),AmberUT,52,490);
        Play(TEXT("block")); DashCool=0;
        if(G.Catches==1)
        {
            GateWave=FMath::Max(G.PulseTime,(History.Num()-1)*DT+.32f);
            if(GateWave<=G.PulseTime) Play(TEXT("trace"),.55f);
            return;
        }
        bDoorOpen=bGateBlocked=true;
        Hero.Yaw=(ExitPoint-Hero.P).Rotation().Yaw; Hero.Pitch=-9;
        Play(TEXT("gate"),.62f);
        UE_LOG(LogTemp,Display,TEXT("UT_GATE two shield catches, missed=%d"),G.Misses);
    }
    if(bGateBlocked && BlockFX<=0) bEcho=false;
    DoorLift=FMath::Clamp(DoorLift+(bDoorOpen?3.4f:-7.f)*DT,0.f,1.f);
    if(Hero.P.X>=712)
    {
        DoorLift=1;
        bEcho=false; History.Reset(); OpenDoor();
    }
}

// The same enamel shield and one/two bars identify both sets of contacts.
void AUndertow::ShieldInlay(FVector Centre,int32 Side,uint32 Hue)
{
    for(int T:{-1,1})
    {
        const FVector A=Centre+FVector(80,0,0), B=A+FVector(0,T*74,0);
        const FVector C=B-FVector(83,0,0), D=Centre-FVector(89,0,0);
        Bar(A,B,9,Hue,1.2f);
        Bar(B,C,9,Hue,1.2f);
        Bar(C,D,9,Hue,1.2f);
    }
    for(int I=0;I<=Side;++I)
        Box(Centre+FVector(13,I*26-Side*13,0),FVector(65,10,4),Hue,FRotator::ZeroRotator,1.64f);
}

void AUndertow::DrawObjectives()
{
    const FVector Up(0,0,1);
    const bool Activated=bCleared || (LevelNo==4 && bDoorOpen);
    const uint32 GateColor=Activated?IceBlue:0x486373;
    for(int32 I=0;I<3;++I)
    {
        const FVector A(1000+I*107,0,3);
        for(int32 Side:{-1,1}) Bar(A,A+FVector(-49,73*Side,0),9,GateColor,bCleared?1.9f:.3f);
        const float Angle=(bCleared?FlowTime*1.7f:0.f)+I*PI*2/3;
        for(int32 J=0;J<11;++J)
        {
            const float B=Angle+J*.14f;
            Box(FVector(1440,141*FMath::Cos(B),211+141*FMath::Sin(B)),FVector(10,14,21),
                GateColor,FRotator(0,0,-FMath::RadiansToDegrees(B)),bCleared?3.f:.2f);
        }
    }
    if(!Activated) for(int32 S:{-1,1})
        Bar(FVector(1432,64*S,151),FVector(1432,-64*S,279),10,0xD04832,1.7f);
    if(LevelNo==1)
    {
        // The cable trays physically connect the relays to the lock.
        for(int I=0;I<2;++I)
        {
            int S=I?1:-1;
            uint32 Hue=I<Calibrated?0x73FEC3:I?IceBlue:AmberUT;
            FVector Points[]={FVector(420,460*S,8),FVector(643,460*S,8),FVector(643,207*S,8),FVector(1454,207*S,8),FVector(1454,207*S,390)};
            for(int J=0;J<4;++J)
            {
                Bar(Points[J],Points[J+1],21,0x192132);
                for(int T=0;T<9;++T)
                {
                    const float A=(T+.5f)/9;
                    float G=I<Calibrated?2.1f:.3f;
                    Box(FMath::Lerp(Points[J],Points[J+1],A)+FVector(-9,0,10),FVector(8,12,7),Hue,FRotator::ZeroRotator,G);
                }
            }
        }
        if(!bCleared)
        {
            for(int32 Side:{-1,1}) Bar(FVector(164,Side*1160,8),FVector(164,Side*12,8),6,AmberUT,2);
            for(int32 I=-7;I<=7;++I)
                Box(FVector(164,I*155,35),FVector(5,85,3),AmberUT,FRotator::ZeroRotator,1.8f);
        }
        for(int32 I=0;I<2;++I)
        {
            const FVector C=Calibrators[I]-Up*FMath::SmoothStep(0.f,.78f,FlashAge)*332;
            const bool PendingNode=I==Calibrated;
            const uint32 Hue=I<Calibrated?0x69FCD1:I?IceBlue:AmberUT;
            const float Gain=PendingNode?2.f:.38f;
            const FRotator Face(90,0,0);
            Drum(C-Up*162,132,24,0x192F3F);
            Drum(C-Up*148,118,6,Hue,FRotator::ZeroRotator,Gain);
            Drum(C-Up*105,31,92,0x1D3241);
            Drum(C,118,43,0x22343C,Face);
            Drum(C-FVector(23,0,0),104,5,Hue,Face,Gain);
            Drum(C-FVector(27,0,0),94,9,0x071923,Face);
            for(int32 J=0;J<24;++J)
            {
                const float A=J*PI/12+FlowTime*.42f;
                Box(C+FVector(-34,80*FMath::Cos(A),80*FMath::Sin(A)),FVector(4,14,6),Hue,
                    FRotator(0,0,-FMath::RadiansToDegrees(A)),Gain);
            }
            if(I>=Calibrated)
            {
                Drum(C-FVector(33,0,0),55,9,0x456271,Face);
                Drum(C-FVector(39,0,0),42,8,Hue,Face,Gain);
                for(int32 Side:{-1,1}) Bar(C+FVector(-48,I?-14:14,0),C+FVector(-48,I?11:-11,Side*22),7,0x142636);
            }
            else
            {
                Bar(C+FVector(-42,-39,0),C+FVector(-42,-9,-28),11,Hue,2);
                Bar(C+FVector(-42,-9,-28),C+FVector(-42,41,29),11,Hue,2);
            }
        }
    }
    if(LevelNo==4)
    {
        const auto& G=GatePractice;
        const uint32 Hue=bDoorOpen||bCleared?IceBlue:AmberUT;
        const auto Flat=FRotator::ZeroRotator;
        // The two induction contacts share a short copper rail across the
        // room. Independent bus bars run from each contact to its own latch.
        Box(FVector(-540,0,2),FVector(86,592,4),0x142733);
        for(int T:{-1,1}) Box(FVector(-540+T*29,0,5),FVector(6,585,4),0xD08948);
        for(int Side=0;Side<2;++Side)
        {
            const int S=Side?1:-1;
            const FVector Pad=G.At(Side);
            const bool Recorded=G.Contacts==2 || (G.Contacts==1 && G.First==Side);
            const bool Latched=G.Catches==2 || (G.Catches==1 && G.First!=Side);
            const bool Incoming=bEcho && !bGateBlocked && Side==(G.Catches?G.First:1-G.First);
            const uint32 Light=Latched?IceBlue:Incoming?DangerUT:AmberUT;
            const float Glow=Latched?2.3f:Incoming?2.1f:Recorded?1.22f:.38f;
            Box(FVector(138,S*430,2),FVector(940,54,4),0x162833);
            for(int T:{-1,1})
            {
                Box(FVector(140,S*430+T*20,5),FVector(932,4,4),0x996437);
            }
            for(int I=0;I<15;++I)
            {
                const FVector A(-294+61*I,S*430,6);
                const float Current=FMath::Frac(30+WorldTick*1.45f+(Incoming?1:-1)*I*.067f);
                // A small, fixed set of levels shares render batches.
                const float Brightness=Current>.86f?1.25f:Current>.67f?.82f:Current>.44f?.55f:.32f;
                Box(A,FVector(42,13,3),Light,Flat,Glow*Brightness);
            }
            const FRotator Face(90,0,0);
            const FVector Lock(592,S*434,201);
            Drum(Lock,84,51,0x0B1D2C,Face);
            Drum(Lock-FVector(27,0,0),71,7,Light,Face,Glow);
            Drum(Lock-FVector(32,0,0),58,8,0x132633,Face);
            for(int I=0;I<=Side;++I)
                Box(Lock+FVector(-42,I*28-Side*14,0),FVector(9,12,61),Light,Flat,Glow);
            // Each plate has a shield-shaped brass inlay. A captured
            // stance lights its inner ring and energises one wall coil.
            Drum(Pad+Up*4,209,8,0x0A1A26);
            Ring(Pad+Up*10,G.Radius,12,Latched?IceBlue:AmberUT,Latched?1.5f:Recorded?.6f:2.15f);
            Ring(Pad+Up*11,163,8,Recorded?IceBlue:0xB57B45,Recorded?2.3f:.22f);
            ShieldInlay(Pad+Up*12,Side,Recorded?IceBlue:AmberUT);
        }
        for(int I=0;I<12;++I)
        {
            const float A=FMath::Frac(30+WorldTick*1.28f+((G.First==0)!=bReverse?-1:1)*I*.084f);
            const float Power=G.Contacts==0?.24f:G.Contacts==2 && !bReverse?1.8f:
                A>.84f?2.5f:A>.65f?1.48f:A>.4f?.91f:.4f;
            Box(FVector(-540,-227+I*41,7),FVector(26,25,4),G.Contacts==2?IceBlue:AmberUT,Flat,Power);
        }
        // Draw the actual remaining tape, not a straight preset path.
        // The dotted trail changes sides as the recorded operator turns.
        if(!bGateBlocked)
        {
            FVector Previous(1.e5,0,0);
            for(const auto& Pose:History)
            {
                const FVector Mark=bReverse?G.Cover(Pose.P):Pose.P;
                if(FVector::Dist2D(Mark,Previous)<36) continue;
                Previous=Mark;
                Box(Mark+Up*20,FVector(13,13,4),bReverse?IceBlue:AmberUT,FRotator(0,45,0),Pose.Guard?2.15f:.55f);
            }
        }
        if(bEcho && !bGateBlocked && History.Num())
        {
            const FVector Spot=G.Cover(Echo.P);
            Ring(Spot+Up*18,167,9,IceBlue,2,40);
            if(Protected()) Ring(Spot+Up*19,144,6,AmberUT,2.2f,40,.68f,WorldTick*2);
            if(GateWave<G.PulseTime)
            {
                // Pulses converge on the true recorded stance at each
                // contact, so the far wave starts before the echo arrives.
                const FVector Impact=G.Catches==0?History.Last().P:History[0].P;
                const float Centre=(Impact-Warden).Rotation().Yaw;
                const double Travel=FVector::Dist2D(Impact,Warden)-104;
                const double Radius=Travel*FMath::Clamp(1.f-GateWave/G.PulseTime,0.f,1.f);
                for(int I=0;I<28;++I)
                {
                    const FVector A=Warden+FRotator(0,Centre-42+I*3,0).Vector()*Radius;
                    const FVector B=Warden+FRotator(0,Centre-39+I*3,0).Vector()*Radius;
                    Bar(A+Up*38,B+Up*38,15,DangerUT,2.4f);
                    Bar(A+Up*96,B+Up*96,4,AmberUT,1.8f);
                }
            }
        }
        for(int32 S:{-1,1})
        {
            Box(FVector(700,945*S,329),FVector(64,1210,665),0x1E3843);
            Box(FVector(700,342*S,340),FVector(123,70,680),0x091A24);
            Box(FVector(636,334*S,320),FVector(9,17,610),Hue,FRotator::ZeroRotator,2);
            for(int32 J=0;J<10;++J)
                Box(FVector(660,(410+121*J)*S,324),FVector(18,37,649),0x44606A);
        }
        for(int32 J=0;J<8;++J)
        {
            const FVector C(700,0,37+74*J+DoorLift*556);
            Box(C,FVector(35,614,72),J%2?0x294453:0x254353);
            Box(C-FVector(19,0,32),FVector(6,614,6),Hue,FRotator::ZeroRotator,1.3f);
            for(int32 S:{-1,1}) Box(C+FVector(-20,S*228,0),FVector(8,68,34),0x10212A);
        }
        Box(FVector(700,0,643),FVector(142,768,118),0x162937);
    }
}

bool AUndertow::Threat() const
{
    for(const auto& U:Sentries)
        if(U.Wind>0 && FVector::Dist2D(U.Lock,Hero.P)<205) return true;
    for(const auto& M:Marks)
        if(FVector::Dist2D(M.P,Hero.P)<204) return true;
    return false;
}
