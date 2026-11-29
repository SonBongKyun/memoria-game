#pragma once
#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
class UMaterialInstanceDynamic;
class UStaticMesh;
#include "MemoriaFieldCharacterComponent.generated.h"
class UMaterialInterface;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UPaperSprite;
class UPaperSpriteComponent;
class UAnimSequence;
class USkeletalMesh;

// S313: how a mannequin-based foe looks. Clip names resolve through MemoriaCombatClips for "Mannequin";
// null keeps Epic's MM_Idle and walk. S326: Model names Codex's model (Field3D/<Model>, imported by
// -run=MemoriaFoeModels); the foe wears it when its assets exist, and the mannequin otherwise.
struct FMemoriaFoeLook
{
    const TCHAR* Model = nullptr;
    float Height = 165.f;
    bool bQuinn = false;
    const TCHAR* Idle = nullptr;
    const TCHAR* Walk = nullptr;
    FLinearColor Color = FLinearColor(.035f, .025f, .05f), Glow = FLinearColor(.55f, .18f, 1.f);
    float Crack = 6.f, Rim = .8f;
    float BladeScale = 0.f; // 0: no blade
    // S342: a foe that shares a model with another kind is told apart by its glow and its rim.
    bool bRetint = false;
    FLinearColor ModelGlow = FLinearColor(.32f, .008f, .72f), ModelRim = FLinearColor::White;
    float ModelCrack = 2.5f, ModelRimStrength = .12f;
    // S353: painted surfaces vary without changing the luminous combat cues.
    FLinearColor SurfaceTint = FLinearColor::White;
    float Weathering = 0.f;
};
// Rigged field figures share distance-driven locomotion. Illustrated/pixel cards remain a fallback.
UCLASS()
class MEMORIA_API UMemoriaFieldCharacterComponent : public USceneComponent
{
    GENERATED_BODY()
public:
    UMemoriaFieldCharacterComponent();
    // Resolves the art for a source character id (arrel, elia, malet...). WorldHeight is the
    // standing figure's height in world units; the card is scaled to it.
    bool InitializeCharacter(const FString& Id, float WorldHeight);
    // S348: an ambient NPC's standing height beside Arrel. Codex's models keep their authored heights (the
    // child 120 cm, the elder 165 cm...) against Arrel's 180 cm source, so each is scaled by its own ratio
    // rather than to Arrel's full height. An unknown id stands as tall as Arrel, as before.
    static float AmbientHeight(const FString& Id, float ArrelWorldHeight);
    // Facing follows real travel; gait advances with distance, not time.
    void AdvanceLocomotion(const FVector& Step, float DeltaSeconds);
    void Face(const FString& Direction);
    const FString& GetFacing() const { return Facing; }
    float GaitPhase() const { return Phase; }
    float LocomotionWeight() const { return Weight; }
    FVector FocusPosition() const;
    float GetWorldHeight() const { return Height; }
    bool IsHighResolution() const { return bHighResolution; }
    // Walk frames per view: 4 for the pixel cycle, 2 for illustrated contacts, 0 when walking is bob and sway only.
    int32 GetWalkFrameCount() const { return WalkFrames; }
    FString GetFrameName() const;
    UPaperSpriteComponent* GetCard() const { return Card; }
    USkeletalMeshComponent* GetSkeletalMesh() const { return Skeletal; }
    bool IsRigged() const { return Skeletal != nullptr; }
    int32 GetPropCount() const { return Props.Num(); }
    // S312: Arrel draws his sword for a fight. The sheathed prop gives way to the empty scabbard at his hip
    // and the drawn blade in his right hand, gripped across the knuckles; sheathing swaps them back.
    bool HasSword() const { return Blade != nullptr && Scabbard != nullptr; }
    void SetSwordDrawn(bool bDrawn);
    bool IsSwordDrawn() const { return bSwordDrawn; }
    UStaticMeshComponent* GetBlade() const { return Blade; }
    virtual void OnUnregister() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
    // Which art a character id resolves to: "rigged", "hd", "pixel" or "missing".
    static FString DescribeArt(const FString& Id);
    // S311 combat: the UE mannequin as the monster stand-in, one-shot action clips, and a free aim yaw.
    // S313: a field foe on Epic's mannequin (Manny, or Quinn), in the M_FieldFoe material, with optional
    // UAL2 idle/walk clips (Combat/Foes) and a short blade in the right hand.
    bool InitializeFoe(const struct FMemoriaFoeLook& Look);
    // S326: true when the foe wears its model rather than the mannequin.
    bool IsFoeModel() const { return bFoeModel; }
    // The M_FieldFoe "Hit" flash, 0..1.
    void SetHitFlash(float Amount);
    // bHold keeps the clip's last pose; HoldAt (0..1) freezes it earlier, at that share of the clip.
    bool PlayAction(const TCHAR* Clip, float Rate = 1.f, bool bHold = false, float HoldAt = 1.f);
    void StopAction();
    bool IsActing() const { return ActionClip != nullptr; }
    const UAnimSequence* GetActionClip() const { return ActionClip; }
    float GetActionTime() const { return ActionTime; }
    float GetActionLength() const;
    void SetAim(float Yaw) { bAim = true; AimYaw = Yaw; ApplyFrame(); }
    void ClearAim() { bAim = false; ApplyFrame(); }
    float GetYaw() const;
    const FString& GetCharacterId() const { return CharacterId; }
    // T-24: hips drop and the legs fold while a cart carries this figure. Off by default,
    // so a standing companion is unchanged.
    void SetSeated(bool bInSeated);
    bool IsSeated() const { return bSeated; }
    // Distance for one full two-step gait cycle.
    static constexpr float StrideLength = 58.f;
    // The blade's handle centre from the knuckle line: toward the fingers, and into the palm.
    static constexpr float GripReach = 2.f;
    static constexpr float GripDepth = 2.5f;
private:
    UPROPERTY(Transient) TObjectPtr<UPaperSpriteComponent> Card;
    UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> Skeletal;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Props;
    bool InitializeRigged(const FString& Id);
    // T-12: the registry clerk. Reuses a townsperson rig; the coat, badge and bag are applied in code.
    bool InitializeTobias();
    // T-21: Hanna. Reuses a townsperson rig; the grey coat, white streaks, hat and bag are applied in code.
    bool InitializeHanna();
    // T-27: the yard man (35화). Preset scarred_man. Grey coat, black hair, a pale scar. No weapon.
    bool InitializeScarredMan();
    // T-18: cooked copies of the coat and hair graphs. Null until the assets exist; the looks load them.
    // T-21: Hanna's combined look. One slot on the donor, so coat and hair share this asset.
    UPROPERTY()
    TObjectPtr<UMaterialInterface> EliaHairMaterial;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> TobiasCoatMaterial;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> HannaLookMaterial;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> ScarredManLookMaterial;
    bool CreateSkeletal(USkeletalMesh* Mesh, UAnimSequence* Idle, UAnimSequence* WalkClip);
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> ActionClip;
    FString CharacterId;
    float ActionTime = 0.f, ActionRate = 1.f, ActionWeight = 0.f, AimYaw = 0.f, MeshYawOffset = 0.f;
    bool bActionHold = false, bAim = false;
    float ActionHoldAt = 1.f;
    // Listed props count in GetPropCount; the sword swap parts (scabbard, blade) are kept aside.
    UStaticMeshComponent* AttachProp(const FString& Id, const FString& Prop, FName Bone, const FVector& Offset, bool bListed = true);
    UStaticMeshComponent* AttachGrip(UStaticMesh* Mesh, float PropScale = 1.f);
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> FoeMaterials;
    bool bFoeModel = false;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Sheathed;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Scabbard;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Blade;
    bool bSwordDrawn = false;
    // Down, Up, Left, Right; a missing Left mirrors Right.
    UPROPERTY(Transient) TObjectPtr<UPaperSprite> Stand[4];
    UPROPERTY(Transient) TArray<TObjectPtr<UPaperSprite>> Walk;
    int32 WalkFrames = 0;
    bool bMirrorLeft = false, bHighResolution = false;
    FString Facing = TEXT("Down");
    float Phase = 0.f, Weight = 0.f, Age = 0.f, Height = 140.f, Scale = 1.f;
    float GaitStride = StrideLength; // S359: match authored foot travel to actual world distance.
    static int32 DirectionIndex(const FString& Direction);
    void ApplyFrame();
    void ApplySitPose();
    void ReleaseSitDelegate();
    bool bSeated = false;
    bool bHaveStandingMesh = false;
    bool bApplyingSit = false;
    FVector StandingMeshRelative = FVector::ZeroVector;
    // Standing component-space pose, captured once. Sit is reapplied from this copy.
    TArray<FTransform> StandingBones;
    FDelegateHandle SitPoseHandle;
};
