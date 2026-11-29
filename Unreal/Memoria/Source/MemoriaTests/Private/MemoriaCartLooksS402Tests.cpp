#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/AutomationCommon.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Engine/Scene.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Framework/MemoriaSliceHost.h"
#include "Framework/MemoriaFieldPawn.h"
#include "Interaction/MemoriaCart.h"
#include "Interaction/MemoriaEliaCompanion.h"
#include "Interaction/MemoriaTobiasCompanion.h"
#include "Presentation/MemoriaFieldCharacterComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/FileManager.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "ShaderCompiler.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#if WITH_DEV_AUTOMATION_TESTS
namespace
{
AMemoriaEliaCompanion* FindElia(UWorld* World)
{
    if (!World) return nullptr;
    for (TActorIterator<AMemoriaEliaCompanion> It(World); It; ++It) return *It;
    return nullptr;
}
AMemoriaTobiasCompanion* FindTobias(UWorld* World)
{
    if (!World) return nullptr;
    for (TActorIterator<AMemoriaTobiasCompanion> It(World); It; ++It) return *It;
    return nullptr;
}
USceneComponent* Named(const AActor* Actor, const TCHAR* Name)
{
    if (!Actor) return nullptr;
    TArray<USceneComponent*> Parts;
    Actor->GetComponents<USceneComponent>(Parts);
    for (USceneComponent* Part : Parts) if (Part && Part->GetName().Equals(Name)) return Part;
    return nullptr;
}
UStaticMeshComponent* NamedMesh(const AActor* Actor, const TCHAR* Name)
{
    return Cast<UStaticMeshComponent>(Named(Actor, Name));
}
FLinearColor ReadConstant(const UStaticMeshComponent* Mesh)
{
    const UMaterialInterface* Material = Mesh ? Mesh->GetMaterial(0) : nullptr;
    const UMaterial* Source = Material ? Material->GetMaterial() : nullptr;
#if WITH_EDITOR
    const UMaterialEditorOnlyData* Editor = Source ? Source->GetEditorOnlyData() : nullptr;
    const auto* Base = Editor ? Cast<UMaterialExpressionConstant3Vector>(Editor->BaseColor.Expression) : nullptr;
    return Base ? Base->Constant : FLinearColor(-1.f, -1.f, -1.f);
#else
    return FLinearColor(-1.f, -1.f, -1.f);
#endif
}
bool DarkerThan(const FLinearColor& Have, const FLinearColor& Old)
{
    return Have.R < Old.R - 0.01f && Have.G < Old.G - 0.01f && Have.B < Old.B - 0.01f;
}
bool ColorsDiffer(const FLinearColor& A, const FLinearColor& B)
{
    return FMath::Abs(A.R - B.R) > 0.02f || FMath::Abs(A.G - B.G) > 0.02f || FMath::Abs(A.B - B.B) > 0.02f;
}
bool WeaponNamed(const UStaticMeshComponent* Mesh)
{
    if (!Mesh) return false;
    const FString Name = Mesh->GetName() + (Mesh->GetStaticMesh() ? Mesh->GetStaticMesh()->GetName() : FString());
    return Name.Contains(TEXT("Sword")) || Name.Contains(TEXT("Blade")) || Name.Contains(TEXT("Lantern"))
        || Name.Contains(TEXT("Staff")) || Name.Contains(TEXT("Weapon"));
}
float AxisX(const UStaticMeshComponent* Mesh)
{
    return Mesh ? Mesh->GetRelativeRotation().RotateVector(FVector::UpVector).X : 0.f;
}
ACameraActor* FrameAt(UWorld* World, APlayerController* PC, const FVector& Focus, const FVector& Eye, float Fov, float Bias, ACameraActor* Camera)
{
    if (!World || !PC) return Camera;
    if (!Camera)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Camera = World->SpawnActor<ACameraActor>(Eye, (Focus - Eye).Rotation(), Params);
    }
    if (!Camera) return nullptr;
    if (UCameraComponent* Cam = Camera->GetCameraComponent())
    {
        Cam->SetFieldOfView(Fov);
        Cam->PostProcessBlendWeight = 1.f;
        FPostProcessSettings& PP = Cam->PostProcessSettings;
        PP.bOverride_AutoExposureMethod = true;
        PP.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
        PP.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
        PP.AutoExposureApplyPhysicalCameraExposure = false;
        PP.bOverride_AutoExposureBias = true;
        PP.AutoExposureBias = Bias;
    }
    Camera->SetActorLocation(Eye);
    Camera->SetActorRotation((Focus - Eye).Rotation());
    PC->SetViewTargetWithBlend(Camera, 0.f);
    return Camera;
}
uint32 BitmapHash(const TArray<FColor>& Bitmap)
{
    uint32 Hash = 2166136261u;
    for (const FColor& Pixel : Bitmap)
    {
        Hash ^= uint32(Pixel.R) | (uint32(Pixel.G) << 8) | (uint32(Pixel.B) << 16);
        Hash *= 16777619u;
    }
    return Hash;
}
bool CaptureCurrentView(UWorld* World, float Bias, TArray<FColor>& Bitmap, FIntPoint& Size, FString& Error)
{
    Size = FIntPoint(1280, 720);
    APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
    AActor* View = PC ? PC->GetViewTarget() : nullptr;
    UCameraComponent* Cam = View ? View->FindComponentByClass<UCameraComponent>() : nullptr;
    if (!View || !Cam)
    {
        Error = TEXT("No view camera");
        return false;
    }
    UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(GetTransientPackage());
    Target->ClearColor = FLinearColor::Black;
    Target->InitCustomFormat(Size.X, Size.Y, PF_B8G8R8A8, false);
    Target->UpdateResourceImmediate(true);
    USceneCaptureComponent2D* Capture = NewObject<USceneCaptureComponent2D>(View);
    Capture->TextureTarget = Target;
    Capture->CaptureSource = SCS_FinalColorLDR;
    Capture->bCaptureEveryFrame = false;
    Capture->bCaptureOnMovement = false;
    Capture->bAlwaysPersistRenderingState = true;
    Capture->bExcludeFromSceneTextureExtents = true;
    Capture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
    Capture->FOVAngle = Cam->FieldOfView;
    Capture->PostProcessBlendWeight = 1.f;
    FPostProcessSettings& PP = Capture->PostProcessSettings;
    PP.bOverride_AutoExposureMethod = true;
    PP.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
    PP.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
    PP.AutoExposureApplyPhysicalCameraExposure = false;
    PP.bOverride_AutoExposureBias = true;
    PP.AutoExposureBias = Bias;
    Capture->RegisterComponentWithWorld(World);
    Capture->SetWorldLocationAndRotation(Cam->GetComponentLocation(), Cam->GetComponentRotation());
    Capture->CaptureScene();
    FTextureRenderTargetResource* Resource = Target->GameThread_GetRenderTargetResource();
    const bool bRead = Resource && Resource->ReadPixels(Bitmap);
    Capture->UnregisterComponent();
    Capture->DestroyComponent();
    Target->ReleaseResource();
    if (!bRead || Bitmap.Num() != Size.X * Size.Y)
    {
        Error = FString::Printf(TEXT("Scene capture read %d pixels"), Bitmap.Num());
        return false;
    }
    return true;
}
int64 AverageLuma(const TArray<FColor>& Bitmap)
{
    int64 Luma = 0;
    int32 Samples = 0;
    const int32 Stride = FMath::Max(1, Bitmap.Num() / 4096);
    for (int32 Index = 0; Index < Bitmap.Num(); Index += Stride)
    {
        const FColor& Pixel = Bitmap[Index];
        Luma += int32(Pixel.R) + int32(Pixel.G) + int32(Pixel.B);
        ++Samples;
    }
    return Samples > 0 ? Luma / Samples : 0;
}
void Shot(UWorld* World, APlayerController* PC, ACameraActor* Camera, const FVector& Focus, const FVector& Eye, float Fov, const TCHAR* Name, FAutomationTestBase* Test, TArray<uint32>& Seen)
{
    const FString Dir = FPaths::ProjectSavedDir() / TEXT("Validation/S402CartLooks");
    IFileManager::Get().MakeDirectory(*Dir, true);
    const FString Path = Dir / Name;
    const float Biases[] = {-1.6f, -0.8f, 0.0f};
    FString Error;
    int64 Luma = 0;
    TArray<FColor> Bitmap;
    FIntPoint Size(0, 0);
    float Used = Biases[0];
    for (float Bias : Biases)
    {
        FrameAt(World, PC, Focus, Eye, Fov, Bias, Camera);
        if (!CaptureCurrentView(World, Bias, Bitmap, Size, Error))
        {
            Test->AddError(FString::Printf(TEXT("%s: %s"), Name, *Error));
            return;
        }
        Luma = AverageLuma(Bitmap);
        Used = Bias;
        if (Luma >= 18) break;
    }
    if (Luma < 18)
    {
        Test->AddError(FString::Printf(TEXT("%s is nearly black (%dx%d, luma %lld)"), Name, Size.X, Size.Y, Luma));
        return;
    }
    const uint32 Hash = BitmapHash(Bitmap);
    if (Seen.Contains(Hash))
        Test->AddError(FString::Printf(TEXT("%s repeats an earlier capture (hash %08x)"), Name, Hash));
    else
        Seen.Add(Hash);
    const FImageView View(Bitmap.GetData(), Size.X, Size.Y);
    if (!FImageUtils::SaveImageByExtension(*Path, View))
        Test->AddError(FString::Printf(TEXT("Could not save %s"), *Path));
    else
        Test->AddInfo(FString::Printf(TEXT("Captured %s %dx%d luma %lld hash %08x bias %.2f"), Name, Size.X, Size.Y, Luma, Hash, Used));
}
class FCartLooksReplay final : public IAutomationLatentCommand
{
public:
    explicit FCartLooksReplay(FAutomationTestBase* InTest) : Test(InTest), Started(FPlatformTime::Seconds()) {}
    ~FCartLooksReplay() override
    {
        if (UWorld* World = GEditor ? GEditor->PlayWorld : nullptr)
        {
            for (TActorIterator<AMemoriaCart> It(World); It; ++It)
                if (It->IsRiding()) It->GetDown();
            if (Man.IsValid()) Man->Destroy();
        }
        if (bFixed) { FApp::SetUseFixedTimeStep(bOldFixed); FApp::SetFixedDeltaTime(OldDelta); }
    }
    bool Update() override
    {
        if (LastFrame == GFrameCounter) return false;
        LastFrame = GFrameCounter;
        if (FPlatformTime::Seconds() - Started > 420.0)
        {
            Test->AddError(FString::Printf(TEXT("Cart looks timeout at step %d"), Step));
            return true;
        }
        UWorld* World = GEditor ? GEditor->PlayWorld : nullptr;
        auto* PC = World ? Cast<AMemoriaSliceController>(World->GetFirstPlayerController()) : nullptr;
        auto* Pawn = PC ? Cast<AMemoriaFieldPawn>(PC->GetPawn()) : nullptr;
        if (!World || !Pawn || World->GetTimeSeconds() < .2) return false;
        if (!bFixed)
        {
            bFixed = true; bOldFixed = FApp::UseFixedTimeStep(); OldDelta = FApp::GetFixedDeltaTime();
            FApp::SetUseFixedTimeStep(true); FApp::SetFixedDeltaTime(1.0 / 60.0);
        }
        ++Frame;
        switch (Step)
        {
        case 0:
            if (!World->GetMapName().EndsWith(TEXT("L_EastRoad")) || !FindElia(World) || !FindTobias(World)) break;
            {
                const FVector Origin = Pawn->GetActorLocation() + FVector(280.f, 0.f, 0.f);
                Cart = AMemoriaCart::SpawnOnRoute(World, {Origin, Origin + FVector(900.f, 0.f, 0.f)});
            }
            Test->TestNotNull(TEXT("Cart stands on the east road"), Cart.Get());
            if (!Cart.IsValid()) return true;
            {
                const FLinearColor Wood = ReadConstant(NamedMesh(Cart.Get(), TEXT("CartBed")));
                const FLinearColor Horse = ReadConstant(NamedMesh(Cart.Get(), TEXT("CartHorseBody")));
                const FLinearColor Hood = ReadConstant(NamedMesh(Cart.Get(), TEXT("DriverHood")));
                const FLinearColor OldWood(0.45f, 0.32f, 0.18f);
                const FLinearColor OldHorse(0.18f, 0.13f, 0.09f);
                const FLinearColor OldHood(0.22f, 0.21f, 0.20f);
                Test->TestTrue(TEXT("Wood is darker than the old beige"), DarkerThan(Wood, OldWood));
                Test->TestTrue(TEXT("The bay is darker than the old horse"), DarkerThan(Horse, OldHorse));
                Test->TestTrue(TEXT("The hood is darker than the old cloth"), DarkerThan(Hood, OldHood));
                Test->TestTrue(TEXT("Wood and horse differ"), ColorsDiffer(Wood, Horse));
                Test->TestTrue(TEXT("Wood and hood differ"), ColorsDiffer(Wood, Hood));
                Test->TestTrue(TEXT("Horse and hood differ"), ColorsDiffer(Horse, Hood));
                Test->TestTrue(TEXT("The bay is redder than the wood"), Horse.G > 0.01f && Wood.G > 0.01f && (Horse.R / Horse.G) > (Wood.R / Wood.G) + 0.3f);
                Test->TestTrue(TEXT("The hood is greyer than the wood"), FMath::Abs(Hood.R - Hood.B) + 0.01f < FMath::Abs(Wood.R - Wood.B));
                auto* Body = NamedMesh(Cart.Get(), TEXT("CartHorseBody"));
                auto* EarL = NamedMesh(Cart.Get(), TEXT("CartHorseEarL"));
                auto* EarR = NamedMesh(Cart.Get(), TEXT("CartHorseEarR"));
                auto* Head = NamedMesh(Cart.Get(), TEXT("CartHorseHead"));
                auto* Leg0 = NamedMesh(Cart.Get(), TEXT("CartHorseLeg0"));
                auto* Hock0 = NamedMesh(Cart.Get(), TEXT("CartHorseHock0"));
                auto* Leg2 = NamedMesh(Cart.Get(), TEXT("CartHorseLeg2"));
                auto* Hock2 = NamedMesh(Cart.Get(), TEXT("CartHorseHock2"));
                Test->TestTrue(TEXT("The barrel is a cylinder"), Body && Body->GetStaticMesh() && Body->GetStaticMesh()->GetName().Contains(TEXT("Cylinder")));
                Test->TestNotNull(TEXT("A left ear"), EarL);
                Test->TestNotNull(TEXT("A right ear"), EarR);
                Test->TestTrue(TEXT("The ears stand above the head"), EarL && Head && EarL->GetRelativeLocation().Z > Head->GetRelativeLocation().Z);
                Test->TestTrue(TEXT("The front knee bends forward"), Leg0 && Hock0 && AxisX(Leg0) > 0.05f && AxisX(Hock0) < -0.05f);
                Test->TestTrue(TEXT("The hind hock bends back"), Leg2 && Hock2 && AxisX(Leg2) < -0.05f && AxisX(Hock2) > 0.05f);
                int32 Hocks = 0;
                TArray<UStaticMeshComponent*> Meshes;
                Cart->GetComponents<UStaticMeshComponent>(Meshes);
                bool bWeapon = false;
                for (UStaticMeshComponent* Part : Meshes)
                {
                    if (Part && Part->GetName().StartsWith(TEXT("CartHorseHock"))) ++Hocks;
                    if (WeaponNamed(Part)) bWeapon = true;
                }
                Test->TestEqual(TEXT("Four hocks"), Hocks, 4);
                Test->TestFalse(TEXT("No weapon on the cart"), bWeapon);
                const FVector Focus = Cart->GetActorLocation() + FVector(90.f, 0.f, 130.f);
                const FVector Eye = Focus + FVector(0.f, -1100.f, 420.f);
                Camera = FrameAt(World, PC, Focus, Eye, 40.f, -1.6f, Camera.Get());
                auto Lateral = [&](const TCHAR* Seat)
                {
                    const USceneComponent* Point = Named(Cart.Get(), Seat);
                    const FVector Right = Camera.IsValid() ? Camera->GetActorRightVector() : FVector::XAxisVector;
                    return Point ? FVector::DotProduct(Point->GetComponentLocation(), Right) : 0.f;
                };
                const float Elia = Lateral(TEXT("SeatElia"));
                const float Arrel = Lateral(TEXT("SeatArrel"));
                const float Tobias = Lateral(TEXT("SeatTobias"));
                Test->TestTrue(TEXT("Elia and Arrel are apart across the view"), FMath::Abs(Elia - Arrel) > 40.f);
                Test->TestTrue(TEXT("Elia and Tobias are apart across the view"), FMath::Abs(Elia - Tobias) > 40.f);
                Test->TestTrue(TEXT("Arrel and Tobias are apart across the view"), FMath::Abs(Arrel - Tobias) > 40.f);
                const USceneComponent* SeatElia = Named(Cart.Get(), TEXT("SeatElia"));
                const USceneComponent* SeatArrel = Named(Cart.Get(), TEXT("SeatArrel"));
                const USceneComponent* SeatTobias = Named(Cart.Get(), TEXT("SeatTobias"));
                Test->TestTrue(TEXT("Elia is forward of Arrel"), SeatElia && SeatArrel && SeatElia->GetRelativeLocation().X > SeatArrel->GetRelativeLocation().X + 40.f);
                Test->TestTrue(TEXT("Tobias is on the other side from Arrel"), SeatTobias && SeatArrel && SeatTobias->GetRelativeLocation().Y * SeatArrel->GetRelativeLocation().Y < 0.f);
            }
            ++Step; Mark = Frame; break;
        case 1:
            if (Frame < Mark + 2 || !Cart.IsValid() || !Camera.IsValid()) break;
            {
                const FVector Focus = Cart->GetActorLocation() + FVector(90.f, 0.f, 130.f);
                Shot(World, PC, Camera.Get(), Focus, Focus + FVector(0.f, -1100.f, 420.f), 40.f, TEXT("Standing.png"), Test, Seen);
            }
            Test->TestTrue(TEXT("Board seats the three"), Cart->Board());
            ++Step; Mark = Frame; break;
        case 2:
            if (Frame < Mark + 8 || !Cart.IsValid()) break;
            Test->TestTrue(TEXT("They are riding"), Cart->IsRiding());
            {
                const FVector Focus = Cart->GetActorLocation() + FVector(90.f, 0.f, 140.f);
                Shot(World, PC, Camera.Get(), Focus, Focus + FVector(0.f, -1150.f, 440.f), 40.f, TEXT("Riding.png"), Test, Seen);
            }
            ++Step; Mark = Frame; break;
        case 3:
        {
            if (!Cart.IsValid()) return true;
            const float Height = UMemoriaFieldCharacterComponent::AmbientHeight(TEXT("scarred_man"), 180.f);
            Test->TestTrue(TEXT("He stands at the traveler's height"), FMath::IsNearlyEqual(Height, 174.f, 0.1f));
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            const FVector Feet = Cart->GetActorLocation() + FVector(40.f, -340.f, 0.f);
            AActor* Actor = World->SpawnActor<AActor>(Feet, FRotator::ZeroRotator, Params);
            Man = Actor;
            Test->TestNotNull(TEXT("The man has a place in the yard"), Actor);
            if (!Actor) return true;
            auto* Root = NewObject<USceneComponent>(Actor);
            Actor->SetRootComponent(Root);
            Root->RegisterComponent();
            Actor->SetActorLocation(Feet);
            auto* Figure = NewObject<UMemoriaFieldCharacterComponent>(Actor);
            Figure->SetupAttachment(Root);
            Figure->RegisterComponent();
            Test->TestTrue(TEXT("scarred_man builds"), Figure->InitializeCharacter(TEXT("scarred_man"), Height));
            Test->TestTrue(TEXT("scarredman builds"), Figure->InitializeCharacter(TEXT("scarredman"), Height));
            Test->TestEqual(TEXT("His id is Scarredman"), Figure->GetCharacterId(), FString(TEXT("Scarredman")));
            Test->TestTrue(TEXT("He is rigged"), Figure->IsRigged());
            Test->TestNull(TEXT("No blade"), Figure->GetBlade());
            Test->TestFalse(TEXT("No sword"), Figure->HasSword());
            Test->TestEqual(TEXT("Only the scar is a prop"), Figure->GetPropCount(), 1);
            Test->TestNotNull(TEXT("A pale scar line"), NamedMesh(Actor, TEXT("ScarLine")));
            const USkeletalMesh* Skin = Figure->GetSkeletalMesh() ? Figure->GetSkeletalMesh()->GetSkeletalMeshAsset() : nullptr;
            const FString MeshPath = Skin ? Skin->GetPathName() : FString();
            Test->TestTrue(FString::Printf(TEXT("Donor is the traveler (%s)"), *MeshPath), MeshPath.Contains(TEXT("Traveler")) || MeshPath.Contains(TEXT("Villagerm")));
            bool bLook = false;
            bool bGlow = false;
            if (USkeletalMeshComponent* Skinned = Figure->GetSkeletalMesh())
            {
                for (int32 Index = 0; Index < Skinned->GetNumMaterials(); ++Index)
                {
                    const UMaterialInterface* Mat = Skinned->GetMaterial(Index);
                    if (!Mat) continue;
                    if (Mat->GetPathName().Contains(TEXT("/Game/Memoria/Presentation/FieldLooks/M_ScarredMan"))) bLook = true;
#if WITH_EDITOR
                    const UMaterial* Source = Mat->GetMaterial();
                    const UMaterialEditorOnlyData* Editor = Source ? Source->GetEditorOnlyData() : nullptr;
                    if (Editor && Editor->EmissiveColor.Expression) bGlow = true;
#endif
                }
            }
            Test->TestTrue(TEXT("The grey coat is the saved look"), bLook);
            Test->TestFalse(TEXT("The coat does not glow"), bGlow);
            TArray<UPointLightComponent*> Lights;
            Actor->GetComponents<UPointLightComponent>(Lights);
            Test->TestEqual(TEXT("No light on the man"), Lights.Num(), 0);
            TArray<UStaticMeshComponent*> Meshes;
            Actor->GetComponents<UStaticMeshComponent>(Meshes);
            bool bWeapon = false;
            for (UStaticMeshComponent* Part : Meshes) if (WeaponNamed(Part)) bWeapon = true;
            Test->TestFalse(TEXT("No weapon on the man"), bWeapon);
            if (const USkeletalMesh* SkinMesh = Figure->GetSkeletalMesh() ? Figure->GetSkeletalMesh()->GetSkeletalMeshAsset() : nullptr)
            {
                if (const FSkeletalMeshRenderData* Render = SkinMesh->GetResourceForRendering())
                {
                    if (Render->LODRenderData.Num() > 0)
                    {
                        const FColorVertexBuffer& Colors = Render->LODRenderData[0].StaticVertexBuffers.ColorVertexBuffer;
                        const int32 Count = Colors.GetNumVertices();
                        const FBoxSphereBounds Bounds = SkinMesh->GetBounds();
                        Test->AddInfo(FString::Printf(TEXT("Donor colors %d cpu %d bounds %s"), Count, Colors.GetAllowCPUAccess() ? 1 : 0, *Bounds.BoxExtent.ToString()));
                        if (Count > 0 && Colors.GetAllowCPUAccess())
                        {
                            int64 Red = 0, Green = 0, Blue = 0, Alpha = 0;
                            int32 Samples = 0;
                            const int32 Stride = FMath::Max(1, Count / 240);
                            for (int32 Index = 0; Index < Count; Index += Stride)
                            {
                                const FColor Sample = Colors.VertexColor(Index);
                                Red += Sample.R; Green += Sample.G; Blue += Sample.B; Alpha += Sample.A;
                                ++Samples;
                            }
                            Test->AddInfo(FString::Printf(TEXT("Donor color mean %lld %lld %lld alpha %lld"), Samples ? Red / Samples : 0, Samples ? Green / Samples : 0, Samples ? Blue / Samples : 0, Samples ? Alpha / Samples : 0));
                        }
                    }
                }
            }
            ++Step; Mark = Frame; break;
        }
        case 4:
            if (Frame < Mark + 2) break;
            if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) break;
            {
                const FVector Feet = Cart.IsValid() ? Cart->GetActorLocation() + FVector(40.f, -340.f, 0.f) : FVector::ZeroVector;
                if (Man.IsValid()) Man->SetActorRotation(FRotator(0.f, 0.f, 0.f));
                const FVector Head = Feet + FVector(8.f, -4.f, 158.f);
                const FVector Eye = Feet + FVector(78.f, -168.f, 154.f);
                Shot(World, PC, Camera.Get(), Head, Eye, 32.f, TEXT("Man.png"), Test, Seen);
            }
            if (Cart.IsValid() && Cart->IsRiding()) Cart->GetDown();
            return true;
        default:
            return true;
        }
        return false;
    }
private:
    FAutomationTestBase* Test;
    double Started = 0, OldDelta = 0;
    uint64 LastFrame = MAX_uint64;
    int32 Step = 0, Frame = 0, Mark = 0;
    bool bFixed = false, bOldFixed = false;
    TArray<uint32> Seen;
    TWeakObjectPtr<ACameraActor> Camera;
    TWeakObjectPtr<AMemoriaCart> Cart;
    TWeakObjectPtr<AActor> Man;
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCartLooksS402, "Memoria.S402.CartLooks", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCartLooksS402::RunTest(const FString&)
{
    if (!AutomationOpenMap(TEXT("/Game/Memoria/Maps/L_EastRoad"))) return false;
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShareable(new FCartLooksReplay(this)));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
