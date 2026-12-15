void AUndertow::RetryFinale()
{
    // Never make a player repeat a solved act after losing a later one.
    const int32 SavedAct=Finale.Act;
    Stage(5);
    if(SavedAct==0) return;
    Finale.Act=FMath::Min(4,SavedAct);
    bActive=Finale.Act>1;
    if(bActive)
    {
        Armor[0]=Armor[1]=0;
        Play(TEXT("helix"),.59f,true);
    }
    ResetLook();
    if(Finale.Act==2) Hero.Pitch=-15;
}

void AUndertow::HallStep(float Dt,const FTimeKeys& K)
{
    auto& F=Finale;
    // The brief survey shows the result of the last action and the next
    // physical link. Nothing can hurt the player while the lens is away.
    if(F.Survey>0)
    {
        F.Survey=K.Start?0.f:FMath::Max(0.f,F.Survey-Dt);
        F.Flash=FMath::Max(0.f,F.Flash-Dt);
        return;
    }
    const float Prev=F.Time;
    F.Time+=Dt;
    F.Flash=FMath::Max(0.f,F.Flash-Dt);
    F.Strain=FMath::Max(0.f,F.Strain-Dt);
    auto StartAct=[&](int32 ActId)
    {
        F.Act=ActId;
        F.Time=F.Charge=F.Bloom=F.Rest=0;
        F.Survey=ActId<5 && !bDuet?FFinaleUT::Reveal:0;
        if(ActId<5)
        {
            const int32 RadioByAct[]={0,14,16,17,18};
            FirstRadio(RadioByAct[ActId]);
            SaveShift();
        }
        F.Flash=.65f;
        Hero.Guard=Hero.Focus=Hero.Moving=Hero.Braced=false;
        ZoomIn=DashCool=DashLeft=PlayerBeam=RewindDelay=Cool=0;
        Waves.Reset(); Marks.Reset(); BeginRecording();
        Health=100;
        const FVector2D ActLook=Facing(ActId==4?F.Heart(false):LensPoint);
        Hero.Yaw=ActLook.X; Hero.Pitch=ActLook.Y;
        if(ActId==1) Hero.Pitch=-15;
        if(ActId==2)
        {
            Hero.Yaw=(F.Well(0)-Hero.P).Rotation().Yaw;
            Hero.Pitch=-18;
        }
        if(ActId==3)
        {
            const auto PetalView=Facing(F.Halo(F.Index()));
            Hero.Yaw=PetalView.X; Hero.Pitch=PetalView.Y;
        }
        Invulnerable=1;
        if(ActId>1 && ActId<5)
        {
            Play(TEXT("rift"),.77f); Shake=.29f;
            Burst(LensPoint,IceBlue,61,630);
        }
        UE_LOG(LogTemp,Display,TEXT("UNDERTOW WARDEN act=%d time=%.2f blocks=%d"),ActId,StageTime,Blocks);
    };
    if(F.Act==0)
    {
        if(Prev==0)
        {
            Play(TEXT("wake"),.86f);
            if(Score) Score->SetVolumeMultiplier(.12f);
        }
        if(Prev<3.11f && F.Time>=3.11f)
        {
            Shake=.3f; F.Flash=.55f;
            Burst(LensPoint,AmberUT,82,560);
        }
        if(F.Time>FFinaleUT::Arrival || K.Start)
        {
            StartAct(1);
            if(Score) Score->SetVolumeMultiplier(.56f);

        }
        return;
    }
    if(F.Act==5)
    {
        if(Prev<1.3f && F.Time>=1.3f)
        {
            F.Flash=.73f; Shake=.56f;
            Burst(LensPoint,AmberUT,173,985);
            Burst(LensPoint,IceBlue,127,780);
            Play(TEXT("end"),.93f);
        }
        if(F.Time>=FFinaleUT::Collapse)
        {
            bWin=true;
            if(!bDuet) Broadcast(10);
            UE_LOG(LogTemp,Display,TEXT("UNDERTOW WIN health=%d blocks=%d falls=%d cycles=%d elapsed=%.1f stage=%.1f"),Health,Blocks,Falls,Cycles,Elapsed,StageTime);
        }
        return;
    }

    const bool Pincer=F.Act==4;
    if(F.Act==1 || Pincer)
    {
        const int32 GoldSide=F.CoreSide()?1:0;
        const int32 On=PadAt(Hero.P);
        const FVector TargetPoint=Pincer?F.Heart(bReverse):LensPoint;
        if(Hero.Fire && PulseHit(TargetPoint,Pincer?127:178))
        {
            Hero.Aim=TargetPoint;
            Hero.OnTarget=!Pincer || On==(bReverse?1-GoldSide:GoldSide);
            if(Pincer && Hero.OnTarget && !bReverse)
            {
                HitFlash=.12f;
                Burst(TargetPoint,AmberUT,7,190);
            }
        }
        if(!bReverse)
        {
            RecordPose();
            if(Pincer && !F.Warned && RecordedPulses>=9-F.Hits%9)
            {
                F.Warned=true; Play(TEXT("gate"),.61f);
                Burst(F.Heart(false),AmberUT,21,260);
            }
            if(!K.Flip) return;
            if((Pincer && (RecordedPulses<9-F.Hits%9 || On!=1-GoldSide)) ||
                (!Pincer && GatePractice.Contacts<2))
            {
                // F before the second contact acts as a request for help.
                TipRecall=2.75f;
                Play(TEXT("block"),.26f);
                return;
            }
            if(!Pincer) FirstRadio(15);
            bEcho=bActive=bReverse=true;
            RewindDelay=.68f; Echo=History.Last(); Cool=0;
            if(!Pincer)
                Hero.P=(Echo.P+(Echo.P-Warden).GetSafeNormal2D()*183).GetClampedToMaxSize(1395);
            Hero.Guard=false;
            const auto StartAim=Facing(Pincer?F.Heart(true):LensPoint);
            Hero.Yaw=StartAim.X; Hero.Pitch=StartAim.Y;
            ++Cycles; Play(TEXT("invert")); FlipFX=.69f;
            NextWave=.04f;
            ToastLeft=0;
            UE_LOG(LogTemp,Display,TEXT("UNDERTOW REVERSE frames=%d holds=%d,%d pulses=%d"),History.Num(),Charged[0],Charged[1],RecordedPulses);
            return;
        }
        if(RewindDelay>0) { RewindDelay-=Dt; return; }
        // At a powered contact the echo braces until the matching wing
        // breaks. Between contacts every movement comes from the tape.
        const int32 Braced=!Pincer && Echo.Guard?PadAt(Echo.P):-1;
        if(Braced>=0 && Armor[Braced]>0)
        {
            Echo.Moving=false;
            if(!Protected()) F.Rest+=Dt;
            else F.Rest=0;
        }
        else if(History.Num())
        {
            Echo=History.Pop(EAllowShrinking::No);
            if(Echo.Fire) EchoBeam=.11f;
        }
        else
        {
            BeginRecording(); Waves.Reset(); Marks.Reset();
            F.Warned=false; F.Strain=0;
            if(Pincer) Notice(TEXT("双核同步进度已保留"),1.35f);
            Play(TEXT("invert")); FlipFX=.58f;
            ResetLook();
            return;
        }
        if(Pincer)
        {
            // Solo has a short grace interval after each live pulse.
            // Duet requires holding the second beam ON the replay frame.
            if(Hero.Fire && Hero.OnTarget) F.Strain=.72f;
            const bool Joined=K.Fire && On==1-GoldSide && PulseHit(TargetPoint,127);
            if(Echo.Fire && Echo.OnTarget && (Joined || (!bDuet && F.Strain>0)))
            {
                ++F.Hits; Core=18-F.Hits;
                HitFlash=.17f; F.Flash=.14f; CoreFX=.12f;
                Burst(TargetPoint,IceBlue,11);
                Burst(Echo.Aim,AmberUT,11);
                if(F.Hits==9)
                {
                    BeginRecording(); F.Warned=false; F.Strain=0;
                    ResetLook();
                    Shake=.21f; FlipFX=.59f;
                    Play(TEXT("rift"),.59f);
                    if(!bDuet) Broadcast(11);
                    Burst(Pads[1]+FVector(0,0,34),AmberUT,39,320);
                }
                if(!Core)
                {
                    const int32 RemainingHP=Health;
                    StartAct(5);
                    Health=RemainingHP;
                    F.Flash=.39f;
                    if(Score) Score->SetVolumeMultiplier(.05f);
                    Play(TEXT("fracture"),.91f);
                }
            }
            return;
        }
        const int32 Open=Echo.Guard?PadAt(Echo.P):-1;
        if(Hero.Fire && Hero.OnTarget && Open>=0 && Armor[Open]>0 && Protected())
        {
            --Armor[Open];
            HitFlash=.14f; CoreFX=.12f;
            Burst(LensPoint,IceBlue,8);
            if(!Armor[Open])
            {
                F.LostWingAt[Open]=WorldTick;
                Play(TEXT("gate")); Shake=.2f;
                Burst(Warden+FVector(-100,Open?240:-240,260),AmberUT,52,550);
                if(Broken())
                {
                    StartAct(2);
                    Play(TEXT("helix"),.56f,true);
                    Hero.Pitch=-15;

                    return;
                }
                Play(TEXT("block"),.55f);
                // Give the player time to move to the second cover.
                NextWave=2.35f;
            }
        }
        if((NextWave-=Dt)<=0)
        {
            NextWave=2.2f;
            Waves.Add(FWaveFront{382,false}); Play(TEXT("slam"),.57f);
        }
    }
    else if(F.Act==2)
    {
        // Only the locked strike detaches the copper plate. Once locked
        // the lightning tracks that exact spot, not the escaping player.
        if(Marks.IsEmpty())
        {
            const bool Aligned=FVector::Dist2D(Hero.P,F.Well(F.Fault))<212;
            if(Aligned)
            {
                if(F.Charge<=0) Play(TEXT("cast"),.58f);
                F.Charge+=Dt;
                if(F.Charge>=FFinaleUT::Windup)
                {
                    Marks.Add(FWarning{Hero.P,0});
                    Play(TEXT("trace"),.87f);
                    F.Charge=0; DashCool=0;
                }
            }
            else F.Charge=0;
        }
    }
    else if(F.Act==3)
    {
        if(K.Flip) Invert();
        F.Bloom+=Dt;
        const FVector Tip=F.Halo(F.Index());
        if(F.Bloom>=FFinaleUT::BloomTime && F.Bloom-Dt<FFinaleUT::BloomTime)
        {
            Play(TEXT("cast"),.76f);
            Burst(Tip,F.Cold()?IceBlue:AmberUT,14,250);
        }
        if(Hero.Fire && PulseHit(Tip,114))
        {
            Hero.Aim=Tip;
            if(F.Cold()==bReverse && F.Bloom>=FFinaleUT::BloomTime)
            {
                ++F.Hits;
                HitFlash=.14f;
                Burst(Tip,F.Cold()?IceBlue:AmberUT,9);
                if(F.Hits>=6)
                {
                    Burst(Tip,F.Cold()?IceBlue:AmberUT,54,550);
                    Play(TEXT("slam"),.66f);
                    F.Hits=0; F.Bloom=0;
                    ++F.Petal;
                    F.Flash=.25f;
                    if(F.Petal==FFinaleUT::PetalCount)
                    {
                        StartAct(4);

                        return;
                    }
                    Waves.Add(FWaveFront{150,false});
                }
            }
            else if(F.Cold()!=bReverse)
                Burst(Tip,F.Cold()?IceBlue:AmberUT,6,144);
        }
    }
    for(int32 I=Waves.Num()-1;I>=0;--I)
    {
        auto& W=Waves[I];
        W.R+=Dt*(F.Act==3?635:740);
        if(!W.Hit && FMath::Abs(W.R-FVector::Dist2D(Warden,Hero.P))<40)
        { W.Hit=true; Damage(F.Act==3?12:18); }
        if(W.R>2140) Waves.RemoveAtSwap(I);
    }
    for(int32 I=Marks.Num()-1;I>=0;--I)
    {
        auto& M=Marks[I];
        if((M.Age+=Dt)<=1.04f) continue;
        const bool FaultStrike=F.Act==2;
        if(FVector::Dist2D(Hero.P,M.P)<204) Damage(24);
        F.FaultPoint=M.P;
        Burst(M.P,DangerUT,46,515);
        Play(TEXT("slam"),.78f);
        Marks.RemoveAtSwap(I);
        if(FaultStrike)
        {
            Shake=.28f; F.Flash=.46f;
            Burst(F.Well(F.Fault),IceBlue,68,720);
            if(++F.Fault==FFinaleUT::FaultCount && !bDead)
            {
                StartAct(3);

                return;
            }
        }
    }
}

