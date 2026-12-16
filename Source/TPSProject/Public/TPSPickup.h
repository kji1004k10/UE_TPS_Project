#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TPSPickup.generated.h"

UCLASS()
class TPSPROJECT_API ATPSPickup : public AActor
{
	GENERATED_BODY()
public:
	ATPSPickup();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	void InitializePickup(bool bHealthPickup);
	bool TryCollect(AActor* Collector);
	UPROPERTY(BlueprintReadOnly) bool bHealth = false;
private:
	UPROPERTY() class USphereComponent* Trigger;
	UPROPERTY() class UStaticMeshComponent* Visual;
	UPROPERTY() class UTextRenderComponent* Label;
	bool bCollected = false;
	
	float Age = 0;
	float NextCheck = .25f;
};
