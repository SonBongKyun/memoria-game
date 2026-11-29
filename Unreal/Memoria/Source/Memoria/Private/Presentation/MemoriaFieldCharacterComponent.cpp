#include "Presentation/MemoriaFieldCharacterComponent.h"
#include "Presentation/MemoriaPresentationMetrics.h"
#include "Presentation/MemoriaVerdanArt.h"
#include "Presentation/MemoriaFieldAnimInstance.h"
#include "Presentation/MemoriaCombatClips.h"
#include "Presentation/MemoriaHeroFinish.h"
#include "Presentation/MemoriaHeroPropMount.h"
#include "Presentation/MemoriaCharacterPersonalityS362.h"
#include "Combat/MemoriaFieldCombatSubsystem.h"
#include "Settings/MemoriaSettingsSubsystem.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_EDITOR
#include "Materials/Material.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialExpressionTransformPosition.h"
#include "MaterialShared.h"
#include "ShaderCompiler.h"
#include "UObject/SavePackage.h"
#include "HAL/FileManager.h"
#include <initializer_list>
#endif
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "ReferenceSkeleton.h"
#include "SkeletalRenderPublic.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "HAL/IConsoleManager.h"
#include "RenderingThread.h"
#include "RenderResource.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"
#include "Misc/PackageName.h"
#include <initializer_list>
namespace
{
const TCHAR* Directions[4] = {TEXT("Down"), TEXT("Up"), TEXT("Left"), TEXT("Right")};
UPaperSprite* LoadAt(const FString& Package)
{ return LoadObject<UPaperSprite>(nullptr, *(Package + TEXT(".") + FPaths::GetBaseFilename(Package)), nullptr, LOAD_NoWarn | LOAD_Quiet); }
FString RiggedPath(const FString& Id, const FString& Prefix, const FString& Suffix = TEXT(""))
{
    const FString Name = Id.Left(1).ToUpper() + Id.Mid(1).ToLower();
    const FString Asset = Prefix + Name + Suffix;
    // S362 immutable prop finish keeps the same original grip/pivot frame.
    if(Prefix==TEXT("SM_") && ((Name==TEXT("Arrel") && Suffix==TEXT("_sword_drawn")) || (Name==TEXT("Elia") && Suffix==TEXT("_staff"))))
    {
        const FString Prop=TEXT("/Game/Memoria/Presentation/Field3D/HeroContactS362/R5/")+Name+TEXT("/")+Asset;
        if(FPackageName::DoesPackageExist(Prop))return Prop;
    }
    // S361 changes only the hero mesh; each existing rig, clip and prop path remains active.
    if((Name==TEXT("Arrel") || Name==TEXT("Elia")) && Prefix==TEXT("SK_") && (Suffix.IsEmpty() || Suffix==TEXT("_Detail")))
    {
        if(Name==TEXT("Arrel"))
        {
            const FString Sole=TEXT("/Game/Memoria/Presentation/Field3D/HeroFinishS362/R4/Arrel/SK_Arrel");
            if(FPackageName::DoesPackageExist(Sole))return Sole;
        }
        const FString Finish=TEXT("/Game/Memoria/Presentation/Field3D/HeroFinishS362/R2/")+Name+TEXT("/SK_")+Name;
        if(FPackageName::DoesPackageExist(Finish))return Finish;
        const FString Hero=TEXT("/Game/Memoria/Presentation/Field3D/HeroPolishS361/R4/")+Name+TEXT("/SK_")+Name;
        if(FPackageName::DoesPackageExist(Hero))return Hero;
    }
    // S360 anatomical NPC rigs and compatible contact-aware loops.
    for(const TCHAR* Person:{TEXT("Traveler"),TEXT("Bureauagent"),TEXT("Guard"),TEXT("Villagerf"),TEXT("Villagerm"),TEXT("Fisherman"),TEXT("Elder"),TEXT("Child"),TEXT("Scholar"),TEXT("Elia"),TEXT("Malet")})
        if(Id.Equals(Person,ESearchCase::IgnoreCase))
        {
            const bool Ambient=FString(Person)!=TEXT("Elia") && FString(Person)!=TEXT("Malet");
            if(Prefix==TEXT("SK_") && (Suffix.IsEmpty() || Suffix==TEXT("_Detail")))
            {
                const FString A=TEXT("SK_")+FString(Person)+(Ambient?TEXT("_Detail"):TEXT(""));
                return TEXT("/Game/Memoria/Presentation/Field3D/HumanoidAnatomyS360/R7/")+FString(Person)+TEXT("/")+A+TEXT(".")+A;
            }
            if(Prefix==TEXT("A_") && (Suffix==TEXT("_Idle") || Suffix==TEXT("_Walk")))
            {
                const FString A=TEXT("A_")+FString(Person)+Suffix;
                return TEXT("/Game/Memoria/Presentation/Field3D/HumanoidAnatomyS360/R7/")+FString(Person)+TEXT("/")+A+TEXT(".")+A;
            }
        }
    if(Prefix==TEXT("SK_") && Suffix.IsEmpty())
    {
        const FString Body=(Id.Equals(TEXT("Husk"),ESearchCase::IgnoreCase) || Id.Equals(TEXT("AshWalker"),ESearchCase::IgnoreCase))?TEXT("AshWalker"):(Id.Equals(TEXT("Thief"),ESearchCase::IgnoreCase) || Id.Equals(TEXT("BeltScavenger"),ESearchCase::IgnoreCase))?TEXT("BeltScavenger"):TEXT("");
        if(!Body.IsEmpty())return TEXT("/Game/Memoria/Presentation/Field3D/HumanoidAnatomyS360/R10/")+Body+TEXT("/SK_")+Body+TEXT(".SK_")+Body;
    }
    // S358 clothing/body revisions remain immutable fallbacks.
    if(Prefix==TEXT("SK_"))
    {
        for(const TCHAR* Ambient:{TEXT("Traveler"),TEXT("Bureauagent"),TEXT("Guard"),TEXT("Villagerf"),TEXT("Villagerm"),TEXT("Fisherman"),TEXT("Elder"),TEXT("Child"),TEXT("Scholar")})
            if(Id.Equals(Ambient,ESearchCase::IgnoreCase) && (Suffix.IsEmpty() || Suffix==TEXT("_Detail")))
                return TEXT("/Game/Memoria/Presentation/Field3D/HumanoidBodiesS358/R3/")+FString(Ambient)+TEXT("/SK_")+Ambient+TEXT("_Detail.SK_")+Ambient+TEXT("_Detail");
        if(Suffix.IsEmpty())
        {
            FString Body;
            if(Id.Equals(TEXT("Husk"),ESearchCase::IgnoreCase) || Id.Equals(TEXT("AshWalker"),ESearchCase::IgnoreCase))Body=TEXT("AshWalker");
            else if(Id.Equals(TEXT("Thief"),ESearchCase::IgnoreCase) || Id.Equals(TEXT("BeltScavenger"),ESearchCase::IgnoreCase))Body=TEXT("BeltScavenger");
            else if(Id.Equals(TEXT("Elia"),ESearchCase::IgnoreCase))Body=TEXT("Elia");
            else if(Id.Equals(TEXT("Malet"),ESearchCase::IgnoreCase))Body=TEXT("Malet");
            if(!Body.IsEmpty())return TEXT("/Game/Memoria/Presentation/Field3D/HumanoidBodiesS358/R3/")+Body+TEXT("/SK_")+Body+TEXT(".SK_")+Body;
        }
    }
    // S357 changes only the two humanoid bodies; identity, safe clips and original props keep their paths.
    if (Prefix == TEXT("SK_") && Suffix.IsEmpty())
    {
        const bool Ash = Id.Equals(TEXT("Husk"), ESearchCase::IgnoreCase) || Id.Equals(TEXT("AshWalker"), ESearchCase::IgnoreCase);
        const bool Scav = Id.Equals(TEXT("Thief"), ESearchCase::IgnoreCase) || Id.Equals(TEXT("BeltScavenger"), ESearchCase::IgnoreCase);
        if (Ash || Scav)
        {
            const FString Revision = Ash ? TEXT("AshWalker") : TEXT("BeltScavenger");
            const FString RevisedAsset = TEXT("SK_") + Revision;
            return TEXT("/Game/Memoria/Presentation/Field3D/HumanoidFacesS357/R4/") + Revision + TEXT("/") + RevisedAsset + TEXT(".") + RevisedAsset;
        }
    }
    // S356 revision bodies share original humanoid rigs; animation/prop fallbacks stay below.
    for (const TCHAR* Revision : {TEXT("Elia"), TEXT("Malet"), TEXT("AshWalker"), TEXT("BeltScavenger"), TEXT("VoidWisp"), TEXT("MemoryLeech")})
        if (Id.Equals(Revision, ESearchCase::IgnoreCase))
        {
            const FString RevisedAsset = Prefix + FString(Revision) + Suffix;
            return (FString(Revision)==TEXT("AshWalker") || FString(Revision)==TEXT("BeltScavenger")
                ? TEXT("/Game/Memoria/Presentation/Field3D/CharacterUpgradeS356/HeadRefinement/")
                : TEXT("/Game/Memoria/Presentation/Field3D/CharacterUpgradeS356/Accepted/")) + FString(Revision) + TEXT("/") + RevisedAsset + TEXT(".") + RevisedAsset;
        }
    return TEXT("/Game/Memoria/Presentation/Field3D/") + Name + TEXT("/") + Asset + TEXT(".") + Asset;
}
template<class T> T* RiggedAsset(const FString& Id, const FString& Prefix, const FString& Suffix = TEXT(""))
{
    if (auto* Revised = LoadObject<T>(nullptr, *RiggedPath(Id, Prefix, Suffix), nullptr, LOAD_NoWarn | LOAD_Quiet)) return Revised;
    const FString Name = Id.Left(1).ToUpper() + Id.Mid(1).ToLower();
    const FString Asset = Prefix + Name + Suffix;
    const FString Original = TEXT("/Game/Memoria/Presentation/Field3D/") + Name + TEXT("/") + Asset + TEXT(".") + Asset;
    return LoadObject<T>(nullptr, *Original, nullptr, LOAD_NoWarn | LOAD_Quiet);
}
bool HasRigged(const FString& Id)
{
    return RiggedAsset<USkeletalMesh>(Id, TEXT("SK_")) &&
        RiggedAsset<UAnimSequence>(Id, TEXT("A_"), TEXT("_Idle")) &&
        RiggedAsset<UAnimSequence>(Id, TEXT("A_"), TEXT("_Walk"));
}
FString HD(const FString& Id, const FString& Name) { return FString::Printf(TEXT("/Game/Memoria/Presentation/FieldHD/SPR_%s_%s"), *Id, *Name); }
// Saved field looks. The graphs match the old editor-only materials, and the cooker packs these assets.
const TCHAR* EliaHairPackageName = TEXT("/Game/Memoria/Presentation/FieldLooks/M_EliaHair");
const TCHAR* EliaHairObjectPath = TEXT("/Game/Memoria/Presentation/FieldLooks/M_EliaHair.M_EliaHair");
const TCHAR* TobiasCoatPackageName = TEXT("/Game/Memoria/Presentation/FieldLooks/M_TobiasCoat");
const TCHAR* TobiasCoatObjectPath = TEXT("/Game/Memoria/Presentation/FieldLooks/M_TobiasCoat.M_TobiasCoat");
const TCHAR* HannaLookPackageName = TEXT("/Game/Memoria/Presentation/FieldLooks/M_HannaLook");
const TCHAR* HannaLookObjectPath = TEXT("/Game/Memoria/Presentation/FieldLooks/M_HannaLook.M_HannaLook");
const TCHAR* ScarredManLookPackageName = TEXT("/Game/Memoria/Presentation/FieldLooks/M_ScarredMan");
const TCHAR* ScarredManLookObjectPath = TEXT("/Game/Memoria/Presentation/FieldLooks/M_ScarredMan.M_ScarredMan");
#if WITH_EDITOR
// M_NaturalHuman and M_HeroFinish have no tint parameter. These saved copies keep the vertex-color
// person and recolour only cloth (coat) or the hair band (vertex alpha .10–.35).
bool SaveFieldLook(const TCHAR* PackageName, bool bHair)
{
    UPackage* Package = CreatePackage(PackageName);
    if (!Package) return false;
    const FString AssetName = FPaths::GetBaseFilename(PackageName);
    UMaterial* Surface = NewObject<UMaterial>(Package, *AssetName, RF_Public | RF_Standalone);
    if (!Surface) return false;
    Surface->SetShadingModel(MSM_DefaultLit);
    Surface->SetUsageByFlag(MATUSAGE_SkeletalMesh, true);
    if (bHair) Surface->SetUsageByFlag(MATUSAGE_MorphTargets, true);
    Surface->TwoSided = true;
    auto* Regions = NewObject<UMaterialExpressionVertexColor>(Surface);
    auto* UV = NewObject<UMaterialExpressionTextureCoordinate>(Surface);
    auto* Category = NewObject<UMaterialExpressionComponentMask>(Surface);
    Surface->GetExpressionCollection().AddExpression(Regions);
    Surface->GetExpressionCollection().AddExpression(UV);
    Surface->GetExpressionCollection().AddExpression(Category);
    Category->Input.Connect(4, Regions);
    Category->R = true;
    auto AddCustom = [&](const FString& Code, ECustomMaterialOutputType Type, std::initializer_list<TPair<FName, UMaterialExpression*>> Inputs)
    {
        auto* Node = NewObject<UMaterialExpressionCustom>(Surface);
        Surface->GetExpressionCollection().AddExpression(Node);
        Node->Code = Code;
        Node->OutputType = Type;
        for (const TPair<FName, UMaterialExpression*>& Pair : Inputs)
        {
            FCustomInput Input;
            Input.InputName = Pair.Key;
            Input.Input.Connect(0, Pair.Value);
            Node->Inputs.Add(Input);
        }
        return Node;
    };
    UMaterialExpressionCustom* Color = nullptr;
    UMaterialExpressionCustom* Rough = nullptr;
    UMaterialExpressionCustom* Spec = nullptr;
    if (bHair)
    {
        Color = AddCustom(TEXT("float hair=step(.10,A)*(1-step(.35,A));float3 silver=float3(0.80,0.82,0.84);return lerp(C.rgb,silver,hair);"), CMOT_Float3, {{TEXT("C"), Regions}, {TEXT("A"), Category}});
        Rough = AddCustom(TEXT("return A<.1?.59:(A<.35?.43:(A<.65?.82:(A<.9?.32:.18)));"), CMOT_Float1, {{TEXT("A"), Category}});
        Spec = AddCustom(TEXT("return A<.1?.25:(A<.35?.30:(A<.65?.22:.48));"), CMOT_Float1, {{TEXT("A"), Category}});
    }
    else
    {
        Color = AddCustom(TEXT("float cloth=1-step(.10,abs(Category-.75));float weave=1-cloth*.035*(.5+.5*sin(UV.x*447)*sin(UV.y*393));float3 ink=float3(0.10,0.075,0.055);return lerp(C.rgb,ink,cloth)*weave;"), CMOT_Float3, {{TEXT("C"), Regions}, {TEXT("Category"), Category}, {TEXT("UV"), UV}});
        Rough = AddCustom(TEXT("return Category>.92?.40:(Category<.12?.66:(Category<.62?.73:.89));"), CMOT_Float1, {{TEXT("Category"), Category}});
        Spec = AddCustom(TEXT("return Category<.12?.28:(Category>.92?.48:.20);"), CMOT_Float1, {{TEXT("Category"), Category}});
    }
    if (UMaterialEditorOnlyData* Editor = Surface->GetEditorOnlyData())
    {
        Editor->BaseColor.Connect(0, Color);
        Editor->Roughness.Connect(0, Rough);
        Editor->Specular.Connect(0, Spec);
    }
    Surface->PostEditChange();
    if (GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
    const FMaterialResource* Resource = Surface->GetMaterialResource(GMaxRHIShaderPlatform);
    if (!Resource || Resource->GetCompileErrors().Num()) return false;
    const FString File = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    Args.SaveFlags = SAVE_NoError;
    return UPackage::SavePackage(Package, Surface, *File, Args);
}
#endif
UMaterialInterface* FieldLook(const TCHAR* PackageName, const TCHAR* ObjectPath, bool bHair)
{
    static TStrongObjectPtr<UMaterialInterface> HairHeld;
    static TStrongObjectPtr<UMaterialInterface> CoatHeld;
    TStrongObjectPtr<UMaterialInterface>& Held = bHair ? HairHeld : CoatHeld;
    if (Held.IsValid()) return Held.Get();
#if WITH_EDITOR
    // Cook is a commandlet. It must load the assets already on disk, not author new ones.
    if (!IsRunningCommandlet() && !FPackageName::DoesPackageExist(PackageName))
    {
        static bool bTriedHair = false;
        static bool bTriedCoat = false;
        bool& bTried = bHair ? bTriedHair : bTriedCoat;
        if (!bTried)
        {
            bTried = true;
            SaveFieldLook(PackageName, bHair);
        }
    }
#endif
    if (UMaterialInterface* Loaded = LoadObject<UMaterialInterface>(nullptr, ObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet))
    {
        Held.Reset(Loaded);
        return Loaded;
    }
    return nullptr;
}
#if WITH_EDITOR
// Villagerf has one NaturalHumanRegions slot, so the coat and the white streaks share this graph.
// Hat, band, patch and bag are props. Local Z is the mesh frame: feet at 0, crown near 165.
bool SaveHannaLook()
{
    UPackage* Package = CreatePackage(HannaLookPackageName);
    if (!Package) return false;
    UMaterial* Surface = NewObject<UMaterial>(Package, TEXT("M_HannaLook"), RF_Public | RF_Standalone);
    if (!Surface) return false;
    Surface->SetShadingModel(MSM_DefaultLit);
    Surface->SetUsageByFlag(MATUSAGE_SkeletalMesh, true);
    Surface->TwoSided = true;
    auto* Regions = NewObject<UMaterialExpressionVertexColor>(Surface);
    auto* UV = NewObject<UMaterialExpressionTextureCoordinate>(Surface);
    auto* Category = NewObject<UMaterialExpressionComponentMask>(Surface);
    auto* World = NewObject<UMaterialExpressionWorldPosition>(Surface);
    auto* Local = NewObject<UMaterialExpressionTransformPosition>(Surface);
    Surface->GetExpressionCollection().AddExpression(Regions);
    Surface->GetExpressionCollection().AddExpression(UV);
    Surface->GetExpressionCollection().AddExpression(Category);
    Surface->GetExpressionCollection().AddExpression(World);
    Surface->GetExpressionCollection().AddExpression(Local);
    Category->Input.Connect(4, Regions);
    Category->R = true;
    World->WorldPositionShaderOffset = WPT_ExcludeAllShaderOffsets;
    Local->TransformSourceType = TRANSFORMPOSSOURCE_World;
    Local->TransformType = TRANSFORMPOSSOURCE_Local;
    Local->Input.Connect(0, World);
    auto AddCustom = [&](const FString& Code, ECustomMaterialOutputType Type, std::initializer_list<TPair<FName, UMaterialExpression*>> Inputs)
    {
        auto* Node = NewObject<UMaterialExpressionCustom>(Surface);
        Surface->GetExpressionCollection().AddExpression(Node);
        Node->Code = Code;
        Node->OutputType = Type;
        for (const TPair<FName, UMaterialExpression*>& Pair : Inputs)
        {
            FCustomInput Input;
            Input.InputName = Pair.Key;
            Input.Input.Connect(0, Pair.Value);
            Node->Inputs.Add(Input);
        }
        return Node;
    };
    UMaterialExpressionCustom* Color = AddCustom(
        TEXT("float cloth=1-step(.10,abs(Category-.75));float skin=1-step(.12,Category);float upper=smoothstep(148.0,156.0,Local.z);float face=smoothstep(-2.0,4.0,Local.x);float crown=skin*upper*(1.0-face);float strand=frac(sin(dot(Local.xy,float2(17.1,41.7)))*43758.5453);float3 silver=float3(0.86,0.87,0.85);float3 hair=lerp(C.rgb,silver,step(.55,strand));float weave=1-cloth*.035*(.5+.5*sin(UV.x*447)*sin(UV.y*393));float3 grey=float3(0.34,0.35,0.36);return lerp(lerp(C.rgb,hair,crown),grey,cloth)*weave;"),
        CMOT_Float3, {{TEXT("C"), Regions}, {TEXT("Category"), Category}, {TEXT("UV"), UV}, {TEXT("Local"), Local}});
    UMaterialExpressionCustom* Rough = AddCustom(TEXT("return Category>.92?.40:(Category<.12?.66:(Category<.62?.73:.89));"), CMOT_Float1, {{TEXT("Category"), Category}});
    UMaterialExpressionCustom* Spec = AddCustom(TEXT("return Category<.12?.28:(Category>.92?.48:.20);"), CMOT_Float1, {{TEXT("Category"), Category}});
    if (UMaterialEditorOnlyData* Editor = Surface->GetEditorOnlyData())
    {
        Editor->BaseColor.Connect(0, Color);
        Editor->Roughness.Connect(0, Rough);
        Editor->Specular.Connect(0, Spec);
    }
    Surface->PostEditChange();
    if (GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
    const FMaterialResource* Resource = Surface->GetMaterialResource(GMaxRHIShaderPlatform);
    if (!Resource || Resource->GetCompileErrors().Num())
    {
        if (Resource)
        {
            for (const FString& CompileError : Resource->GetCompileErrors())
                UE_LOG(LogTemp, Error, TEXT("Hanna look: %s"), *CompileError);
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("Hanna look: no material resource"));
        }
        return false;
    }
    const FString File = FPackageName::LongPackageNameToFilename(HannaLookPackageName, FPackageName::GetAssetPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    Args.SaveFlags = SAVE_NoError;
    return UPackage::SavePackage(Package, Surface, *File, Args);
}
#endif
UMaterialInterface* HannaFieldLook()
{
    static TStrongObjectPtr<UMaterialInterface> Held;
    if (Held.IsValid()) return Held.Get();
#if WITH_EDITOR
    if (!IsRunningCommandlet() && !FPackageName::DoesPackageExist(HannaLookPackageName))
    {
        static bool bTried = false;
        if (!bTried)
        {
            bTried = true;
            SaveHannaLook();
        }
    }
#endif
    if (UMaterialInterface* Loaded = LoadObject<UMaterialInterface>(nullptr, HannaLookObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet))
    {
        Held.Reset(Loaded);
        return Loaded;
    }
    return nullptr;
}
#if WITH_EDITOR
// Unlit vertex color, no emissive. The coat, hair, skin and scar are painted
// into this mesh's own color buffer. A flat constant turned the whole body one grey.
bool SaveScarredManLook()
{
    UPackage* Package = CreatePackage(ScarredManLookPackageName);
    if (!Package) return false;
    if (UObject* Existing = StaticFindObject(UMaterial::StaticClass(), Package, TEXT("M_ScarredMan")))
    {
        Existing->ClearFlags(RF_Standalone | RF_Public);
        Existing->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional | REN_DoNotDirty);
    }
    UMaterial* Surface = NewObject<UMaterial>(Package, TEXT("M_ScarredMan"), RF_Public | RF_Standalone);
    if (!Surface) return false;
    Surface->SetShadingModel(MSM_Unlit);
    Surface->SetUsageByFlag(MATUSAGE_SkeletalMesh, true);
    Surface->TwoSided = true;
    auto* Ink = NewObject<UMaterialExpressionVertexColor>(Surface);
    Surface->GetExpressionCollection().AddExpression(Ink);
    if (UMaterialEditorOnlyData* Editor = Surface->GetEditorOnlyData())
    {
        Editor->BaseColor.Connect(0, Ink);
    }
    Surface->PostEditChange();
    if (GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
    const FMaterialResource* Resource = Surface->GetMaterialResource(GMaxRHIShaderPlatform);
    if (!Resource || Resource->GetCompileErrors().Num())
    {
        if (Resource)
        {
            for (const FString& CompileError : Resource->GetCompileErrors())
                UE_LOG(LogTemp, Error, TEXT("Scarred man look: %s"), *CompileError);
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("Scarred man look: no material resource"));
        }
        return false;
    }
    const FString File = FPackageName::LongPackageNameToFilename(ScarredManLookPackageName, FPackageName::GetAssetPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    Args.SaveFlags = SAVE_NoError;
    return UPackage::SavePackage(Package, Surface, *File, Args);
}
#endif
// Pale unlit ink for the one scar bar. The coat material stays a separate asset.
UMaterialInterface* ScarredLineInk()
{
#if WITH_EDITOR
    static TStrongObjectPtr<UMaterial> Held;
    if (Held.IsValid()) return Held.Get();
    UMaterial* Surface = NewObject<UMaterial>(GetTransientPackage(), TEXT("M_ScarredLine"), RF_Transient);
    if (!Surface) return nullptr;
    Surface->SetShadingModel(MSM_Unlit);
    Surface->TwoSided = true;
    Surface->SetUsageByFlag(MATUSAGE_StaticMesh, true);
    auto* Pale = NewObject<UMaterialExpressionConstant3Vector>(Surface);
    Surface->GetExpressionCollection().AddExpression(Pale);
    Pale->Constant = FLinearColor(0.78f, 0.70f, 0.62f);
    if (UMaterialEditorOnlyData* Editor = Surface->GetEditorOnlyData())
    {
        Editor->BaseColor.Connect(0, Pale);
    }
    Surface->PostEditChange();
    if (GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
    Held.Reset(Surface);
    return Surface;
#else
    return nullptr;
#endif
}
// Grey unlit cloth. The skeletal color buffer is rewritten, and the coat pixel still
// samples the donor. A static mesh is the path that has actually shown up in the shot.
UMaterialInterface* ScarredCoatInk()
{
#if WITH_EDITOR
    static TStrongObjectPtr<UMaterial> Held;
    if (Held.IsValid()) return Held.Get();
    UMaterial* Surface = NewObject<UMaterial>(GetTransientPackage(), TEXT("M_ScarredCoat"), RF_Transient);
    if (!Surface) return nullptr;
    Surface->SetShadingModel(MSM_Unlit);
    Surface->TwoSided = true;
    Surface->SetUsageByFlag(MATUSAGE_StaticMesh, true);
    auto* Grey = NewObject<UMaterialExpressionConstant3Vector>(Surface);
    Surface->GetExpressionCollection().AddExpression(Grey);
    Grey->Constant = FLinearColor(0.40f, 0.42f, 0.46f);
    if (UMaterialEditorOnlyData* Editor = Surface->GetEditorOnlyData())
    {
        Editor->BaseColor.Connect(0, Grey);
    }
    Surface->PostEditChange();
    if (GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
    Held.Reset(Surface);
    return Surface;
#else
    return nullptr;
#endif
}
UMaterialInterface* ScarredManFieldLook()
{
    static TStrongObjectPtr<UMaterialInterface> Held;
#if WITH_EDITOR
    auto VertexColored = [](const UMaterialInterface* Mat) -> bool
    {
        const UMaterial* Source = Mat ? Mat->GetMaterial() : nullptr;
        const UMaterialEditorOnlyData* Editor = Source ? Source->GetEditorOnlyData() : nullptr;
        return Editor && Cast<UMaterialExpressionVertexColor>(Editor->BaseColor.Expression) != nullptr;
    };
    if (Held.IsValid() && VertexColored(Held.Get())) return Held.Get();
    if (!IsRunningCommandlet())
    {
        UMaterialInterface* Loaded = LoadObject<UMaterialInterface>(nullptr, ScarredManLookObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
        if (!VertexColored(Loaded))
        {
            static bool bTried = false;
            if (!bTried)
            {
                bTried = true;
                SaveScarredManLook();
            }
        }
    }
#else
    if (Held.IsValid()) return Held.Get();
#endif
    if (UMaterialInterface* Loaded = LoadObject<UMaterialInterface>(nullptr, ScarredManLookObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet))
    {
        Held.Reset(Loaded);
        return Loaded;
    }
    return nullptr;
}
// The confession seal is a thin plate on the coat, not a box held in front of the chest.
// X is forward in the imported frame. The engine cube is 100cm, so scale X .012 is 1.2cm thick.
FVector TobiasBadgeOffset(USkeletalMeshComponent* Skeletal, FName Bone)
{
    const FVector Fallback(11.f, 0.f, 8.f);
    if (!Skeletal || Bone.IsNone()) return Fallback;
    const FVector Origin = Skeletal->GetSocketTransform(Bone, RTS_Component).GetLocation();
    TArray<FFinalSkinVertex> Vertices;
    Skeletal->GetCPUSkinnedVertices(Vertices, 0);
    float MaxForward = -1.e9f;
    FVector Sum = FVector::ZeroVector;
    int32 Count = 0;
    for (const FFinalSkinVertex& Vertex : Vertices)
    {
        const FVector P(Vertex.Position.X, Vertex.Position.Y, Vertex.Position.Z);
        if (P.X < Origin.X - 1.f) continue;
        if (FMath::Abs(P.Y - Origin.Y) > 12.f) continue;
        if (P.Z < Origin.Z - 4.f || P.Z > Origin.Z + 18.f) continue;
        MaxForward = FMath::Max(MaxForward, P.X);
        Sum += P;
        ++Count;
    }
    if (Count < 12) return Fallback;
    const FVector Center = Sum / static_cast<float>(Count);
    constexpr float HalfThickness = 0.6f;
    constexpr float Clearance = 0.25f;
    return FVector(MaxForward + HalfThickness + Clearance - Origin.X, Center.Y - Origin.Y, Center.Z - Origin.Z);
}
// Garment triangles only (cloth alpha ~0.75, leather ~0.5). Skin and hair stay on the skeletal mesh.
// TangentZ on this donor points into the body, so a small along-normal inflate stayed under the brown coat.
FVector CoatShellPoint(const FFinalSkinVertex& Vertex, float Inflate)
{
    const FVector P(Vertex.Position);
    FVector N(Vertex.TangentZ.ToFVector3f());
    FVector Radial(P.X, P.Y, 0.f);
    if (!Radial.Normalize()) Radial = FVector::XAxisVector;
    if (FVector::DotProduct(N, Radial) < 0.f) N *= -1.f;
    if (N.IsNearlyZero()) N = Radial;
    // Sit outside the donor so the black skeletal draw does not hide the shell.
    return P + N * Inflate;
}
UStaticMesh* BuildGreyCoatShell(const TArray<FFinalSkinVertex>& Verts, const FColorVertexBuffer& Colors, const FSkeletalMeshLODRenderData& LOD, UMaterialInterface* Coat, int32& OutTriangles, FLinearColor Tint, bool bFace = false, float MinZ = 0.f)
{
    OutTriangles = 0;
    if (!Coat || !LOD.MultiSizeIndexContainer.IsIndexBufferValid()) return nullptr;
    const int32 ColorCount = static_cast<int32>(Colors.GetNumVertices());
    if (ColorCount <= 0 || Verts.Num() != ColorCount) return nullptr;
    TArray<uint32> Indices;
    LOD.MultiSizeIndexContainer.GetIndexBuffer(Indices);
    if (Indices.Num() < 3) return nullptr;
    FMeshDescription Description;
    FStaticMeshAttributes Attributes(Description);
    Attributes.Register();
    Attributes.GetVertexInstanceUVs().SetNumChannels(1);
    const FPolygonGroupID Group = Description.CreatePolygonGroup();
    Attributes.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Coat");
    auto Garment = [](uint8 Alpha)
    {
        const float Tone = Alpha / 255.f;
        return FMath::Abs(Tone - 0.75f) < 0.08f || FMath::Abs(Tone - 0.50f) < 0.08f;
    };
    for (int32 Index = 0; Index + 2 < Indices.Num(); Index += 3)
    {
        const uint32 I0 = Indices[Index], I1 = Indices[Index + 1], I2 = Indices[Index + 2];
        if (I0 >= static_cast<uint32>(ColorCount) || I1 >= static_cast<uint32>(ColorCount) || I2 >= static_cast<uint32>(ColorCount)) continue;
        auto FaceSkin = [&](uint32 Vert)
        {
            const FColor Sample = Colors.VertexColor(Vert);
            if (Sample.A >= 20) return false;
            if (Sample.R < 40 && Sample.G < 40 && Sample.B < 40) return false;
            return Verts[Vert].Position.Z > MinZ;
        };
        if (bFace)
        {
            if (!FaceSkin(I0) || !FaceSkin(I1) || !FaceSkin(I2)) continue;
        }
        else if (!Garment(Colors.VertexColor(I0).A) || !Garment(Colors.VertexColor(I1).A) || !Garment(Colors.VertexColor(I2).A)) continue;
        auto Place = [&](uint32 Vert)
        {
            // The man camera sits on +X. Both shells step toward it so the black body does not cover them.
            return bFace ? CoatShellPoint(Verts[Vert], 2.f) + FVector(1.5f, 0.f, 0.f) : CoatShellPoint(Verts[Vert], 3.5f) + FVector(6.f, 0.f, 0.f);
        };
        const FVector Points[3] = { Place(I0), Place(I1), Place(I2) };
        // BasicShapeMaterial is one-sided. Emit both windings so the camera side still draws.
        for (int32 Side = 0; Side < 2; ++Side)
        {
            const int32 Order[3] = {0, Side == 0 ? 1 : 2, Side == 0 ? 2 : 1};
            const FVector& A = Points[Order[0]];
            const FVector& B = Points[Order[1]];
            const FVector& C = Points[Order[2]];
            const FVector Normal = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
            if (Normal.IsNearlyZero()) continue;
            TArray<FVertexInstanceID> Instances;
            Instances.Reserve(3);
            const FVector Corners[3] = {A, B, C};
            for (int32 Corner = 0; Corner < 3; ++Corner)
            {
                const FVertexID Vertex = Description.CreateVertex();
                Attributes.GetVertexPositions()[Vertex] = FVector3f(Corners[Corner]);
                const FVertexInstanceID Instance = Description.CreateVertexInstance(Vertex);
                Instances.Add(Instance);
                Attributes.GetVertexInstanceNormals()[Instance] = FVector3f(Normal);
                const FVector Tangent = (B - A).GetSafeNormal();
                Attributes.GetVertexInstanceTangents()[Instance] = FVector3f(Tangent.IsNearlyZero() ? FVector::XAxisVector : Tangent);
                Attributes.GetVertexInstanceBinormalSigns()[Instance] = 1.f;
                Attributes.GetVertexInstanceColors()[Instance] = FVector4f(Tint.R, Tint.G, Tint.B, 1.f);
                Attributes.GetVertexInstanceUVs().Set(Instance, 0, FVector2f(0.f, 0.f));
            }
            Description.CreatePolygon(Group, Instances);
            ++OutTriangles;
        }
    }
    if (OutTriangles <= 0) return nullptr;
    const FName MeshName = MakeUniqueObjectName(GetTransientPackage(), UStaticMesh::StaticClass(), bFace ? TEXT("SM_FaceSkin") : TEXT("SM_CoatCloth"));
    UStaticMesh* Mesh = NewObject<UStaticMesh>(GetTransientPackage(), MeshName, RF_Transient);
    if (!Mesh) return nullptr;
    Mesh->GetNaniteSettings().bEnabled = false;
    Mesh->GetStaticMaterials().Add(FStaticMaterial(Coat, TEXT("Coat")));
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild = true;
    Params.bCommitMeshDescription = false;
    Params.bBuildSimpleCollision = false;
    Params.bMarkPackageDirty = false;
    if (!Mesh->BuildFromMeshDescriptions({&Description}, Params)) return nullptr;
    return Mesh;
}
// Same 100cm cube as BasicShapes/Cube, with a pale vertex color so the unlit view-mode material stays faded.
UStaticMesh* BuildPaleCube(UMaterialInterface* Ink, const FLinearColor& Tint)
{
    if (!Ink) return nullptr;
    FMeshDescription Description;
    FStaticMeshAttributes Attributes(Description);
    Attributes.Register();
    Attributes.GetVertexInstanceUVs().SetNumChannels(1);
    const FPolygonGroupID Group = Description.CreatePolygonGroup();
    Attributes.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Scar");
    const FVector Corners[8] = {
        FVector(-50.f, -50.f, -50.f), FVector(50.f, -50.f, -50.f), FVector(50.f, 50.f, -50.f), FVector(-50.f, 50.f, -50.f),
        FVector(-50.f, -50.f, 50.f), FVector(50.f, -50.f, 50.f), FVector(50.f, 50.f, 50.f), FVector(-50.f, 50.f, 50.f)
    };
    const int32 Quads[6][4] = {{0, 1, 2, 3}, {4, 7, 6, 5}, {0, 4, 5, 1}, {1, 5, 6, 2}, {2, 6, 7, 3}, {3, 7, 4, 0}};
    const FVector4f Color(Tint.R, Tint.G, Tint.B, 1.f);
    for (const int32 (&Quad)[4] : Quads)
    {
        const int32 Tris[2][3] = {{Quad[0], Quad[1], Quad[2]}, {Quad[0], Quad[2], Quad[3]}};
        for (const int32 (&Tri)[3] : Tris)
        {
            for (int32 Side = 0; Side < 2; ++Side)
            {
                const int32 Order[3] = {Tri[0], Side == 0 ? Tri[1] : Tri[2], Side == 0 ? Tri[2] : Tri[1]};
                const FVector& A = Corners[Order[0]];
                const FVector& B = Corners[Order[1]];
                const FVector& C = Corners[Order[2]];
                const FVector Normal = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
                if (Normal.IsNearlyZero()) continue;
                TArray<FVertexInstanceID> Instances;
                const FVector P[3] = {A, B, C};
                for (int32 Corner = 0; Corner < 3; ++Corner)
                {
                    const FVertexID Vertex = Description.CreateVertex();
                    Attributes.GetVertexPositions()[Vertex] = FVector3f(P[Corner]);
                    const FVertexInstanceID Instance = Description.CreateVertexInstance(Vertex);
                    Instances.Add(Instance);
                    Attributes.GetVertexInstanceNormals()[Instance] = FVector3f(Normal);
                    Attributes.GetVertexInstanceTangents()[Instance] = FVector3f(FVector::XAxisVector);
                    Attributes.GetVertexInstanceBinormalSigns()[Instance] = 1.f;
                    Attributes.GetVertexInstanceColors()[Instance] = Color;
                    Attributes.GetVertexInstanceUVs().Set(Instance, 0, FVector2f(0.f, 0.f));
                }
                Description.CreatePolygon(Group, Instances);
            }
        }
    }
    const FName MeshName = MakeUniqueObjectName(GetTransientPackage(), UStaticMesh::StaticClass(), TEXT("SM_ScarBar"));
    UStaticMesh* Mesh = NewObject<UStaticMesh>(GetTransientPackage(), MeshName, RF_Transient);
    if (!Mesh) return nullptr;
    Mesh->GetNaniteSettings().bEnabled = false;
    Mesh->GetStaticMaterials().Add(FStaticMaterial(Ink, TEXT("Scar")));
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild = true;
    Params.bCommitMeshDescription = false;
    Params.bBuildSimpleCollision = false;
    Params.bMarkPackageDirty = false;
    if (!Mesh->BuildFromMeshDescriptions({&Description}, Params)) return nullptr;
    return Mesh;
}
// Pale line on the face-on shell. Stations follow the measured brow-to-cheek bow, not the straight chord.
UStaticMesh* BuildScarRibbon(UMaterialInterface* Ink, const TArray<FVector>& Points, const FLinearColor& Tint, const FVector& Facing, float HalfWidth);
UStaticMesh* BuildScarFaceStrip(const TArray<FFinalSkinVertex>& Verts, const FColorVertexBuffer& Colors, const FSkeletalMeshLODRenderData& LOD, UMaterialInterface* Ink, const FLinearColor& Tint, float CrownZ)
{
    if (!Ink || !LOD.MultiSizeIndexContainer.IsIndexBufferValid()) return nullptr;
    const int32 ColorCount = static_cast<int32>(Colors.GetNumVertices());
    if (ColorCount <= 0 || Verts.Num() != ColorCount) return nullptr;
    TArray<uint32> Indices;
    LOD.MultiSizeIndexContainer.GetIndexBuffer(Indices);
    if (Indices.Num() < 3) return nullptr;
    auto Skin = [&](uint32 Vert)
    {
        if (Vert >= static_cast<uint32>(ColorCount)) return false;
        const FColor Sample = Colors.VertexColor(Vert);
        if (Sample.A >= 20) return false;
        if (Sample.R < 40 && Sample.G < 40 && Sample.B < 40) return false;
        const float Z = Verts[Vert].Position.Z;
        return Z > CrownZ - 16.f && Z < CrownZ - 3.f;
    };
    auto Place = [&](uint32 Vert)
    {
        return CoatShellPoint(Verts[Vert], 2.12f) + FVector(1.5f, 0.f, 0.f);
    };
    auto Outward = [&](uint32 Vert) -> FVector
    {
        const FVector P(Verts[Vert].Position);
        FVector N(Verts[Vert].TangentZ.ToFVector3f());
        FVector Radial(P.X, P.Y, 0.f);
        if (!Radial.Normalize()) Radial = FVector::XAxisVector;
        if (FVector::DotProduct(N, Radial) < 0.f) N *= -1.f;
        if (N.IsNearlyZero()) N = Radial;
        return N.GetSafeNormal();
    };
    float FrontX = -1.e9f;
    for (int32 Vert = 0; Vert < ColorCount; ++Vert)
    {
        if (!Skin(static_cast<uint32>(Vert))) continue;
        FrontX = FMath::Max(FrontX, Place(static_cast<uint32>(Vert)).X);
    }
    if (FrontX < -1.e8f) return nullptr;
    // Face-on skin sits near Behind 4. A straight brow-to-cheek chord misses the bow (mid Y about -3).
    const FVector TowardLens(0.392f, -0.920f, -0.022f);
    // The straight chord misses the bow. These stations are the measured face-on bands.
    const FVector2D Station[] = {
        FVector2D(-5.0f, CrownZ - 6.6f),
        FVector2D(-4.3f, CrownZ - 7.9f),
        FVector2D(-3.3f, CrownZ - 9.1f),
        FVector2D(-2.7f, CrownZ - 10.5f),
        FVector2D(-3.0f, CrownZ - 11.8f),
        FVector2D(-3.3f, CrownZ - 13.2f),
    };
    auto NearScar = [&](float Y, float Z)
    {
        const FVector2D P(Y, Z);
        float Best = 1.e9f;
        for (int32 Seg = 0; Seg < 5; ++Seg)
        {
            const FVector2D A = Station[Seg];
            const FVector2D B = Station[Seg + 1];
            const FVector2D AB = B - A;
            const float Den = FMath::Max(AB.SizeSquared(), 1.e-4f);
            const float T = FMath::Clamp(FVector2D::DotProduct(P - A, AB) / Den, 0.f, 1.f);
            Best = FMath::Min(Best, FVector2D::Distance(P, A + AB * T));
        }
        return Best;
    };
    FMeshDescription Description;
    FStaticMeshAttributes Attributes(Description);
    Attributes.Register();
    Attributes.GetVertexInstanceUVs().SetNumChannels(1);
    const FPolygonGroupID Group = Description.CreatePolygonGroup();
    Attributes.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Scar");
    int32 ScarTriangles = 0;
    float StripY0 = 1.e9f, StripY1 = -1.e9f, StripZ0 = 1.e9f, StripZ1 = -1.e9f;
    for (int32 Index = 0; Index + 2 < Indices.Num(); Index += 3)
    {
        const uint32 I0 = Indices[Index], I1 = Indices[Index + 1], I2 = Indices[Index + 2];
        if (!Skin(I0) || !Skin(I1) || !Skin(I2)) continue;
        const FVector Points[3] = { Place(I0), Place(I1), Place(I2) };
        const FVector Centroid = (Points[0] + Points[1] + Points[2]) / 3.f;
        const float Behind = FrontX - Centroid.X;
        if (Behind < 0.9f || Behind > 4.8f) continue;
        const FVector Out = (Outward(I0) + Outward(I1) + Outward(I2)).GetSafeNormal();
        // The nose rim faces +X (dot ~0.39). 0.50 kept only the cheek, which the nose hides.
        if (Out.IsNearlyZero() || FVector::DotProduct(Out, TowardLens) < 0.32f) continue;
        // 0.85 copied whole triangles into a jagged shard. 0.42 opened a hole across the nose.
        if (NearScar(Centroid.Y, Centroid.Z) > 0.55f) continue;
        if (NearScar(Points[0].Y, Points[0].Z) > 1.00f
            || NearScar(Points[1].Y, Points[1].Z) > 1.00f
            || NearScar(Points[2].Y, Points[2].Z) > 1.00f) continue;
        StripY0 = FMath::Min(StripY0, Centroid.Y);
        StripY1 = FMath::Max(StripY1, Centroid.Y);
        StripZ0 = FMath::Min(StripZ0, Centroid.Z);
        StripZ1 = FMath::Max(StripZ1, Centroid.Z);
        for (int32 Side = 0; Side < 2; ++Side)
        {
            const int32 Order[3] = {0, Side == 0 ? 1 : 2, Side == 0 ? 2 : 1};
            const FVector& A = Points[Order[0]];
            const FVector& B = Points[Order[1]];
            const FVector& C = Points[Order[2]];
            const FVector Normal = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
            if (Normal.IsNearlyZero()) continue;
            TArray<FVertexInstanceID> Instances;
            Instances.Reserve(3);
            const FVector Corners[3] = {A, B, C};
            for (int32 Corner = 0; Corner < 3; ++Corner)
            {
                const FVertexID Vertex = Description.CreateVertex();
                Attributes.GetVertexPositions()[Vertex] = FVector3f(Corners[Corner]);
                const FVertexInstanceID Instance = Description.CreateVertexInstance(Vertex);
                Instances.Add(Instance);
                Attributes.GetVertexInstanceNormals()[Instance] = FVector3f(Normal);
                Attributes.GetVertexInstanceTangents()[Instance] = FVector3f(FVector::XAxisVector);
                Attributes.GetVertexInstanceBinormalSigns()[Instance] = 1.f;
                Attributes.GetVertexInstanceColors()[Instance] = FVector4f(Tint.R, Tint.G, Tint.B, 1.f);
                Attributes.GetVertexInstanceUVs().Set(Instance, 0, FVector2f(0.f, 0.f));
            }
            Description.CreatePolygon(Group, Instances);
            ++ScarTriangles;
        }
    }
    UE_LOG(LogTemp, Display, TEXT("Scarred man face strip tris %d front %.1f y %.1f..%.1f z %.1f..%.1f"), ScarTriangles, FrontX, StripY0, StripY1, StripZ0, StripZ1);
    if (ScarTriangles <= 0) return nullptr;
    const FName MeshName = MakeUniqueObjectName(GetTransientPackage(), UStaticMesh::StaticClass(), TEXT("SM_ScarBar"));
    UStaticMesh* Mesh = NewObject<UStaticMesh>(GetTransientPackage(), MeshName, RF_Transient);
    if (!Mesh) return nullptr;
    Mesh->GetNaniteSettings().bEnabled = false;
    Mesh->GetStaticMaterials().Add(FStaticMaterial(Ink, TEXT("Scar")));
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild = true;
    Params.bCommitMeshDescription = false;
    Params.bBuildSimpleCollision = false;
    Params.bMarkPackageDirty = false;
    if (!Mesh->BuildFromMeshDescriptions({&Description}, Params)) return nullptr;
    return Mesh;
}
// A straight bar cuts through the nose. This strip follows the face shell.
UStaticMesh* BuildScarRibbon(UMaterialInterface* Ink, const TArray<FVector>& Points, const FLinearColor& Tint, const FVector& Facing, float HalfWidth)
{
    if (!Ink || Points.Num() < 2) return nullptr;
    HalfWidth = FMath::Clamp(HalfWidth, 0.15f, 1.2f);
    FMeshDescription Description;
    FStaticMeshAttributes Attributes(Description);
    Attributes.Register();
    Attributes.GetVertexInstanceUVs().SetNumChannels(1);
    const FPolygonGroupID Group = Description.CreatePolygonGroup();
    Attributes.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Scar");
    const FVector4f Color(Tint.R, Tint.G, Tint.B, 1.f);
    TArray<FVector> Left;
    TArray<FVector> Right;
    Left.Reserve(Points.Num());
    Right.Reserve(Points.Num());
    for (int32 Index = 0; Index < Points.Num(); ++Index)
    {
        const FVector Prev = Points[FMath::Max(Index - 1, 0)];
        const FVector Next = Points[FMath::Min(Index + 1, Points.Num() - 1)];
        FVector Axis = Facing.GetSafeNormal();
        if (Axis.IsNearlyZero()) Axis = FVector::XAxisVector;
        FVector Side = FVector::CrossProduct(Next - Prev, Axis).GetSafeNormal();
        if (Side.IsNearlyZero()) Side = FVector::YAxisVector;
        Left.Add(Points[Index] - Side * HalfWidth);
        Right.Add(Points[Index] + Side * HalfWidth);
    }
    auto AddTri = [&](const FVector& A, const FVector& B, const FVector& C)
    {
        const FVector Normal = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
        if (Normal.IsNearlyZero()) return;
        TArray<FVertexInstanceID> Instances;
        const FVector Corner[3] = {A, B, C};
        for (int32 CornerIndex = 0; CornerIndex < 3; ++CornerIndex)
        {
            const FVertexID Vertex = Description.CreateVertex();
            Attributes.GetVertexPositions()[Vertex] = FVector3f(Corner[CornerIndex]);
            const FVertexInstanceID Instance = Description.CreateVertexInstance(Vertex);
            Instances.Add(Instance);
            Attributes.GetVertexInstanceNormals()[Instance] = FVector3f(Normal);
            Attributes.GetVertexInstanceTangents()[Instance] = FVector3f(FVector::XAxisVector);
            Attributes.GetVertexInstanceBinormalSigns()[Instance] = 1.f;
            Attributes.GetVertexInstanceColors()[Instance] = Color;
            Attributes.GetVertexInstanceUVs().Set(Instance, 0, FVector2f(0.f, 0.f));
        }
        Description.CreatePolygon(Group, Instances);
    };
    for (int32 Index = 0; Index < Points.Num() - 1; ++Index)
    {
        const FVector& L0 = Left[Index];
        const FVector& R0 = Right[Index];
        const FVector& L1 = Left[Index + 1];
        const FVector& R1 = Right[Index + 1];
        AddTri(L0, R0, R1);
        AddTri(L0, R1, L1);
        AddTri(L0, R1, R0);
        AddTri(L0, L1, R1);
    }
    const FName MeshName = MakeUniqueObjectName(GetTransientPackage(), UStaticMesh::StaticClass(), TEXT("SM_ScarBar"));
    UStaticMesh* Mesh = NewObject<UStaticMesh>(GetTransientPackage(), MeshName, RF_Transient);
    if (!Mesh) return nullptr;
    Mesh->GetNaniteSettings().bEnabled = false;
    Mesh->GetStaticMaterials().Add(FStaticMaterial(Ink, TEXT("Scar")));
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild = true;
    Params.bCommitMeshDescription = false;
    Params.bBuildSimpleCollision = false;
    Params.bMarkPackageDirty = false;
    if (!Mesh->BuildFromMeshDescriptions({&Description}, Params)) return nullptr;
    return Mesh;
}
}
UMemoriaFieldCharacterComponent::UMemoriaFieldCharacterComponent()
{
    PrimaryComponentTick.bCanEverTick = true; PrimaryComponentTick.TickGroup = TG_PostPhysics;
    Walk.SetNum(0);
    // Hard references so the cooker packs the saved looks. Quiet when the editor has not written them yet.
    ConstructorHelpers::FObjectFinderOptional<UMaterialInterface> Hair(EliaHairObjectPath, LOAD_Quiet | LOAD_NoWarn);
    ConstructorHelpers::FObjectFinderOptional<UMaterialInterface> Coat(TobiasCoatObjectPath, LOAD_Quiet | LOAD_NoWarn);
    ConstructorHelpers::FObjectFinderOptional<UMaterialInterface> Hanna(HannaLookObjectPath, LOAD_Quiet | LOAD_NoWarn);
    ConstructorHelpers::FObjectFinderOptional<UMaterialInterface> Scarred(ScarredManLookObjectPath, LOAD_Quiet | LOAD_NoWarn);
    EliaHairMaterial = Hair.Get();
    TobiasCoatMaterial = Coat.Get();
    HannaLookMaterial = Hanna.Get();
    ScarredManLookMaterial = Scarred.Get();
}
FString UMemoriaFieldCharacterComponent::DescribeArt(const FString& Id)
{
    const FString Name = Id.Left(1).ToUpper() + Id.Mid(1).ToLower();
    if (HasRigged(Id)) return TEXT("rigged");
    if (LoadAt(HD(Name, TEXT("Down")))) return TEXT("hd");
    return MemoriaVerdanArt::LoadSprite(Name + TEXT("Down")) || MemoriaVerdanArt::LoadSprite(Name) ? TEXT("pixel") : TEXT("missing");
}
int32 UMemoriaFieldCharacterComponent::DirectionIndex(const FString& Direction)
{
    for (int32 I = 0; I < 4; ++I) if (Direction == Directions[I]) return I;
    return 0;
}
bool UMemoriaFieldCharacterComponent::InitializeCharacter(const FString& Id, float WorldHeight)
{
    const FString Name = Id.Left(1).ToUpper() + Id.Mid(1).ToLower();
    Height = WorldHeight; Walk.Reset(); WalkFrames = 0; bMirrorLeft = false;
    if (Skeletal)
    {
        ReleaseSitDelegate(); bSeated = false; bHaveStandingMesh = false; StandingBones.Reset();
        Skeletal->bPauseAnims = false;
        FMemoriaHeroFinish::ClearBlink(Skeletal); Skeletal->DestroyComponent(); Skeletal = nullptr;
    }
    for (const auto& Prop : Props) if (Prop) Prop->DestroyComponent();
    for (UStaticMeshComponent* Part : {Scabbard.Get(), Blade.Get()}) if (Part) Part->DestroyComponent();
    Props.Reset(); Sheathed = Scabbard = Blade = nullptr; bSwordDrawn = false; Phase = Weight = Age = 0.f;
    if (InitializeRigged(Id)) { if (Card) Card->SetHiddenInGame(true); return true; }
    if (Card) Card->SetHiddenInGame(false);
    // FIELD_SPRITE_ART_SPEC.md: down/up/right (left mirrors right), two optional walk contacts per view.
    bHighResolution = LoadAt(HD(Name, TEXT("Down"))) != nullptr;
    if (bHighResolution)
    {
        Stand[0] = LoadAt(HD(Name, TEXT("Down"))); Stand[1] = LoadAt(HD(Name, TEXT("Up"))); Stand[3] = LoadAt(HD(Name, TEXT("Right")));
        Stand[2] = nullptr; bMirrorLeft = true;
        if (LoadAt(HD(Name, TEXT("WalkDown0"))))
        {
            WalkFrames = 2;
            for (int32 D = 0; D < 4; ++D) for (int32 F = 0; F < 2; ++F)
                Walk.Add(D == 2 ? nullptr : LoadAt(HD(Name, FString::Printf(TEXT("Walk%s%d"), Directions[D], F))));
        }
    }
    else
    {
        // Source pixel field sprites (assets/sprites/field/<id>): four views, and Arrel's four walk frames.
        for (int32 D = 0; D < 4; ++D) Stand[D] = MemoriaVerdanArt::LoadSprite(Name + Directions[D]);
        if (!Stand[0]) Stand[0] = MemoriaVerdanArt::LoadSprite(Name);
        for (int32 D = 1; D < 4; ++D) if (!Stand[D]) Stand[D] = Stand[0];
        if (MemoriaVerdanArt::LoadSprite(Name + TEXT("WalkDown0")))
        {
            WalkFrames = 4;
            for (int32 D = 0; D < 4; ++D) for (int32 F = 0; F < 4; ++F)
                Walk.Add(MemoriaVerdanArt::LoadSprite(FString::Printf(TEXT("%sWalk%s%d"), *Name, Directions[D], F)));
        }
    }
    if (!Stand[0]) return false;
    if (!Stand[1]) Stand[1] = Stand[0];
    if (!Stand[3]) Stand[3] = Stand[0];
    if (!Card)
    {
        Card = NewObject<UPaperSpriteComponent>(GetOwner(), NAME_None);
        Card->SetupAttachment(this); Card->RegisterComponent();
        Card->SetCollisionEnabled(ECollisionEnabled::NoCollision); Card->SetGenerateOverlapEvents(false);
        Card->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Paper2D/MaskedLitSpriteMaterial.MaskedLitSpriteMaterial")));
        // Grazing lantern light made the tilted card shadow itself in streaks; the ground blob grounds it instead.
        Card->SetCastShadow(false);
        // Channel 1 receives the character fill light; channel 0 the lanterns and moon.
        Card->SetLightingChannels(true, true, false);
    }
    // Pixel art keeps its dots: point sampling, never bilinear smear.
    if (!bHighResolution)
    {
        TSet<UTexture2D*> Seen;
        auto Crisp = [&](UPaperSprite* Sprite)
        {
            UTexture2D* Texture = Sprite ? Sprite->GetBakedTexture() : nullptr;
            if (Texture && !Seen.Contains(Texture)) { Seen.Add(Texture); if (Texture->Filter != TF_Nearest) { Texture->Filter = TF_Nearest; Texture->UpdateResource(); } }
        };
        for (auto& S : Stand) Crisp(S); for (auto& S : Walk) Crisp(S);
    }
    // The card faces the 48-degree field camera, feet on the visual ground anchor.
    const float ArtHeight = FMath::Max(1.f, float(Stand[0]->GetRenderBounds().BoxExtent.Z * 2.0));
    Scale = Height / ArtHeight;
    Card->SetRelativeRotation(FRotator(0, 0, 42)); Card->SetRelativeLocation(FVector(0, 0, -8));
    ApplyFrame();
    return true;
}
void UMemoriaFieldCharacterComponent::Face(const FString& Direction)
{
    Facing = Directions[DirectionIndex(Direction)]; ApplyFrame();
}
void UMemoriaFieldCharacterComponent::AdvanceLocomotion(const FVector& Step, float DeltaSeconds)
{
    if (bSeated)
    {
        Weight = 0.f;
        ApplyFrame();
        return;
    }
    const double Distance = Step.Size2D();
    const bool bMoving = Distance > .01 && DeltaSeconds > 0;
    if (bMoving)
    {
        Facing = FMath::Abs(Step.X) >= FMath::Abs(Step.Y) ? (Step.X > 0 ? TEXT("Right") : TEXT("Left")) : (Step.Y > 0 ? TEXT("Up") : TEXT("Down"));
        Phase = FMath::Fmod(Phase + float(Distance) / GaitStride, 1.f);
    }
    // The gait blends in quickly and settles within a few frames of stopping.
    const float Target = bMoving ? 1.f : 0.f;
    Weight = Target + (Weight - Target) * FMath::Exp(-14.f * FMath::Max(DeltaSeconds, 0.f));
    if (!bMoving && Weight < .02f) Weight = 0.f;
    ApplyFrame();
}
FVector UMemoriaFieldCharacterComponent::FocusPosition() const { return GetComponentLocation() + FVector(0, 0, Height * .55f); }
FString UMemoriaFieldCharacterComponent::GetFrameName() const
{
    if (Skeletal) return FString::Printf(TEXT("%s_%s_%02d"), *Skeletal->GetSkeletalMeshAsset()->GetName(), *Facing, FMath::FloorToInt(Phase * 30));
    const UPaperSprite* Sprite = Card ? Card->GetSprite() : nullptr;
    return Sprite ? Sprite->GetName() + (Card->GetRelativeScale3D().X < 0 ? TEXT("#mirror") : TEXT("")) : FString();
}
void UMemoriaFieldCharacterComponent::ApplyFrame()
{
    if (Skeletal)
    {
        Skeletal->SetRelativeRotation(FRotator(0, GetYaw() + MeshYawOffset, 0));
        if (auto* Anim = Cast<UMemoriaFieldAnimInstance>(Skeletal->GetAnimInstance()))
        {
            Anim->Age = Age; Anim->Phase = Phase; Anim->Weight = Weight;
            Anim->Action = ActionClip; Anim->ActionTime = ActionTime; Anim->ActionWeight = ActionWeight;
            const auto* World=GetWorld();
            const auto* Combat=World?World->GetSubsystem<UMemoriaFieldCombatSubsystem>():nullptr;
            const auto* Game=World?World->GetGameInstance():nullptr;
            const auto* Settings=Game?Game->GetSubsystem<UMemoriaSettingsSubsystem>():nullptr;
            Anim->IdlePersonality=MemoriaCharacterPersonalityS362::Sample(CharacterId,Age,Weight,ActionClip!=nullptr,
                Combat && Combat->LiveMonsterCount()>0,Settings && Settings->IsReduceMotion());
        }
        // New dedicated lids follow transient presentation time. Active/held death stays neutral.
        const bool bDeath = ActionClip && ActionClip->GetName().Contains(TEXT("Death"));
        FMemoriaHeroFinish::ApplyBlink(Skeletal,
            FMemoriaHeroFinish::BlinkWeight(Age, GetTypeHash(CharacterId), bDeath), bDeath);
        return;
    }
    if (!Card) return;
    int32 D = DirectionIndex(Facing);
    const bool bMirror = D == 2 && (bMirrorLeft || !Stand[2]);
    const int32 Source = bMirror ? 3 : D;
    UPaperSprite* Frame = Stand[Source];
    if (Weight > .5f && WalkFrames > 0)
    {
        // Pixel walk cycles have four frames; the illustrated set has two contact poses.
        const int32 F = FMath::Clamp(FMath::FloorToInt(Phase * WalkFrames), 0, WalkFrames - 1);
        if (UPaperSprite* W = Walk.IsValidIndex(Source * WalkFrames + F) ? Walk[Source * WalkFrames + F].Get() : nullptr) Frame = W;
    }
    if (Card->GetSprite() != Frame) Card->SetSprite(Frame);
    // Two soft bounces per stride while walking; a slow breath while standing.
    const float Bounce = Weight * FMath::Abs(FMath::Sin(Phase * 2.f * PI)) * Height * (bHighResolution ? .022f : .014f);
    const float Breath = (1.f - Weight) * .009f * FMath::Sin(Age * 1.8f);
    Card->SetRelativeLocation(FVector(0, 0, -8 + Bounce));
    Card->SetRelativeScale3D(FVector(Scale * (bMirror ? -1.f : 1.f) * (1.f - Breath * .5f), Scale, Scale * (1.f + Breath)));
}
void UMemoriaFieldCharacterComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    MemoriaPresentationMetrics::FScopedCpu Cpu(MemoriaPresentationMetrics::EScope::CharacterUpdate);
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    Age += DeltaTime;
    if (ActionClip)
    {
        // Blend in over 0.08 s and out over the last 0.12 s; a held clip (death) rests on its final pose.
        const float Length = GetActionLength();
        ActionTime = FMath::Min(ActionTime + DeltaTime * ActionRate, Length * ActionHoldAt);
        const float In = FMath::Clamp(ActionTime / .08f, 0.f, 1.f), Out = bActionHold ? 1.f : FMath::Clamp((Length - ActionTime) / .12f, 0.f, 1.f);
        ActionWeight = FMath::Min(In, Out);
        if (!bActionHold && ActionTime >= Length) StopAction();
    }
    if (bSeated) Weight = 0.f;
    ApplyFrame();
}


float UMemoriaFieldCharacterComponent::GetActionLength() const { return ActionClip ? ActionClip->GetPlayLength() : 0.f; }
float UMemoriaFieldCharacterComponent::GetYaw() const
{
    const float Yaws[4] = {-90.f, 90.f, 180.f, 0.f};
    return bAim ? AimYaw : Yaws[DirectionIndex(Facing)];
}
bool UMemoriaFieldCharacterComponent::PlayAction(const TCHAR* Clip, float Rate, bool bHold, float HoldAt)
{
    // A character with the sword set (Arrel) plays its cuts in place of the melee set.
    UAnimSequence* Sequence = MemoriaCombatClips::Load(CharacterId, MemoriaCombatClips::ForAction(CharacterId, Clip));
    if (!Sequence || !Skeletal || Sequence->GetSkeleton() != Skeletal->GetSkeletalMeshAsset()->GetSkeleton()) return false;
    ActionClip = Sequence; ActionTime = 0.f; ActionRate = FMath::Max(.05f, Rate); ActionWeight = 0.f; bActionHold = bHold;
    ActionHoldAt = bHold ? FMath::Clamp(HoldAt, .01f, 1.f) : 1.f;
    ApplyFrame(); return true;
}
void UMemoriaFieldCharacterComponent::StopAction()
{
    ActionClip = nullptr; ActionTime = ActionWeight = 0.f; bActionHold = false;
    ApplyFrame(); FMemoriaHeroFinish::ClearBlink(Skeletal);
}
void UMemoriaFieldCharacterComponent::ReleaseSitDelegate()
{
    if (Skeletal && SitPoseHandle.IsValid())
        Skeletal->UnregisterOnBoneTransformsFinalizedDelegate(SitPoseHandle);
    SitPoseHandle.Reset();
}
void UMemoriaFieldCharacterComponent::SetSeated(bool bInSeated)
{
    if (bSeated == bInSeated) return;
    if (!Skeletal)
    {
        bSeated = bInSeated;
        return;
    }
    if (bInSeated)
    {
        StandingMeshRelative = Skeletal->GetRelativeLocation();
        bHaveStandingMesh = true;
        Skeletal->SetRelativeLocation(StandingMeshRelative + FVector(0.f, 0.f, -Height * 0.52f));
        Weight = 0.f;
        bSeated = true;
        if (Skeletal->GetComponentSpaceTransforms().Num() == 0)
        {
            Skeletal->TickAnimation(0.f, false);
            Skeletal->RefreshBoneTransforms();
        }
        StandingBones = Skeletal->GetComponentSpaceTransforms();
        Skeletal->bPauseAnims = true;
        ApplyFrame();
        if (!SitPoseHandle.IsValid())
            SitPoseHandle = Skeletal->RegisterOnBoneTransformsFinalizedDelegate(
                FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(this, &UMemoriaFieldCharacterComponent::ApplySitPose));
        ApplySitPose();
    }
    else
    {
        ReleaseSitDelegate();
        Skeletal->bPauseAnims = false;
        StandingBones.Reset();
        if (bHaveStandingMesh) Skeletal->SetRelativeLocation(StandingMeshRelative);
        bHaveStandingMesh = false;
        bSeated = false;
        ApplyFrame();
    }
}
void UMemoriaFieldCharacterComponent::ApplySitPose()
{
    if (bApplyingSit || !bSeated || !Skeletal) return;
    TGuardValue<bool> Guard(bApplyingSit, true);
    const USkeletalMesh* Mesh = Skeletal->GetSkeletalMeshAsset();
    if (!Mesh) return;
    const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
    if (StandingBones.Num() != Ref.GetNum())
    {
        const TArray<FTransform>& Read = Skeletal->GetComponentSpaceTransforms();
        if (Read.Num() == Ref.GetNum()) StandingBones = Read;
        else if (!Skeletal->bPauseAnims)
        {
            Skeletal->TickAnimation(0.f, false);
            Skeletal->RefreshBoneTransforms();
            const TArray<FTransform>& Fresh = Skeletal->GetComponentSpaceTransforms();
            if (Fresh.Num() == Ref.GetNum()) StandingBones = Fresh;
        }
    }
    if (StandingBones.Num() != Ref.GetNum())
    {
        static bool bLoggedEmpty = false;
        if (!bLoggedEmpty)
        {
            bLoggedEmpty = true;
            UE_LOG(LogTemp, Warning, TEXT("Sit pose has no standing bones on %s (%d/%d)"),
                *GetCharacterId(), StandingBones.Num(), Ref.GetNum());
        }
        return;
    }
    auto WriteFold = [&](TArray<FTransform>& Bones)
    {
        Bones = StandingBones;
    auto IndexOf = [&](std::initializer_list<const TCHAR*> Names) -> int32
    {
        for (const TCHAR* Name : Names)
        {
            const int32 Index = Ref.FindBoneIndex(FName(Name));
            if (Index != INDEX_NONE) return Index;
        }
        return INDEX_NONE;
    };
    auto RotateSubtree = [&](int32 Bone, float Degrees)
    {
        if (!Bones.IsValidIndex(Bone)) return;
        const FQuat Delta(FVector::YAxisVector, FMath::DegreesToRadians(Degrees));
        const FVector Pivot = Bones[Bone].GetLocation();
        for (int32 Index = 0; Index < Bones.Num(); ++Index)
        {
            bool bUnder = false;
            for (int32 Parent = Index; Parent != INDEX_NONE; Parent = Ref.GetParentIndex(Parent))
                if (Parent == Bone) { bUnder = true; break; }
            if (!bUnder) continue;
            FTransform& BoneTransform = Bones[Index];
            BoneTransform.SetLocation(Pivot + Delta.RotateVector(BoneTransform.GetLocation() - Pivot));
            BoneTransform.SetRotation((Delta * BoneTransform.GetRotation()).GetNormalized());
            BoneTransform.NormalizeRotation();
        }
    };
    const int32 Spine = IndexOf({TEXT("spine_01"), TEXT("Spine_01"), TEXT("spine")});
    const int32 ThighL = IndexOf({TEXT("thigh_l"), TEXT("LeftUpLeg"), TEXT("thigh_L")});
    const int32 ThighR = IndexOf({TEXT("thigh_r"), TEXT("RightUpLeg"), TEXT("thigh_R")});
    const int32 CalfL = IndexOf({TEXT("calf_l"), TEXT("LeftLeg"), TEXT("calf_L")});
    const int32 CalfR = IndexOf({TEXT("calf_r"), TEXT("RightLeg"), TEXT("calf_R")});
    if (ThighL == INDEX_NONE || CalfL == INDEX_NONE)
    {
        static bool bLogged = false;
        if (!bLogged)
        {
            bLogged = true;
            FString Names;
            for (int32 Index = 0; Index < Ref.GetNum(); ++Index)
                Names += Ref.GetBoneName(Index).ToString() + TEXT(" ");
            UE_LOG(LogTemp, Warning, TEXT("Sit pose missing a leg bone on %s. Bones: %s"), *GetCharacterId(), *Names);
        }
    }
        RotateSubtree(Spine, -12.f);
        RotateSubtree(ThighL, -78.f);
        RotateSubtree(ThighR, -78.f);
        RotateSubtree(CalfL, 78.f);
        RotateSubtree(CalfR, 78.f);
    };
    TArray<FTransform>& ReadBuffer = const_cast<TArray<FTransform>&>(Skeletal->GetComponentSpaceTransforms());
    TArray<FTransform>& EditBuffer = Skeletal->GetEditableComponentSpaceTransforms();
    WriteFold(ReadBuffer);
    if (&EditBuffer != &ReadBuffer) WriteFold(EditBuffer);
    Skeletal->MarkRenderDynamicDataDirty();
}
void UMemoriaFieldCharacterComponent::OnUnregister()
{
    if (Skeletal) Skeletal->bPauseAnims = false;
    StandingBones.Reset();
    ReleaseSitDelegate();
    FMemoriaHeroFinish::ClearBlink(Skeletal);
    Super::OnUnregister();
}
bool UMemoriaFieldCharacterComponent::InitializeFoe(const FMemoriaFoeLook& Look)
{
    Height = Look.Height; CharacterId = TEXT("Mannequin"); bFoeModel = false;
    if (Skeletal)
    {
        ReleaseSitDelegate(); bSeated = false; bHaveStandingMesh = false; StandingBones.Reset();
        Skeletal->bPauseAnims = false;
        FMemoriaHeroFinish::ClearBlink(Skeletal); Skeletal->DestroyComponent(); Skeletal = nullptr;
    }
    FoeMaterials.Reset();
    if (Blade) { Blade->DestroyComponent(); Blade = nullptr; }
    // S326: Codex's model, its idle and walk and the clips retargeted onto it; the material's Hit flash is
    // driven like M_FieldFoe's, and the thief takes its dagger in hand.
    if (Look.Model)
    {
        const FString Id = Look.Model;
        auto* Mesh = RiggedAsset<USkeletalMesh>(Id, TEXT("SK_"));
        CharacterId = Id; MeshYawOffset = 0.f;
        if (CreateSkeletal(Mesh, MemoriaCombatClips::Load(Id, Look.Idle ? Look.Idle : TEXT("Idle")), MemoriaCombatClips::Load(Id, Look.Walk ? Look.Walk : TEXT("Walk"))))
        {
            for (int32 I = 0; I < Skeletal->GetNumMaterials(); ++I)
                if (UMaterialInterface* Base = Skeletal->GetMaterial(I))
                {
                    auto* Material = UMaterialInstanceDynamic::Create(Base, Skeletal); Skeletal->SetMaterial(I, Material); FoeMaterials.Add(Material);
                    Material->SetVectorParameterValue(TEXT("SurfaceTint"), Look.SurfaceTint);
                    Material->SetScalarParameterValue(TEXT("Weathering"), FMath::Clamp(Look.Weathering, 0.f, 1.f));
                    if (Look.bRetint)
                    {
                        Material->SetVectorParameterValue(TEXT("Glow"), Look.ModelGlow); Material->SetScalarParameterValue(TEXT("CrackStrength"), Look.ModelCrack);
                        Material->SetVectorParameterValue(TEXT("RimColor"), Look.ModelRim); Material->SetScalarParameterValue(TEXT("RimStrength"), Look.ModelRimStrength);
                    }
                }
            if (auto* Dagger = RiggedAsset<UStaticMesh>(Id == TEXT("BeltScavenger") ? TEXT("Thief") : Id, TEXT("SM_"), TEXT("_dagger")))
            { Skeletal->TickAnimation(0.f, false); Skeletal->RefreshBoneTransforms(); Blade = AttachGrip(Dagger, 1.f); }
            if (Card) Card->SetHiddenInGame(true);
            bFoeModel = true; bHighResolution = true; WalkFrames = 30; ApplyFrame(); return true;
        }
        CharacterId = TEXT("Mannequin");
    }
    auto Seq = [](const TCHAR* Path) { return LoadObject<UAnimSequence>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet); };
    auto Clip = [&](const TCHAR* Name, const TCHAR* Fallback) { UAnimSequence* S = Name ? MemoriaCombatClips::Load(CharacterId, Name) : nullptr; return S ? S : Seq(Fallback); };
    const FString MeshPath = Look.bQuinn ? TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple") : MemoriaCombatClips::MannequinMesh() + TEXT(".SKM_Manny_Simple");
    auto* Mesh = LoadObject<USkeletalMesh>(nullptr, *MeshPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
    // Epic's mannequin faces +Y in mesh space; the field figures face +X at yaw 0.
    MeshYawOffset = -90.f;
    if (!CreateSkeletal(Mesh, Clip(Look.Idle, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle")),
        Clip(Look.Walk, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd")))) return false;
    // Every slot takes M_FieldFoe (a skeletal-mesh material; BasicShapeMaterial rendered as the default).
    if (auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Memoria/Presentation/Combat/M_FieldFoe.M_FieldFoe"), nullptr, LOAD_NoWarn | LOAD_Quiet))
        for (int32 I = 0; I < Skeletal->GetNumMaterials(); ++I)
        {
            auto* Material = UMaterialInstanceDynamic::Create(Base, Skeletal);
            Material->SetVectorParameterValue(TEXT("SurfaceTint"), Look.SurfaceTint);
            Material->SetScalarParameterValue(TEXT("Weathering"), FMath::Clamp(Look.Weathering, 0.f, 1.f));
            Material->SetVectorParameterValue(TEXT("Color"), Look.Color); Material->SetVectorParameterValue(TEXT("Glow"), Look.Glow);
            Material->SetScalarParameterValue(TEXT("CrackStrength"), Look.Crack); Material->SetScalarParameterValue(TEXT("RimStrength"), Look.Rim);
            Skeletal->SetMaterial(I, Material); FoeMaterials.Add(Material);
        }
    if (Look.BladeScale > 0.f)
    {
        Skeletal->TickAnimation(0.f, false); Skeletal->RefreshBoneTransforms();
        Blade = AttachGrip(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Memoria/Presentation/Field3D/Arrel/SM_Arrel_sword_drawn.SM_Arrel_sword_drawn"), nullptr, LOAD_NoWarn | LOAD_Quiet), Look.BladeScale);
    }
    if (Card) Card->SetHiddenInGame(true);
    bHighResolution = true; WalkFrames = 30; ApplyFrame(); return true;
}
void UMemoriaFieldCharacterComponent::SetHitFlash(float Amount)
{ for (const auto& Material : FoeMaterials) if (Material) Material->SetScalarParameterValue(TEXT("Hit"), Amount); }
bool UMemoriaFieldCharacterComponent::CreateSkeletal(USkeletalMesh* Mesh, UAnimSequence* Idle, UAnimSequence* WalkClip)
{
    if (!Mesh || !Idle || !WalkClip || Idle->GetSkeleton() != Mesh->GetSkeleton() || WalkClip->GetSkeleton() != Mesh->GetSkeleton()) return false;
    Skeletal = NewObject<USkeletalMeshComponent>(GetOwner(), NAME_None);
    Skeletal->SetupAttachment(this);
    Skeletal->SetCollisionEnabled(ECollisionEnabled::NoCollision); Skeletal->SetGenerateOverlapEvents(false);
    Skeletal->SetSkeletalMesh(Mesh);
    Skeletal->SetRelativeScale3D(FVector(Height / FMath::Max(1.f, float(Mesh->GetBounds().BoxExtent.Z * 2))));
    Skeletal->SetRelativeLocation(FVector(0, 0, -8));
    Skeletal->SetLightingChannels(true, true, false); Skeletal->SetCastShadow(true);
    Skeletal->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Skeletal->PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
    Skeletal->SetAnimationMode(EAnimationMode::AnimationBlueprint);
    Skeletal->SetAnimInstanceClass(UMemoriaFieldAnimInstance::StaticClass());
    // The yard man must be born on the GPU-skin path. A Nanite proxy ignores this
    // component's material override, so the traveler's brown coat would stick.
    if (CharacterId.Equals(TEXT("Scarredman"), ESearchCase::IgnoreCase))
    {
        Skeletal->bDisallowNanite = true;
        Skeletal->SetForceDisableNanite(true);
        // The first proxy is the one that draws. Bind the coat before it is created.
        if (UMaterialInterface* Look = ScarredManFieldLook())
        {
            for (int32 Index = 0; Index < Skeletal->GetNumMaterials(); ++Index)
            {
                Skeletal->SetMaterial(Index, Look);
            }
        }
    }
    Skeletal->RegisterComponent(); Skeletal->AddTickPrerequisiteComponent(this);
    FMemoriaHeroFinish::ClearBlink(Skeletal);
    auto* Anim = Cast<UMemoriaFieldAnimInstance>(Skeletal->GetAnimInstance());
    if (!Anim) { Skeletal->DestroyComponent(); Skeletal = nullptr; return false; }
    Anim->Idle = Idle; Anim->Walk = WalkClip;
    GaitStride=StrideLength;
    if(WalkClip->GetPathName().Contains(TEXT("HumanoidAnatomyS360/")))
    {
        const float Step=CharacterId.Equals(TEXT("Child"),ESearchCase::IgnoreCase)?17.f:
            (CharacterId.Equals(TEXT("AshWalker"),ESearchCase::IgnoreCase) || CharacterId.Equals(TEXT("Husk"),ESearchCase::IgnoreCase))?23.f:
            (CharacterId.Equals(TEXT("BeltScavenger"),ESearchCase::IgnoreCase) || CharacterId.Equals(TEXT("Thief"),ESearchCase::IgnoreCase))?26.f:30.f;
        // One grounded stance traverses one authored step. Scale its full cycle to the live figure.
        GaitStride=2.f*Step*Height/180.f;
    }
    return true;
}
// Animation assets and their skeleton must agree before replacing a working card.
float UMemoriaFieldCharacterComponent::AmbientHeight(const FString& Id, float ArrelWorldHeight)
{
    // Authored heights in cm (models/MANIFEST.md S334, models/S347_NPC_MANIFEST.md); Arrel's source model is 180.
    static const TMap<FString, float> Authored = {
        {TEXT("traveler"), 174.f}, {TEXT("bureauagent"), 176.f}, {TEXT("guard"), 178.f},
        {TEXT("villagerf"), 165.f}, {TEXT("villagerm"), 175.f}, {TEXT("fisherman"), 172.f},
        {TEXT("elder"), 165.f}, {TEXT("child"), 120.f}, {TEXT("scholar"), 172.f},
        {TEXT("scarredman"), 174.f}};
    const float* Cm = Authored.Find(Id.Replace(TEXT("_"), TEXT("")).ToLower());
    return Cm ? ArrelWorldHeight * *Cm / 180.f : ArrelWorldHeight;
}
bool UMemoriaFieldCharacterComponent::InitializeTobias()
{
    // 23화: a third-grade registry clerk. The bureau agent's rig is the coat; scholar is the fallback if that mesh is absent.
    const TCHAR* Donor = TEXT("bureauagent");
    auto LoadDonor = [&](const TCHAR* Id, USkeletalMesh*& Mesh, UAnimSequence*& Idle, UAnimSequence*& WalkClip)
    {
        Mesh = RiggedAsset<USkeletalMesh>(Id, TEXT("SK_"), TEXT("_Detail"));
        if (!Mesh) Mesh = RiggedAsset<USkeletalMesh>(Id, TEXT("SK_"));
        Idle = RiggedAsset<UAnimSequence>(Id, TEXT("A_"), TEXT("_Idle"));
        WalkClip = RiggedAsset<UAnimSequence>(Id, TEXT("A_"), TEXT("_Walk"));
    };
    USkeletalMesh* Mesh = nullptr; UAnimSequence* Idle = nullptr; UAnimSequence* WalkClip = nullptr;
    LoadDonor(Donor, Mesh, Idle, WalkClip);
    if (!Mesh || !Idle || !WalkClip) { Donor = TEXT("scholar"); LoadDonor(Donor, Mesh, Idle, WalkClip); }
    CharacterId = TEXT("Tobias"); MeshYawOffset = 0.f;
    if (!CreateSkeletal(Mesh, Idle, WalkClip)) return false;
    Skeletal->TickAnimation(0.f, false); Skeletal->RefreshBoneTransforms();
    // The bureau mesh has one M_NaturalHuman slot: vertex color is the person, and alpha near 0.75 is cloth.
    // A flat FieldFoe instance would erase the face. Recolour only that cloth. No weapon and no lantern.
    if (UMaterialInterface* Coat = FieldLook(TobiasCoatPackageName, TobiasCoatObjectPath, false))
    {
        TobiasCoatMaterial = Coat;
        const TArray<FSkeletalMaterial>& Slots = Skeletal->GetSkeletalMeshAsset()->GetMaterials();
        for (int32 Index = 0; Index < Slots.Num() && Index < Skeletal->GetNumMaterials(); ++Index)
        {
            const FString Name = Slots[Index].MaterialSlotName.ToString() + Slots[Index].ImportedMaterialSlotName.ToString() + GetNameSafe(Slots[Index].MaterialInterface);
            if (Name.Contains(TEXT("Face")) || Name.Contains(TEXT("Eye")) || Name.Contains(TEXT("Hair")) || Name.Contains(TEXT("Brow")) || Name.Contains(TEXT("Head"))) continue;
            Skeletal->SetMaterial(Index, Coat);
        }
    }
    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"), nullptr, LOAD_NoWarn | LOAD_Quiet);
    auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"), nullptr, LOAD_NoWarn | LOAD_Quiet);
    auto Kit = [&](const TCHAR* Name, const FVector& Offset, const FVector& Scale, const FLinearColor& Ink)
    {
        if (!Cube || !Skeletal || !Skeletal->GetSkeletalMeshAsset()) return;
        const auto& Ref = Skeletal->GetSkeletalMeshAsset()->GetRefSkeleton();
        FName Bone = NAME_None;
        for (const TCHAR* Candidate : {TEXT("spine_03"), TEXT("spine_02"), TEXT("spine_01"), TEXT("pelvis")})
            if (Ref.FindBoneIndex(Candidate) != INDEX_NONE) { Bone = Candidate; break; }
        if (Bone.IsNone()) return;
        const FTransform BoneTransform = Skeletal->GetSocketTransform(Bone, RTS_Component);
        auto* Part = NewObject<UStaticMeshComponent>(GetOwner(), Name);
        Part->SetStaticMesh(Cube); Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false); Part->SetCastShadow(true); Part->SetLightingChannels(true, true, false);
        Part->SetupAttachment(Skeletal, Bone);
        Part->SetRelativeTransform(FTransform(FQuat::Identity, BoneTransform.GetLocation() + Offset, Scale).GetRelativeTransform(BoneTransform));
        if (Base)
        {
            auto* InkMid = UMaterialInstanceDynamic::Create(Base, Part);
            InkMid->SetVectorParameterValue(TEXT("Color"), Ink); InkMid->SetVectorParameterValue(TEXT("BaseColor"), Ink);
            Part->SetMaterial(0, InkMid);
        }
        Part->RegisterComponent(); Props.Add(Part);
    };
    // A thin plate on the coat, parented to the same chest bone the kit attaches to. The bag stays on the back.
    FName Chest = NAME_None;
    if (Skeletal->GetSkeletalMeshAsset())
    {
        const auto& ChestRef = Skeletal->GetSkeletalMeshAsset()->GetRefSkeleton();
        for (const TCHAR* Candidate : {TEXT("spine_03"), TEXT("spine_02"), TEXT("spine_01"), TEXT("pelvis")})
            if (ChestRef.FindBoneIndex(Candidate) != INDEX_NONE) { Chest = Candidate; break; }
    }
    Kit(TEXT("TobiasBadge"), TobiasBadgeOffset(Skeletal, Chest), FVector(0.012f, 0.05f, 0.065f), FLinearColor(0.86f, 0.84f, 0.76f));
    Kit(TEXT("TobiasBag"), FVector(-16.f, 0.f, 4.f), FVector(0.15f, 0.18f, 0.24f), FLinearColor(0.15f, 0.10f, 0.06f));
    Kit(TEXT("TobiasStrap"), FVector(-14.f, 0.f, 18.f), FVector(0.035f, 0.20f, 0.045f), FLinearColor(0.11f, 0.08f, 0.05f));
    bHighResolution = true; WalkFrames = 30; ApplyFrame(); return true;
}
bool UMemoriaFieldCharacterComponent::InitializeHanna()
{
    // 28화, 30화: a woman in a grey coat. villager_f is the donor; the elder is the same height if that mesh is absent.
    const TCHAR* Donor = TEXT("villagerf");
    auto LoadDonor = [&](const TCHAR* Id, USkeletalMesh*& Mesh, UAnimSequence*& Idle, UAnimSequence*& WalkClip)
    {
        Mesh = RiggedAsset<USkeletalMesh>(Id, TEXT("SK_"), TEXT("_Detail"));
        if (!Mesh) Mesh = RiggedAsset<USkeletalMesh>(Id, TEXT("SK_"));
        Idle = RiggedAsset<UAnimSequence>(Id, TEXT("A_"), TEXT("_Idle"));
        WalkClip = RiggedAsset<UAnimSequence>(Id, TEXT("A_"), TEXT("_Walk"));
    };
    USkeletalMesh* Mesh = nullptr; UAnimSequence* Idle = nullptr; UAnimSequence* WalkClip = nullptr;
    LoadDonor(Donor, Mesh, Idle, WalkClip);
    if (!Mesh || !Idle || !WalkClip) { Donor = TEXT("elder"); LoadDonor(Donor, Mesh, Idle, WalkClip); }
    CharacterId = TEXT("Hanna"); MeshYawOffset = 0.f;
    if (!CreateSkeletal(Mesh, Idle, WalkClip)) return false;
    Skeletal->TickAnimation(0.f, false); Skeletal->RefreshBoneTransforms();
    if (UMaterialInterface* Look = HannaFieldLook())
    {
        HannaLookMaterial = Look;
        const TArray<FSkeletalMaterial>& Slots = Skeletal->GetSkeletalMeshAsset()->GetMaterials();
        for (int32 Index = 0; Index < Slots.Num() && Index < Skeletal->GetNumMaterials(); ++Index)
        {
            const FString Name = Slots[Index].MaterialSlotName.ToString() + Slots[Index].ImportedMaterialSlotName.ToString() + GetNameSafe(Slots[Index].MaterialInterface);
            if (Name.Contains(TEXT("Face")) || Name.Contains(TEXT("Eye")) || Name.Contains(TEXT("Brow"))) continue;
            Skeletal->SetMaterial(Index, Look);
        }
    }
    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"), nullptr, LOAD_NoWarn | LOAD_Quiet);
    auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"), nullptr, LOAD_NoWarn | LOAD_Quiet);
    auto Kit = [&](const TCHAR* Name, FName Bone, const FVector& Offset, const FVector& Scale, const FLinearColor& Ink)
    {
        if (!Cube || !Skeletal || Bone.IsNone()) return;
        const FTransform BoneTransform = Skeletal->GetSocketTransform(Bone, RTS_Component);
        auto* Part = NewObject<UStaticMeshComponent>(GetOwner(), Name);
        Part->SetStaticMesh(Cube); Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false); Part->SetCastShadow(true); Part->SetLightingChannels(true, true, false);
        Part->SetupAttachment(Skeletal, Bone);
        Part->SetRelativeTransform(FTransform(FQuat::Identity, BoneTransform.GetLocation() + Offset, Scale).GetRelativeTransform(BoneTransform));
        if (Base)
        {
            auto* InkMid = UMaterialInstanceDynamic::Create(Base, Part);
            InkMid->SetVectorParameterValue(TEXT("Color"), Ink); InkMid->SetVectorParameterValue(TEXT("BaseColor"), Ink);
            Part->SetMaterial(0, InkMid);
        }
        Part->RegisterComponent(); Props.Add(Part);
    };
    auto Bone = [&](std::initializer_list<const TCHAR*> Candidates)
    {
        FName Found = NAME_None;
        if (!Skeletal || !Skeletal->GetSkeletalMeshAsset()) return Found;
        const auto& Ref = Skeletal->GetSkeletalMeshAsset()->GetRefSkeleton();
        for (const TCHAR* Candidate : Candidates)
            if (Ref.FindBoneIndex(Candidate) != INDEX_NONE) return FName(Candidate);
        return Found;
    };
    const FName Head = Bone({TEXT("head"), TEXT("neck_01"), TEXT("spine_03")});
    const FName Back = Bone({TEXT("spine_03"), TEXT("spine_02"), TEXT("spine_01"), TEXT("pelvis")});
    Kit(TEXT("HannaHat"), Head, FVector(0.f, 0.f, 10.f), FVector(0.16f, 0.15f, 0.05f), FLinearColor(0.30f, 0.31f, 0.32f));
    Kit(TEXT("HannaHatBand"), Head, FVector(0.f, 0.f, 7.f), FVector(0.18f, 0.17f, 0.02f), FLinearColor(0.22f, 0.22f, 0.23f));
    Kit(TEXT("HannaHatPatch"), Head, FVector(6.f, -8.f, 7.f), FVector(0.06f, 0.08f, 0.028f), FLinearColor(0.08f, 0.08f, 0.09f));
    Kit(TEXT("HannaBag"), Back, FVector(-16.f, 0.f, 0.f), FVector(0.16f, 0.18f, 0.22f), FLinearColor(0.18f, 0.16f, 0.13f));
    Kit(TEXT("HannaBuckle"), Back, FVector(-23.f, 6.f, 2.f), FVector(0.045f, 0.055f, 0.03f), FLinearColor(0.55f, 0.52f, 0.42f));
    bHighResolution = true; WalkFrames = 30; ApplyFrame(); return true;
}
bool UMemoriaFieldCharacterComponent::InitializeScarredMan()
{
    // 35화: a man in a grey coat. The traveler is the donor. He has no name and no weapon.
    const TCHAR* Donor = TEXT("traveler");
    auto LoadDonor = [&](const TCHAR* Id, USkeletalMesh*& Mesh, UAnimSequence*& Idle, UAnimSequence*& WalkClip)
    {
        Mesh = RiggedAsset<USkeletalMesh>(Id, TEXT("SK_"), TEXT("_Detail"));
        if (!Mesh) Mesh = RiggedAsset<USkeletalMesh>(Id, TEXT("SK_"));
        Idle = RiggedAsset<UAnimSequence>(Id, TEXT("A_"), TEXT("_Idle"));
        WalkClip = RiggedAsset<UAnimSequence>(Id, TEXT("A_"), TEXT("_Walk"));
    };
    USkeletalMesh* Mesh = nullptr; UAnimSequence* Idle = nullptr; UAnimSequence* WalkClip = nullptr;
    LoadDonor(Donor, Mesh, Idle, WalkClip);
    if (!Mesh || !Idle || !WalkClip) { Donor = TEXT("villagerm"); LoadDonor(Donor, Mesh, Idle, WalkClip); }
    CharacterId = TEXT("Scarredman"); MeshYawOffset = 0.f;
    if (AActor* Owner = GetOwner())
    {
        TArray<UStaticMeshComponent*> OldShells;
        Owner->GetComponents<UStaticMeshComponent>(OldShells);
        for (UStaticMeshComponent* Old : OldShells)
        {
            if (Old && (Old->GetName().StartsWith(TEXT("CoatCloth")) || Old->GetName().StartsWith(TEXT("FaceSkin")))) Old->DestroyComponent();
        }
    }
    // Component overrides have not changed the captured coat. A copy carries the look on
    // its own slots and its own color buffer. The shared traveler mesh stays untouched.
    bool bPrivateRender = false;
    const FSkeletalMeshRenderData* DonorRender = Mesh ? Mesh->GetResourceForRendering() : nullptr;
    if (Mesh)
    {
        if (UMaterialInterface* Look = ScarredManFieldLook())
        {
            const TCHAR* OwnedBase = FCString::Stricmp(Donor, TEXT("villagerm")) == 0
                ? TEXT("SK_Villagerm_ScarredMan") : TEXT("SK_Traveler_ScarredMan");
            const FName OwnedName = MakeUniqueObjectName(GetTransientPackage(), USkeletalMesh::StaticClass(), OwnedBase);
            USkeletalMesh* Owned = DuplicateObject<USkeletalMesh>(Mesh, GetTransientPackage(), OwnedName);
            if (Owned && Owned->GetResourceForRendering())
            {
                bPrivateRender = Owned->GetResourceForRendering() != DonorRender;
                TArray<FSkeletalMaterial> Slots = Owned->GetMaterials();
                for (FSkeletalMaterial& Slot : Slots)
                {
                    Slot.MaterialInterface = Look;
                    Slot.OverlayMaterialInterface = nullptr;
                }
                Owned->SetMaterials(Slots);
                if (UMaterialInterface* AssetOverlay = Owned->GetOverlayMaterial())
                {
                    UE_LOG(LogTemp, Display, TEXT("Scarred man asset overlay %s"), *AssetOverlay->GetPathName());
                    Owned->SetOverlayMaterial(nullptr);
                }
                else
                {
                    UE_LOG(LogTemp, Display, TEXT("Scarred man asset overlay none"));
                }
                Mesh = Owned;
                UE_LOG(LogTemp, Display, TEXT("Scarred man owns %s slots %d private %d"), *Owned->GetPathName(), Slots.Num(), bPrivateRender ? 1 : 0);
            }
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("Scarred man kept the shared donor mesh"));
            }
        }
    }
    // The 5.8 skinned state stream builds a Nanite proxy from the asset materials and never
    // reads this component's override or its force-disable flag. GPU skin does read the override.
    if (IConsoleVariable* NaniteSkin = IConsoleManager::Get().FindConsoleVariable(TEXT("r.SkinnedMesh.RenderNanite")))
    {
        // SetByCode loses to a console/scalability set. The coat override is ignored while this stays on.
        NaniteSkin->Set(0, ECVF_SetByConsole);
        UE_LOG(LogTemp, Display, TEXT("Scarred man skinned Nanite cvar %d"), NaniteSkin->GetInt());
    }
    if (!CreateSkeletal(Mesh, Idle, WalkClip)) return false;
    Skeletal->SetOverlayMaterial(nullptr);
    Skeletal->SetForceDisableNanite(true);
    Skeletal->TickAnimation(0.f, false); Skeletal->RefreshBoneTransforms();
    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"), nullptr, LOAD_NoWarn | LOAD_Quiet);
    auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"), nullptr, LOAD_NoWarn | LOAD_Quiet);
    // VertexColorMaterial is default-lit, so the night yard leaves a grey coat black. ColorOnly is unlit.
    auto* VertexInk = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineDebugMaterials/VertexColorViewMode_ColorOnly.VertexColorViewMode_ColorOnly"), nullptr, LOAD_NoWarn | LOAD_Quiet);
    const FLinearColor CoatTint(0.40f, 0.42f, 0.46f);
    const FLinearColor SkinTint(0.55f, 0.42f, 0.34f);
    // +X is the face, -Y is his left. The collar sticks out in +X, so the scar uses
    // skin in the band just under the crown, not the max-+X of the whole head.
    float Crown = 174.f, FaceX = 0.f;
    TArray<FFinalSkinVertex> FaceVerts;
    Skeletal->GetCPUSkinnedVertices(FaceVerts, 0);
    if (FaceVerts.Num() > 0)
    {
        Crown = -1.e9f;
        for (const FFinalSkinVertex& Vertex : FaceVerts) Crown = FMath::Max(Crown, Vertex.Position.Z);
        FaceX = -1.e9f;
        for (const FFinalSkinVertex& Vertex : FaceVerts)
        {
            if (Vertex.Position.Z > Crown - 26.f) FaceX = FMath::Max(FaceX, Vertex.Position.X);
        }
    }
    FVector Brow(FaceX + 0.4f, -3.2f, Crown - 6.f);
    FVector Cheek(FaceX + 0.2f, 2.4f, Crown - 10.f);
    TArray<FVector> ScarPath;
    int32 BrowCount = 0, CheekCount = 0;
    int32 ColorCount = 0, ClothCount = 0, HairCount = 0, ScarPaint = 0, FaceCount = 0;
    FSkeletalMeshLODRenderData* CoatLod = nullptr;
    if (!bPrivateRender)
    {
        UE_LOG(LogTemp, Warning, TEXT("Scarred man skipped shared color buffer"));
    }
    else if (USkeletalMesh* Asset = Skeletal->GetSkeletalMeshAsset())
    {
        FSkeletalMeshRenderData* Render = const_cast<FSkeletalMeshRenderData*>(Asset->GetResourceForRendering());
        if (Render && Render->LODRenderData.Num() > 0)
        {
            CoatLod = &Render->LODRenderData[0];
            FColorVertexBuffer& Dst = CoatLod->StaticVertexBuffers.ColorVertexBuffer;
            ColorCount = static_cast<int32>(Dst.GetNumVertices());
            if (ColorCount > 0 && Dst.GetAllowCPUAccess() && FaceVerts.Num() == ColorCount)
            {
                TArray<FVector> FaceSkin;
                TArray<FVector> FaceNrm;
                FaceSkin.Reserve(512);
                FaceNrm.Reserve(512);
                const FVector TowardLens(0.392f, -0.920f, -0.022f);
                for (int32 Index = 0; Index < ColorCount; ++Index)
                {
                    const FColor Sample = Dst.VertexColor(static_cast<uint32>(Index));
                    if (Sample.A >= 20) continue;
                    const FVector P(FaceVerts[Index].Position);
                    if (P.Z <= Crown - 18.f || P.Z >= Crown - 3.f) continue;
                    if (Sample.R < 40 && Sample.G < 40 && Sample.B < 40) continue;
                    FVector Out(FaceVerts[Index].TangentZ.ToFVector3f());
                    FVector Radial(P.X, P.Y, 0.f);
                    if (!Radial.Normalize()) Radial = FVector::XAxisVector;
                    if (FVector::DotProduct(Out, Radial) < 0.f) Out *= -1.f;
                    if (Out.IsNearlyZero()) Out = Radial;
                    // The silhouette faces across the lens. Keep the planes that look back at the man camera.
                    if (FVector::DotProduct(Out, TowardLens) < 0.45f) continue;
                    // Match the lit face shell so the strip stays on those planes.
                    FaceSkin.Add(CoatShellPoint(FaceVerts[Index], 2.f) + FVector(1.5f, 0.f, 0.f));
                    FaceNrm.Add(Out);
                }
                FaceCount = FaceSkin.Num();
                float FrontX = -1.e9f;
                for (const FVector& P : FaceSkin) FrontX = FMath::Max(FrontX, P.X);
                if (FaceCount >= 8 && FrontX > -1.e8f)
                {
                    const float MidZ = Crown - 8.f;
                    FVector BrowSum = FVector::ZeroVector, CheekSum = FVector::ZeroVector;
                    for (const FVector& P : FaceSkin)
                    {
                        if (P.X < FrontX - 2.8f) continue;
                        // The man camera sits on -Y. Positive Y is the far cheek and the ribbon sinks into the head.
                        if (P.Z >= MidZ && P.Y < -0.4f && P.Y > -6.f) { BrowSum += P; ++BrowCount; }
                        else if (P.Z < MidZ - 1.f && P.Z > Crown - 16.f && P.Y > -4.2f && P.Y < 0.5f) { CheekSum += P; ++CheekCount; }
                    }
                    if (BrowCount >= 4 && CheekCount >= 4)
                    {
                        Brow = BrowSum / static_cast<float>(BrowCount);
                        Cheek = CheekSum / static_cast<float>(CheekCount);
                    }
                    else
                    {
                        Brow = FVector(FrontX - 0.8f, -3.2f, Crown - 6.f);
                        Cheek = FVector(FrontX - 0.5f, -0.8f, Crown - 14.f);
                        BrowCount = 0;
                        CheekCount = 0;
                    }
                }
                // Stay on the near side of the nose. Do not push the end onto +Y.
                if (Cheek.Y < Brow.Y + 1.2f) Cheek.Y = Brow.Y + 1.2f;
                if (Cheek.Y > 0.3f) Cheek.Y = 0.3f;
                if (Cheek.Z > Brow.Z - 7.f) Cheek.Z = Brow.Z - 8.f;
                if (FaceCount >= 8)
                {
                    const int32 Steps = 7;
                    ScarPath.Reserve(Steps);
                    TArray<FVector> ScarNrm;
                    ScarNrm.Reserve(Steps);
                    FVector FaceCenter = FVector::ZeroVector;
                    int32 CenterCount = 0;
                    for (int32 Vert = 0; Vert < FaceSkin.Num(); ++Vert)
                    {
                        const float Nd = FVector::DotProduct(FaceNrm[Vert], TowardLens);
                        const float Behind = FrontX - FaceSkin[Vert].X;
                        // The whole-mask average sits inside the skull. Keep the leading planes, just off the rim.
                        if (Nd < 0.58f || Behind < 0.35f || Behind > 2.4f) continue;
                        FaceCenter += FaceSkin[Vert];
                        ++CenterCount;
                    }
                    if (CenterCount > 0) FaceCenter /= static_cast<float>(CenterCount);
                    for (int32 Step = 0; Step < Steps; ++Step)
                    {
                        const float Along = float(Step) / float(Steps - 1);
                        // Y=-3.2 is the outline. Y=-1.1 is the point that drew on the cheek. Walk from the brow toward that cheek.
                        const float WantZ = FMath::Lerp(Brow.Z, FMath::Min(Cheek.Z, Brow.Z - 8.f), Along);
                        const FVector Want(FrontX - FMath::Lerp(0.9f, 1.6f, Along), FMath::Lerp(-2.4f, -0.9f, Along), WantZ);
                        float Best = 1.e9f;
                        FVector Pick = Want;
                        FVector PickN = TowardLens;
                        bool bFound = false;
                        for (int32 Vert = 0; Vert < FaceSkin.Num(); ++Vert)
                        {
                            const FVector& P = FaceSkin[Vert];
                            const FVector& Nrm = FaceNrm[Vert];
                            const float Nd = FVector::DotProduct(Nrm, TowardLens);
                            const float Behind = FrontX - P.X;
                            if (Nd < 0.50f || Behind < 0.15f || Behind > 3.2f) continue;
                            const float Dx = P.X - Want.X;
                            const float Dy = P.Y - Want.Y;
                            const float Dz = P.Z - Want.Z;
                            const float Score = Dz * Dz + 0.25f * Dx * Dx + 2.8f * Dy * Dy;
                            if (Score < Best)
                            {
                                Best = Score;
                                Pick = P;
                                PickN = Nrm;
                                bFound = true;
                            }
                        }
                        if (!bFound) continue;
                        ScarPath.Add(Pick);
                        ScarNrm.Add(PickN);
                    }
                    if (ScarPath.Num() >= 2)
                    {
                        // 0.75cm on a sideways normal throws the brow into the air. A short step clears the shell.
                        for (int32 PointIndex = 0; PointIndex < ScarPath.Num(); ++PointIndex)
                        {
                            ScarPath[PointIndex] += ScarNrm[PointIndex] * 0.40f;
                        }
                        FString PathText;
                        for (const FVector& P : ScarPath)
                        {
                            PathText += FString::Printf(TEXT(" (%.1f,%.1f,%.1f)"), P.X, P.Y, P.Z);
                        }
                        UE_LOG(LogTemp, Display, TEXT("Scarred man scar path %d face %d brow %d cheek %d front %.1f center %d (%.1f,%.1f,%.1f) anchor (%.1f,%.1f,%.1f)->(%.1f,%.1f,%.1f)%s"),
                            ScarPath.Num(), FaceCount, BrowCount, CheekCount, FrontX,
                            CenterCount, FaceCenter.X, FaceCenter.Y, FaceCenter.Z,
                            Brow.X, Brow.Y, Brow.Z, Cheek.X, Cheek.Y, Cheek.Z, *PathText);
                    }
                }
                TArray<FColor> Painted;
                Painted.SetNum(ColorCount);
                const FColor Grey = FLinearColor(0.40f, 0.42f, 0.46f).ToFColor(true);
                const FColor Pale = FLinearColor(0.78f, 0.70f, 0.62f).ToFColor(true);
                const FVector Seg = Cheek - Brow;
                const float SegLen2 = FMath::Max(Seg.SizeSquared(), 1.f);
                for (int32 Index = 0; Index < ColorCount; ++Index)
                {
                    FColor C = Dst.VertexColor(static_cast<uint32>(Index));
                    const FVector P(FaceVerts[Index].Position);
                    const uint8 Alpha = C.A;
                    if (Alpha < 20 && P.Z > Crown - 16.f && P.X < FaceX - 1.5f && C.R < 40 && C.G < 40 && C.B < 40) ++HairCount;
                    if (FMath::Abs(Alpha / 255.f - 0.75f) < 0.08f)
                    {
                        C = Grey; C.A = Alpha; ++ClothCount;
                    }
                    const float Along = FMath::Clamp(FVector::DotProduct(P - Brow, Seg) / SegLen2, 0.f, 1.f);
                    if (Alpha < 20 && FVector::Dist(P, Brow + Seg * Along) < 1.2f && P.X > FaceX - 4.f)
                    {
                        C = Pale; C.A = Alpha; ++ScarPaint;
                    }
                    Painted[Index] = C;
                }
                if (Dst.IsInitialized()) ReleaseResourceAndFlush(&Dst);
                Dst.InitFromColorArray(Painted);
                BeginInitResource(&Dst);
                FlushRenderingCommands();
            }
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("Scarred man color buffer unread colors %d verts %d cpu %d"), ColorCount, FaceVerts.Num(), Dst.GetAllowCPUAccess() ? 1 : 0);
            }
        }
    }
    if (FMath::Abs(Brow.Y - Cheek.Y) < 2.f)
    {
        Brow.Y -= 2.f;
        Cheek.Y += 2.f;
    }
    if (Cheek.Z > Brow.Z - 2.f) Cheek.Z = Brow.Z - 3.5f;
    const FVector ScarCenter = (Brow + Cheek) * 0.5f;
    UE_LOG(LogTemp, Display, TEXT("Scarred man paint colors %d verts %d cloth %d hair %d scar %d brow %d cheek %d crown %.1f center %s face %d private %d"), ColorCount, FaceVerts.Num(), ClothCount, HairCount, ScarPaint, BrowCount, CheekCount, Crown, *ScarCenter.ToString(), FaceCount, bPrivateRender ? 1 : 0);
    if (UMaterialInterface* Look = ScarredManFieldLook())
    {
        ScarredManLookMaterial = Look;
        const TArray<FSkeletalMaterial>& Slots = Skeletal->GetSkeletalMeshAsset()->GetMaterials();
        for (int32 Index = 0; Index < Slots.Num() && Index < Skeletal->GetNumMaterials(); ++Index)
        {
            const FString Name = Slots[Index].MaterialSlotName.ToString() + Slots[Index].ImportedMaterialSlotName.ToString() + GetNameSafe(Slots[Index].MaterialInterface);
            if (Name.Contains(TEXT("Face")) || Name.Contains(TEXT("Eye")) || Name.Contains(TEXT("Brow")))
            {
                UE_LOG(LogTemp, Display, TEXT("Scarred man keeps slot %d %s"), Index, *Name);
                continue;
            }
            Skeletal->SetMaterial(Index, Look);
            UE_LOG(LogTemp, Display, TEXT("Scarred man look on slot %d %s"), Index, *Name);
        }
#if WITH_EDITOR
        if (GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
#endif
    }
    // The color buffer is already re-inited. Rebuild the proxy so the draw uses it.
    if (Skeletal->IsRegistered())
    {
        Skeletal->RecreateRenderState_Concurrent();
        FlushRenderingCommands();
    }
    if (UMaterialInterface* Drawn = Skeletal->GetMaterial(0))
        UE_LOG(LogTemp, Display, TEXT("Scarred man drawn slot0 %s shading %d pso %d renderstate %d"), *Drawn->GetPathName(), int32(Drawn->GetShadingModels().HasShadingModel(MSM_Unlit)), Skeletal->IsPSOPrecaching() ? 1 : 0, Skeletal->IsRenderStateCreated() ? 1 : 0);
    int32 ShellTris = 0;
    if (CoatLod)
    {
        UMaterialInterface* SlotMat = VertexInk ? VertexInk : (Base ? static_cast<UMaterialInterface*>(Base) : ScarredCoatInk());
        if (SlotMat)
        {
            if (UStaticMesh* ShellMesh = BuildGreyCoatShell(FaceVerts, CoatLod->StaticVertexBuffers.ColorVertexBuffer, *CoatLod, SlotMat, ShellTris, CoatTint))
            {
                UObject* ShellOuter = GetOwner() ? static_cast<UObject*>(GetOwner()) : static_cast<UObject*>(this);
                const FName ShellName = MakeUniqueObjectName(ShellOuter, UStaticMeshComponent::StaticClass(), TEXT("CoatCloth"));
                auto* Shell = NewObject<UStaticMeshComponent>(ShellOuter, ShellName);
                Shell->SetMobility(EComponentMobility::Movable);
                Shell->SetStaticMesh(ShellMesh);
                UMaterialInterface* DrawnCoat = SlotMat;
                if (!VertexInk && Base)
                {
                    auto* CoatMid = UMaterialInstanceDynamic::Create(Base, Shell);
                    CoatMid->SetVectorParameterValue(TEXT("Color"), CoatTint);
                    CoatMid->SetVectorParameterValue(TEXT("BaseColor"), CoatTint);
                    DrawnCoat = CoatMid;
                }
                Shell->SetMaterial(0, DrawnCoat);
                Shell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Shell->SetGenerateOverlapEvents(false);
                Shell->SetCastShadow(false);
                Shell->SetLightingChannels(true, true, false);
                Shell->bDisallowNanite = true;
                Shell->SetForceDisableNanite(true);
                Shell->SetupAttachment(Skeletal);
                Shell->SetRelativeTransform(FTransform::Identity);
                Shell->RegisterComponent();
                UE_LOG(LogTemp, Display, TEXT("Scarred man coat shell tris %d built %d sections %d mat %s extent %s world %s registered %d render %d"), ShellTris, ShellMesh->GetNumTriangles(0), ShellMesh->GetNumSections(0), *GetNameSafe(DrawnCoat), *ShellMesh->GetBounds().BoxExtent.ToString(), *Shell->Bounds.GetBox().ToString(), Shell->IsRegistered() ? 1 : 0, Shell->IsRenderStateCreated() ? 1 : 0);
            }
        }
    }
    if (ShellTris <= 0) UE_LOG(LogTemp, Warning, TEXT("Scarred man coat shell missing"));
    int32 FaceTris = 0;
    // The face stays lit. An unlit shell flattens the head into one grey oval and hides the black hair.
    if (CoatLod && Base && Skeletal)
    {
        if (UStaticMesh* FaceMesh = BuildGreyCoatShell(FaceVerts, CoatLod->StaticVertexBuffers.ColorVertexBuffer, *CoatLod, Base, FaceTris, SkinTint, true, Crown - 18.f))
        {
            UObject* FaceOuter = GetOwner() ? static_cast<UObject*>(GetOwner()) : static_cast<UObject*>(this);
            const FName FaceName = MakeUniqueObjectName(FaceOuter, UStaticMeshComponent::StaticClass(), TEXT("FaceSkin"));
            auto* Face = NewObject<UStaticMeshComponent>(FaceOuter, FaceName);
            Face->SetMobility(EComponentMobility::Movable);
            Face->SetStaticMesh(FaceMesh);
            auto* SkinMid = UMaterialInstanceDynamic::Create(Base, Face);
            SkinMid->SetVectorParameterValue(TEXT("Color"), SkinTint);
            SkinMid->SetVectorParameterValue(TEXT("BaseColor"), SkinTint);
            Face->SetMaterial(0, SkinMid);
            Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Face->SetGenerateOverlapEvents(false);
            Face->SetCastShadow(false);
            Face->SetLightingChannels(true, true, false);
            Face->bDisallowNanite = true;
            Face->SetForceDisableNanite(true);
            Face->SetupAttachment(Skeletal);
            Face->SetRelativeTransform(FTransform::Identity);
            Face->RegisterComponent();
            UE_LOG(LogTemp, Display, TEXT("Scarred man face shell tris %d built %d extent %s world %s registered %d render %d"), FaceTris, FaceMesh->GetNumTriangles(0), *FaceMesh->GetBounds().BoxExtent.ToString(), *Face->Bounds.GetBox().ToString(), Face->IsRegistered() ? 1 : 0, Face->IsRenderStateCreated() ? 1 : 0);
        }
    }
    if (FaceTris <= 0) UE_LOG(LogTemp, Warning, TEXT("Scarred man face shell missing"));
    UStaticMesh* SurfaceScar = nullptr;
    if (VertexInk && CoatLod)
    {
        SurfaceScar = BuildScarFaceStrip(FaceVerts, CoatLod->StaticVertexBuffers.ColorVertexBuffer, *CoatLod, VertexInk, FLinearColor(0.58f, 0.52f, 0.46f), Crown);
    }
    UStaticMesh* Ribbon = nullptr;
    if (!SurfaceScar && VertexInk && ScarPath.Num() >= 2)
    {
        const FVector TowardLens(0.392f, -0.920f, -0.022f);
        Ribbon = BuildScarRibbon(VertexInk, ScarPath, FLinearColor(0.58f, 0.52f, 0.46f), TowardLens, 0.55f);
    }
    UStaticMesh* ScarMesh = SurfaceScar ? SurfaceScar : (Ribbon ? Ribbon : (VertexInk ? BuildPaleCube(VertexInk, FLinearColor(0.58f, 0.52f, 0.46f)) : Cube));
    if (ScarMesh && Skeletal)
    {
        // One pale bar in component space. The collar is ~9cm below this band.
        const FVector Dir = (Cheek - Brow).GetSafeNormal();
        const float LineLength = FMath::Clamp(FVector::Distance(Brow, Cheek), 7.f, 11.f);
        const FVector LineCenter = (Brow + Cheek) * 0.5f;
        const FVector BarScale(0.010f, LineLength / 100.f, 0.007f);
        auto* Part = NewObject<UStaticMeshComponent>(GetOwner(), TEXT("ScarLine"));
        Part->SetStaticMesh(ScarMesh);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCastShadow(false);
        Part->SetLightingChannels(true, true, false);
        Part->bDisallowNanite = true;
        Part->SetForceDisableNanite(true);
        Part->SetupAttachment(Skeletal);
        if (SurfaceScar || Ribbon)
        {
            Part->SetRelativeTransform(FTransform::Identity);
        }
        else
        {
            Part->SetRelativeLocation(LineCenter);
            Part->SetRelativeRotation(FRotationMatrix::MakeFromY(Dir).Rotator());
            Part->SetRelativeScale3D(BarScale);
        }
        if (VertexInk)
        {
            Part->SetMaterial(0, VertexInk);
        }
        else if (Base)
        {
            auto* LitInk = UMaterialInstanceDynamic::Create(Base, Part);
            const FLinearColor Pale(0.58f, 0.52f, 0.46f);
            LitInk->SetVectorParameterValue(TEXT("Color"), Pale);
            LitInk->SetVectorParameterValue(TEXT("BaseColor"), Pale);
            Part->SetMaterial(0, LitInk);
        }
        else if (UMaterialInterface* Ink = ScarredLineInk())
        {
            Part->SetMaterial(0, Ink);
        }
        Part->RegisterComponent();
        UE_LOG(LogTemp, Display, TEXT("Scarred man scar bone root component %s world %s path %d ribbon %d"), *LineCenter.ToString(), *Part->GetComponentLocation().ToString(), ScarPath.Num(), Ribbon ? 1 : 0);
        Props.Add(Part);
    }
    UMaterialInterface* DrawnOverlay = Skeletal ? Skeletal->GetOverlayMaterial() : nullptr;
    if (DrawnOverlay)
    {
        UE_LOG(LogTemp, Display, TEXT("Scarred man component overlay %s"), *DrawnOverlay->GetPathName());
    }
    else
    {
        UE_LOG(LogTemp, Display, TEXT("Scarred man component overlay none"));
    }
    // Case 4 holds the shot while shaders compile, and the riding cart leaves the man behind.
    // Finish the man's materials on this tick, before the next frames queue the same jobs.
#if WITH_EDITOR
    if (AActor* Owner = GetOwner())
    {
        TInlineComponentArray<UPrimitiveComponent*> Prims(Owner);
        for (UPrimitiveComponent* Prim : Prims)
        {
            if (!Prim) continue;
            const int32 Slots = Prim->GetNumMaterials();
            for (int32 Slot = 0; Slot < Slots; ++Slot)
            {
                if (UMaterialInterface* Mat = Prim->GetMaterial(Slot)) Mat->EnsureIsComplete();
            }
        }
    }
    if (VertexInk) VertexInk->EnsureIsComplete();
    if (Base) Base->EnsureIsComplete();
    if (UWorld* World = GetWorld()) World->SendAllEndOfFrameUpdates();
    for (int32 Pass = 0; Pass < 3; ++Pass)
    {
        FlushRenderingCommands();
        if (!GShaderCompilingManager) break;
        const int32 Pending = GShaderCompilingManager->IsCompiling() ? 1 : 0;
        GShaderCompilingManager->FinishAllCompilation();
        UE_LOG(LogTemp, Display, TEXT("Scarred man shader drain pass %d pending %d still %d"), Pass, Pending, GShaderCompilingManager->IsCompiling() ? 1 : 0);
        if (Pending == 0 && !GShaderCompilingManager->IsCompiling()) break;
    }
#endif
    bHighResolution = true; WalkFrames = 30; ApplyFrame(); return true;
}
bool UMemoriaFieldCharacterComponent::InitializeRigged(const FString& Id)
{
    if (Id.Equals(TEXT("tobias"), ESearchCase::IgnoreCase)) return InitializeTobias();
    if (Id.Equals(TEXT("hanna"), ESearchCase::IgnoreCase)) return InitializeHanna();
    if (Id.Equals(TEXT("scarredman"), ESearchCase::IgnoreCase) || Id.Equals(TEXT("scarred_man"), ESearchCase::IgnoreCase)) return InitializeScarredMan();
    // S354: tailored ambient geometry shares the original skeleton, clips and painted material.
    auto* Mesh = RiggedAsset<USkeletalMesh>(Id, TEXT("SK_"), TEXT("_Detail"));
    if (!Mesh) Mesh = RiggedAsset<USkeletalMesh>(Id, TEXT("SK_"));
    CharacterId = Id.Left(1).ToUpper() + Id.Mid(1).ToLower(); MeshYawOffset = 0.f;
    if (!CreateSkeletal(Mesh, RiggedAsset<UAnimSequence>(Id, TEXT("A_"), TEXT("_Idle")), RiggedAsset<UAnimSequence>(Id, TEXT("A_"), TEXT("_Walk")))) return false;
    // Bind rigid grips against the actual idle pose, including the FBX import basis.
    Skeletal->TickAnimation(0.f, false); Skeletal->RefreshBoneTransforms();
    bHighResolution = true; WalkFrames = 30;
    // Coordinates are in the imported reference-pose frame: X forward, Y right, Z up.
    if (Id == TEXT("arrel"))
    {
        Sheathed = AttachProp(Id, TEXT("sword_sheathed"), TEXT("pelvis"), FVector(0, -21, 13));
        // S312: the drawn pair keeps the sheathed prop's frame, so the scabbard hangs exactly where it was.
        Scabbard = AttachProp(Id, TEXT("scabbard"), TEXT("pelvis"), FVector(0, -21, 13), false);
        Blade = AttachGrip(RiggedAsset<UStaticMesh>(Id, TEXT("SM_"), TEXT("_sword_drawn")));
        if (!Scabbard || !Blade)
        {
            for (UStaticMeshComponent* Part : {Scabbard.Get(), Blade.Get()}) if (Part) Part->DestroyComponent();
            Scabbard = Blade = nullptr;
        }
        else { Scabbard->SetHiddenInGame(true); Blade->SetHiddenInGame(true); }
    }
    else if (Id == TEXT("elia"))
    {
        // 23화: silver hair, and she does not carry a staff. The face and cloak stay on their own slots.
        if (UMaterialInterface* Hair = FieldLook(EliaHairPackageName, EliaHairObjectPath, true))
        {
            EliaHairMaterial = Hair;
            const TArray<FSkeletalMaterial>& Slots = Skeletal->GetSkeletalMeshAsset()->GetMaterials();
            for (int32 Index = 0; Index < Slots.Num() && Index < Skeletal->GetNumMaterials(); ++Index)
            {
                const UMaterialInterface* Current = Skeletal->GetMaterial(Index);
                const FString Name = Slots[Index].MaterialSlotName.ToString() + Slots[Index].ImportedMaterialSlotName.ToString() + GetNameSafe(Current);
                if (Name.Contains(TEXT("EliaSkin")) || Name.Contains(TEXT("Face")) || Name.Contains(TEXT("Eye"))) continue;
                if (Name.Contains(TEXT("HeroFinish")) || Name.Contains(TEXT("Hair")))
                    Skeletal->SetMaterial(Index, Hair);
            }
        }
    }
    else if (Id == TEXT("malet"))
    {
        AttachProp(Id, TEXT("ledger"), TEXT("hand_r"), FVector(3, 0, -3));
        AttachProp(Id, TEXT("vials"), TEXT("pelvis"), FVector(10, 18, 0));
    }
    ApplyFrame(); return true;
}
UStaticMeshComponent* UMemoriaFieldCharacterComponent::AttachProp(const FString& Id, const FString& Prop, FName Bone, const FVector& Offset, bool bListed)
{
    auto* Mesh = RiggedAsset<UStaticMesh>(Id, TEXT("SM_"), TEXT("_") + Prop);
    if (!Mesh || !Skeletal) return nullptr;
    const auto& Ref = Skeletal->GetSkeletalMeshAsset()->GetRefSkeleton();
    const int32 Index = Ref.FindBoneIndex(Bone); if (Index == INDEX_NONE) return nullptr;
    const FTransform BoneTransform = Skeletal->GetSocketTransform(Bone, RTS_Component);
    auto* Part = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None);
    Part->SetStaticMesh(Mesh); Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false); Part->SetLightingChannels(true, true, false);
    Part->SetupAttachment(Skeletal, Bone);
    // The prop FBX origin is its grip. Cancel the idle grip rotation, then follow the animated bone.
    FTransform Desired(FRotator(0, 90, 0).Quaternion(), BoneTransform.GetLocation() + Offset);
    if(Id==TEXT("arrel") && (Prop==TEXT("sword_sheathed") || Prop==TEXT("scabbard"))) Desired=FMemoriaHeroPropMount::FinishScabbardMount(Desired);
    Part->SetRelativeTransform(Desired.GetRelativeTransform(BoneTransform));
    if (Prop == TEXT("staff")) Part->SetRelativeScale3D(FVector(.85f));
    Part->RegisterComponent();
    if (bListed) Props.Add(Part);
    return Part;
}
UStaticMeshComponent* UMemoriaFieldCharacterComponent::AttachGrip(UStaticMesh* Mesh, float PropScale)
{
    if (!Mesh || !Skeletal) return nullptr;
    const auto& Ref = Skeletal->GetSkeletalMeshAsset()->GetRefSkeleton();
    for (const TCHAR* Bone : {TEXT("hand_r"), TEXT("index_01_r"), TEXT("middle_01_r"), TEXT("pinky_01_r")})
        if (Ref.FindBoneIndex(Bone) == INDEX_NONE) return nullptr;
    auto At = [&](const TCHAR* Bone) { return Skeletal->GetSocketTransform(Bone, RTS_Component).GetLocation(); };
    // The grip is built from the hand itself rather than a hand-tuned socket, so it holds for any rig with
    // UE finger names: the handle runs across the knuckles with the pommel on the little-finger side (the
    // prop's +Z), the guard's width (+X) follows the back of the hand, and the handle sits inside the fist.
    const FTransform Hand = Skeletal->GetSocketTransform(TEXT("hand_r"), RTS_Component);
    const FVector Index = At(TEXT("index_01_r")), Pinky = At(TEXT("pinky_01_r")), Knuckles = (Index + Pinky) * .5f;
    const FVector Z = (Pinky - Index).GetSafeNormal();
    const FVector Along = At(TEXT("middle_01_r")) - Hand.GetLocation();
    const FVector X = (Along - Z * FVector::DotProduct(Along, Z)).GetSafeNormal();
    FVector Palm = Ref.FindBoneIndex(TEXT("thumb_01_r")) != INDEX_NONE ? At(TEXT("thumb_01_r")) - Knuckles : FVector::ZeroVector;
    Palm = (Palm - Z * FVector::DotProduct(Palm, Z) - X * FVector::DotProduct(Palm, X)).GetSafeNormal();
    const FTransform Desired(FRotationMatrix::MakeFromZX(Z, X).ToQuat(), Knuckles + X * GripReach + Palm * GripDepth, FVector(PropScale));
    auto* Part = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None);
    Part->SetStaticMesh(Mesh); Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false); Part->SetLightingChannels(true, true, false);
    Part->SetupAttachment(Skeletal, TEXT("hand_r"));
    Part->SetRelativeTransform(Desired.GetRelativeTransform(Hand));
    Part->RegisterComponent();
    return Part;
}
void UMemoriaFieldCharacterComponent::SetSwordDrawn(bool bDrawn)
{
    if (!HasSword() || bDrawn == bSwordDrawn) return;
    bSwordDrawn = bDrawn;
    if (Sheathed) Sheathed->SetHiddenInGame(bDrawn);
    Scabbard->SetHiddenInGame(!bDrawn); Blade->SetHiddenInGame(!bDrawn);
}
