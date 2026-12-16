#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"
#include "Engine/GameInstance.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "TPSWaveEnemy.h"
#include "TPSPlayer.h"
#include "TPSCombatComponent.h"
#include "PlayerMoveComp.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "TPSPickup.h"
#include "EngineUtils.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTPSCombatStateTest, "TPS.Combat.EnemyStateTransitions", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTPSCombatStateTest::RunTest(const FString& Parameters)
{
	const UWorld::InitializationValues Settings = UWorld::InitializationValues().AllowAudioPlayback(false).CreatePhysicsScene(true).CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Settings);
	World->SetGameInstance(NewObject<UGameInstance>(World));
	World->GetWorldSettings()->DefaultGameMode = AGameModeBase::StaticClass();
	World->SetGameMode(FURL());
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto Player = World->SpawnActor<ATPSPlayer>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	auto Enemy = World->SpawnActor<ATPSWaveEnemy>(FVector(500,0,0), FRotator::ZeroRotator, Spawn);
	if (!Player || !Enemy) { AddError(TEXT("Failed to create test actors")); World->DestroyWorld(false); return false; }
	Player->CombatComp->bEnableWaves = false;
	Player->CombatComp->BeginPlay();
	TestNotNull(TEXT("Rifle model loaded"), Player->CombatComp->Weapons[0].Mesh.Get());
	TestNotNull(TEXT("Sniper model loaded"), Player->CombatComp->Weapons[1].Mesh.Get());
	TestTrue(TEXT("Weapons use distinct models"), Player->CombatComp->Weapons[0].Mesh != Player->CombatComp->Weapons[1].Mesh);
	auto IdlePose = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS.MF_Rifle_Idle_ADS"));
	Player->GetMesh()->PlayAnimation(IdlePose, true);
	Player->GetMesh()->TickAnimation(.1f, false);
	Player->GetMesh()->RefreshBoneTransforms();
	const auto Socket = Player->GetMesh()->GetSocketTransform(TEXT("hand_rSocket"));
	const auto RifleRotation = Socket.GetRotation() * Player->CombatComp->Weapons[0].GripTransform.GetRotation();
	TestTrue(TEXT("Rifle muzzle points forward in firing pose"), FVector::DotProduct(RifleRotation.GetForwardVector(), Player->GetActorForwardVector()) > .99f);
	TestTrue(TEXT("Rifle sights face up in firing pose"), FVector::DotProduct(RifleRotation.GetUpVector(), FVector::UpVector) > .99f);
		TArray<USkeletalMeshComponent*> Meshes;
	Player->GetComponents(Meshes);
	USkeletalMeshComponent* Arms=nullptr;
	for (auto Mesh : Meshes) if (Mesh->GetFName()==TEXT("FirstPersonMesh")) Arms=Mesh;
	TArray<UStaticMeshComponent*> Guns;
	Player->GetComponents(Guns);
	UStaticMeshComponent* AimGun=nullptr;
	for (auto Gun : Guns) if (Gun->GetFName()==TEXT("FirstPersonGun")) AimGun=Gun;
	auto Camera=Player->FindComponentByClass<UCameraComponent>();
	if (Arms && AimGun && Camera)
	{
		Arms->SetSkeletalMesh(Player->GetMesh()->GetSkeletalMeshAsset());
		Arms->PlayAnimation(IdlePose,true);
		Arms->TickAnimation(.1f,false);
		Arms->RefreshBoneTransforms();
		Player->RefreshWeaponView();
		Player->StartAim();
		TestTrue(TEXT("Rifle enables iron sights"),Player->IsRifleAiming());
		const FTransform GunInCamera=AimGun->GetComponentTransform().GetRelativeTransform(Camera->GetComponentTransform());
		TestTrue(TEXT("ADS barrel aligned to camera"),GunInCamera.GetRotation().GetForwardVector().Equals(FVector::ForwardVector,.001f));
		const FVector Sight=GunInCamera.TransformPosition(FVector(35,0,18.25f));
		TestTrue(TEXT("Sight tip centered on firing ray"),FMath::Abs(Sight.Y)<.01f && FMath::Abs(Sight.Z)<.01f && Sight.X>0);
		TestTrue(TEXT("ADS uses first person camera"),Camera->GetAttachParent()==Player->GetRootComponent());
		Player->StopAim();
		TestFalse(TEXT("Release exits ADS"),Player->IsRifleAiming());
		TestTrue(TEXT("Release restores third person"),Camera->GetAttachParent()!=Player->GetRootComponent());
		Player->TogglePerspective();
		Player->StartAim();
		Player->StopAim();
		TestTrue(TEXT("Release preserves first person preference"),Camera->GetAttachParent()==Player->GetRootComponent());
		Player->TogglePerspective();
	}
	else AddError(TEXT("Missing first person components"));
