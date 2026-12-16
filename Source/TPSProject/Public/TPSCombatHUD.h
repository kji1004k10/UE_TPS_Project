#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "TPSCombatHUD.generated.h"

UCLASS()
class TPSPROJECT_API ATPSCombatHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
private:
UPROPERTY() TObjectPtr<class UFont> KoreanFont;
};
