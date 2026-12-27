#include "SolarModelsCommandlet.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Algo/AllOf.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

IMPLEMENT_MODULE(FDefaultModuleImpl,SolarwerkAssets)

USolarModelsCommandlet::USolarModelsCommandlet()
{
    IsClient=false;
    IsServer=false;
    IsEditor=true;
    LogToConsole=true;
}

namespace solarimport
{
using FValues=TArray<TSharedPtr<FJsonValue>>;

// Re-use the exact metre-scale authoring geometry, including the original UVs.
// The engine packages stay untouched. Only the game-owned geometry is built
// for clustered rendering, including non-uniformly scaled building instances.
bool BuildSceneryShape(const FString& Shape)
{
    const FString SourcePath=TEXT("/Engine/BasicShapes/")+Shape+TEXT(".")+Shape;
    UStaticMesh* Source=LoadObject<UStaticMesh>(nullptr,*SourcePath);
    FMeshDescription M;
    if(!Source || !Source->CloneMeshDescription(0,M)) return false;
    const FString Name=TEXT("SM_Scene_")+Shape;
    const FString PackagePath=TEXT("/Game/Solarwerk/Models/")+Name;
    const FString File=FPackageName::LongPackageNameToFilename(PackagePath,FPackageName::GetAssetPackageExtension());
    UPackage* Package=CreatePackage(*PackagePath);
    Package->FullyLoad();
    UStaticMesh* Mesh=FindObject<UStaticMesh>(Package,*Name);
    const bool Fresh=!Mesh;
    if(Fresh) Mesh=NewObject<UStaticMesh>(Package,*Name,RF_Public|RF_Standalone);
    Mesh->SetLightingGuid();
    Mesh->SetStaticMaterials(Source->GetStaticMaterials());
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Solarwerk/Surfaces/M_Surface.M_Surface"));
    if(!Surface) return false;
    Mesh->SetMaterial(0,Surface);
    Mesh->SetNumSourceModels(1);
    FMeshBuildSettings& Settings=Mesh->GetSourceModel(0).BuildSettings;
    Settings=Source->GetSourceModel(0).BuildSettings;
    Settings.bGenerateLightmapUVs=false;
    Settings.bRecomputeNormals=false;
    Mesh->GetNaniteSettings().bEnabled=true;
    Mesh->GetNaniteSettings().PositionPrecision=8;
    Mesh->GetNaniteSettings().FallbackRelativeError=0.f;
    Mesh->CreateMeshDescription(0,MoveTemp(M));
    Mesh->CommitMeshDescription(0);
    Mesh->Build(true);
    FStaticMeshCompilingManager::Get().FinishCompilation(MakeArrayView(&Mesh,1));
    if(Mesh->GetNumTriangles(0)<=0 || !Mesh->HasValidNaniteData()) return false;
    if(Fresh) FAssetRegistryModule::AssetCreated(Mesh);
    Package->MarkPackageDirty();
    FSavePackageArgs Save;
    Save.TopLevelFlags=RF_Public|RF_Standalone;
    Save.SaveFlags=SAVE_None;
    if(!UPackage::SavePackage(Package,Mesh,*File,Save)) return false;
    UE_LOG(LogTemp,Display,TEXT("SolarScene %s Nanite ready, fallback triangles=%d"),*Name,Mesh->GetNumTriangles(0));
    return true;
}

bool BuildOne(const FJsonObject& Obj,int32 Id)
{
    const FValues* Vertices=nullptr;
    const FValues* Triangles=nullptr;
    FString Label,Finish;
    if(!Obj.TryGetStringField(TEXT("name"),Label) || !Obj.TryGetStringField(TEXT("finish"),Finish)
       || !Obj.TryGetArrayField(TEXT("vertices"),Vertices) || !Obj.TryGetArrayField(TEXT("triangles"),Triangles)
       || Vertices->Num()<3 || Triangles->Num()<1 || (Finish.IsEmpty() || !Algo::AllOf(Finish,[](TCHAR C){return FChar::IsAlpha(C);}))) return false;
    const FString MatName=FString(TEXT("M_Work_"))+Finish;
    const FString MatPath=TEXT("/Game/Solarwerk/Surfaces/")+MatName+TEXT(".")+MatName;
    auto* Parent=LoadObject<UMaterialInterface>(nullptr,*MatPath);
    if(!Parent)
    {
        UE_LOG(LogTemp,Error,TEXT("Missing surface %s"),*MatPath);
        return false;
    }

    FMeshDescription M;
    FStaticMeshAttributes A(M);
    A.Register();
    auto Points=A.GetVertexPositions();
    auto Normals=A.GetVertexInstanceNormals();
    auto UVs=A.GetVertexInstanceUVs();
    auto Colors=A.GetVertexInstanceColors();
    // UV1 stores an unfiltered per-vertex address into the face movement maps.
    const FValues* First=nullptr;
    if(!(*Vertices)[0]->TryGetArray(First)) return false;
    const bool WithAddress=First->Num()==13;
    UVs.SetNumChannels(WithAddress?2:1);
    const auto Group=M.CreatePolygonGroup();
    A.GetPolygonGroupMaterialSlotNames()[Group]=FName(TEXT("Surface"));
    M.ReserveNewVertices(Vertices->Num());
    M.ReserveNewVertexInstances(Triangles->Num()*3);
    M.ReserveNewTriangles(Triangles->Num());
    struct FCorner
    {
        FVertexID Point;
        FVector3f Normal;
        FVector2f UV;
        FVector2f Address;
        FVector4f Tint;
    };
    TArray<FCorner> Corners;
    Corners.Reserve(Vertices->Num());
    for(const auto& Row:*Vertices)
    {
        const FValues* V=nullptr;
        if(!Row->TryGetArray(V) || (WithAddress?V->Num()!=13:(V->Num()!=8 && V->Num()!=11))) return false;
        double X[13]={0.,0.,0.,0.,0.,0.,0.,0.,255.,255.,255.,0.,0.};
        for(int32 I=0;I<V->Num();++I)
            if(!(*V)[I]->TryGetNumber(X[I]) || !FMath::IsFinite(X[I])) return false;
        const FVector3f Normal=FVector3f(float(X[3]),float(X[4]),float(X[5])).GetSafeNormal();
        if(Normal.IsNearlyZero()) return false;
        auto Channel=[](double S){return uint8(FMath::Clamp(FMath::RoundToInt(S),0,255));};
        const FLinearColor Ink=FLinearColor::FromSRGBColor(FColor(Channel(X[8]),Channel(X[9]),Channel(X[10])));
        const FVertexID P=M.CreateVertex();
        Points[P]=FVector3f(X[0],X[1],X[2]);
        Corners.Add(FCorner{P,Normal,FVector2f(X[6],X[7]),FVector2f(X[11],X[12]),FVector4f(Ink.R,Ink.G,Ink.B,1.f)});
    }
    int32 Degenerate=0;
    for(const auto& Row:*Triangles)
    {
        const FValues* Face=nullptr;
        if(!Row->TryGetArray(Face) || Face->Num()!=3) return false;
        int32 Index[3];
        for(int32 I=0;I<3;++I)
            if(!(*Face)[I]->TryGetNumber(Index[I]) || !Corners.IsValidIndex(Index[I])) return false;
        const auto Base=Points[Corners[Index[0]].Point];
        const auto E1=Points[Corners[Index[1]].Point]-Base;
        const auto E2=Points[Corners[Index[2]].Point]-Base;
        if(FVector3f::CrossProduct(E1,E2).SizeSquared()<1.e-16f){++Degenerate;continue;}
        // Authoring data uses mathematical CCW fronts. UE's triangle order is clockwise.
        FVertexInstanceID Instances[3];
        for(int32 I=0;I<3;++I)
        {
            const FCorner& C=Corners[Index[(3-I)%3]];
            const auto Handle=M.CreateVertexInstance(C.Point);
            Normals[Handle]=C.Normal;
            UVs.Set(Handle,0,C.UV);
            if(WithAddress) UVs.Set(Handle,1,C.Address);
            Colors[Handle]=C.Tint;
            Instances[I]=Handle;
        }
        M.CreateTriangle(Group,MakeArrayView(Instances));
    }
    if(!M.Triangles().Num()) return false;
    const FString Name=FString::Printf(TEXT("SM_Work_%03d"),Id);
    const FString PackagePath=TEXT("/Game/Solarwerk/Models/")+Name;
    const FString File=FPackageName::LongPackageNameToFilename(PackagePath,FPackageName::GetAssetPackageExtension());
    auto* Package=CreatePackage(*PackagePath);
    Package->FullyLoad();
    auto* Mesh=FindObject<UStaticMesh>(Package,*Name);
    const bool Fresh=!Mesh;
    if(Fresh) Mesh=NewObject<UStaticMesh>(Package,*Name,RF_Public|RF_Standalone);
    Mesh->SetLightingGuid();
    Mesh->GetStaticMaterials().Reset();
    Mesh->GetStaticMaterials().Emplace(Parent,FName(TEXT("Surface")),FName(TEXT("Surface")));
    Mesh->SetNumSourceModels(1);
    auto& Settings=Mesh->GetSourceModel(0).BuildSettings;
    Settings.bGenerateLightmapUVs=false;
    Settings.bRecomputeNormals=false;
    Settings.bRecomputeTangents=true;
    Settings.bUseMikkTSpace=true;
    Settings.bUseHighPrecisionTangentBasis=true;
    Settings.bUseFullPrecisionUVs=WithAddress;
    Settings.bRemoveDegenerates=true;
    Mesh->CreateMeshDescription(0,MoveTemp(M));
    Mesh->CommitMeshDescription(0);
    Mesh->Build(true);
    FStaticMeshCompilingManager::Get().FinishCompilation(MakeArrayView(&Mesh,1));
    if(Mesh->GetNumTriangles(0)<=0) return false;
    if(Fresh) FAssetRegistryModule::AssetCreated(Mesh);
    Package->MarkPackageDirty();
    FSavePackageArgs Save;
    Save.TopLevelFlags=RF_Public|RF_Standalone;
    Save.SaveFlags=SAVE_None;
    if(!UPackage::SavePackage(Package,Mesh,*File,Save)) return false;
    UE_LOG(LogTemp,Display,TEXT("SolarModel id=%d name=%s finish=%s points=%d triangles=%d discarded=%d"),
        Id,*Label,*Finish,Vertices->Num(),Mesh->GetNumTriangles(0),Degenerate);
    return true;
}
}

