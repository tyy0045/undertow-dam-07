// A save resumes at a playable room or phase boundary. Store the actual
// bridge trace as plain pose data, never a pointer into a live UE world.
namespace UTShift
{
    constexpr uint32 Version=0x07045202;
    FString Path(bool Test)
    {
        return FPaths::ProjectSavedDir()/TEXT("SaveGames")/(Test?TEXT("ReplayCheck.sav"):TEXT("Dam07.sav"));
    }
    void Pose(FArchive& Ar,FTimePose& P)
    {
        Ar<<P.P<<P.Direction<<P.Yaw<<P.Pitch<<P.Step<<P.Moving;
    }
}

bool AUndertow::ReadShift(bool Resume)
{
    const FString File=UTShift::Path(bTest);
    const int64 Size=IFileManager::Get().FileSize(*File);
    TArray<uint8> Bytes;
    if(Size<40 || Size>256*1024 || !FFileHelper::LoadFileToArray(Bytes,*File)) return false;
    FMemoryReader Read(Bytes);
    uint32 Version,Checksum;
    Read<<Version<<Checksum;
    if(Version!=UTShift::Version || Checksum!=FCrc::MemCrc32(Bytes.GetData()+8,Bytes.Num()-8)) return false;
    int32 ChapterNo,Room,Deaths,Count,Act;
    float Time;
    double Clock;
    Read<<ChapterNo<<Room<<Act<<Time<<Clock<<Deaths<<Count;
    if(ChapterNo<1 || ChapterNo>5 || (Room!=0 && Room!=1) || Act<0 || Act>4 ||
        (Act && (ChapterNo!=5 || Room)) || Count<0 || Count>2200 || Time<0 ||
        !FMath::IsFinite(Time) || !FMath::IsFinite(Clock)) return false;
    TArray<FTimePose> Trace;
    Trace.SetNum(Count);
    for(auto& P:Trace)
    {
        UTShift::Pose(Read,P);
        if(Read.IsError() || P.P.ContainsNaN() || P.Direction.ContainsNaN() ||
           !FMath::IsFinite(P.Yaw) || !FMath::IsFinite(P.Pitch) || !FMath::IsFinite(P.Step)) return false;
    }
    if(Read.Tell()!=Bytes.Num()) return false;
    SaveChapter=ChapterNo; SaveAct=Act; SaveSeconds=Time;
    if(!Resume) return true;
    bCampaign=true; bTitle=false; bDuet=false; ++SessionUT; RadioPlayed=0;
    Selected=ChapterNo; Elapsed=Time; DamClock=Clock; Falls=Deaths; SplitStart=Time;
    TraceUT=MoveTemp(Trace);
    if(Act)
    {
        Finale.Act=Act;
        RetryFinale();
        Finale.Survey=FFinaleUT::Reveal;
        const int32 Lines[]={0,14,16,17,18};
        FirstRadio(Lines[Act]);
    }
    else if(Room && ChapterNo!=3)
    {
        LevelNo=ChapterNo; bOpening=false; bWin=bPausedUT=bDead=false;
        bRiverScene=ChapterNo==2; RadioTime=0; BridgeFilm=0;
        EnterRoute();
    }
    else Stage(ChapterNo,ChapterNo==3 && !Room);
    UE_LOG(LogTemp,Display,TEXT("UT_RESUME chapter=%d route=%d act=%d frames=%d"),ChapterNo,Room,Act,Count);
    return true;
}

void AUndertow::SaveShift()
{
    if(!bCampaign || bTitle || bDuet || bWin || Finale.Act>=5) return;
    uint32 Version=UTShift::Version, Checksum=0;
    int32 Count=TraceUT.Num(),Room=bRoute?1:0,Act=LevelNo==5 && !bRoute?Finale.Act:0;
    TArray<uint8> Data;
    FMemoryWriter Write(Data);
    Write<<Version<<Checksum<<LevelNo<<Room<<Act<<Elapsed<<DamClock<<Falls<<Count;
    for(auto& P:TraceUT) UTShift::Pose(Write,P);
    Checksum=FCrc::MemCrc32(Data.GetData()+8,Data.Num()-8);
    Write.Seek(4);
    Write<<Checksum;
    Write.Close();
    const FString PathUT=UTShift::Path(bTest);
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(PathUT),true);
    if(!FFileHelper::SaveArrayToFile(Data,*(PathUT+TEXT(".tmp"))) ||
        !IFileManager::Get().Move(*PathUT,*(PathUT+TEXT(".tmp")),true,false,false,true))
    {
        UE_LOG(LogTemp,Warning,TEXT("UT_SAVE could not write local checkpoint"));
        return;
    }
    SaveChapter=LevelNo; SaveAct=Act; SaveSeconds=Elapsed;
    if(bTest)
    {
        if(!ReadShift(false) || SaveChapter!=LevelNo || SaveAct!=Act)
        {
            bSaveFail=true;
            UE_LOG(LogTemp,Error,TEXT("UT_SAVE round trip failed"));
        }
        else { UE_LOG(LogTemp,Display,TEXT("UT_SAVE verified chapter=%d route=%d act=%d frames=%d"),LevelNo,Room,Act,Count); }
    }
}
