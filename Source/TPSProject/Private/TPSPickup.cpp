#include "TPSPickup.h"
#include "TPSFeedbackSound.h"
#include "TPSCombatComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "UObject/ConstructorHelpers.h"

ATPSPickup::ATPSPickup()
{
	PrimaryActorTick.bCanEverTick = true;
	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("PickupRadius"));
	SetRootComponent(Trigger);
	Trigger->InitSphereRadius(75);
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Trigger->SetGenerateOverlapEvents(true);
	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
	Visual->SetupAttachment(RootComponent);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetRelativeScale3D(FVector(.3f,.22f,.22f));
	ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded()) Visual->SetStaticMesh(Cube.Object);
	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PickupLabel"));
	Label->SetupAttachment(RootComponent);
	Label->SetRelativeLocation(FVector(0,0,25));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(17);
	InitialLifeSpan = 90;
}

void ATPSPickup::BeginPlay()
{
	Super::BeginPlay();
	
	InitializePickup(bHealth);
}

void ATPSPickup::InitializePickup(bool bHealthPickup)
{
	bHealth = bHealthPickup;
	const FLinearColor Color = bHealth ? FLinearColor(.1f,1.f,.2f) : FLinearColor(.1f,.5f,1.f);
	if (auto Material = Visual->CreateDynamicMaterialInstance(0)) Material->SetVectorParameterValue(TEXT("Color"), Color);
	Label->SetText(FText::FromString(bHealth ? TEXT("HEALTH +25") : TEXT("AMMO")));
	Label->SetTextRenderColor(Color.ToFColor(true));
}

bool ATPSPickup::TryCollect(AActor* Collector)
{
	if (bCollected || !IsValid(Collector)) return false;
	auto Combat = Collector->FindComponentByClass<UTPSCombatComponent>();
	if (!Combat || Combat->IsDead()) return false;
	FHitResult Hit;
	FCollisionQueryParams Params; Params.AddIgnoredActor(this); Params.AddIgnoredActor(Collector);
	if (GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation(), Collector->GetActorLocation(), ECC_Visibility, Params)) return false;
	if (!(bHealth ? Combat->CollectHealth() : Combat->CollectAmmo())) return false;
	bCollected = true;
PlayTPSFeedback(Collector,bHealth ? ETPSFeedback::Health : ETPSFeedback::Ammo);
	SetActorEnableCollision(false);
	Destroy();
	return true;
}

void ATPSPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	Visual->SetRelativeLocation(FVector(0,0,FMath::Sin(Age*3)*5));
	Visual->AddLocalRotation(FRotator(0,DeltaSeconds*60,0));
	if (auto Camera = UGameplayStatics::GetPlayerCameraManager(this,0))
		Label->SetWorldRotation((Camera->GetCameraLocation()-Label->GetComponentLocation()).Rotation());
	if (Age >= NextCheck)
	{
		NextCheck = Age + .2f;
		TArray<AActor*> Actors;
		Trigger->GetOverlappingActors(Actors);
		for (auto Actor : Actors) if (TryCollect(Actor)) break;
	}
}
