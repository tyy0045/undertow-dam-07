#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "InfiltrationData.h"
#include "RapidsData.h"
#include "FinaleData.h"
#include "ArchiveData.h"
#include "EchoPractice.h"
#include "Undertow.generated.h"

class UInstancedStaticMeshComponent;
class UAnimSequence;
class USoundWaveProcedural;

UCLASS()
class AUndertowMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AUndertowMode();
    virtual AActor* FindPlayerStart_Implementation(AController* Player, const FString& IncomingName) override;
};

UCLASS()
class AUndertowHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

struct FSceneTipUT
{
    FVector At=FVector::ZeroVector;
    FString Text,Key;
    uint32 Tint=0x68E6FF;
    float Fill=-1;
    bool Aim=false;
};

struct FTimeKeys
{
    FVector Axis = FVector::ZeroVector;
    FVector2D Look = FVector2D::ZeroVector;
    bool Sprint=false, Jump=false, Crouch=false, Focus=false, Center=false, Home=false;
    int32 Select=0;
    bool Resume=false, Start=false, Flip=false, Equip=false, Fire=false, Guard=false, Dash=false, Retry=false, Menu=false, Challenge=false;
};

struct FTimePose
{
    FVector P = FVector::ZeroVector;
    FVector Aim=FVector::ZeroVector, Direction=FVector::ZeroVector;
    float Yaw=0, Pitch=0, Step=0;
    bool Focus=false, Braced=false, OnTarget=false;
    bool Crouch=false, Moving=false, Guard=false, Fire=false;
};

struct FSentinelUT
{
    FVector P=FVector::ZeroVector;
    int32 HP=5;
    bool Cold=false;
    float Blink=0, Wind=0;
    FVector Lock=FVector::ZeroVector;
};

struct FPoolTile { FVector P; float Age; bool Cold; };
struct FFlight { FVector A,B; float Age; bool Cold; };
struct FWaveFront { float R; bool Hit; };
struct FWarning { FVector P; float Age; };
struct FFlash { FVector P, V; float Life, Max; uint32 Tint; };
struct FBatchUT
{
    UInstancedStaticMeshComponent* Mesh = nullptr;
    TArray<FTransform> Forms;
};

