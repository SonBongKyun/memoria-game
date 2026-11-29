#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "MemoriaFabPropsCommandlet.generated.h"

// S404: imports the free Quixel Megascans pieces from Fab that stand in for the primitive set pieces of Chapters 14-19
// (two boulders, a farm cart, a castle arch, a gate pillar). Each is one static mesh with a lit material of its colour,
// normal and roughness maps, saved under /Game/Fab/<Name>/.
// The Fab licence allows use in the game but not redistribution, and the repository is public: the sources
// (Unreal/ArtSource/Fab/<folder>/, the FBX and its maps as Fab gives them) and the imports (Content/Fab/) are
// gitignored. The chapters use them when they are there and keep their primitives when they are not.
// Additive: existing assets are kept. -Force re-imports.
UCLASS()
class UMemoriaFabPropsCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UMemoriaFabPropsCommandlet();
    virtual int32 Main(const FString& Params) override;
};
