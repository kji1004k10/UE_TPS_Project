#include "TPSWaveEnemy.h"
#include "TPSCombatComponent.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/DamageEvents.h"
#include "TPSPickup.h"
#include "Sound/SoundBase.h"
#include "Particles/ParticleSystem.h"
#include "Components/LineBatchComponent.h"
#include "Engine/World.h"

ATPSWaveEnemy::ATPSWaveEnemy()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();
	GetCapsuleComponent()->InitCapsuleSize(35, 88);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	BodyHitbox = CreateDefaultSubobject<UCapsuleComponent>(TEXT("BodyHitbox"));
	BodyHitbox->SetupAttachment(RootComponent);
	BodyHitbox->InitCapsuleSize(30,72);
	BodyHitbox->SetRelativeLocation(FVector(0,0,-16));
	BodyHitbox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BodyHitbox->SetCollisionResponseToAllChannels(ECR_Ignore);
	BodyHitbox->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
	HeadHitbox = CreateDefaultSubobject<USphereComponent>(TEXT("HeadHitbox"));
	HeadHitbox->SetupAttachment(GetMesh(),TEXT("head"));
	HeadHitbox->SetRelativeLocation(FVector(0,0,3));
	HeadHitbox->InitSphereRadius(13);
	HeadHitbox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	HeadHitbox->SetCollisionResponseToAllChannels(ECR_Ignore);
	HeadHitbox->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	GetCharacterMovement()->MaxWalkSpeed = 230;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	ConstructorHelpers::FObjectFinder<USkeletalMesh> EnemyMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	if (EnemyMesh.Succeeded()) GetMesh()->SetSkeletalMesh(EnemyMesh.Object);
	GetMesh()->SetRelativeLocation(FVector(0,0,-88));
	GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"));
	ConstructorHelpers::FObjectFinder<UAnimSequence> Attack(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"));
	ConstructorHelpers::FObjectFinder<UAnimSequence> Death(TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01.MM_Death_Front_01"));
	ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
	ConstructorHelpers::FObjectFinder<UAnimSequence> Hit(TEXT("/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Front_Lgt_01.MM_HitReact_Front_Lgt_01"));
	HitAnimation = Hit.Object;
	WalkAnimation = Walk.Object; AttackAnimation = Attack.Object; DeathAnimation = Death.Object; IdleAnimation = Idle.Object;
		RifleMesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EnemyRifle"));
	RifleMesh->SetupAttachment(GetMesh(),TEXT("hand_rSocket"));
	RifleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RifleMesh->SetVisibility(false);
	ConstructorHelpers::FObjectFinder<UAnimSequence> RIdle(TEXT("/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS.MF_Rifle_Idle_ADS"));
	ConstructorHelpers::FObjectFinder<UAnimSequence> RWalk(TEXT("/Game/Characters/Mannequins/Anims/Rifle/Walk/MF_Rifle_Walk_Fwd.MF_Rifle_Walk_Fwd"));
	ConstructorHelpers::FObjectFinder<USoundBase> RSound(TEXT("/Game/SniperGun/Rifle.Rifle"));
	ConstructorHelpers::FObjectFinder<UParticleSystem> Flash(TEXT("/Game/StarterContent/Particles/P_Sparks.P_Sparks"));
	RifleIdle=RIdle.Object; RifleWalk=RWalk.Object; RifleSound=RSound.Object; ShotEffect=Flash.Object;
	HealthLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HealthLabel"));
	HealthLabel->SetupAttachment(RootComponent);
	HealthLabel->SetRelativeLocation(FVector(0, 0, 115));
	HealthLabel->SetHorizontalAlignment(EHTA_Center);
	HealthLabel->SetWorldSize(25);
	HealthLabel->SetTextRenderColor(FColor::Red);
}

bool ATPSWaveEnemy::HasLivingTarget() const
{
	if (!IsValid(Target)) return false;
	const auto Combat = Target->FindComponentByClass<UTPSCombatComponent>();
	return Combat && !Combat->IsDead();
}

bool ATPSWaveEnemy::CanSeeTarget() const
{
	if (!IsValid(Target)) return false;
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation(), Target->GetActorLocation(), ECC_Visibility, Params);
	return !Hit.bBlockingHit || Hit.GetActor() == Target;
}

void ATPSWaveEnemy::StopMoving()
{
	if (auto AI = Cast<AAIController>(GetController())) AI->StopMovement();
	GetCharacterMovement()->StopMovementImmediately();
}