TestEqual(TEXT("Rifle starts with full magazine"), Player->CombatComp->Ammo, 30);
	TestTrue(TEXT("Initial rifle shot accepted"), Player->CombatComp->ConsumeShot());
	Player->CombatComp->Reload();
	TestTrue(TEXT("Reload starts"), Player->CombatComp->bReloading);
	Player->CombatComp->EquipSniper();
	TestFalse(TEXT("Switch cancels reload"), Player->CombatComp->bReloading);
	TestEqual(TEXT("Sniper has separate magazine"), Player->CombatComp->Ammo, 5);
	TestEqual(TEXT("Sniper has separate reserve"), Player->CombatComp->Reserve, 30);
	TestEqual(TEXT("Sniper damage selected"), Player->CombatComp->ShotDamage, 100.f);
	Player->CombatComp->EquipRifle();
	TestEqual(TEXT("Rifle ammo survives switch"), Player->CombatComp->Ammo, 29);
	TestEqual(TEXT("Cancelled reload preserves reserve"), Player->CombatComp->Reserve, 120);
	TestFalse(TEXT("Switch cannot bypass fire cooldown"), Player->CombatComp->ConsumeShot());
	Player->CombatComp->EquipWeapon(999);
	TestEqual(TEXT("Invalid slot is ignored"), Player->CombatComp->WeaponIndex, 0);
	Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Player->GetCharacterMovement()->Velocity = FVector(650,0,0);
	Player->PlayerMoveComp->StartSprint();
	Player->PlayerMoveComp->TickComponent(.01f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Sprint increases movement speed"), Player->GetCharacterMovement()->MaxWalkSpeed, 650.f);
	TestTrue(TEXT("Moving sprint is exposed to animation"), Player->PlayerMoveComp->bIsSprinting);
	Player->bAiming = true;
	Player->PlayerMoveComp->TickComponent(.01f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Aiming suppresses sprint"), Player->GetCharacterMovement()->MaxWalkSpeed, 300.f);
	Player->bAiming = false;
	Player->PlayerMoveComp->StopSprint();
	Player->PlayerMoveComp->TickComponent(.01f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Releasing sprint restores walking"), Player->GetCharacterMovement()->MaxWalkSpeed, 300.f);
	Player->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		auto Occluder=World->SpawnActor<AActor>(FVector(4000,0,0),FRotator::ZeroRotator,Spawn);
	auto Wall=NewObject<UBoxComponent>(Occluder);
	Occluder->SetRootComponent(Wall);
	Wall->SetBoxExtent(FVector(50,500,500));
	Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Wall->SetCollisionResponseToAllChannels(ECR_Block);
	Wall->RegisterComponent();
	Occluder->SetActorLocation(FVector(4000,0,0));
	Enemy->SetActorLocation(FVector(8000,0,0));
Enemy->Target = Player;
	TestTrue(TEXT("Starts idle"), Enemy->State == ETPSEnemyState::Idle);
	Enemy->Tick(.01f);
	TestTrue(TEXT("Distant target behind wall triggers chase"), Enemy->State == ETPSEnemyState::Chase);
	Enemy->SetActorLocation(FVector(12000,0,0));
Enemy->Tick(.01f);
TestTrue(TEXT("Distance never cancels pursuit"),Enemy->State==ETPSEnemyState::Chase);
Enemy->SetActorLocation(FVector(120,0,0));
	Enemy->Tick(.01f);
	TestTrue(TEXT("Close target triggers attack"), Enemy->State == ETPSEnemyState::Attack);
	Enemy->Tick(.1f);
	TestEqual(TEXT("No damage before windup"), Player->CombatComp->Health, 100.f);
	Enemy->Tick(.3f);
	TestEqual(TEXT("Attack deals damage at impact"), Player->CombatComp->Health, 88.f);
	Enemy->Tick(.1f);
	TestEqual(TEXT("Attack damages only once"), Player->CombatComp->Health, 88.f);
	FDamageEvent Damage;
	Enemy->TakeDamage(10, Damage, nullptr, Player);
	TestTrue(TEXT("Damage interrupts attack"), Enemy->State == ETPSEnemyState::HitReaction);
	Enemy->Tick(.4f);
	TestTrue(TEXT("Hit reaction recovers to chase"), Enemy->State == ETPSEnemyState::Chase);
	Enemy->TakeDamage(1000, Damage, nullptr, Player);
	TestTrue(TEXT("Lethal damage enters dead state"), Enemy->State == ETPSEnemyState::Dead);
	TestEqual(TEXT("Kill counted once"), Player->CombatComp->Kills, 1);
	Enemy->TakeDamage(1000, Damage, nullptr, Player);
	Enemy->Tick(5);
	TestTrue(TEXT("Death is terminal"), Enemy->State == ETPSEnemyState::Dead);
	TestEqual(TEXT("Repeated damage does not duplicate kill"), Player->CombatComp->Kills, 1);
			auto Shooter=World->SpawnActor<ATPSWaveEnemy>(FVector(1200,0,0),FRotator::ZeroRotator,Spawn);
	Shooter->ConfigureRifleEnemy();
	Shooter->Target=Player;
	Player->CombatComp->Health=100;
	Shooter->Tick(.01f);
	Shooter->Tick(.01f);
	TestTrue(TEXT("Rifle enemy attacks at range"),Shooter->State==ETPSEnemyState::Attack);
	Shooter->Tick(.5f);
	TestEqual(TEXT("Rifle hits player after windup"),Player->CombatComp->Health,92.f);
	Shooter->Tick(.1f);
	TestEqual(TEXT("One shot per rifle attack"),Player->CombatComp->Health,92.f);
	Occluder->SetActorLocation(FVector(600,0,0));
	Shooter->Tick(1.f);
	Shooter->Tick(.01f);
	TestTrue(TEXT("Obstructed rifle enemy resumes pursuit"),Shooter->State==ETPSEnemyState::Chase);
	TestEqual(TEXT("Wall prevents rifle damage"),Player->CombatComp->Health,92.f);
	Occluder->SetActorLocation(FVector(4000,0,0));
	Shooter->Destroy();
auto Combat=Player->CombatComp;
	TestEqual(TEXT("Normal kill credits"),Combat->Credits,100);
	auto Floor=World->SpawnActor<AActor>(FVector(1000,0,-100),FRotator::ZeroRotator,Spawn);
	auto Box=NewObject<UBoxComponent>(Floor);
	Floor->SetRootComponent(Box);
	Box->SetBoxExtent(FVector(200,200,10));
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
	Box->RegisterComponent();
	Floor->SetActorLocation(FVector(1000,0,-100));
	auto HeadEnemy=World->SpawnActor<ATPSWaveEnemy>(FVector(1000,0,0),FRotator::ZeroRotator,Spawn);
	HeadEnemy->GetMesh()->RefreshBoneTransforms();
	const FVector Head=HeadEnemy->HeadHitbox->GetComponentLocation();
	FHitResult HeadHit;
	World->LineTraceSingleByChannel(HeadHit,Head-FVector(100,0,0),Head+FVector(100,0,0),ECC_Visibility);
	TestTrue(TEXT("Ray reaches head hitbox"),HeadHit.GetComponent()==HeadEnemy->HeadHitbox);
	FPointDamageEvent HeadDamage;
	HeadDamage.HitInfo.Component=HeadEnemy->HeadHitbox;
	TestEqual(TEXT("Body damage"),HeadEnemy->TakeDamage(25,Damage,nullptr,Player),25.f);
	TestEqual(TEXT("Head damage doubled"),HeadEnemy->TakeDamage(25,HeadDamage,nullptr,Player),50.f);
	HeadEnemy->TakeDamage(25,HeadDamage,nullptr,Player);
	TestEqual(TEXT("Headshot kill credits"),Combat->Credits,250);
	TestEqual(TEXT("Headshot counter"),Combat->Headshots,2);
	HeadEnemy->TakeDamage(25,HeadDamage,nullptr,Player);
	TestEqual(TEXT("No duplicate credits"),Combat->Credits,250);
	int32 Drops=0;
	for (TActorIterator<ATPSPickup> It(World);It;++It) ++Drops;
	TestEqual(TEXT("Death drops one pickup"),Drops,1);
	Combat->Health=80;
	auto Pickup=World->SpawnActor<ATPSPickup>(FVector::ZeroVector,FRotator::ZeroRotator,Spawn);
	Pickup->InitializePickup(true);
	TestTrue(TEXT("Collect health pickup"),Pickup->TryCollect(Player));
	TestEqual(TEXT("Health capped"),Combat->Health,100.f);
	TestFalse(TEXT("No double collection"),Pickup->TryCollect(Player));
	auto FullPickup=World->SpawnActor<ATPSPickup>(FVector::ZeroVector,FRotator::ZeroRotator,Spawn);
	FullPickup->InitializePickup(true);
	TestFalse(TEXT("Full health preserves pickup"),FullPickup->TryCollect(Player));
	Combat->Reserve=0;
	TestTrue(TEXT("Collect ammo"),Combat->CollectAmmo());
	TestEqual(TEXT("Rifle gains magazine"),Combat->Reserve,30);
	Combat->EquipSniper();
	TestEqual(TEXT("Inactive weapon gains ammo"),Combat->Reserve,35);
	for (int32 I=0;I<20;++I) Combat->CollectAmmo();
	TestEqual(TEXT("Sniper ammo cap"),Combat->Reserve,50);
	TestFalse(TEXT("Full reserves reject pickup"),Combat->CollectAmmo());
	Combat->EquipRifle();
	TestEqual(TEXT("Rifle ammo cap"),Combat->Reserve,300);
	TestFalse(TEXT("Combat prevents upgrades"),Combat->BuyUpgrade(0));
	Combat->Wave=1;
	Combat->BeginIntermission();
	TestTrue(TEXT("Intermission opens shop"),Combat->bUpgradePhase);
	TestFalse(TEXT("Shop blocks firing"),Combat->ConsumeShot());
	TestTrue(TEXT("Buy damage"),Combat->BuyUpgrade(0));
	TestEqual(TEXT("Purchase deducts credits"),Combat->Credits,150);
	TestTrue(TEXT("Damage upgraded"),FMath::IsNearlyEqual(Combat->ShotDamage,30.f,.001f));
	TestTrue(TEXT("Buy reload"),Combat->BuyUpgrade(1));
	TestTrue(TEXT("Reload faster"),FMath::IsNearlyEqual(Combat->ReloadSeconds,1.35f,.001f));
	TestFalse(TEXT("Insufficient credits rejected"),Combat->BuyUpgrade(2));
	TestEqual(TEXT("Failed purchase preserves funds"),Combat->Credits,50);
	Combat->EquipSniper();
	TestTrue(TEXT("Upgrade persists on sniper"),FMath::IsNearlyEqual(Combat->ShotDamage,120.f,.001f));
	Combat->EquipRifle();
	TestTrue(TEXT("Upgrade persists on rifle"),FMath::IsNearlyEqual(Combat->ShotDamage,30.f,.001f));
	Combat->Credits=10000;
	for (int32 I=0;I<5;++I) TestTrue(TEXT("Buy health"),Combat->BuyUpgrade(2));
	TestEqual(TEXT("Max health upgraded"),Combat->MaxHealth,225.f);
	TestFalse(TEXT("Upgrade cap enforced"),Combat->BuyUpgrade(2));
	Combat->Health=0;
	TestFalse(TEXT("Dead cannot collect"),FullPickup->TryCollect(Player));
	TestFalse(TEXT("Dead cannot upgrade"),Combat->BuyUpgrade(0));
World->DestroyWorld(false);
	return true;
}
#endif
