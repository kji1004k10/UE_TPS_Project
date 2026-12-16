#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TPSCombatComponent.generated.h"

class ATPSWaveEnemy;

USTRUCT(BlueprintType)
struct FTPSWeapon
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Name = TEXT("Rifle");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Capacity = 30;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 InitialReserve = 120;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Damage = 25;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FireInterval = .12f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ReloadTime = 1.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ZoomFOV = 65;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAutomatic = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bScope = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<class UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform GripTransform = FTransform::Identity;
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class TPSPROJECT_API UTPSCombatComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UTPSCombatComponent();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTick) override;
	UPROPERTY(EditAnywhere, Category="Combat") float MaxHealth = 100;
	UPROPERTY(EditAnywhere, Category="Combat") int32 MagazineSize = 10;
	UPROPERTY(EditAnywhere, Category="Combat") int32 StartingReserve = 60;
	UPROPERTY(EditAnywhere, Category="Combat") float ReloadSeconds = 1.5f;
	UPROPERTY(EditAnywhere, Category="Combat") float ShotDamage = 34;
	UPROPERTY(EditAnywhere, Category="Waves") bool bEnableWaves = true;
	UPROPERTY(EditAnywhere, Category="Waves") TSubclassOf<ATPSWaveEnemy> EnemyClass;
	UPROPERTY(BlueprintReadOnly, Category="Combat") float Health = 100;
	UPROPERTY(BlueprintReadOnly, Category="Combat") int32 Ammo = 10;
	UPROPERTY(BlueprintReadOnly, Category="Combat") int32 Reserve = 60;
	UPROPERTY(BlueprintReadOnly, Category="Combat") bool bReloading = false;
	UPROPERTY(BlueprintReadOnly, Category="Waves") int32 Wave = 0;
	UPROPERTY(BlueprintReadOnly, Category="Waves") int32 Kills = 0;
	bool ConsumeShot();
	bool IsEquipping() const;
	UPROPERTY(EditAnywhere, Category="Weapons") TArray<FTPSWeapon> Weapons;
	UPROPERTY(BlueprintReadOnly, Category="Weapons") int32 WeaponIndex = 0;
	const FTPSWeapon* GetWeapon() const { return Weapons.IsValidIndex(WeaponIndex) ? &Weapons[WeaponIndex] : nullptr; }
	void EquipWeapon(int32 Index);
	void EquipRifle() { EquipWeapon(0); }
	void EquipSniper() { EquipWeapon(1); }
	void NextWeapon() { if (Weapons.Num()) EquipWeapon((WeaponIndex + 1) % Weapons.Num()); }
	void Reload();
	void Restart();
	bool IsDead() const { return Health <= 0; }
	int32 LivingEnemies() const;
	float HitMarkerUntil = 0;
	float NextWaveAt = 0;
	FString WaveStatus;
	UPROPERTY(BlueprintReadOnly, Category="Progression") int32 Credits = 0;
	UPROPERTY(BlueprintReadOnly, Category="Progression") int32 Headshots = 0;
	UPROPERTY(BlueprintReadOnly, Category="Progression") bool bUpgradePhase = false;
	UPROPERTY(BlueprintReadOnly, Category="Progression") int32 DamageLevel = 0;
	UPROPERTY(BlueprintReadOnly, Category="Progression") int32 ReloadLevel = 0;
	UPROPERTY(BlueprintReadOnly, Category="Progression") int32 HealthLevel = 0;
	float HeadshotMarkerUntil = 0;
	float NoticeUntil = 0;
	FString Notice;
	void RegisterKill(bool bHeadshot);
	bool CollectHealth(float Amount = 25);
	bool CollectAmmo();
	void BeginIntermission();
	bool BuyUpgrade(int32 Type);
	void BuyDamage() { BuyUpgrade(0); }
	void BuyReload() { BuyUpgrade(1); }
	void BuyHealth() { BuyUpgrade(2); }
	int32 UpgradeCost(int32 Type) const;
	void ShowNotice(const FString& Message);
private:
	void UpdateWeaponStats();
	float EquipUntil = 0;
	void ApplyWeapon();
	TArray<int32> StoredAmmo;
	TArray<int32> StoredReserve;
	TArray<float> StoredNextShot;
	UFUNCTION() void ReceiveDamage(AActor* Actor, float Damage, const UDamageType* Type, AController* Instigator, AActor* Causer);
	void StartWave();
	void FinishReload();
	float NextShotAt = 0;
	FTimerHandle ReloadTimer;
	TArray<TWeakObjectPtr<ATPSWaveEnemy>> Enemies;
	bool bHadEnemies = false;
};
