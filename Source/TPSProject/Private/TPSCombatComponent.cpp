#include "TPSCombatComponent.h"
#include "TPSFeedbackSound.h"
#include "TPSCombatHUD.h"
#include "TPSWaveEnemy.h"
#include "TPSPlayer.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

UTPSCombatComponent::UTPSCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	EnemyClass = ATPSWaveEnemy::StaticClass();
	Weapons.Add(FTPSWeapon());
	FTPSWeapon Sniper;
	Sniper.Name=TEXT("Sniper"); Sniper.Capacity=5; Sniper.InitialReserve=30;
	Sniper.Damage=100; Sniper.FireInterval=.9f; Sniper.ReloadTime=2.2f;
	Sniper.ZoomFOV=35; Sniper.bAutomatic=false; Sniper.bScope=true;
	Weapons.Add(Sniper);
	ConstructorHelpers::FObjectFinder<UStaticMesh> RifleMesh(TEXT("/Game/Weapons/SM_AssaultRifle.SM_AssaultRifle"));
	ConstructorHelpers::FObjectFinder<UStaticMesh> SniperMesh(TEXT("/Game/SniperGun/sniper11.sniper11"));
	Weapons[0].Mesh = RifleMesh.Object;
	// Calibrated against MF_Rifle_Idle_ADS: rifle +X is forward, +Z is up.
	Weapons[0].GripTransform = FTransform(FRotator(-8.973073,168.714134,18.008657), FVector::ZeroVector, FVector(1));
	Weapons[1].Mesh = SniperMesh.Object;
	Weapons[1].GripTransform = FTransform(FRotator(12.874484,81.148078,7.023060), FVector(-33.475898,9.059893,-4.253204), FVector(.1875));
}

void UTPSCombatComponent::BeginPlay()
{
	Super::BeginPlay();
	Health = FMath::Max(1.f, MaxHealth);
	MagazineSize = FMath::Max(1, MagazineSize);
	Ammo = MagazineSize;
	Reserve = FMath::Max(0, StartingReserve);
	if (Weapons.IsEmpty()) Weapons.Add(FTPSWeapon());
	const auto Defaults = GetDefault<UTPSCombatComponent>();
	for (int32 Index=0; Index<Weapons.Num(); ++Index)
	{
		if (!Weapons[Index].Mesh && Defaults->Weapons.IsValidIndex(Index))
		{
			Weapons[Index].Mesh=Defaults->Weapons[Index].Mesh;
			Weapons[Index].GripTransform=Defaults->Weapons[Index].GripTransform;
		}
	}
	StoredAmmo.Reset(); StoredReserve.Reset(); StoredNextShot.Init(0, Weapons.Num());
	for (const auto& Weapon : Weapons) { StoredAmmo.Add(FMath::Max(1, Weapon.Capacity)); StoredReserve.Add(FMath::Max(0, Weapon.InitialReserve)); }
	WeaponIndex=0;
	ApplyWeapon();
	GetOwner()->OnTakeAnyDamage.AddDynamic(this, &UTPSCombatComponent::ReceiveDamage);
	NextWaveAt = GetWorld()->GetTimeSeconds() + 5;
	UE_LOG(LogTemp, Display, TEXT("TPS combat initialized for %s"), *GetOwner()->GetName());
}

void UTPSCombatComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
	for (auto Enemy : Enemies) if (Enemy.IsValid()) Enemy->Destroy();
	Super::EndPlay(Reason);
}

int32 UTPSCombatComponent::LivingEnemies() const
{
	int32 Count = 0;
	for (auto Enemy : Enemies) if (Enemy.IsValid() && Enemy->Health > 0) ++Count;
	return Count;
}

void UTPSCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTick)
{
	Super::TickComponent(DeltaTime, TickType, ThisTick);
	auto Player = Cast<ATPSPlayer>(GetOwner());
	if (!Player || !Player->IsLocallyControlled()) return;
	if (auto PC = Cast<APlayerController>(Player->GetController()))
	{
		if (!Cast<ATPSCombatHUD>(PC->GetHUD())) PC->ClientSetHUD(ATPSCombatHUD::StaticClass());
	}
	if (IsDead() || !bEnableWaves || bUpgradePhase) return;
	if (LivingEnemies() == 0)
	{
		if (bHadEnemies)
		{
			BeginIntermission();
		}
		if (!bUpgradePhase && GetWorld()->GetTimeSeconds() >= NextWaveAt) StartWave();
	}
}

