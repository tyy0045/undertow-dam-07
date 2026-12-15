// Record selected intervals at fixed 30fps. No time retiming, scripted
// outcomes or poses: the same test path drives the live campaign.
void AUndertow::CaptureReel()
{
    if(bDuet || bWin || Transition>0) return;
    auto In=[](float T,float A,float B){return T>=A && T<B;};
    int32 Clip=0;
    if(bTitle && WorldTick>.17f) Clip=1;
    else if(bOpening && In(OpenTime,.4f,3.62f)) Clip=2;
    else if(BridgeFilm>0 && In(BridgeFilm,2.03f,4.58f)) Clip=3;
    else if(LevelNo==1 && !bRoute && TestPhase==4 && TestTime<2.24f) Clip=4;
    else if(LevelNo==2 && !bRoute && TestPhase>=10 && TestPhase<=13) Clip=5;
    else if(LevelNo==3 && bRoute && In(StageTime,14.62f,17.94f)) Clip=6;
    else if(LevelNo==4 && !bRoute && TestPhase==21 && TestTime>=.32f) Clip=7;
    else if(LevelNo==4 && !bRoute && TestPhase==23 && In(TestTime,3.56f,8.28f)) Clip=8;
    else if(LevelNo==5 && !bRoute)
    {
        if(Finale.Act==0 && In(Finale.Time,.25f,4.3f)) Clip=9;
        if(Finale.Act==1 && In(StageTime,10.25f,14.23f)) Clip=10;
        if(Finale.Act==2 && In(StageTime,21.55f,24.55f)) Clip=11;
        if(Finale.Act==3 && In(StageTime,44.f,47.22f)) Clip=12;
        if(Finale.Act==4 && In(StageTime,69.13f,71.36f)) Clip=13;
        if(Finale.Act==5 && In(Finale.Time,.44f,3.18f)) Clip=14;
    }
    if(!Clip) return;
    const FString File=FPaths::ProjectSavedDir()/TEXT("Cut")/FString::Printf(TEXT("%02d_%05d.png"),Clip,ReelFrame++);
    FScreenshotRequest::RequestScreenshot(File,false,false);
}

