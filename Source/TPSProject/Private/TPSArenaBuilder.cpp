#if WITH_EDITOR
#include "CoreMinimal.h"
#include "FileHelpers.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/PlayerStart.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationSystem.h"
#include "Builders/CubeBuilder.h"
#include "ActorFactories/ActorFactory.h"
#include "Materials/MaterialInterface.h"
#include "TPSPlayer.h"
#include "GameFramework/GameModeBase.h"

int32 BuildTPSArena()
{
	UWorld* World=UEditorLoadingAndSavingUtils::NewBlankMap(false);
	if (!World) return 1;
	auto Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
	auto Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	auto Concrete=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/StarterContent/Materials/M_Concrete_Poured.M_Concrete_Poured"));
	auto Steel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/StarterContent/Materials/M_Metal_Steel.M_Metal_Steel"));
	auto Copper=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/StarterContent/Materials/M_Metal_Copper.M_Metal_Copper"));
	auto Dark=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/StarterContent/Materials/M_Concrete_Grime.M_Concrete_Grime"));
	auto Tech=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/StarterContent/Materials/M_Tech_Hex_Tile_Pulse.M_Tech_Hex_Tile_Pulse"));
	if (!Cube || !Cylinder || !Concrete || !Steel || !Tech) return 2;
	int32 Pieces=0;
	auto Shape=[&](const FString& Name,FVector Position,FVector Size,UMaterialInterface* Material,FRotator Rotation=FRotator::ZeroRotator,UStaticMesh* Mesh=nullptr,bool Collision=true)
	{
		auto Actor=World->SpawnActor<AStaticMeshActor>(Position,Rotation);
		Actor->SetActorLabel(Name);
		Actor->SetFolderPath(TEXT("Foundry/Geometry"));
		auto Component=Actor->GetStaticMeshComponent();
		Component->SetStaticMesh(Mesh ? Mesh : Cube);
		Component->SetMaterial(0,Material);
		Component->SetCollisionProfileName(Collision ? TEXT("BlockAll") : TEXT("NoCollision"));
		Component->SetCanEverAffectNavigation(Collision);
		Actor->SetActorScale3D(Size/100.f);
		++Pieces;
		return Actor;
	};
	auto Sign=[&](const FString& Words,FVector Position,FRotator Rotation,float Size,FColor Color)
	{
		auto Actor=World->SpawnActor<AActor>(Position,Rotation);
		auto Text=NewObject<UTextRenderComponent>(Actor,TEXT("Sign"),RF_Transactional);
		Actor->AddInstanceComponent(Text);
		Actor->SetRootComponent(Text);
		Text->SetText(FText::FromString(Words));
		Text->SetHorizontalAlignment(EHTA_Center);
		Text->SetWorldSize(Size);
		Text->SetTextRenderColor(Color);
		Text->RegisterComponent();
		Actor->SetActorLocationAndRotation(Position,Rotation);
		Actor->SetActorLabel(Words);
		Actor->SetFolderPath(TEXT("Foundry/Signs"));
	};
	// 64 m courtyard. Floor tiles avoid stretched textures across the entire arena.
	for (int32 X=-4;X<4;++X) for (int32 Y=-4;Y<4;++Y)
		Shape(TEXT("Courtyard floor"),FVector(X*800+400,Y*800+400,-25),FVector(800,800,50),Concrete);
	for (int32 Side : {-1,1})
	{
		Shape(TEXT("Perimeter north south"),FVector(0,Side*3240,350),FVector(6560,80,700),Dark);
		Shape(TEXT("Perimeter east west"),FVector(Side*3240,0,350),FVector(80,6400,700),Dark);
		for (int32 P=-3;P<=3;++P)
		{
			Shape(TEXT("Structural buttress"),FVector(P*900,Side*3170,340),FVector(65,120,680),Steel);
			Shape(TEXT("Structural buttress"),FVector(Side*3170,P*900,340),FVector(120,65,680),Steel);
		}
		Shape(TEXT("Perimeter trim"),FVector(0,Side*3185,650),FVector(6400,25,35),Copper,FRotator::ZeroRotator,nullptr,false);
		Shape(TEXT("Perimeter trim"),FVector(Side*3185,0,650),FVector(25,6400,35),Copper,FRotator::ZeroRotator,nullptr,false);
	}
	// Central landmark with a walkable ring and four open approaches.
	Shape(TEXT("Reactor plinth"),FVector(0,0,45),FVector(580,580,90),Steel);
	Shape(TEXT("Reactor core"),FVector(0,0,260),FVector(240,240,340),Tech,FRotator::ZeroRotator,Cylinder);
	Shape(TEXT("Reactor cap"),FVector(0,0,445),FVector(300,300,35),Steel,FRotator::ZeroRotator,Cylinder);
	for (int32 X : {-1,1}) for (int32 Y : {-1,1})
		Shape(TEXT("Reactor support"),FVector(X*190,Y*190,240),FVector(45,45,440),Copper);
	// Low side decks and gentle ramps remain inside the enemy spawn height budget.
	for (int32 Side : {-1,1})
	{
		Shape(TEXT("Side observation deck"),FVector(Side*2350,0,70),FVector(900,1800,140),Steel);
		for (int32 Y : {-600,600})
			Shape(TEXT("Accessible deck ramp"),FVector(Side*1500,Y,60),FVector(812,400,20),Concrete,FRotator(Side*10,0,0));
		Shape(TEXT("Deck back cover"),FVector(Side*2740,0,210),FVector(90,1100,140),Concrete);
		for (int32 Y : {-1,1})
		{
			Shape(TEXT("Deck end cover"),FVector(Side*2450,Y*830,205),FVector(520,100,130),Concrete);
			Shape(TEXT("Cargo container"),FVector(Side*1750,Y*2100,170),FVector(760,360,340),Steel);
			Shape(TEXT("Cargo orange header"),FVector(Side*1750,Y*2100,345),FVector(760,365,18),Copper,FRotator::ZeroRotator,nullptr,false);
			for (int32 Rib=-3;Rib<=3;++Rib)
				Shape(TEXT("Cargo rib"),FVector(Side*1750+Rib*95,Y*2290,170),FVector(12,18,330),Copper,FRotator::ZeroRotator,nullptr,false);
			Shape(TEXT("Inner low cover"),FVector(Side*850,Y*1100,65),FVector(400,100,130),Concrete,FRotator(0,Side*Y*15,0));
			Shape(TEXT("Approach crate"),FVector(Side*520,Y*2250,75),FVector(180,180,150),Steel);
			Shape(TEXT("Approach crate cap"),FVector(Side*520,Y*2250,153),FVector(185,185,10),Copper,FRotator::ZeroRotator,nullptr,false);
		}
		// Narrow markings are non-colliding and do not affect navigation.
		Shape(TEXT("Long lane stripe"),FVector(Side*1050,0,1),FVector(12,5700,2),Copper,FRotator::ZeroRotator,nullptr,false);
	}
	// Door bays and overhead lintels define the two ends of the arena.
	for (int32 Side : {-1,1})
	{
		Shape(TEXT("Loading door"),FVector(0,Side*3170,230),FVector(850,35,460),Steel);
		Shape(TEXT("Loading lintel"),FVector(0,Side*3120,500),FVector(1000,100,80),Copper);
		Sign(Side<0 ? TEXT("01 / ARRIVAL") : TEXT("03 / FOUNDRY"),FVector(0,Side*3100,590),FRotator(0,Side<0 ? 90 : -90,0),75,FColor(245,184,75));
	}
	Sign(TEXT("02 / OVERLOOK"),FVector(-3120,0,520),FRotator(0,0,0),65,FColor(100,215,240));
	Sign(TEXT("04 / LOADING"),FVector(3120,0,520),FRotator(0,180,0),65,FColor(245,184,75));
	// Existing decorative props outside the main combat lanes.
	auto Rock=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/StarterContent/Props/SM_Rock.SM_Rock"));
	auto Bush=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/StarterContent/Props/SM_Bush.SM_Bush"));
	for (int32 X : {-1,1}) for (int32 Y : {-1,1})
	{
		if (Rock) { auto A=Shape(TEXT("Edge rubble"),FVector(X*2920,Y*2800,25),FVector(100),Concrete,FRotator(0,X*Y*35,0),Rock,false); A->SetActorScale3D(FVector(1.4)); }
		if (Bush) { auto A=Shape(TEXT("Overgrowth"),FVector(X*2700,Y*2920,0),FVector(100),nullptr,FRotator::ZeroRotator,Bush,false); A->GetStaticMeshComponent()->SetMaterial(0,Bush->GetMaterial(0)); }
	}
	auto Sun=World->SpawnActor<ADirectionalLight>(FVector(0,0,2000),FRotator(-42,-35,0));
	Sun->SetActorLabel(TEXT("Warm afternoon sunlight"));
	Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
	Sun->GetLightComponent()->SetIntensity(4.f);
Cast<UDirectionalLightComponent>(Sun->GetLightComponent())->SetAtmosphereSunLight(true);
	Sun->GetLightComponent()->SetLightColor(FLinearColor(1.f,.86f,.69f));
	auto Sky=World->SpawnActor<ASkyLight>();
	Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
	Sky->GetLightComponent()->SetIntensity(1.1f);
	Sky->GetLightComponent()->SetRealTimeCaptureEnabled(true);
	World->SpawnActor<ASkyAtmosphere>();
	auto Fog=World->SpawnActor<AExponentialHeightFog>();
	Fog->GetComponent()->SetFogDensity(.008f);
	auto Post=World->SpawnActor<APostProcessVolume>();
	Post->bUnbound=true;
	Post->Settings.bOverride_AutoExposureMinBrightness=true;
	Post->Settings.bOverride_AutoExposureMaxBrightness=true;
	Post->Settings.AutoExposureMinBrightness=0;
	Post->Settings.AutoExposureMaxBrightness=0;
	auto Start=World->SpawnActor<APlayerStart>(FVector(0,-2550,100),FRotator(0,90,0));
	Start->SetActorLabel(TEXT("Arrival player start"));
	auto PlayerClass=LoadClass<ATPSPlayer>(nullptr,TEXT("/Game/Blueprints/BP_TPSPlayer.BP_TPSPlayer_C"));
	if (!PlayerClass) return 3;
	auto Player=World->SpawnActor<ATPSPlayer>(PlayerClass,FVector(0,-2550,100),FRotator(0,90,0));
	Player->AutoPossessPlayer=EAutoReceiveInput::Player0;
	Player->SetActorLabel(TEXT("TPS player"));
	World->GetWorldSettings()->DefaultGameMode=AGameModeBase::StaticClass();
	auto Bounds=World->SpawnActor<ANavMeshBoundsVolume>(FVector(0,0,450),FRotator::ZeroRotator);
	auto Builder=NewObject<UCubeBuilder>();
	Builder->X=6500; Builder->Y=6500; Builder->Z=1100;
	UActorFactory::CreateBrushForVolumeActor(Bounds,Builder);
	Bounds->SetActorLabel(TEXT("Arena navigation bounds"));
	if (auto Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
	{
		Nav->OnNavigationBoundsUpdated(Bounds);
		Nav->Build();
	}
	const bool Saved=UEditorLoadingAndSavingUtils::SaveMap(World,TEXT("/Game/Maps/Lvl_Foundry"));
	UE_LOG(LogTemp,Display,TEXT("FOUNDRY_BUILD saved=%d pieces=%d"),Saved,Pieces);
	return Saved ? 0 : 4;
}
#endif
