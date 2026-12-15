#include "Undertow.h"
#include "Animation/AnimSequence.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/MemoryReader.h"
#include "Misc/Crc.h"
#include "Sound/SoundWaveProcedural.h"
#include "UnrealClient.h"

namespace
{
    constexpr uint32 IceBlue=0x5FE8FF, AmberUT=0xFF8839, DangerUT=0xFF3E27;
    constexpr float DT=1.f/60.f;
    FLinearColor SRGB(uint32 RGB)
    {
        return FLinearColor::FromSRGBColor(FColor(RGB>>16,(RGB>>8)&255,RGB&255));
    }
}

AUndertowMode::AUndertowMode()
{
    DefaultPawnClass=AUndertow::StaticClass();
    HUDClass=AUndertowHUD::StaticClass();
}
AActor* AUndertowMode::FindPlayerStart_Implementation(AController*,const FString&) { return this; }

AUndertow::AUndertow()
{
    PrimaryActorTick.bCanEverTick=true;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Station"));
    bUseControllerRotationYaw=false;
    bCanAffectNavigationGeneration=false;
}

void AUndertow::BeginPlay()
{
    Super::BeginPlay();
    bTest=FParse::Param(FCommandLine::Get(),TEXT("UndertowTest"));
    bReel=bTest && !GUsingNullRHI && FParse::Param(FCommandLine::Get(),TEXT("UTReel"));
    if(bReel) IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Cut")),true);
    SetupWorld();
    if(bTest && !CheckRules())
    {
        UE_LOG(LogTemp,Error,TEXT("UT_RULES FAILED"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    Stage(2); // Establishing shot of the spillway for the title.
    Selected=1;
    if(!bTest) ReadShift(false);
    if(bTest && FParse::Value(FCommandLine::Get(),TEXT("UTStart="),TestStart))
        Selected=TestStart=FMath::Clamp(TestStart,1,5);
    if(APlayerController* PC=GetWorld()->GetFirstPlayerController())
    {
        PC->bShowMouseCursor=false;
        PC->SetInputMode(FInputModeGameOnly());
        PC->SetViewTarget(this);
    }
    UE_LOG(LogTemp,Display,TEXT("UNDERTOW ONLINE test=%d"),bTest);
}

void AUndertow::Stage(int32 Number,bool AfterInfil)
{
    bRoute=false;
    if(Number!=LevelNo || bTitle || Elapsed<=0) SplitStart=Elapsed;
    LevelNo=FMath::Clamp(Number,1,5);
    CameraBoxes.Reset(); GroundZ=AirZ=0;
    JumpSpeed=Duck=Footfall=0;
    bOpening=LevelNo==1 && !bTitle && !AfterInfil;
    GatePractice=FEchoPracticeUT();
    BridgeFilm=GateWave=TipRecall=0; bGateBlocked=false;
    OpenTime=OutcomeTime=0; RadioTime=0; RadioId=-1;
    if(RadioVoice.IsValid()) RadioVoice->Stop();
    Finale=FFinaleUT();
    bRiverScene=LevelNo==2;
    bActive=bDead=bWin=bEcho=bReverse=bBottle=bPausedUT=bDoorOpen=false;
    bCleared=bRiverScene;
    DashLeft=DashCool=Cool=Invulnerable=Hurt=FlipFX=StageTime=PlayerBeam=EchoBeam=RewindDelay=ToastLeft=BlockFX=CoreFX=Shake=0;
    Health=100; Core=18; Armor[0]=Armor[1]=8;
    NextWave=.28f; NextMark=2.35f;
    Sentries.Reset(); Swarm=Calibrated=0;
    SwarmTime=HitFlash=ZoomIn=DoorLift=Transition=FlashAge=0;
    Tiles.Reset(); Flights.Reset(); Waves.Reset(); Marks.Reset(); Sparks.Reset();
    Hero=FTimePose(); Echo=FTimePose();
    Hero.P=FVector(bRiverScene?-1450:LevelNo==5?-1090:-1300,0,0);
    Hero.Pitch=bRiverScene?-16.f:LevelNo==4?-10.f:LevelNo==3?-11.f:-3.5f;
    if(LevelNo==5) { const auto StartView=Facing(LensPoint); Hero.Yaw=StartView.X; Hero.Pitch=StartView.Y; }
    Blocks=Cycles=0;
    BeginRecording();
    if(LevelNo==3 && !AfterInfil) { EnterRoute(); return; }
    for(auto& Pair:StaticGroups) Pair.Value.Mesh->DestroyComponent();
    StaticGroups.Reset();
    bBuilding=true;
    if(bRiverScene || LevelNo==5) BuildFacility();
    else BuildChamber();
    if(LevelNo==1 || (LevelNo==5 && !bDuet)) BuildDistrict();
    if(bRiverScene)
        Form(0,FVector(0,0,-49),FVector(1300,9200,66),FRotator::ZeroRotator,0x3FAFC1,.24f,1);
    if(bRiverScene || LevelNo==5)
    {
        // The rear of the dam is now visible with a free camera.
        Box(FVector(-3740,0,485),FVector(175,11800,3360),0x1D3340);
        for(int32 I=-6;I<=6;++I)
        {
            const FVector P(-3400,735*I,350);
            Box(P,FVector(360,660,2200),0x354852);
            Box(P+FVector(186,0,0),FVector(33,550,1880),0x111C28);
            for(int32 J=-2;J<=2;++J)
            {
                Drum(P+FVector(224,J*92,0),38,1760,J%2?0x445663:0x624237);
                for(int32 K=-3;K<=3;++K)
                    Drum(P+FVector(224,J*92,K*240),44,30,0x18262C);
            }
            Box(P+FVector(189,326,365),FVector(24,35,1040),IceBlue,FRotator::ZeroRotator,1.7f);
            Box(P+FVector(238,0,-259),FVector(96,670,62),0xB7742E);
            Box(P+FVector(235,0,945),FVector(80,515,22),0xE9E7DB,FRotator::ZeroRotator,1.5f);
        }
    }
    if(LevelNo<5)
    {
        for(int32 Side:{-1,1})
        {
            Box(FVector(1530,200*Side,212),FVector(126,78,435),0x16212B);
            Box(FVector(1464,196*Side,210),FVector(10,19,400),IceBlue,FRotator::ZeroRotator,3);
        }
        Box(FVector(1530,0,440),FVector(126,472,52),0x263636);
        Box(FVector(1450,0,438),FVector(16,340,14),IceBlue,FRotator::ZeroRotator,3);
        Box(FVector(1530,0,202),FVector(12,333,403),0x092737,FRotator::ZeroRotator,1);
    }
    Flush();
    bBuilding=false;
    const FString Track=LevelNo==3 || LevelNo==5?TEXT("rotor"):TEXT("flow");
    const float Gain=LevelNo==1?.29f:.51f;
    if(MusicId!=Track) Play(Track,Gain,true);
    else if(Score) Score->SetVolumeMultiplier(Gain);
    if(!bTitle && !bOpening) { Play(TEXT("gate")); FlipFX=.39f; }
    if(bOpening) { Broadcast(0); DamClock=11820; }
    else if(!bTitle && !AfterInfil && LevelNo==2) Broadcast(5);
    else if(!bTitle && !AfterInfil && LevelNo==4) FirstRadio(7);
    UE_LOG(LogTemp,Display,TEXT("UNDERTOW STAGE %d static batches %d"),LevelNo,StaticGroups.Num());
}

void AUndertow::BeginRecording()
{
    bEcho=bReverse=false;
    GatePractice=FEchoPracticeUT();
    History.Reset(); Charged[0]=Charged[1]=RecordedPulses=LockFrames=0;
    Hero.Guard=Hero.Fire=false;
    EchoBeam=0;
}

void AUndertow::Play(const FString& Id,float Gain,bool Loop)
{
    if(Loop)
    {
        if(Score) Score->Stop();
        Score=nullptr; MusicWave=nullptr; MusicId=Id;
    }
    if(bMuted || !GetWorld()->AllowAudioPlayback()) return;
    TArray<uint8>& PCM=Clips.FindOrAdd(Id);
    if(!PCM.Num())
    {
        const FString File=FPaths::ProjectContentDir()/TEXT("Undertow/Audio")/(Id+TEXT(".wav"));
        if(!FFileHelper::LoadFileToArray(PCM,*File) || PCM.Num()<=44) { PCM.Reset(); return; }
        PCM.RemoveAt(0,44,EAllowShrinking::No);
    }
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(32000); Wave->NumChannels=1;
    const float Duration=PCM.Num()/64000.f;
    Wave->Duration=Loop?INDEFINITELY_LOOPING_DURATION:Duration;
    if(Loop) { MusicWave=Wave; ScoreCursorUT=0; FeedScoreUT(); }
    else Wave->QueueAudio(PCM.GetData(),PCM.Num());
    UAudioComponent* AC=UGameplayStatics::SpawnSound2D(this,Wave,Gain);
    if(Loop) { Score=AC; MusicWave=Wave; }
    else if(AC) Sounds.Emplace(AC,Duration+.08f);
}

void AUndertow::Mix(float Dt)
{
    for(int32 I=Sounds.Num()-1;I>=0;--I)
    {
        auto& S=Sounds[I];
        if(bPausedUT && S.Key==RadioVoice && !bMuted) continue;
        if((S.Value-=Dt)<=0 || bMuted)
        {
            if(S.Key.IsValid()) S.Key->Stop();
            Sounds.RemoveAtSwap(I);
        }
    }
    if(MusicWave) FeedScoreUT();
}

void AUndertow::EndPlay(const EEndPlayReason::Type Reason)
{
    if(IsValid(Score)) Score->Stop();
    for(auto& S:Sounds) if(S.Key.IsValid()) S.Key->Stop();
    Super::EndPlay(Reason);
}

void AUndertow::Notice(const FString& Msg,float Time) { Toast=Msg; ToastLeft=Time; }
void AUndertow::Burst(FVector P,uint32 Tint,int32 Count,float Speed)
{
    for(int32 I=0;I<Count;++I)
    {
        const float Life=FMath::FRandRange(.22f,.69f);
        FVector V=FMath::VRand()*FMath::FRandRange(.38f,1.f)*Speed;
        V.Z=FMath::Abs(V.Z)+Speed*.27f;
        Sparks.Add(FFlash{P,V,Life,Life,Tint});
    }
}

FTimeKeys AUndertow::ReadInput()
{
    FTimeKeys K;
    APlayerController* PC=Cast<APlayerController>(GetController());
    if(!PC) return K;
    auto Down=[PC](FKey Key){ return PC->IsInputKeyDown(Key); };
    auto Press=[PC](FKey Key){ return PC->WasInputKeyJustPressed(Key); };
    K.Axis=FVector(Down(EKeys::W)-Down(EKeys::S),Down(EKeys::D)-Down(EKeys::A),0).GetSafeNormal2D();
    K.Focus=Down(EKeys::RightMouseButton);
    K.Center=Press(EKeys::E);
    if(PC->PlayerInput)
    {
        const float Speed=K.Focus?.068f:.115f;
        K.Look=FVector2D(PC->PlayerInput->GetRawKeyValue(EKeys::MouseX),PC->PlayerInput->GetRawKeyValue(EKeys::MouseY))*Speed;
    }
    K.Look+=FVector2D(Down(EKeys::Right)-Down(EKeys::Left),Down(EKeys::Up)-Down(EKeys::Down))*GetWorld()->GetDeltaSeconds()*(K.Focus?47.f:105.f);
    K.Resume=Press(EKeys::C);
    K.Start=Press(EKeys::Enter);
    K.Challenge=Press(EKeys::H);
    K.Flip=Press(EKeys::F);
    K.Equip=Press(EKeys::Q);
    K.Fire=Down(EKeys::LeftMouseButton)||Down(EKeys::J)||Press(EKeys::LeftMouseButton)||Press(EKeys::J);
    K.Guard=Down(EKeys::SpaceBar);
    K.Jump=Press(EKeys::SpaceBar);
    K.Crouch=Down(EKeys::LeftControl)||Down(EKeys::C);
    K.Sprint=Down(EKeys::LeftShift)||Down(EKeys::RightShift);
    K.Dash=Press(EKeys::LeftShift)||Press(EKeys::RightShift);
    K.Retry=Press(EKeys::R);
    K.Menu=Press(EKeys::Escape)||Press(EKeys::P);
    K.Home=Press(EKeys::Tab);
    K.Select=Press(EKeys::One)?1:Press(EKeys::Two)?2:Press(EKeys::Three)?3:Press(EKeys::Four)?4:Press(EKeys::Five)?5:0;
    if(Press(EKeys::M))
    {
        bMuted=!bMuted;
        Play(MusicId,.56f,true);
    }
    if((bPausedUT || bTitle || bWin || bDead) && Press(EKeys::X)) PC->ConsoleCommand(TEXT("quit"));
    return K;
}

void AUndertow::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Mix(DeltaSeconds);
    FTimeKeys K=ReadInput();
    Pending.Jump|=K.Jump; Pending.Crouch=K.Crouch;
    Pending.Sprint=K.Sprint; Pending.Axis=K.Axis; Pending.Guard=K.Guard; Pending.Focus=K.Focus;
    Pending.Look+=K.Look; Pending.Center|=K.Center; Pending.Home|=K.Home;
    if(K.Select) Pending.Select=K.Select;
    Pending.Flip|=K.Flip; Pending.Fire|=K.Fire; Pending.Start|=K.Start; Pending.Equip|=K.Equip;
    Pending.Challenge|=K.Challenge; Pending.Resume|=K.Resume;
    Pending.Dash|=K.Dash; Pending.Retry|=K.Retry; Pending.Menu|=K.Menu;
    ClockRemainder+=FMath::Min(DeltaSeconds,.10f);
    while(ClockRemainder>=DT)
    {
        ClockRemainder-=DT;
        StepGame(DT,bTest?TestInput(DT):Pending);
        UpdateEntropy(DT);
        Pending=FTimeKeys();
        Pending.Sprint=K.Sprint; Pending.Axis=K.Axis; Pending.Crouch=K.Crouch; Pending.Focus=K.Focus; Pending.Guard=K.Guard; Pending.Fire=K.Fire;
    }
    if(!GUsingNullRHI) { UpdateLights(); DrawScene(); }
    if(bReel) CaptureReel();
}

void AUndertow::StepGame(float Dt,FTimeKeys K)
{
    if(K.Home && (bPausedUT||bDead||bWin))
    {
        Selected=LevelNo; bTitle=true; bDuet=false; Stage(2); return;
    }
    if(K.Menu && !bDead && !bWin && !bTitle) bPausedUT=!bPausedUT;
    if(bPausedUT && K.Start) { bPausedUT=false; K.Start=false; K.Menu=true; }
    if(RadioVoice.IsValid() && (K.Menu || K.Start || K.Retry)) RadioVoice->SetPaused(bPausedUT && !K.Retry);
    if(bPausedUT && !K.Retry) return;
    if(bWin) OutcomeTime+=Dt;
    if(!bTitle && !bDead && !bWin) DamClock+=bReverse?-Dt:Dt;
    if(RadioTime>0) RadioTime=FMath::Max(0.f,RadioTime-Dt);
    WorldTick+=Dt;
    FlowTime+=bReverse?-Dt:Dt;
    for(float* V:{&TipRecall,&ToastLeft,&Hurt,&Shake,&Cool,&PlayerBeam,&EchoBeam,&Invulnerable,&DashLeft,&DashCool,&FlipFX,&BlockFX,&CoreFX,&HitFlash})
        *V=FMath::Max(0.f,*V-Dt);
    for(int32 I=Sparks.Num()-1;I>=0;--I)
    {
        FFlash& S=Sparks[I];
        S.P+=S.V*Dt; S.V.Z-=650*Dt;
        if((S.Life-=Dt)<=0) Sparks.RemoveAtSwap(I);
    }
    if(bTitle)
    {
        if(K.Resume && SaveChapter && ReadShift(true)) return;
        if(K.Select) { Selected=K.Select; Play(TEXT("cast"),.41f); }
        if(K.Start || K.Fire)
        {
            bCampaign=Selected==1;
            bTitle=false; bDuet=false; TraceUT.Reset(); ++SessionUT; RadioPlayed=0; Elapsed=0; Falls=0; DamClock=11820; Stage(Selected);
        }
        return;
    }
    if(bOpening)
    {
        OpenTime+=Dt;
        if(OpenTime>=5.33f && RadioId==0) Broadcast(1);
        if(OpenTime>=9.87f && RadioId==1) Broadcast(2);
        if(OpenTime>=12.15f || K.Start)
        {
            bOpening=false;
            if(RadioId!=2) Broadcast(2);
            FlipFX=.22f;
        }
        return;
    }
    if(BridgeFilm>0)
    {
        BridgeStep(Dt,K.Start || K.Retry);
        return;
    }
    if(bWin && K.Challenge)
    {
        bDuet=true; Elapsed=0; Falls=0; Stage(5);
        Notice(TEXT("双向夹击   /   终局必须与回声同步命中两颗光核"),4.f);
        return;
    }
    if(K.Retry || ((bDead||bWin) && K.Start))
    {
        if(bWin) { TraceUT.Reset(); bCampaign=true; Elapsed=0; Falls=0; bDuet=false; ++SessionUT; RadioPlayed=0; Stage(1); }
        else if(bRoute) ResetRoute();
        else if(LevelNo==5) RetryFinale();
        else Stage(LevelNo,true);
        return;
    }
    if(bWin || bDead) return;
    if(Transition>0)
    {
        if((Transition-=Dt)<=0)
        {
            if(bRoute && (LevelNo==3 || LevelNo==5)) Stage(LevelNo,true);
            else if(!bRoute && LevelNo!=3) EnterRoute();
            else
            {
                UE_LOG(LogTemp,Display,TEXT("UT_SPLIT chapter=%d game=%.2f total=%.2f falls=%d"),LevelNo,Elapsed-SplitStart,Elapsed,Falls);
                if(LevelNo==4) { LevelNo=5; SplitStart=Elapsed; EnterRoute(); }
                else Stage(LevelNo+1);
            }
            SaveShift();
        }
        return;
    }
    StageTime+=Dt; Elapsed+=Dt;
    if(LevelNo==5 && !bRoute && (Finale.Cinema() || Finale.Survey>0)) { HallStep(Dt,K); return; }
    LastFoot=Hero.P;
    Hero.Focus=K.Focus;
    ZoomIn=FMath::FInterpTo(ZoomIn,Hero.Focus?1.f:0.f,Dt,15);
    Hero.Yaw=FRotator::NormalizeAxis(Hero.Yaw+K.Look.X);
    Hero.Pitch=FMath::Clamp(float(Hero.Pitch+K.Look.Y),-48.f,34.f);
    if(K.Center) { TipRecall=3.6f; ResetLook(); }
    Hero.Guard=LevelNo>=4 && (!bReverse || (bRoute && LevelNo==5)) && K.Guard;
    Hero.Fire=false;
    Hero.Braced=K.Fire && !bRiverScene;
    const FVector Axis=FRotator(0,Hero.Yaw,0).RotateVector(K.Axis);
    const bool Athletic=bRoute && (LevelNo==3 || LevelNo==1);
    Hero.Crouch=Athletic && K.Crouch && AirZ<=0 && DashLeft<=0 && !K.Jump;
    Duck=FMath::FInterpTo(Duck,Hero.Crouch?1.f:0.f,Dt,16);
    if(Athletic && K.Jump && AirZ<=0)
    {
        JumpSpeed=560; Play(TEXT("cast"),.29f);
    }
    if(Athletic && (JumpSpeed!=0 || AirZ>0))
    {
        JumpSpeed-=1300*Dt;
        AirZ+=JumpSpeed*Dt;
        if(AirZ<=0)
        {
            AirZ=JumpSpeed=0; Shake=.088f; Play(TEXT("step"),.72f);
        }
    }
    if(bRoute) Hero.P.Z=GroundZ+AirZ;
    const bool SteamRun=bRoute && LevelNo==1 && RunNode==0 && Hero.P.Y>=760 && Axis.Y>.2 && K.Sprint;
    const bool AtRunUp=bRoute && LevelNo==1 && RunNode==0 && Hero.P.Y<760 && Axis.Y>.2 && K.Sprint;
    if(((K.Dash && !AtRunUp) || SteamRun) && DashCool<=0)
    {
        DashDir=Axis.IsNearlyZero()?FRotator(0,Hero.Yaw,0).Vector():Axis;
        DashLeft=.18f; DashCool=1.54f; Invulnerable=.30f;
        Play(TEXT("cast"),.45f);
    }
    // Preserve the stride used to chain ice tiles. One tap can dash on any surface.
    const bool OnRiver=bRiverScene && (!bRoute?FMath::Abs(Hero.P.X)<1020:!Rapids.Upstairs && Hero.P.X<4530);
    const float Speed=Hero.Crouch?225:Hero.Guard?206:K.Focus?275:OnRiver?399:
        K.Sprint?805:bRiverScene?540:LevelNo==1 && bRoute?620:510;
    Hero.Direction=DashLeft>0?DashDir:Axis;
    Hero.Moving=!Hero.Direction.IsNearlyZero();
    Hero.P+=Hero.Direction*(DashLeft>0?1500:Speed)*Dt;
    Hero.Step+=Dt*(Hero.Moving?(Speed/453.f):.9f);
    if(Hero.Moving && !Hero.Crouch && AirZ<=0 && (Footfall-=Dt)<=0)
    {
        Footfall=Speed>700?.234f:Speed>=400?.316f:.435f;
        Play(TEXT("step"),bRiverScene?.26f:.2f);
    }
    if(LevelNo==5 && !bRoute)
    {
        Hero.P=Hero.P.GetClampedToMaxSize(1395);
        if(FVector::Dist2D(Hero.P,Warden)<290) Hero.P=Warden+(Hero.P-Warden).GetSafeNormal2D()*290;
    }
    else if(!bRoute)
    {
        Hero.P.X=FMath::Clamp(Hero.P.X,bRiverScene?-1680.:-1500.,1385.);
        Hero.P.Y=FMath::Clamp(Hero.P.Y,-1180.,1180.);
    }
    if(LevelNo==1 && !bRoute)
    {
        if(!bCleared) Hero.P.X=FMath::Min(Hero.P.X,128.);
        else
        {
            FlashAge+=Dt;
            if(Hero.P.X>752)
            {
                if(LastFoot.X<=752 && FMath::Abs(Hero.P.Y)>248) Hero.P.X=751;
                else Hero.P.Y=FMath::Clamp(Hero.P.Y,-248.,248.);
            }
        }
    }
    if(K.Flip && LevelNo<=3) Invert();
    if(DashLeft>0) Burst(Hero.P+FVector(0,0,49),IceBlue,2,115);
    if(!bRiverScene && K.Fire && !Hero.Guard && Cool<=0 && RewindDelay<=0)
    {
        Hero.Fire=true;
        Hero.Aim=Eye()+Gaze()*4400;
        Hero.OnTarget=false;
        Cool=.18f; PlayerBeam=.105f;
        Play(TEXT("pulse"),.46f);
    }
    if(bRoute)
    {
        switch(LevelNo)
        {
            case 1: StepRun(K); break;
            case 2: StepRapids(Dt,K); break;
            case 3: StepInfiltration(Dt,K); break;
            case 4: StepArchive(K); break;
            case 5: StepRecall(K); break;
        }
        if(bDead) ResetRoute();
        return;
    }
    switch(LevelNo)
    {
        case 1: Tutorial(K); break;
        case 2: RiverStep(Dt,K); break;
        case 3: SentryStep(Dt,K); break;
        case 4: EchoLock(K); break;
        case 5: HallStep(Dt,K); break;
    }
    if(LevelNo<5 && bCleared && Hero.P.X>=1270 && FMath::Abs(Hero.P.Y)<175 && !bDead)
    {
        Transition=.78f; Play(TEXT("invert"),.56f);
    }
}

void AUndertow::Invert()
{
    bReverse=!bReverse; FlipFX=.48f; Play(TEXT("invert"),.6f);

}

void AUndertow::RiverStep(float Dt,const FTimeKeys& K)
{
    if(K.Equip) { bBottle=!bBottle; Play(TEXT("cast"),.45f); }
    if(K.Fire && Cool<=0)
    {
        if(!bBottle) { Notice(TEXT("按 Q 装备燃烧瓶")); Cool=.5f; }
        else if(Hero.P.X<-1030) { Notice(TEXT("靠近岸边，等落点环出现在河面上")); Cool=.5f; }
        else if(Hero.P.X<650)
        {
            if(Target().X < -640 || FMath::Abs(Target().Y)>1390)
            {
                Notice(TEXT("瞄向河面   /   E 回正镜头"),1.3f); Cool=.3f;
            }
            else
            {
                Flights.Add(FFlight{Hero.P+FRotator(0,Hero.Yaw,0).RotateVector(FVector(28,38,136)),Target(),0,bReverse});
                Cool=.52f; Play(TEXT("cast"));
            }
        }
    }
    for(int32 I=Flights.Num()-1;I>=0;--I)
    {
        FFlight& F=Flights[I];
        if((F.Age+=Dt)<.33f) continue;
        Tiles.RemoveAll([&](const FPoolTile& T){ return FVector::Dist2D(T.P,F.B)<95; });
        Tiles.Add(FPoolTile{F.B,0,F.Cold});
        Burst(F.B,F.Cold?IceBlue:AmberUT,38,420);
        Play(F.Cold?TEXT("frost"):TEXT("steam"));
        if(!F.Cold && ToastLeft<=0) Notice(TEXT("热量散进了水里。按 F 逆行，再投一次。"),2.6f);
        Flights.RemoveAtSwap(I);
    }
    bool Safe=FMath::Abs(Hero.P.X)>=650;
    for(int32 I=Tiles.Num()-1;I>=0;--I)
    {
        auto& T=Tiles[I];
        T.Age+=Dt*(T.Cold&&!bReverse?3.5f:1.f);
        if(T.Age>(T.Cold?IceLife:1.05f)) { Tiles.RemoveAtSwap(I); continue; }
        if(T.Cold && FVector::Dist2D(T.P,Hero.P)<258) Safe=true;
    }
    // A dash can reach a seam just before the next bottle lands. Only
    // bridge that seam for a cold flight already within a few ticks of impact.
    if(!Safe && bReverse && DashCool>0)
    {
        for(const auto& Flight:Flights)
        {
            if(Flight.Cold && Flight.Age>.19f && FVector::Dist2D(Flight.B,Hero.P)<258 &&
                Tiles.ContainsByPredicate([&](const FPoolTile& Tile)
                { return Tile.Cold && FVector::Dist2D(Tile.P,Hero.P)<378; }))
            { Safe=true; break; }
        }
    }
    if(!Safe)
    {
        Burst(Hero.P,0xD3F8FF,48,540); Play(TEXT("hit")); Hurt=.31f; ++Falls;
        Hero.P=FVector(-846,Hero.P.Y,0); DashLeft=0;
        Notice(TEXT("被急流卷走了   /   在岸边按住投掷，沿相连的冰面前进"),2.7f);
    }

}

int32 AUndertow::PadAt(FVector P) const
{
    for(int32 I=0;I<2;++I) if(FVector::Dist2D(P,Pads[I])<226) return I;
    return -1;
}

bool AUndertow::Protected() const
{
    if(!bEcho || !Echo.Guard) return false;
    const FVector ToBoss=(Warden-Echo.P).GetSafeNormal2D();
    const FVector D=Hero.P-Echo.P;
    return (D|ToBoss)<98 && (D|ToBoss)>-530 && FMath::Abs((D^ToBoss).Z)<220;
}

void AUndertow::Damage(int32 Amount)
{
    if(Invulnerable>0 || bWin) return;
    if(Protected())
    {
        ++Blocks; BlockFX=.36f; Play(TEXT("block"));
        Burst(Echo.P+FVector(0,0,102),AmberUT,26,400);
        return;
    }
    Health=FMath::Max(0,Health-Amount);
    Invulnerable=.73f; Hurt=.42f; Shake=.23f;
    Burst(Hero.P+FVector(0,0,85),DangerUT,17); Play(TEXT("hit"));
    if(Health<=0) bDead=true;
}

#include "Shift.inl"
#include "Lighting.inl"
#include "Layouts.inl"
#include "Forge.inl"
#include "Radio.inl"
#include "Entropy.inl"
#include "Routes.inl"
#include "Run.inl"
#include "Recall.inl"
#include "Rapids.inl"
#include "Infiltration.inl"
#include "Archive.inl"
#include "Finale.inl"
#include "Campaign.inl"
#include "Chambers.inl"
#include "Sentries.inl"
#include "Operative.inl"
#include "Facility.inl"
#include "Warden.inl"
#include "StageArt.inl"
#include "SceneTip.inl"
#include "Playtest.inl"
