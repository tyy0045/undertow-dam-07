// Each long location owns one set of static instances. Checkpoint recovery
// leaves that set intact, and only restores the live state for this leg.
void AUndertow::EnterRoute()
{
    bRoute=true;
    GroundZ=AirZ=0; LegUT=0; CameraBoxes.Reset(); RouteGoal=FVector::ZeroVector;
    StageTime=Transition=JumpSpeed=Duck=DashLeft=DashCool=ZoomIn=PlayerBeam=EchoBeam=Cool=ToastLeft=0;
    Hero=FTimePose(); Echo=FTimePose();
    BeginRecording(); ResetLook();
    Health=100; bCleared=bDead=bActive=bDoorOpen=false;
    bReverse=bBottle=bRiverScene;
    Sentries.Reset(); Sparks.Reset(); Tiles.Reset(); Flights.Reset();
    CheckpointNo=RouteShot=0; RouteSpawn=RouteGoal=FVector::ZeroVector;
    RouteStatus.Reset(); RouteHint.Reset(); RouteName.Reset();
    for(auto& Pair:StaticGroups) Pair.Value.Mesh->DestroyComponent();
    StaticGroups.Reset();
    bBuilding=true;
    switch(LevelNo)
    {
        case 1: BuildRun(); break;
        case 2: BuildRapids(); break;
        case 3: BuildInfiltration(); break;
        case 4: BuildArchive(); break;
        case 5: BuildRecall(); break;
    }
    GroundZ=Hero.P.Z; LastFoot=Hero.P;
    Flush(); bBuilding=false;
    if(LevelNo!=2) FirstRadio(LevelNo==1?4:LevelNo==3?6:LevelNo==4?19:9);
    const FString Track=LevelNo==5?TEXT("palindrome"):LevelNo==1?TEXT("accelerator"):LevelNo==4?TEXT("palindrome"):LevelNo==2?TEXT("flow"):TEXT("rotor");
    if(MusicId!=Track) Play(Track,.49f,true);
    Play(TEXT("gate"),.53f); FlipFX=.39f;
    UE_LOG(LogTemp,Display,TEXT("UT_ROUTE %d entered time=%.2f batches=%d"),LevelNo,Elapsed,StaticGroups.Num());
}

void AUndertow::CompleteRoute()
{
    if(Transition>0) return;
    Transition=.78f;
    Play(TEXT("invert"),.56f);
    UE_LOG(LogTemp,Display,TEXT("UT_ROUTE %d clear %.2fs checkpoints=%d"),LevelNo,StageTime,CheckpointNo);
}

void AUndertow::SaveRouteCheckpoint(FVector Spawn)
{
    if(CheckpointNo>0 && Spawn.Equals(RouteSpawn,1)) return;
    RouteSpawn=Spawn; ++CheckpointNo;
    UE_LOG(LogTemp,Display,TEXT("UT_CP %d.%d time=%.1f pos=%s"),LevelNo,CheckpointNo,StageTime,*RouteSpawn.ToString());
}

void AUndertow::ResetRoute()
{
    ++Falls;
    bDead=bPausedUT=false;
    DashLeft=DashCool=Transition=JumpSpeed=Duck=PlayerBeam=EchoBeam=ZoomIn=Cool=Shake=0;
    Health=100; Hero=FTimePose(); Hero.P=RouteSpawn;
    GroundZ=Hero.P.Z; LastFoot=Hero.P; AirZ=0;
    BeginRecording(); ResetLook();
    bReverse=bBottle=bRiverScene;
    Tiles.Reset(); Flights.Reset();
    if(LevelNo==1)
    {
        RunWave=0; bReverse=false;
        RunNode=RouteSpawn.Z<670?0:RouteSpawn.Y>1800?1:2;
        Hero.Yaw=RunNode==0?90:RunNode==1?-90:180;
        Hero.Pitch=-10;
    }
    if(LevelNo==5)
    {
        SpanUT=CheckpointNo>1?1:0;
        RelayLift=0; MemoryTime=SpanUT?1.2f:0.f;
        bReverse=bEcho=SpanUT==0;
        Hero.Yaw=SpanUT?-90:90; Hero.Pitch=-12;
    }
    if(LevelNo==4) { RewindDelay=0; ResetArchive(); }
    Invulnerable=.62f; FlipFX=.28f;
    Play(TEXT("invert"),.41f);
    ToastLeft=0;
}

void AUndertow::Steer(FTimeKeys& K,FVector Destination) const
{
    const FVector Delta=Destination-Hero.P;
    K.Axis=Delta.Size2D()<5?FVector::ZeroVector:FRotator(0,Hero.Yaw+K.Look.X,0).UnrotateVector(Delta.GetSafeNormal2D());
}

void AUndertow::TrackAim(FTimeKeys& K,FVector Point) const
{
    FVector2D Goal=Facing(Point);
    K.Look=FVector2D(FRotator::NormalizeAxis(Goal.X-Hero.Yaw),Goal.Y-Hero.Pitch).GetClampedToMaxSize(2.15);
}


void AUndertow::CameraSolid(FVector Center,FVector FullSize)
{
    const FVector Extent=FullSize*.5+FVector(16);
    CameraBoxes.Emplace(Center-Extent,Center+Extent);
}

void AUndertow::RoutePhoto(int32 Sequence)
{
    if(!bTest || Sequence<=RouteShot) return;
    RouteShot=Sequence;
    const FString Name=FString::Printf(TEXT("0%d_Route_%d"),LevelNo,Sequence);
    if(!GUsingNullRHI) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    UE_LOG(LogTemp,Display,TEXT("UT_CHECK %s pos=%s dir=%.0f t=%.2f"),*Name,*Hero.P.ToString(),Hero.Yaw,StageTime);
}