void UTPSCombatComponent::StartWave()
{
	Enemies.Empty();
	const int32 Count = FMath::Min(3 + Wave * 2, 15);
	for (int32 Attempt = 0; Attempt < Count * 12 && Enemies.Num() < Count; ++Attempt)
	{
		const float Angle = FMath::FRandRange(0, 2 * PI);
		const float Radius = FMath::FRandRange(800.f, 1400.f);
		const FVector Center = GetOwner()->GetActorLocation();
		const FVector Point = Center + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0) * Radius;
		FHitResult Ground;
		FCollisionQueryParams Params; Params.AddIgnoredActor(GetOwner());
		if (!GetWorld()->LineTraceSingleByChannel(Ground, Point + FVector(0,0,350), Point - FVector(0,0,600), ECC_Visibility, Params)) continue;
		if (Ground.ImpactNormal.Z < .7f || FMath::Abs(Ground.ImpactPoint.Z - (Center.Z - 90)) > 180) continue;
		FActorSpawnParameters Spawn;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
		auto Enemy = GetWorld()->SpawnActor<ATPSWaveEnemy>(EnemyClass, Ground.ImpactPoint + FVector(0,0,95), FRotator::ZeroRotator, Spawn);
		if (Enemy) { if (Enemies.IsEmpty() || FMath::FRand()<.3f) Enemy->ConfigureRifleEnemy(); Enemy->Target = GetOwner(); Enemy->Health = 100 + Wave * 10; Enemies.Add(Enemy); }
	}
	if (Enemies.Num() > 0)
	{
		++Wave; bHadEnemies = true; WaveStatus.Empty();
		UE_LOG(LogTemp, Display, TEXT("TPS wave %d spawned %d enemies"), Wave, Enemies.Num());
	}
	else { NextWaveAt = GetWorld()->GetTimeSeconds() + 5; WaveStatus = TEXT("No clear spawn point. Move to an open area."); }
}

bool UTPSCombatComponent::ConsumeShot()
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (IsDead() || bUpgradePhase || IsEquipping() || bReloading || Now < NextShotAt) return false;
	if (Ammo <= 0) { Reload(); return false; }
	--Ammo;
	NextShotAt = Now + FMath::Max(.05f, GetWeapon()->FireInterval);
	return true;
}

void UTPSCombatComponent::ApplyWeapon()
{
	
	UpdateWeaponStats();
	
	Ammo=StoredAmmo[WeaponIndex]; Reserve=StoredReserve[WeaponIndex]; NextShotAt=StoredNextShot[WeaponIndex];
}

bool UTPSCombatComponent::IsEquipping() const
{
	return GetWorld() && EquipUntil > GetWorld()->GetTimeSeconds();
}

void UTPSCombatComponent::EquipWeapon(int32 Index)
{
	if (IsDead() || Index==WeaponIndex || !Weapons.IsValidIndex(Index) || !StoredAmmo.IsValidIndex(Index)) return;
	GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
	bReloading=false;
	StoredAmmo[WeaponIndex]=Ammo; StoredReserve[WeaponIndex]=Reserve; StoredNextShot[WeaponIndex]=NextShotAt;
	WeaponIndex=Index;
	ApplyWeapon();
	// Equipping does not bypass a weapon's firing cooldown.
	EquipUntil=GetWorld()->GetTimeSeconds()+.65f;
NextShotAt=FMath::Max(NextShotAt, EquipUntil);
	if (auto Player=Cast<ATPSPlayer>(GetOwner())) { Player->StopFire(); Player->RefreshWeaponView(); Player->PlayEquipPresentation(); }
}

void UTPSCombatComponent::Reload()
{
	if (IsDead() || IsEquipping() || bReloading || Ammo >= MagazineSize || Reserve <= 0) return;
	bReloading = true;
if (auto Player = Cast<ATPSPlayer>(GetOwner())) Player->PlayReloadPresentation(ReloadSeconds);
	GetWorld()->GetTimerManager().SetTimer(ReloadTimer, this, &UTPSCombatComponent::FinishReload, FMath::Max(.1f, ReloadSeconds), false);
}

void UTPSCombatComponent::FinishReload()
{
	if (!IsDead()) { const int32 Added = FMath::Min(MagazineSize - Ammo, Reserve); Ammo += Added; Reserve -= Added; }
	bReloading = false;
}

