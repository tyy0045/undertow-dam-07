// Static instances are laid out in Blender. Keep the same UE collision,
// camera bounds and interaction logic when changing a room's set dressing.
// -UTDumpStages is an explicit developer-only reconstruction of the
// initial layout and never writes into the authored art folders.
void AUndertow::PlaceLayout()
{
    const FString Key=FString::Printf(TEXT("C%d%s.csv"),LevelNo,bRoute?TEXT("B"):TEXT("A"));
    if(bTest && FParse::Param(FCommandLine::Get(),TEXT("UTDumpStages")))
    {
        if(bDuet || bTitle) return;
        FString Buffer;
        for(const auto& Entry:StaticGroups)
        {
            const bool Custom=bool(Entry.Key>>63);
            const FString ModelName=Entry.Value.Mesh->GetStaticMesh()->GetName();
            const uint32 Tint=uint32(Entry.Key&0xFFFFFF);
            const float Emit=Custom?0.f:float((Entry.Key>>24)&65535)*.01f;
            const int32 Kind=Custom?0:int32((Entry.Key>>40)&255);
            for(const auto& Item:Entry.Value.Forms)
            {
                const auto X=Item.GetTranslation(), S=Item.GetScale3D();
                const auto Q=Item.GetRotation();
                Buffer+=FString::Printf(TEXT("%s,%.6f,%.6f,%.6f,%.9f,%.9f,%.9f,%.9f,%.8f,%.8f,%.8f,%u,%.4f,%d\n"),
                    *ModelName,X.X,X.Y,X.Z,Q.W,Q.X,Q.Y,Q.Z,S.X,S.Y,S.Z,Tint,Emit,Kind);
            }
        }
        const FString Stages=FPaths::ProjectSavedDir()/TEXT("Stages");
        IFileManager::Get().MakeDirectory(*Stages,true);
        FFileHelper::SaveStringToFile(Buffer,*(Stages/Key),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        return;
    }

    TArray<FString> Lines;
    const FString LayoutPath=FPaths::ProjectContentDir()/TEXT("Undertow/Layouts")/Key;
    if(!FFileHelper::LoadFileToStringArray(Lines,*LayoutPath) || Lines.IsEmpty()) return;
    struct FPlacedUT
    {
        FName Name;
        FVector X,Scale;
        FQuat Q;
        int32 Shape,Kind;
        uint32 Tint;
        float Glow;
    };
    TArray<FPlacedUT> Parts;
    Parts.Reserve(Lines.Num());
    TArray<FString> Columns;
    for(const auto& Line:Lines)
    {
        if(Line.IsEmpty()) continue;
        Line.ParseIntoArray(Columns,TEXT(","),false);
        if(Columns.Num()!=14) return;
        FPlacedUT& P=Parts.Emplace_GetRef();
        P.Name=FName(*Columns[0]);
        auto V=[&](int32 I){ return FCString::Atod(*Columns[I]); };
        P.X=FVector(V(1),V(2),V(3));
        P.Q=FQuat(V(5),V(6),V(7),V(4));
        P.Q.Normalize();
        P.Scale=FVector(V(8),V(9),V(10));
        P.Tint=FCString::Atoi(*Columns[11])&0xFFFFFF;
        P.Glow=V(12);
        P.Kind=FCString::Atoi(*Columns[13]);
        P.Shape=P.Name==TEXT("StockPanel")?0:P.Name==TEXT("StockBarrel")?1:P.Name==TEXT("StockDome")?2:P.Name==TEXT("StockFlush")?3:-1;
        if(P.Kind<0 || P.Kind>=Surfaces.Num() || P.X.ContainsNaN() || P.Q.ContainsNaN() || P.Scale.ContainsNaN() ||
            (P.Shape<0 && !Columns[0].StartsWith(TEXT("Station")))) return;
    }
    if(Parts.IsEmpty()) return;
    for(auto& B:StaticGroups) B.Value.Forms.Reset();
    for(const auto& P:Parts)
    {
        if(P.Shape<0) ArtPart(P.Name,P.X,P.Q.Rotator(),P.Scale,P.Tint);
        else Form(P.Shape,P.X,P.Scale*100.,P.Q.Rotator(),P.Tint,P.Glow,P.Kind);
    }
    UE_LOG(LogTemp,Display,TEXT("UT_LAYOUT %s installed %d"),*Key,Parts.Num());
}