UCLASS()
class AUndertow : public APawn
{
    GENERATED_BODY()
    friend class AUndertowHUD;
    friend class UStationViewport;
    FSceneTipUT SceneTip() const;
    float TipRecall=0;
public:
    AUndertow();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& View) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    void Stage(int32 Number,bool AfterInfil=false);
    void EnterRoute();
    void CompleteRoute();
    void SaveRouteCheckpoint(FVector Spawn);
    void ResetRoute();
    void Steer(FTimeKeys& K,FVector Destination) const;
    void TrackAim(FTimeKeys& K,FVector Point) const;
    bool bRoute=false;
    FVector RouteSpawn=FVector::ZeroVector, RouteGoal=FVector::ZeroVector;
    FString RouteName,RouteHint,RouteStatus;
    float JumpSpeed=0, Duck=0, Footfall=0, SplitStart=0;
    int32 CheckpointNo=0, TestStart=1, RouteShot=0;
    FRapidsUT Rapids;
    FInfiltrationUT Infil;
    FFinaleUT Finale;
    void FinaleCamera(FMinimalViewInfo& View) const;
    void RetryFinale();
    FTimeKeys PilotFinale();
    int32 RunNode=0;
    float RunWave=0, BridgeFilm=0;
    void BridgeShot(FMinimalViewInfo& View) const;
    void BridgeStep(float Dt,bool Skip);
    float GateWave=0;
    FEchoPracticeUT GatePractice;
    bool bTrainingJump=false, bGateBlocked=false;
    uint32 SessionUT=0;
    uint32 RadioPlayed=0;
    void FirstRadio(int32 Clip);
    FArchiveUT ArchiveUT;
    void ResetArchive();
    void CameraSolid(FVector Center,FVector FullSize);
    void RoutePhoto(int32 Sequence);
    TArray<FBox> CameraBoxes;
    FVector LastFoot=FVector::ZeroVector;
    float AirZ=0, GroundZ=0;
    void DrawEntropy();
    void UpdateEntropy(float Dt);
    void FeedScoreUT();
    bool bLastEntropy=false;
    int32 ScoreCursorUT=0;
    float EntropySweep=0, GlassFault=1;
    FVector EntropyOrigin=FVector::ZeroVector;
    bool bOpening=false;
    float OpenTime=0, RadioTime=0, OutcomeTime=0;
    double DamClock=11820;
    int32 RadioId=-1;
    TWeakObjectPtr<UAudioComponent> RadioVoice;
    void Broadcast(int32 Clip);
    FString Transmission() const;
    void BuildDistrict();
    void DrawDistrict();
    void OpeningCamera(FMinimalViewInfo& View) const;
    void BuildMotorHall(bool Revisit);
    void DrawMotorHall(bool Revisit);
    int32 LegUT=0;
    float RelayLift=0, MemoryTime=0;
    void BuildRun();
    void StepRun(const FTimeKeys& K);
    void DrawRun();
    FTimeKeys PilotRun();
    TArray<FTimePose> TraceUT;
    int32 SpanUT=0;
    void BuildRecall();
    void DrawRecall();
    void StepRecall(const FTimeKeys& K);
    FTimeKeys PilotRecall();
    void BuildArchive();
    void StepArchive(const FTimeKeys& K);
    void DrawArchive();
    FTimeKeys PilotArchive();
    void BuildRapids();
    void StepRapids(float Dt,const FTimeKeys& K);
    void DrawRapids();
    FTimeKeys PilotRapids();
    void BuildInfiltration();
    void StepInfiltration(float Dt,const FTimeKeys& K);
    void DrawInfiltration();
    FTimeKeys PilotInfiltration();
    void SentryStep(float Dt,const FTimeKeys& K);
    void DrawSentries();
    FVector SentryGoal() const;
    FString SentryObjective() const;
    void BuildChamber();
    void DrawObjectives();
    void ShieldInlay(FVector Centre,int32 Side,uint32 Hue);
    void Tutorial(const FTimeKeys& K);
    void EchoLock(const FTimeKeys& K);
    void RecordPose();
    void OpenDoor();
    bool PulseHit(FVector Center,float Radius) const;
    FVector Eye() const;
    FVector Gaze() const;
    FVector2D Facing(FVector TargetPoint) const;
    void ResetLook();
    void Invert();
    FString Chapter() const;
    bool Threat() const;
    int32 LevelNo=1, Swarm=0, Calibrated=0, Selected=1;
    bool bCleared=false, bDoorOpen=false;
    float SwarmTime=0, HitFlash=0, ZoomIn=0, Transition=0;
    float DoorLift=0, FlashAge=0;
    TArray<FSentinelUT> Sentries;
    const FVector Calibrators[2]={FVector(420,-460,175),FVector(420,460,175)};
    const FVector ExitPoint=FVector(1440,0,0);
    const FVector LensPoint=FVector(485,0,290);
    void StepGame(float Dt, FTimeKeys K);
    void RiverStep(float Dt, const FTimeKeys& K);
    void HallStep(float Dt, const FTimeKeys& K);
    void BeginRecording();
    void Damage(int32 Amount);
    void Notice(const FString& Msg, float Time=2.f);
    void Burst(FVector P, uint32 Tint, int32 Count, float Speed=280.f);
    FVector Target() const;
    int32 PadAt(FVector P) const;
    bool Protected() const;
    bool Broken() const { return Armor[0]<=0 && Armor[1]<=0; }
    FTimeKeys ReadInput();
    FTimeKeys TestInput(float Dt);
    bool CheckRules();
    void Play(const FString& Id, float Gain=.7f, bool Loop=false);
    void Mix(float Dt);
    void BuildFacility();
    void SetupWorld();
    void SaveShift();
    bool ReadShift(bool Resume);
    bool bCampaign=false, bSaveFail=false;
    int32 SaveChapter=0,SaveAct=0;
    float SaveSeconds=0;
    UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> AccentLamps;
    void UpdateLights();
    void TidalField();
    void PlaceLayout();
    bool bReel=false;
    int32 ReelFrame=0;
    void CaptureReel();
    bool ArtPart(FName Part,FVector WorldPos,FRotator Rotation,FVector Scale=FVector(1),uint32 Signal=0);
    TMap<FName,int32> ArtIndex;
    void DrawScene();
    void DrawWater();
    void DrawWarden();
    void DrawOperative(int32 Id,const FTimePose& Pose);
    void Ring(FVector C,float Radius,float Width,uint32 RGB,float Glow,int32 Segments=48,float Amount=1,float Spin=0);
    void Box(FVector Center,FVector Size,uint32 RGB,FRotator Rot=FRotator::ZeroRotator,float Glow=0);
    void Drum(FVector Center,float Radius,float Height,uint32 RGB,FRotator Rot=FRotator::ZeroRotator,float Glow=0);
    void Bar(FVector A,FVector B,float Width,uint32 RGB,float Glow=0);
    void Form(int32 Shape,FVector P,FVector Size,FRotator Rot,uint32 RGB,float Glow,int32 Surface=0);
    void Flush();
    UMaterialInstanceDynamic* Paint(uint32 RGB,float Glow,int32 Surface=0);
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Shapes;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> Surfaces;
    UPROPERTY() TMap<uint64,TObjectPtr<UMaterialInstanceDynamic>> Paints;
    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> ActorsUT;
    UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Moves;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WaterMat;
    UPROPERTY() TObjectPtr<UAudioComponent> Score;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> MusicWave;
    TMap<uint64,FBatchUT> StaticGroups, LiveGroups;
    bool bBuilding=false, bRiverScene=false, bTitle=true, bPausedUT=false, bDead=false, bWin=false;
    bool bReverse=false, bBottle=false, bEcho=false, bActive=false, bMuted=false;
    FVector DashDir=FVector::ForwardVector;
    float Elapsed=0, WorldTick=0, FlowTime=0, StageTime=0, Cool=0, Invulnerable=0, Hurt=0, FlipFX=0;
    float DashLeft=0, DashCool=0, ToastLeft=0, Shake=0, PlayerBeam=0, EchoBeam=0, BlockFX=0, CoreFX=0;
    float NextWave=0, NextMark=0, RewindDelay=0, ClockRemainder=0;
    int32 LockFrames=0;
    int32 Falls=0, Blocks=0, Cycles=0, Health=100, Armor[2]={8,8}, Core=18;
    int32 Charged[2]={0,0};
    const FVector Warden=FVector(625,0,0);
    const FVector Pads[2]={FVector(-250,-560,0), FVector(-250,560,0)};
    static constexpr int32 LifeFrames=18*60;
    static constexpr float IceLife=9.f;
    FString Toast, MusicId;
    TMap<FString,TArray<uint8>> Clips;
    TArray<TPair<TWeakObjectPtr<UAudioComponent>,float>> Sounds;
    FTimePose Hero, Echo;
    float WallOpen[2]={0,0};
    int32 LastMove[2]={-1,-1};
    TArray<FTimePose> History;
    TArray<FPoolTile> Tiles;
    TArray<FFlight> Flights;
    TArray<FWaveFront> Waves;
    TArray<FWarning> Marks;
    TArray<FFlash> Sparks;
    FTimeKeys Pending;
    bool bTest=false, bDuet=false;
    int32 RecordedPulses=0;
    int32 TestPhase=0;
    float TestTime=0;
};