// Exercise failure paths in the real simulation before the end-to-end run.
bool AUndertow::CheckRules()
{
    auto Fail=[](int32 Line)
    {
        UE_LOG(LogTemp,Error,TEXT("UT_RULES failed assertion in Playtest.inl line %d"),Line);
        return false;
    };
    bTitle=false;
    bMuted=true;
    FTimeKeys K;
    LevelNo=2; bRiverScene=true;
    ResetLook();
    Hero.P=FVector(-651,0,0);
    K.Axis.X=1;
    StepGame(DT,K);
    if(Falls!=1 || Hero.P.X>=-650) return Fail(__LINE__);
    K=FTimeKeys(); K.Equip=K.Fire=true;
    StepGame(DT,K);
    for(int I=0;I<25;++I) StepGame(DT,{});
    if(Tiles.Num()!=1 || Tiles[0].Cold) return Fail(__LINE__);
    K=FTimeKeys(); K.Flip=true;
    StepGame(DT,K);
    for(int I=0;I<38;++I) StepGame(DT,{});
    K=FTimeKeys(); K.Fire=true;
    StepGame(DT,K);
    for(int I=0;I<25;++I) StepGame(DT,{});
    if(Tiles.Num()!=1 || !Tiles[0].Cold) return Fail(__LINE__);
    Hero.P=Tiles[0].P;
    for(int I=0;I<560;++I) StepGame(DT,{});
    if(!Tiles.IsEmpty() || Falls!=2) return Fail(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("UT_RULES warm/cold, thaw, recovery PASS"));
    Hero.P=FVector(-1250,0,0); K=FTimeKeys(); K.Axis.X=1; K.Dash=true;
    StepGame(DT,K);
    if(DashLeft<=0 || Hero.P.X<-1226) return Fail(__LINE__);
    DashLeft=DashCool=Invulnerable=0;
    UE_LOG(LogTemp,Display,TEXT("UT_RULES spillway dash PASS"));

    bRiverScene=false; LevelNo=5; Finale.Act=1;
    Hero.P=Pads[0]; BeginRecording(); ResetLook();
    K=FTimeKeys(); K.Flip=true;
    StepGame(DT,K);
    if(bReverse) return Fail(__LINE__);
    K=FTimeKeys(); K.Guard=true;
    for(int I=0;I<75;++I) StepGame(DT,K);
    K=FTimeKeys(); K.Flip=true;
    StepGame(DT,K);
    if(bReverse || GatePractice.Contacts!=1 || Charged[1]) return Fail(__LINE__);
    // Idling never lets one station satisfy both interlocks.
    for(int I=0;I<LifeFrames+1;++I) StepGame(DT,{});
    if(GatePractice.Contacts!=1 || History.Num()>3 || !Charged[0]) return Fail(__LINE__);
    Hero.P=Pads[1]; K=FTimeKeys(); K.Guard=true;
    StepGame(DT,K);
    K=FTimeKeys(); K.Flip=true; StepGame(DT,K);
    if(!bReverse || !Protected()) return Fail(__LINE__);
    Hero.P=FVector(-1210,0,0);
    K=FTimeKeys(); K.Fire=true; K.Center=true;
    for(int I=0;I<95;++I) StepGame(DT,K);
    if(Protected() || Armor[1]!=8 || !bReverse) return Fail(__LINE__);
    Hero.P=FEchoPracticeUT::Cover(Echo.P);
    for(int I=0;I<30;++I) StepGame(DT,K);
    if(Armor[1]>=8 || Armor[0]!=8) return Fail(__LINE__);
    BeginRecording(); Invulnerable=0;
    Damage(100);
    if(!bDead) return Fail(__LINE__);
    K=FTimeKeys(); K.Retry=true;
    StepGame(DT,K);
    if(bDead || bRiverScene || Health!=100 || !History.IsEmpty() || Armor[0]!=8) return Fail(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("UT_RULES two distinct contacts, idle, shield required, death/retry PASS"));
    LevelNo=1; Calibrated=0; Hero.P=FVector(-1300,0,0);
    Hero.Fire=true; Hero.Yaw=90;
    Tutorial({});
    if(Calibrated!=0) return Fail(__LINE__);
    const auto LookAt=Facing(Calibrators[0]);
    Hero.Yaw=LookAt.X; Hero.Pitch=LookAt.Y; bReverse=true;
    Tutorial({});
    if(Calibrated!=0) return Fail(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("UT_RULES off-axis pulse and wrong timeline rejected PASS"));
    LevelNo=4; Hero.P=FVector(611,0,0); Hero.Yaw=0;
    BeginRecording();
    K=FTimeKeys(); K.Axis.X=1;
    for(int I=0;I<18;++I) StepGame(DT,K);
    if(Hero.P.X>612 || bCleared) return Fail(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("UT_RULES sealed echo gate PASS"));
    // The leaking line on the lower floor requires a dash.
    bRoute=true; LevelNo=1; RunNode=0; Hero=FTimePose(); Hero.P=FVector(0,1000,0); Hero.Yaw=90;
    K=FTimeKeys(); K.Axis.X=1;
    for(int I=0;I<8;++I) StepGame(DT,K);
    if(RunNode!=0 || Hero.P.Y>1000) return Fail(__LINE__);
    K.Dash=true; StepGame(DT,K);
    if(RunNode!=1) return Fail(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("UT_RULES first dash required PASS"));
    DashLeft=DashCool=0;
    K=FTimeKeys(); K.Center=true;
    Hero.P=FVector(0,1390,0);
    StepGame(DT,K);
    if(SceneTip().At.X<650 || Hero.Yaw>=90 || Hero.Yaw<=0) return Fail(__LINE__);
    Hero.P=FVector(2020,2295,340); GroundZ=340; Hero.Yaw=0;
    K=FTimeKeys(); K.Axis.X=1;
    for(int I=0;I<4;++I) StepGame(DT,K);
    if(Hero.P.X>2020.01 || SceneTip().Key!=TEXT("空格")) return Fail(__LINE__);
    K.Jump=true; StepGame(DT,K); K.Jump=false;
    for(int I=0;I<55;++I) StepGame(DT,K);
    if(!bTrainingJump || Hero.P.X<2250) return Fail(__LINE__);
    K=FTimeKeys(); K.Center=true;
    RunNode=2; RunWave=1; Hero.P=FVector(0,0,680); GroundZ=680;
    Hero.Yaw=0; StepGame(DT,{}); StepGame(DT,K);
    if(!RouteGoal.Equals(Motor07::Exit) || Hero.Yaw>-80 || Hero.Yaw<-120) return Fail(__LINE__);
    BridgeFilm=4.65f; K.Start=true; StepGame(DT,K);
    if(BridgeFilm || RunWave) return Fail(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("UT_RULES stair anchor, reverse view and bridge film skip PASS"));
    LevelNo=2; bRiverScene=true; bReverse=true; K.Start=false;
    Rapids=FRapidsUT(); Rapids.LastFalls=Falls; Rapids.Thawed=Rapids.Upstairs=true;
    Rapids.Bridge=1; GroundZ=SpillUT::Gallery;
    Hero.P=FVector(4700,-445,GroundZ); Hero.Yaw=180; StepGame(DT,{});
    if(!RouteGoal.Equals(SpillUT::Hinge)) return Fail(__LINE__);
    Hero.P=FVector(925,-785,GroundZ); StepGame(DT,{}); StepGame(DT,K);
    if(!RouteGoal.Equals(SpillUT::Door) || Hero.Yaw<90 || Hero.Yaw>=180) return Fail(__LINE__);
    Hero.P=FVector(700,5,GroundZ); StepGame(DT,{});
    if(!RouteGoal.Equals(SpillUT::Door)) return Fail(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("UT_RULES physical bridge entrance, left door and E bearing PASS"));
    GroundZ=0; bRiverScene=bReverse=false; Rapids=FRapidsUT();
    LevelNo=3; Hero=FTimePose(); Hero.P=LastFoot=FVector(860,0,0); Infil=FInfiltrationUT();
    DashLeft=DashCool=0;
    RouteSpawn=FVector::ZeroVector;
    const int32 Before=Falls;
    K=FTimeKeys(); K.Crouch=true;
    for(int I=0;I<75;++I) StepGame(DT,K);
    if(Infil.Alert>0 || !Infil.Concealed || Falls!=Before) return Fail(__LINE__);
    K.Crouch=false;
    for(int I=0;I<75;++I) StepGame(DT,K);
    if(Falls!=Before+1 || !Hero.P.IsNearlyZero()) return Fail(__LINE__);
    Hero.P=FVector(1970,0,0); StepGame(DT,K);
    if(!RouteGoal.IsNearlyZero() || !RouteHint.IsEmpty()) return Fail(__LINE__);
    Hero.Yaw=44; K.Center=true; StepGame(DT,K); K.Center=false;
    if(Hero.Yaw!=44 || !SceneTip().Text.IsEmpty()) return Fail(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("UT_RULES warehouse free choice PASS"));
    GroundZ=520; Hero.P=FVector(3920,900,520); StepGame(DT,K);
    if(Falls!=Before+2 || !Hero.P.Equals(FVector(1970,0,0),1)) return Fail(__LINE__);
    GroundZ=520; AirZ=0; Hero.P=FVector(3710,900,520); Hero.Yaw=0;
    K.Axis.X=1; K.Jump=true; StepGame(DT,K); K.Jump=false;
    for(int I=0;I<55;++I) StepGame(DT,K);
    if(Falls!=Before+2 || Hero.P.X<4100 || Hero.P.Z!=520) return Fail(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("UT_RULES crouch, exposure, missed jump, recovery and landing PASS"));
    bRoute=false;
    bMuted=false; bTitle=true; MusicId.Reset();
    FlowTime=WorldTick=0;
    return true;
}

