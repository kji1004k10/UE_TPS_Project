#pragma once
#include "CoreMinimal.h"
enum class ETPSFeedback { Hurt, Health, Ammo, Upgrade };
void PlayTPSFeedback(UObject* Context, ETPSFeedback Kind);
