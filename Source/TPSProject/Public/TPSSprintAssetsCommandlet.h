#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "TPSSprintAssetsCommandlet.generated.h"

// Rebuilds the existing locomotion blend space using the project's rifle clips.
UCLASS()
class TPSPROJECT_API UTPSSprintAssetsCommandlet : public UCommandlet
{
	GENERATED_BODY()
public:
	virtual int32 Main(const FString& Params) override;
};
