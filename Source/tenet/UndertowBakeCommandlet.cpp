#include "UndertowBakeCommandlet.h"

#if WITH_EDITOR
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "StaticMeshAttributes.h"
#include "UObject/SavePackage.h"
#include "AssetCompilingManager.h"
#include "Serialization/MemoryReader.h"

namespace UTForge
{
    const FString Folder=TEXT("/Game/Undertow/Forge/");
    bool Write(UPackage* Package,UObject* Obj)
    {
        const FString File=FPackageName::LongPackageNameToFilename(Package->GetName(),FPackageName::GetAssetPackageExtension());
        FSavePackageArgs Args;
        Args.TopLevelFlags=RF_Public|RF_Standalone;
        Args.SaveFlags=SAVE_NoError;
        return UPackage::SavePackage(Package,Obj,*File,Args);
    }

    UMaterialInstanceConstant* Coat(FString Tag,UMaterialInterface* Parent,uint32 RGB,uint32 Rough,uint32 Alloy,uint32 Glow)
    {
        const FString NameUT=TEXT("MI_")+Tag;
        const FString Path=Folder+TEXT("Finish/")+NameUT;
        if(FPackageName::DoesPackageExist(Path))
            return LoadObject<UMaterialInstanceConstant>(nullptr,*(Path+TEXT(".")+NameUT));
        auto* Pkg=CreatePackage(*Path);
        auto* MI=NewObject<UMaterialInstanceConstant>(Pkg,*NameUT,RF_Public|RF_Standalone);
        const auto Color=FLinearColor::FromSRGBColor(FColor(RGB>>16,(RGB>>8)&255,RGB&255));
        MI->SetParentEditorOnly(Parent);
        MI->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Tint")),Color);
        MI->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Glow")),Glow*.01f);
        MI->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Rough")),Rough/255.f);
        MI->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Alloy")),Alloy/255.f);
        MI->PostEditChange();
        return Write(Pkg,MI)?MI:nullptr;
    }

    bool Convert(const FString& File,UMaterialInterface* Parent,bool Force)
    {
        FString NameUT=FPaths::GetBaseFilename(File);
        const FString Asset=Folder+NameUT;
        const FString Disk=FPackageName::LongPackageNameToFilename(Asset,FPackageName::GetAssetPackageExtension());
        if(!Force && IFileManager::Get().GetTimeStamp(*Disk)>IFileManager::Get().GetTimeStamp(*File)) return true;
        TArray<uint8> Data;
        if(!FFileHelper::LoadFileToArray(Data,*File) || Data.Num()<16 || FMemory::Memcmp(Data.GetData(),"UTB7",4)) return false;
        FMemoryReader Reader(Data);
        Reader.Seek(4);
        int32 Slots=0,Points=0,Faces=0;
        Reader<<Slots<<Points<<Faces;
        if(Slots<1 || Slots>256 || Points<3 || Faces<1 || Data.Num()!=16ll+20ll*Slots+12ll*Points+76ll*Faces) return false;
        UPackage* Package=CreatePackage(*Asset);
        Package->FullyLoad();
        UStaticMesh* Shape=FindObject<UStaticMesh>(Package,*NameUT);
        if(!Shape) Shape=NewObject<UStaticMesh>(Package,*NameUT,RF_Public|RF_Standalone);
        Shape->GetStaticMaterials().Reset();
        Shape->SetNumSourceModels(1);
        FMeshDescription Model;
        FStaticMeshAttributes Attr(Model);
        Attr.Register();
        auto Pos=Attr.GetVertexPositions();
        auto Norm=Attr.GetVertexInstanceNormals();
        auto UV=Attr.GetVertexInstanceUVs();
        UV.SetNumChannels(1);
        auto SlotNames=Attr.GetPolygonGroupMaterialSlotNames();
        for(int32 I=0;I<Slots;++I)
        {
            uint32 RGB,Rough,Alloy,Glow,Signal;
            Reader<<RGB<<Rough<<Alloy<<Glow<<Signal;
            FString Tag=FString::Printf(TEXT("%s%06XG%dR%dM%d"),Signal?TEXT("Lamp"):TEXT("Coat"),RGB,Glow,Rough,Alloy);
            auto* Finish=Coat(Tag,Parent,RGB,Rough,Alloy,Glow);
            if(!Finish) return false;
            const FName Slot(*Tag);
            Shape->GetStaticMaterials().Add(FStaticMaterial(Finish,Slot,Slot));
            SlotNames[Model.CreatePolygonGroup()]=Slot;
        }
        Model.ReserveNewVertices(Points);
        Model.ReserveNewVertexInstances(Faces*3);
        Model.ReserveNewTriangles(Faces);
        for(int32 I=0;I<Points;++I)
        {
            FVector3f X;
            Reader<<X.X<<X.Y<<X.Z;
            if(X.ContainsNaN()) return false;
            Pos[Model.CreateVertex()]=X;
        }
        for(int32 I=0;I<Faces;++I)
        {
            int32 Section;
            Reader<<Section;
            if(Section<0 || Section>=Slots) return false;
            FVertexInstanceID IDs[3];
            for(int32 J=0;J<3;++J)
            {
                int32 Id;
                FVector3f N;
                FVector2f ST;
                Reader<<Id<<N.X<<N.Y<<N.Z<<ST.X<<ST.Y;
                if(Id<0 || Id>=Points || N.ContainsNaN() || ST.ContainsNaN()) return false;
                IDs[J]=Model.CreateVertexInstance(FVertexID(Id));
                Norm[IDs[J]]=N;
                UV.Set(IDs[J],0,ST);
            }
            Model.CreateTriangle(FPolygonGroupID(Section),MakeArrayView(IDs));
        }
        auto& Settings=Shape->GetSourceModel(0).BuildSettings;
        Settings.bGenerateLightmapUVs=false;
        Settings.bRecomputeNormals=false;
        Settings.bRecomputeTangents=true;
        Settings.bUseMikkTSpace=false;
        Settings.bUseHighPrecisionTangentBasis=true;
        Shape->CreateMeshDescription(0,MoveTemp(Model));
        Shape->CommitMeshDescription(0);
        Shape->Build(false);
        FAssetCompilingManager::Get().FinishAllCompilation();
        UE_LOG(LogTemp,Display,TEXT("UT_BAKE %s triangles=%d materials=%d"),*NameUT,Faces,Slots);
        return Write(Package,Shape);
    }
}
#endif

UUndertowBakeCommandlet::UUndertowBakeCommandlet()
{
    IsClient=IsServer=false;
    IsEditor=true;
    LogToConsole=true;
}
int32 UUndertowBakeCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
    UMaterialInterface* Parent=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Undertow/M_Metal.M_Metal"));
    if(!Parent) return 1;
    const FString Dir=FPaths::ProjectSavedDir()/TEXT("Forge");
    TArray<FString> Files;
    IFileManager::Get().FindFiles(Files,*(Dir/TEXT("*.utb")),true,false);
    if(!Files.Num()) return 2;
    Files.Sort();
    for(const FString& File:Files)
    {
        if(!UTForge::Convert(Dir/File,Parent,FParse::Param(*Params,TEXT("ForceBake"))))
        {
            UE_LOG(LogTemp,Error,TEXT("UT_BAKE failed %s"),*File);
            return 3;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("UT_BAKE COMPLETE %d"),Files.Num());
    return 0;
#else
    return 1;
#endif
}