int32 USolarModelsCommandlet::Main(const FString& Params)
{
    const FString Folder=FPaths::ProjectDir()/TEXT("SourceArt/Models");
    FString Prefix;
    FParse::Value(*Params,TEXT("OnlyModel="),Prefix);
    if(Prefix.IsEmpty() || Prefix==TEXT("scenery"))
    {
        for(const TCHAR* Shape:{TEXT("Cube"),TEXT("Cylinder"),TEXT("Sphere")})
            if(!solarimport::BuildSceneryShape(Shape)) return 5;
        if(!Prefix.IsEmpty()) return 0;
    }
    TArray<FString> Files;
    IFileManager::Get().FindFiles(Files,*(Folder/TEXT("*.json")),true,false);
    Files.Sort();
    TSet<int32> Ids;
    for(const auto& File:Files)
    {
        if(!Prefix.IsEmpty() && !File.StartsWith(Prefix)) continue;
        FString Text;
        TSharedPtr<FJsonObject> Document;
        const solarimport::FValues* Meshes=nullptr;
        if(!FFileHelper::LoadFileToString(Text,*(Folder/File)) ||
           !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Document) || !Document ||
           !Document->TryGetArrayField(TEXT("meshes"),Meshes))
        {
            UE_LOG(LogTemp,Error,TEXT("Invalid model document %s"),*File);
            return 2;
        }
        for(const auto& Item:*Meshes)
        {
            const auto Obj=Item->AsObject();
            int32 Id=0;
            if(!Obj || !Obj->TryGetNumberField(TEXT("id"),Id) || Id<10 || Id>126 || Ids.Contains(Id)
               || !solarimport::BuildOne(*Obj,Id))
            {
                UE_LOG(LogTemp,Error,TEXT("Could not compile mesh %d from %s"),Id,*File);
                return 3;
            }
            Ids.Add(Id);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("SolarModel built %d assets"),Ids.Num());
    return Ids.IsEmpty()?4:0;
}