void ATPSWaveEnemy::ChangeState(ETPSEnemyState NewState)
{
	if (State == ETPSEnemyState::Dead) return;
	State = NewState;
	StateElapsed = 0;
	bAttackApplied = false;
	ActiveAnimation = nullptr;
	if (State != ETPSEnemyState::Chase) StopMoving();
	switch (State)
	{
	case ETPSEnemyState::Idle: PlayAnimation(IdleAnimation, true); break;
	case ETPSEnemyState::Chase:
		NextMoveAt = 0;
		PlayAnimation(WalkAnimation, true);
		break;
	case ETPSEnemyState::Attack: PlayAnimation(AttackAnimation, bRifleEnemy); break;
	case ETPSEnemyState::HitReaction: PlayAnimation(HitAnimation, false); break;
	case ETPSEnemyState::Dead:
		GetCharacterMovement()->DisableMovement();
		SetActorEnableCollision(false);
		HealthLabel->SetVisibility(false);
		PlayAnimation(DeathAnimation, false);
		SetLifeSpan(3);
		break;
	}
}

void ATPSWaveEnemy::ChaseTarget()
{
	auto Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (Nav && Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate))
	{
		const float Now = GetWorld()->GetTimeSeconds();
		if (Now >= NextMoveAt)
		{
			if (auto AI = Cast<AAIController>(GetController()))
							{
				// Project the target's feet, retaining the elevated floor instead of aiming at its torso.
				const auto Pawn=Cast<APawn>(Target);
				const FVector Feet=Pawn ? Pawn->GetNavAgentLocation() : Target->GetActorLocation();
				FNavLocation Destination;
				if (Nav->ProjectPointToNavigation(Feet,Destination,FVector(80,80,100)))
					AI->MoveToLocation(Destination.Location,50.f,false,true,false,false,nullptr,false);
			}
			NextMoveAt = Now + .5f;
		}
	}
	else if (CanSeeTarget() && FMath::Abs(Target->GetActorLocation().Z-GetActorLocation().Z)<GetCharacterMovement()->MaxStepHeight) AddMovementInput((Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D());
	PlayAnimation(GetVelocity().SizeSquared2D() > 100 ? WalkAnimation.Get() : IdleAnimation.Get(), true);
}

void ATPSWaveEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (State == ETPSEnemyState::Dead) return;
	StateElapsed += DeltaTime;
if (!HasLivingTarget()) Target = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!HasLivingTarget())
	{
		if (State != ETPSEnemyState::Idle) ChangeState(ETPSEnemyState::Idle);
		PlayAnimation(IdleAnimation, true);
		return;
	}
	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	const float Distance = ToTarget.Size();
	HealthLabel->SetText(FText::FromString(FString::Printf(TEXT("%d  %s"), FMath::CeilToInt(Health), *StaticEnum<ETPSEnemyState>()->GetNameStringByValue(static_cast<int64>(State)))));
	HealthLabel->SetWorldRotation(ToTarget.Rotation());

	switch (State)
	{
	case ETPSEnemyState::Idle:
		PlayAnimation(IdleAnimation, true);
		ChangeState(ETPSEnemyState::Chase);
		break;
	case ETPSEnemyState::Chase:
		
		if (Distance <= AttackRange && CanSeeTarget()) ChangeState(ETPSEnemyState::Attack);
		else ChaseTarget();
		break;
	case ETPSEnemyState::Attack:
		SetActorRotation(FRotator(0, ToTarget.Rotation().Yaw, 0));
		if (!bAttackApplied && StateElapsed >= FMath::Max(0.f, AttackWindup))
		{
			bAttackApplied = true;
			// Recheck range and walls at impact time. One hit per attack.
			if (Distance <= AttackRange && CanSeeTarget())
				{
if (bRifleEnemy) FireRifle();
else UGameplayStatics::ApplyDamage(Target, AttackDamage, GetController(), this, UDamageType::StaticClass());
}
		}
		if (StateElapsed >= FMath::Max(AttackDuration, AttackWindup + .1f))
			ChangeState(ETPSEnemyState::Chase);
		break;
	case ETPSEnemyState::HitReaction:
		if (StateElapsed >= HitRecoveryTime) ChangeState(ETPSEnemyState::Chase);
		break;
	case ETPSEnemyState::Dead: break;
	}
}