void UTPSCombatComponent::ReceiveDamage(AActor* Actor, float Damage, const UDamageType* Type, AController* Instigator, AActor* Causer)
{
	if (IsDead() || Damage <= 0) return;
	Health = FMath::Max(0.f, Health - Damage);
if (Cast<ATPSWaveEnemy>(Causer)) PlayTPSFeedback(GetOwner(),ETPSFeedback::Hurt);
	if (IsDead())
	{
		GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
		bReloading = false;
		if (auto Player = Cast<ATPSPlayer>(GetOwner()))
		{
			Player->CancelWeaponPresentation();
if (Player->bAiming) Player->Aim();
			Player->GetCharacterMovement()->StopMovementImmediately();
			Player->GetCharacterMovement()->DisableMovement();
		}
	}
}

void UTPSCombatComponent::Restart()
{
	if (IsDead()) UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
else if (bUpgradePhase) { bUpgradePhase=false; StartWave(); }
}

void UTPSCombatComponent::UpdateWeaponStats()
{
	const auto* Weapon=GetWeapon();
	if (!Weapon) return;
	MagazineSize=FMath::Max(1,Weapon->Capacity);
	ShotDamage=FMath::Max(0.f,Weapon->Damage)*(1.f+.2f*DamageLevel);
	ReloadSeconds=FMath::Max(.1f,Weapon->ReloadTime*(1.f-.1f*ReloadLevel));
}

void UTPSCombatComponent::ShowNotice(const FString& Message)
{
	Notice=Message;
	NoticeUntil=GetWorld()->GetTimeSeconds()+2.5f;
}

void UTPSCombatComponent::RegisterKill(bool bHeadshot)
{
	++Kills;
	Credits+=bHeadshot ? 150 : 100;
}

bool UTPSCombatComponent::CollectHealth(float Amount)
{
	if (IsDead() || Health>=MaxHealth || Amount<=0) return false;
	Health=FMath::Min(MaxHealth,Health+Amount);
	ShowNotice(TEXT("Health restored"));
	return true;
}

bool UTPSCombatComponent::CollectAmmo()
{
	if (IsDead()) return false;
	bool bAdded=false;
	for (int32 Index=0; Index<Weapons.Num() && Index<StoredReserve.Num(); ++Index)
	{
		int32& Current=Index==WeaponIndex ? Reserve : StoredReserve[Index];
		const int32 Capacity=FMath::Max(1,Weapons[Index].Capacity);
		if (Current<Capacity*10) { Current=FMath::Min(Capacity*10,Current+Capacity); bAdded=true; }
	}
	if (bAdded) ShowNotice(TEXT("Ammo collected for all weapons"));
	return bAdded;
}

void UTPSCombatComponent::BeginIntermission()
{
	if (IsDead() || Wave<=0 || LivingEnemies()>0 || bUpgradePhase) return;
	bHadEnemies=false;
	bUpgradePhase=true;
	Health=FMath::Min(MaxHealth,Health+25);
	CollectAmmo();
	WaveStatus=TEXT("Wave cleared! Choose upgrades, then press Enter.");
	if (auto Player=Cast<ATPSPlayer>(GetOwner())) { Player->StopFire(); Player->StopAim(); }
}

int32 UTPSCombatComponent::UpgradeCost(int32 Type) const
{
	const int32 Level=Type==0 ? DamageLevel : Type==1 ? ReloadLevel : HealthLevel;
	return 100*(Level+1);
}

bool UTPSCombatComponent::BuyUpgrade(int32 Type)
{
	if (IsDead() || !bUpgradePhase || Type<0 || Type>2) return false;
	int32& Level=Type==0 ? DamageLevel : Type==1 ? ReloadLevel : HealthLevel;
	if (Level>=5) { ShowNotice(TEXT("이미 최대 단계까지 강화했습니다")); return false; }
	const int32 Cost=UpgradeCost(Type);
	if (Credits<Cost) { ShowNotice(TEXT("크레딧이 부족합니다")); return false; }
	Credits-=Cost;
	++Level;
	if (Type==2) { MaxHealth+=25; Health=FMath::Min(MaxHealth,Health+25); }
	UpdateWeaponStats();
	ShowNotice(TEXT("증강을 구매했습니다"));
PlayTPSFeedback(GetOwner(),ETPSFeedback::Upgrade);
	return true;
}
