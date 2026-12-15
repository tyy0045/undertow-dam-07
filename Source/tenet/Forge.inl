// Native, cooked meshes. Slot names and finish instances come from UndertowBake.
// The same component batches fixed scenery and articulated parts in their
// respective update groups. Only the time lamps need different materials.
bool AUndertow::ArtPart(FName Part,FVector WorldPos,FRotator Rotation,FVector Scale,uint32 Signal)
{
    int32* Index=ArtIndex.Find(Part);
    if(!Index)
    {
        const FString Path=TEXT("/Game/Undertow/Forge/")+Part.ToString();
        UStaticMesh* Geometry=LoadObject<UStaticMesh>(nullptr,*(Path+TEXT(".")+Part.ToString()),nullptr,LOAD_NoWarn);
        Index=&ArtIndex.Add(Part,Geometry?Shapes.Add(Geometry):INDEX_NONE);
        if(!Geometry) { UE_LOG(LogTemp,Warning,TEXT("UT_MISSING %s"),*Path); }
        else if(bTest) { UE_LOG(LogTemp,Display,TEXT("UT_ART %s"),*Part.ToString()); }
    }
    if(*Index==INDEX_NONE) return false;
    const uint64 Id=(1ull<<63) | (uint64(*Index)<<32) | Signal;
    FBatchUT& Group=(bBuilding?StaticGroups:LiveGroups).FindOrAdd(Id);
    if(!Group.Mesh)
    {
        auto* M=NewObject<UInstancedStaticMeshComponent>(this);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCanEverAffectNavigation(false);
        M->SetMobility(EComponentMobility::Movable);
        UStaticMesh* Geometry=Shapes[*Index];
        M->SetStaticMesh(Geometry);
        const auto& Slots=Geometry->GetStaticMaterials();
        const bool Ghost=(Signal & 0x01000000)!=0;
        for(int32 J=0;J<Slots.Num();++J)
        {
            const bool Lamp=Slots[J].MaterialSlotName.ToString().StartsWith(TEXT("Lamp"));
            if(!Ghost && (!Lamp || !Signal)) continue;
            UMaterialInterface* Finish=Slots[J].MaterialInterface;
            if(!Finish) continue;
            auto* Mat=UMaterialInstanceDynamic::Create(Finish,this);
            if(Lamp) Mat->SetVectorParameterValue(TEXT("Tint"),SRGB(Signal&0xFFFFFF));
            else
            {
                FLinearColor Base=FLinearColor::White;
                Finish->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Tint")),Base);
                Mat->SetVectorParameterValue(TEXT("Tint"),Base*FLinearColor(1.2f,.65f,.3f)+SRGB(AmberUT)*.19f);
                Mat->SetScalarParameterValue(TEXT("Glow"),.6f);
            }
            M->SetMaterial(J,Mat);
        }
        M->SetCastShadow(!Ghost);
        M->RegisterComponent();
        Group.Mesh=M;
    }
    Group.Forms.Emplace(Rotation,WorldPos,Scale);
    return true;
}