float ATPSWaveEnemy::TakeDamage(float Damage, const FDamageEvent& Event, AController* DamageInstigator, AActor* Causer)
{
	if (State == ETPSEnemyState::Dead || Health <= 0 || Damage <= 0) return 0;
	bool bHeadshot = false;
	if (Event.IsOfType(FPointDamageEvent::ClassID))
	{
		const auto& Point = static_cast<const FPointDamageEvent&>(Event);
		bHeadshot = Point.HitInfo.GetComponent() == HeadHitbox;
	}
	const float Applied = FMath::Min(Health, Damage * (bHeadshot ? FMath::Max(1.f,HeadshotMultiplier) : 1.f));
	Health -= Applied;
	if (Applied > 0 && IsValid(Causer))
		if (auto Combat = Causer->FindComponentByClass<UTPSCombatComponent>())
		{
			if (bHeadshot) ++Combat->Headshots;
			Combat->HitMarkerUntil = GetWorld()->GetTimeSeconds() + .15f;
			Combat->HeadshotMarkerUntil = bHeadshot ? GetWorld()->GetTimeSeconds() + .5f : 0;
		}
	if (Health <= 0)
	{
		if (IsValid(Causer))
			if (auto Combat = Causer->FindComponentByClass<UTPSCombatComponent>()) Combat->RegisterKill(bHeadshot);
		ChangeState(ETPSEnemyState::Dead);
		FHitResult Ground;
		FCollisionQueryParams Params; Params.AddIgnoredActor(this);
		const FVector Location=GetActorLocation();
		if (GetWorld()->LineTraceSingleByChannel(Ground,Location,Location-FVector(0,0,300),ECC_Visibility,Params))
		{
			FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (auto Pickup=GetWorld()->SpawnActor<ATPSPickup>(Ground.ImpactPoint+FVector(0,0,30),FRotator::ZeroRotator,Spawn))
				Pickup->InitializePickup(FMath::RandBool());
		}
	}
	else
	{
		if (IsValid(Causer) && Causer->FindComponentByClass<UTPSCombatComponent>()) Target = Causer;
		ChangeState(ETPSEnemyState::HitReaction);
	}
	return Applied;
}

void ATPSWaveEnemy::PlayAnimation(UAnimSequence* Animation, bool bLoop)
{
	if (Animation && ActiveAnimation != Animation)
	{
		GetMesh()->PlayAnimation(Animation, bLoop);
		ActiveAnimation = Animation;
	}
}

void ATPSWaveEnemy::ConfigureRifleEnemy()
{
	bRifleEnemy=true;
	AttackRange=1600;
	AttackDamage=8;
	AttackWindup=.45f;
	AttackDuration=1.2f;
	IdleAnimation=RifleIdle;
	WalkAnimation=RifleWalk;
	AttackAnimation=RifleIdle;
	const auto Defaults=GetDefault<UTPSCombatComponent>();
	if (Defaults->Weapons.IsValidIndex(0))
	{
		RifleMesh->SetStaticMesh(Defaults->Weapons[0].Mesh);
		RifleMesh->SetRelativeTransform(Defaults->Weapons[0].GripTransform);
		RifleMesh->SetVisibility(true);
	}
	ActiveAnimation=nullptr;
	PlayAnimation(IdleAnimation,true);
}

void ATPSWaveEnemy::FireRifle()
{
	if (!HasLivingTarget()) return;
	const FVector Start=RifleMesh->GetComponentTransform().TransformPosition(FVector(55,0,8));
	const FVector End=Target->GetActorLocation();
	FHitResult Hit;
	FCollisionQueryParams Params; Params.AddIgnoredActor(this);
	const bool bHit=GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Params);
		// Use the same collision result for the visible tracer and damage.
	// World depth testing keeps the trail hidden behind cover.
	if (auto Lines=GetWorld()->GetLineBatcher(UWorld::ELineBatcherType::WorldPersistent))
	{
		const FVector Impact=bHit ? Hit.ImpactPoint : End;
		TArray<FBatchedLine> Trail;
		Trail.Emplace(Start,Impact,FLinearColor(1.f,.18f,.025f),.22f,4.f,SDPG_World);
		Trail.Emplace(Start,Impact,FLinearColor(1.f,.85f,.4f),.22f,1.5f,SDPG_World);
		Lines->DrawLines(Trail);
	}
	if (RifleSound) UGameplayStatics::PlaySoundAtLocation(this,RifleSound,Start,.35f);
	if (ShotEffect)
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(),ShotEffect,Start,GetActorRotation(),FVector(.2f));
	if (!bHit || Hit.GetActor()==Target)
		UGameplayStatics::ApplyPointDamage(Target,AttackDamage,(End-Start).GetSafeNormal(),Hit,GetController(),this,UDamageType::StaticClass());
}