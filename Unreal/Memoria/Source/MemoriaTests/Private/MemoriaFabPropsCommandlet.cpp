#include "MemoriaFabPropsCommandlet.h"
#include "MemoriaRetargetKit.h"
#include "Factories/FbxFactory.h"
#include "Factories/FbxImportUI.h"
#include "Factories/FbxStaticMeshImportData.h"
#include "Factories/TextureFactory.h"
#include "AssetImportTask.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "StaticMeshCompiler.h"
#include "TextureCompiler.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
using namespace MemoriaRetargetKit;
namespace
{
// Folder is where Fab's zip was unpacked under Unreal/ArtSource/Fab; Name is the asset name under /Game/Fab.
struct FFabProp { const TCHAR* Folder; const TCHAR* Name; };
const FFabProp Props[] = {{TEXT("forest_boulder"), TEXT("ForestBoulder")}, {TEXT("mossy_boulder"), TEXT("MossyBoulder")},
    {TEXT("farm_cart"), TEXT("FarmCart")}, {TEXT("castle_arch"), TEXT("CastleArch")}, {TEXT("gate_pillars"), TEXT("GatePillar")},
    {TEXT("dead_tree"), TEXT("DeadTree")}};
// The one file in Dir that ends with Suffix ("*.fbx", "*_BaseColor.jpg").
FString Find(const FString& Dir, const FString& Suffix)
{
    TArray<FString> Files; IFileManager::Get().FindFiles(Files, *(Dir / TEXT("*") + Suffix), true, false);
    return Files.Num() == 1 ? Dir / Files[0] : FString();
}
UTexture2D* ImportTexture(const FString& File, const FString& Path, bool bColor, bool bNormal, bool bForce)
{
    if (!bForce) if (auto* Existing = Load<UTexture2D>(Path)) return Existing;
    auto* Factory = NewObject<UTextureFactory>(); bool bCancelled = false;
    auto* T = Cast<UTexture2D>(Factory->FactoryCreateFile(UTexture2D::StaticClass(), CreatePackage(*Path), *FPackageName::GetShortName(Path),
        RF_Public | RF_Standalone, File, nullptr, GWarn, bCancelled));
    if (!T || bCancelled) return nullptr;
    T->SRGB = bColor; T->LODGroup = TEXTUREGROUP_World; T->MaxTextureSize = 2048;
    T->CompressionSettings = bNormal ? TC_Normalmap : bColor ? TC_Default : TC_Masks;
    T->PostEditChange(); FTextureCompilingManager::Get().FinishCompilation({T});
    return Save(T) ? T : nullptr;
}
template<class T> T* Node(UMaterial* M) { auto* N = NewObject<T>(M); M->GetExpressionCollection().AddExpression(N); return N; }
UMaterialExpressionTextureSample* Sample(UMaterial* M, UTexture2D* Texture, EMaterialSamplerType Type)
{ auto* S = Node<UMaterialExpressionTextureSample>(M); S->Texture = Texture; S->SamplerType = Type; return S; }
// Lit, the scanned colour times a Tint the chapter sets to sit the piece in its light (white by default), with the
// scan's normal, roughness and occlusion.
UMaterial* MakeMaterial(const FString& Path, UTexture2D* Color, UTexture2D* Normal, UTexture2D* Rough, UTexture2D* Occlusion)
{
    auto* M = NewObject<UMaterial>(CreatePackage(*Path), *FPackageName::GetShortName(Path), RF_Public | RF_Standalone);
    M->SetShadingModel(MSM_DefaultLit); M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
    auto* Data = M->GetEditorOnlyData();
    auto* Tint = Node<UMaterialExpressionVectorParameter>(M); Tint->ParameterName = TEXT("Tint"); Tint->DefaultValue = FLinearColor::White;
    auto* Colour = Node<UMaterialExpressionMultiply>(M); Colour->A.Connect(0, Sample(M, Color, SAMPLERTYPE_Color)); Colour->B.Connect(0, Tint);
    Data->BaseColor.Connect(0, Colour);
    Data->Normal.Connect(0, Sample(M, Normal, SAMPLERTYPE_Normal));
    Data->Roughness.Connect(1, Sample(M, Rough, SAMPLERTYPE_Masks));
    if (Occlusion) Data->AmbientOcclusion.Connect(1, Sample(M, Occlusion, SAMPLERTYPE_Masks));
    M->PostEditChange();
    return Save(M) ? M : nullptr;
}
UStaticMesh* ImportMesh(const FString& File, const FString& Path)
{
    auto* Factory = NewObject<UFbxFactory>(); Factory->SetDetectImportTypeOnImport(false);
    auto* UI = Factory->ImportUI.Get();
    UI->MeshTypeToImport = FBXIT_StaticMesh; UI->OriginalImportType = FBXIT_StaticMesh; UI->bAutomatedImportShouldDetectType = false;
    UI->bImportAsSkeletal = false; UI->bImportMesh = true; UI->bImportAnimations = false; UI->bCreatePhysicsAsset = false;
    UI->bImportMaterials = false; UI->bImportTextures = false; UI->bOverrideFullName = true;
    auto* Data = UI->StaticMeshImportData.Get();
    Data->bConvertScene = true; Data->bForceFrontXAxis = false; Data->bConvertSceneUnit = true;
    Data->NormalImportMethod = FBXNIM_ImportNormalsAndTangents; Data->bAutoGenerateCollision = false; Data->bCombineMeshes = true;
    auto* Task = NewObject<UAssetImportTask>(); Task->bAutomated = true; Task->Options = UI; Factory->SetAssetImportTask(Task);
    bool bCancelled = false;
    return Cast<UStaticMesh>(Factory->ImportObject(UStaticMesh::StaticClass(), CreatePackage(*Path), *FPackageName::GetShortName(Path),
        RF_Public | RF_Standalone, File, nullptr, bCancelled));
}
}
UMemoriaFabPropsCommandlet::UMemoriaFabPropsCommandlet()
{ IsClient = false; IsServer = false; IsEditor = true; LogToConsole = true; }
int32 UMemoriaFabPropsCommandlet::Main(const FString& Params)
{
    const bool bForce = Params.Contains(TEXT("-Force"));
    const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../ArtSource/Fab"));
    int32 Made = 0;
    for (const FFabProp& Prop : Props)
    {
        const FString Dir = Root / Prop.Folder, B = FString::Printf(TEXT("/Game/Fab/%s/"), Prop.Name), MeshPath = B + TEXT("SM_") + Prop.Name;
        if (!bForce && Load<UStaticMesh>(MeshPath)) { UE_LOG(LogTemp, Display, TEXT("FAB_PROP_KEPT %s"), Prop.Name); continue; }
        const FString Fbx = Find(Dir, TEXT(".fbx")), ColorFile = Find(Dir, TEXT("_BaseColor.jpg")), NormalFile = Find(Dir, TEXT("_Normal.jpg"));
        const FString RoughFile = Find(Dir, TEXT("_Roughness.jpg")), AoFile = Find(Dir, TEXT("_AO.jpg"));
        if (Fbx.IsEmpty() || ColorFile.IsEmpty() || NormalFile.IsEmpty() || RoughFile.IsEmpty())
        { UE_LOG(LogTemp, Warning, TEXT("FAB_PROP_SOURCE_MISSING %s in %s (download it from Fab, see S404_REVIEW)"), Prop.Name, *Dir); continue; }
        UTexture2D* Color = ImportTexture(ColorFile, B + TEXT("T_") + Prop.Name + TEXT("_Color"), true, false, bForce);
        UTexture2D* Normal = ImportTexture(NormalFile, B + TEXT("T_") + Prop.Name + TEXT("_Normal"), false, true, bForce);
        UTexture2D* Rough = ImportTexture(RoughFile, B + TEXT("T_") + Prop.Name + TEXT("_Roughness"), false, false, bForce);
        UTexture2D* Occlusion = AoFile.IsEmpty() ? nullptr : ImportTexture(AoFile, B + TEXT("T_") + Prop.Name + TEXT("_AO"), false, false, bForce);
        UMaterial* Material = Color && Normal && Rough ? MakeMaterial(B + TEXT("M_") + Prop.Name, Color, Normal, Rough, Occlusion) : nullptr;
        UStaticMesh* Mesh = Material ? ImportMesh(Fbx, MeshPath) : nullptr;
        if (!Mesh) { UE_LOG(LogTemp, Error, TEXT("FAB_PROP_IMPORT_FAILED %s"), Prop.Name); return 1; }
        FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
        for (int32 Slot = 0; Slot < Mesh->GetStaticMaterials().Num(); ++Slot) Mesh->SetMaterial(Slot, Material);
        Mesh->PostEditChange(); FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
        if (!Save(Mesh)) return 1;
        const FBoxSphereBounds Bounds = Mesh->GetBounds();
        UE_LOG(LogTemp, Display, TEXT("FAB_PROP_IMPORTED %s slots=%d size=%.1fx%.1fx%.1f origin=%.1f,%.1f,%.1f"), Prop.Name, Mesh->GetStaticMaterials().Num(),
            Bounds.BoxExtent.X * 2, Bounds.BoxExtent.Y * 2, Bounds.BoxExtent.Z * 2, Bounds.Origin.X, Bounds.Origin.Y, Bounds.Origin.Z);
        ++Made;
    }
    UE_LOG(LogTemp, Display, TEXT("FAB_PROPS_DONE imported=%d"), Made);
    return 0;
}