// Opt-in functional test. Uses the same movement, cooldowns, collisions, damage
// and recorder as the keyboard. Screenshots include the in-game HUD.
FTimeKeys AUndertow::TestInput(float Dt)
{
    FTimeKeys K;
    TestTime+=Dt;
    auto Next=[&](){ ++TestPhase; TestTime=0; };
    auto Shot=[&](const TCHAR* NameUT)
    {
        if(!GUsingNullRHI) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/((bDuet?FString(TEXT("EX_")):FString())+NameUT+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("UT_CHECK %s phase=%d, hero=%.0f,%.0f HP=%d armor=%d,%d core=%d"),NameUT,TestPhase,Hero.P.X,Hero.P.Y,Health,Armor[0],Armor[1],Core);
    };
    auto AimAt=[&](const FVector& P)
    {
        const FVector2D Goal=Facing(P);
        const float Y=FRotator::NormalizeAxis(Goal.X-Hero.Yaw);
        K.Look=FVector2D(Y,Goal.Y-Hero.Pitch).GetClampedToMaxSize(1.74);
        return FMath::Abs(Y)<3 && FMath::Abs(Goal.Y-Hero.Pitch)<3;
    };
    auto Walk=[&](const FVector& P)
    {
        if(FVector::Dist2D(Hero.P,P)<17) return true;
        const double Yaw=Hero.Yaw+K.Look.X;
        K.Axis=FRotator(0,Yaw,0).UnrotateVector((P-Hero.P).GetSafeNormal2D());
        return false;
    };
    auto Gate=[&](int32 From)
    {
        if(LevelNo!=From) { Next(); return; }
        AimAt(ExitPoint+FVector(0,0,126));
        Walk(ExitPoint);
    };
    if(bRoute)
    {
        TestTime=0;
        if(BridgeFilm>0)
        {
            if(BridgeFilm<3.14f && BridgeFilm>=3.14f-Dt) Shot(TEXT("01_BridgeCollapse"));
            if(BridgeFilm<1.28f && BridgeFilm>=1.28f-Dt) Shot(TEXT("01_BrokenSpan"));
            if(BridgeFilm<.55f && BridgeFilm>=.55f-Dt) Shot(TEXT("01_Motor"));
            return K;
        }
        if(LevelNo==1 && RunNode==1 && Hero.P.Y>1360 && Hero.P.Y<1374 && Hero.P.X<200) Shot(TEXT("01_Stairs"));
        if(LevelNo==1 && RunNode==1 && Hero.P.X>=2120 && LastFoot.X<2120 && AirZ>0) Shot(TEXT("01_Jump"));
        if(LevelNo==1 && RunNode==2 && Hero.P.X<735 && Hero.P.X>721 && Hero.P.Y>-200) Shot(TEXT("01_Exit"));
        if(StageTime>240 || bDead || Falls>2)
        {
            UE_LOG(LogTemp,Error,TEXT("UT_TEST FAIL route=%d %s pos=%s goal=%s %s falls=%d"),LevelNo,*RouteName,*Hero.P.ToString(),*RouteGoal.ToString(),*RouteHint,Falls);
            FPlatformMisc::RequestExit(false);
            return K;
        }
        if(LevelNo==1) return PilotRun();
        if(LevelNo==2) return PilotRapids();
        if(LevelNo==3 && GroundZ>1100 && Hero.P.X<=3340 && LastFoot.X>3340) Shot(TEXT("03_Orange"));
        if(LevelNo==3) return PilotInfiltration();
        if(LevelNo==4) return PilotArchive();
        return PilotRecall();
    }
    if(bOpening)
    {
        if(OpenTime>2 && OpenTime<2+Dt) Shot(TEXT("01_Hospital"));
        if(OpenTime>7 && OpenTime<7+Dt) Shot(TEXT("01_Dam"));
        TestTime=0; return K;
    }
    switch(TestPhase)
    {
        case 0: if(TestTime>1.7f) { Shot(TEXT("00_Title")); Next(); } break;
        case 1: if(TestTime>.26f) { K.Start=true; Next(); TestPhase=TestStart==1?2:TestStart==2?6:TestStart==3?15:TestStart==4?19:25; } break;
        case 2:
            if(TestTime<.77f) K.Axis.X=1;
            if(TestTime>1.35f) { Shot(TEXT("01_Calibration")); Next(); }
            break;
        case 3:
            K.Focus=true;
            if(AimAt(Calibrators[0]) && TestTime>.66f) K.Fire=true;
            if(Calibrated==1) { Shot(TEXT("01_Aim")); Next(); }
            break;
        case 4:
            if(!bReverse && TestTime>.55f) K.Flip=true;
            if(TestTime>2.16f && TestTime<2.16f+Dt) Shot(TEXT("01_Rewind"));
            if(AimAt(Calibrators[1]) && TestTime>2.25f) K.Fire=true;
            if(bCleared) Next();
            break;
        case 5: Gate(1); break;
        case 6: if(TestTime>.63f) { K.Equip=true; Next(); } break;
        case 7: if(Walk(FVector(-821,0,0))) Next(); break;
        case 8: K.Fire=true; Next(); break;
        case 9: if(TestTime>.58f) { Shot(TEXT("02_Spillway")); Next(); } break;
        case 10: if(TestTime>.55f) { K.Flip=true; Next(); } break;
        case 11: K.Fire=true; if(TestTime>.62f) Next(); break;
        case 12: K.Fire=true; K.Axis.X=1; if(Hero.P.X>-220) { Shot(TEXT("02_Ice")); Next(); } break;
        case 13: K.Fire=true; K.Axis.X=1; if(Hero.P.X>=670) Next(); break;
        case 14: Gate(2); break;
        case 15:
            AimAt(PumpWellUT+FVector(0,0,40));
            if(TestTime>1.17f) { Shot(TEXT("03_Pumps")); Next(); }
            break;
        case 16:
        {
            if(Sentries.IsEmpty()) break;
            const auto& Unit=Sentries[0];
            static const bool RetryLock=FParse::Param(FCommandLine::Get(),TEXT("UTParkour"));
            if(Swarm==PumpGroundUT)
            {
                AimAt(Warden+FVector(0,-25,-172));
                if(Unit.Wind<=0) Walk(PumpWellUT);
                // The alternate route intentionally misses the first dodge.
                else if(Unit.Wind<1.07f && DashCool<=0 && (!RetryLock || TestTime>4.7f))
                {
                    Shot(TEXT("03_Ground"));
                    K.Axis.Y=1; K.Dash=true;
                }
                break;
            }
            K.Focus=true;
            // Test real, aligned wrong-colour shots after the iris has opened.
            K.Fire=AimAt(Unit.P) && SwarmTime>FFinaleUT::BloomTime;
            if(SwarmTime>FFinaleUT::BloomTime+.42f)
            {
                if(Unit.HP!=5 || Unit.Blink>=0 || Health<100 || (RetryLock && TestTime<8.f))
                {
                    UE_LOG(LogTemp,Error,TEXT("UT_TEST FAIL pump ground or mismatched pulse"));
                    FPlatformMisc::RequestExit(false);
                    break;
                }
                Shot(TEXT("03_Swarm")); Next();
            }
            break;
        }
        case 17:
        {
            if(bCleared)
            {
                if(Health!=100)
                {
                    UE_LOG(LogTemp,Error,TEXT("UT_TEST FAIL pump wave dodge"));
                    FPlatformMisc::RequestExit(false);
                }
                else UE_LOG(LogTemp,Display,TEXT("UT_RULES pump red lock, wrong colour, wave dodge and both irises PASS"));
                Next();
                break;
            }
            if(Sentries.IsEmpty()) break;
            const auto& Unit=Sentries[0];
            K.Flip=Unit.Cold!=bReverse;
            K.Focus=Swarm==PumpBlueUT;
            K.Fire=AimAt(Unit.P) && SwarmTime>=FFinaleUT::BloomTime;
            for(const auto& Wave:Waves)
            {
                const double Gap=FVector::Dist2D(Hero.P,Warden)-Wave.R;
                if(!Wave.Hit && Gap<113 && Gap>45 && DashCool<=0)
                {
                    Shot(TEXT("03_Wave"));
                    K.Axis.X=1; K.Dash=true;
                }
            }
            break;
        }
        case 18: Gate(3); break;
        case 19: if(TestTime>.95f) { Shot(TEXT("04_Lock")); Next(); } break;
        case 20:
        {
            // Run the two legitimate recording orders on different routes.
            const bool Alternate=FParse::Param(FCommandLine::Get(),TEXT("UTParkour"));
            if(Walk(FEchoPracticeUT::At(Alternate?1:0))) Next();
            break;
        }
        case 21:
        {
            K.Guard=true;
            if(GatePractice.Contacts==0) break;
            if(TestTime>.25f && TestTime<.25f+Dt) K.Flip=true;
            if(TestTime>.4f && (bReverse || bDoorOpen))
            {
                UE_LOG(LogTemp,Error,TEXT("UT_TEST FAIL gate accepted a stationary shield"));
                FPlatformMisc::RequestExit(false);
                break;
            }
            if(TestTime>.5f) Walk(GatePractice.Target());
            if(TestTime>1.86f && TestTime<=1.86f+Dt) Shot(TEXT("04_Trace"));
            if(GatePractice.Contacts==2) { Shot(TEXT("04_Shield")); Next(); }
            break;
        }
        case 22: if(TestTime>.35f) { K.Flip=true; Next(); } break;
        case 23:
        {
            const auto& G=GatePractice;
            const bool Miss=FParse::Param(FCommandLine::Get(),TEXT("UTParkour"));
            if(TestTime>.39f && TestTime<=.39f+Dt)
            {
                Shot(TEXT("04_Cover"));
                if(!bEcho || Protected() || History.Num()<90)
                {
                    UE_LOG(LogTemp,Error,TEXT("UT_TEST FAIL shield path missing or spawned inside cover"));
                    FPlatformMisc::RequestExit(false);
                }
            }
            if(TestTime>.5f && (!Miss || G.Misses>0))
            {
                AimAt(Warden+FVector(0,0,55));
                Walk(G.Cover(Echo.P));
            }
            if(G.Catches==0 && GateWave<.78f && GateWave>=.78f-Dt && (!Miss || G.Misses>0))
                Shot(TEXT("04_Intercept"));
            if(G.Catches==1 && History.Num()==97) Shot(TEXT("04_Follow"));
            if(bGateBlocked && bDoorOpen)
            {
                if(!Protected() || G.Catches!=2 || G.Misses!=(Miss?1:0) ||
                    FVector::Dist2D(Echo.P,G.At(G.First))>G.Radius)
                {
                    UE_LOG(LogTemp,Error,TEXT("UT_TEST FAIL recorded crossing catches=%d missed=%d"),G.Catches,G.Misses);
                    FPlatformMisc::RequestExit(false);
                }
                else UE_LOG(LogTemp,Display,TEXT("UT_RULES moving shield, two catches, retained path and gate PASS"));
                Shot(TEXT("04_Echo")); Next();
            }
            break;
        }
        case 24: Gate(4); break;
        case 25: case 26: case 27: case 28: case 29: case 30: case 31: case 32: case 33:
        {
            K=PilotFinale();
            const auto& F=Finale;
            auto Capture=[&](bool Ready,const TCHAR* Image)
            {
                if(Ready) { Shot(Image); Next(); }
            };
            if(F.Survey<1.25f && F.Survey>=1.25f-Dt)
            {
                const TCHAR* Views[]={TEXT(""),TEXT("05_Pads"),TEXT("05_Relay"),TEXT("05_Iris"),TEXT("05_Link")};
                Shot(Views[F.Act]);
            }
            if(TestPhase==25) Capture(F.Act==0 && F.Time>2.38f,TEXT("05_Warden"));
            else if(TestPhase==26) Capture(F.Act==1 && GatePractice.Contacts==2,TEXT("05_Record"));
            else if(TestPhase==27) Capture(F.Act==1 && Blocks>0,TEXT("05_Reverse"));
            else if(TestPhase==28) Capture(F.Act==2 && F.Fault==1 && !Marks.IsEmpty() && Marks[0].Age>.15f,TEXT("05_Fault"));
            else if(TestPhase==29) Capture(F.Act==3 && F.Petal==1 && F.Bloom>2.42f,TEXT("05_Crown"));
            else if(TestPhase==30) Capture(F.Act==4 && !bReverse && RecordedPulses>4,TEXT("05_Core"));
            else if(TestPhase==31) Capture(F.Act==4 && bReverse && Core<16,TEXT("05_Pincer"));
            else if(TestPhase==32) Capture(F.Act==5 && F.Time>1.63f,TEXT("05_Fracture"));
            else if(TestPhase==33 && bWin) Next();
            if(TestTime>38.f || StageTime>155.f)
            {
                UE_LOG(LogTemp,Error,TEXT("UT_TEST FAIL Warden shot=%d act=%d well=%d petal=%d hits=%d pos=%s"),TestPhase,F.Act,F.Fault,F.Petal,F.Hits,*Hero.P.ToString());
                FPlatformMisc::RequestExit(false);
            }
            return K;
        }
        case 34: if(TestTime>(bDuet?1.f:4.95f)) { Shot(TEXT("05_Result")); Next(); } break;
        case 35:
            if(TestTime>.65f)
            {
                UE_LOG(LogTemp,Display,TEXT("UT_TEST %s elapsed=%.1f stage=%.1f blocks=%d falls=%d"),bDuet?TEXT("DUET"):TEXT("CAMPAIGN"),Elapsed,StageTime,Blocks,Falls);
                if(!bDuet && bWin && Blocks>0 && Falls==0)
                { K.Challenge=true; TestPhase=25; TestTime=0; break; }
                bool Pass=bWin&&bDuet&&Blocks>0&&Falls==0 && !bSaveFail;
                if(TestStart==1 && Pass)
                {
                    TraceUT.Reset();
                    Pass=ReadShift(true) && LevelNo==5 && Finale.Act==4 && !bWin && !bRoute && !bDuet && TraceUT.Num()>20;
                    if(!Pass) { UE_LOG(LogTemp,Error,TEXT("UT_SAVE could not resume phase four")); }
                }
                UE_LOG(LogTemp,Display,TEXT("UT_TEST %s"),Pass?TEXT("PASS"):TEXT("FAIL"));
                // Shipping builds normally omit the engine log. Still leave
                // an explicit result for the isolated unattended smoke run.
                if(FParse::Param(FCommandLine::Get(),TEXT("UTReport")))
                {
                    const FString Report=FString::Printf(TEXT("test=%s\nchapters=%d\nresumeAct=%d\nbridgeFrames=%d\nmodelKeys=%d\n"),
                        Pass?TEXT("PASS"):TEXT("FAIL"),6-TestStart,Finale.Act,TraceUT.Num(),ArtIndex.Num());
                    FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("Playthrough.txt")),
                        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
                }
                FPlatformMisc::RequestExit(false); Next();
            }
            break;
        default: break;
    }
    if(TestTime>13 || bDead)
    {
        UE_LOG(LogTemp,Error,TEXT("UT_TEST FAIL phase=%d level=%d position=%s yaw=%.1f pitch=%.1f falls=%d"),TestPhase,LevelNo,*Hero.P.ToString(),Hero.Yaw,Hero.Pitch,Falls);
        FPlatformMisc::RequestExit(false);
    }
    return K;
}
