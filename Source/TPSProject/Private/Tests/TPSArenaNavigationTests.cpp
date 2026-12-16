#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "FileHelpers.h"
#include "NavigationSystem.h"
#include "NavigationData.h"
#include "NavigationPath.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTPSArenaNavigationTest,"TPS.Combat.ArenaElevatedRoutes",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTPSArenaNavigationTest::RunTest(const FString& Parameters)
{
	auto World=UEditorLoadingAndSavingUtils::LoadMap(TEXT("/Game/Maps/Lvl_Foundry"));
	if (!World) { AddError(TEXT("Cannot load Foundry")); return false; }
	auto Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!Nav) { AddError(TEXT("No navigation system")); return false; }
	Nav->Build();
	auto Data=Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate);
	if (!Data) { AddError(TEXT("No navigation data")); return false; }
	Data->EnsureBuildCompletion();
	FNavLocation Start;
	if (!Nav->ProjectPointToNavigation(FVector(0,-2550,10),Start,FVector(100,100,100))) { AddError(TEXT("Arrival is outside navigation")); return false; }
	for (int32 Side : {-1,1})
	{
		FNavLocation Goal;
		if (!Nav->ProjectPointToNavigation(FVector(Side*2350,0,150),Goal,FVector(100,100,60))) { AddError(TEXT("Deck is outside navigation")); continue; }
		auto Path=UNavigationSystemV1::FindPathToLocationSynchronously(World,Start.Location,Goal.Location);
		TestTrue(TEXT("Full route from arrival to elevated deck"),Path && Path->IsValid() && !Path->IsPartial());
		TestTrue(TEXT("Route reaches raised floor"),Goal.Location.Z>100);
		if (Path) TestTrue(TEXT("Route follows corners and ramp"),Path->PathPoints.Num()>2);
	}
	return true;
}
#endif