void AUndertow::FinaleCamera(FMinimalViewInfo& View) const
{
    const auto& F=Finale;
    auto& PP=View.PostProcessSettings;
    // Keep the optical axis intact during interaction. Blend the handoff
    // into shoulder view instead of taking control away mid-encounter.
    if(F.Act==0)
    {
        const float T=F.Time;
        const float Blend=FMath::SmoothStep(2.8f,FFinaleUT::Arrival,T);
        const float Arc=.91f*FMath::SmoothStep(0.f,3.8f,T);
        const FVector Start=LensPoint+FVector(-615-90*T,-873+1033*Arc,199-62*T);
        const FVector Aim=LensPoint+FVector(0,0,36+50*FMath::Cos(T));
        View.Location=FMath::Lerp(Start,View.Location,Blend);
        View.Rotation=FQuat::Slerp((Aim-Start).Rotation().Quaternion(),View.Rotation.Quaternion(),Blend).Rotator();
        View.FOV=FMath::Lerp(57.f+T*3,View.FOV,Blend);
    }
    if(F.Survey>0)
    {
        const float S=1-F.Survey/FFinaleUT::Reveal;
        const float MixIn=FMath::SmoothStep(.44f,1.f,S);
        const FVector From=F.Act==3?FVector(-640,-496+359*S,592):
            F.Act==2?FVector(-1390,-474+534*S,1170):FVector(-1440,-197+333*S,887);
        const FVector Focus=F.Act==3?F.Halo(F.Index()):F.Act==2?
            FMath::Lerp(FVector(-230,15,56),F.Well(0),.61):FVector(-45,0,134);
        View.Location=FMath::Lerp(From,View.Location,MixIn);
        View.Rotation=FQuat::Slerp((Focus-From).Rotation().Quaternion(),View.Rotation.Quaternion(),MixIn).Rotator();
        View.FOV=FMath::Lerp(F.Act==3?61.f:F.Act==2?77.f:88.f,View.FOV,MixIn);
    }
    if(F.Act==5)
    {
        const float T=F.Time;
        const float Pull=FMath::SmoothStep(1.1f,FFinaleUT::Collapse,T);
        View.Location=FVector(-416-799*Pull,475-T*160,218+276*Pull);
        View.Rotation=(LensPoint-View.Location-FVector(0,0,168*Pull)).Rotation();
        View.FOV=55+24*Pull;
        if(!bPausedUT && F.Flash>0) View.Location+=FMath::VRand()*F.Flash*12;
    }
    if(!F.Cinema())
    {
        View.FOV+=F.Flash*8;
        if(BlockFX>0 && !bPausedUT) View.Location-=Gaze()*BlockFX*38;
    }
    const float Whiteout=F.Flash*(F.Act==5?2.f:.26f);
    PP.AutoExposureBias+=Whiteout;
    PP.BloomIntensity+=F.Flash*.75f;
    PP.SceneFringeIntensity+=F.Flash*3.8f;
    if(F.Act==2) PP.SceneColorTint=FLinearColor(1.18f,.903f,.744f);
    if(F.Act==5) PP.SceneColorTint=FLinearColor(.83f,1.f,1.13f);
}

FTimeKeys AUndertow::PilotFinale()
{
    FTimeKeys K;
    auto Aim=[&](FVector Point)
    {
        const FVector2D Goal=Facing(Point);
        const float Y=FRotator::NormalizeAxis(Goal.X-Hero.Yaw);
        K.Look=FVector2D(Y,Goal.Y-Hero.Pitch).GetClampedToMaxSize(1.7);
        return FMath::Abs(Y)<2 && FMath::Abs(Goal.Y-Hero.Pitch)<2;
    };
    auto Go=[&](FVector Point)
    {
        if(FVector::Dist2D(Hero.P,Point)<18) return true;
        K.Axis=FRotator(0,Hero.Yaw+K.Look.X,0).UnrotateVector((Point-Hero.P).GetSafeNormal2D());
        return false;
    };
    const auto& F=Finale;
    if(F.Survey>0) return K;
    if(F.Act==1)
    {
        Aim(LensPoint);
        if(!bReverse)
        {
            const int32 Index=GatePractice.Contacts?1-GatePractice.First:0;
            if(GatePractice.Contacts==2) K.Flip=true;
            else
            {
                Go(Pads[Index]);
                K.Guard=GatePractice.Contacts>0 || FVector::Dist2D(Hero.P,Pads[Index])<68;
            }
        }
        else
        {
            K.Fire=true;
            if(bEcho) Go(Echo.P+(Echo.P-Warden).GetSafeNormal2D()*180);
        }
    }
    if(F.Act==2)
    {
        // Keep both the target plate and approaching strike in view.
        const bool Locked=!Marks.IsEmpty();
        const bool BreakAway=Locked && Marks[0].Age>.29f;
        const FVector Destination=F.Well(F.Fault);
        const FVector Exit=F.Fault<FFinaleUT::FaultCount-1?F.Well(F.Fault+1):FVector(-990,0,0);
        Aim(FMath::Lerp(Destination,Exit,BreakAway?.86f:.15f)+FVector(0,0,58));
        if(BreakAway)
        {
            Go(Exit);
            K.Dash=DashCool<=0;
        }
        else Go(Destination);
    }
    if(F.Act==3)
    {
        K.Flip=F.Cold()!=bReverse;
        K.Fire=Aim(F.Halo(F.Index())) && F.Bloom>FFinaleUT::BloomTime;
        for(const auto& Wave:Waves)
        {
            const float Gap=FVector::Dist2D(Warden,Hero.P)-Wave.R;
            if(!Wave.Hit && Gap<103 && Gap>48)
            {
                K.Axis.Y=Hero.P.Y<0?1:-1;
                K.Dash=true;
            }
        }
    }
    if(F.Act==4)
    {
        const int32 Side=F.CoreSide()?1:0;
        if(!bReverse)
        {
            if(RecordedPulses<9-F.Hits%9)
            {
                const bool Aligned=Aim(F.Heart(false));
                K.Fire=Go(Pads[Side]) && Aligned;
            }
            else
            {
                Aim(F.Heart(true));
                K.Flip=Go(Pads[1-Side]);
            }
        }
        else { Aim(F.Heart(true)); K.Fire=true; }
    }
    return K;
}
