#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TPSWaveEnemy.generated.h"

UENUM(BlueprintType)
enum class ETPSEnemyState : uint8
{
	Idle,
	Chase,
	Attack,
	HitReaction,
	Dead
};

UCLASS()
class TPSPROJECT_API ATPSWaveEnemy : public ACharacter
{
	GENERATED_BODY()
public:
	ATPSWaveEnemy();
void ConfigureRifleEnemy();
UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat") bool bRifleEnemy = false;
	virtual void Tick(float DeltaTime) override;
	virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* DamageInstigator, AActor* Causer) override;
	UPROPERTY(EditAnywhere, Category="Combat") float Health = 100;
	UPROPERTY(EditAnywhere, Category="Combat") float AttackDamage = 12;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="AI") ETPSEnemyState State = ETPSEnemyState::Idle;
	UPROPERTY(EditAnywhere, Category="AI", meta=(ClampMin="1")) float AttackRange = 150;
	UPROPERTY(EditAnywhere, Category="AI", meta=(ClampMin="0")) float AttackWindup = .35f;
	UPROPERTY(EditAnywhere, Category="AI", meta=(ClampMin="0.1")) float AttackDuration = 1;
	UPROPERTY(EditAnywhere, Category="AI", meta=(ClampMin="0")) float HitRecoveryTime = .3f;
	UPROPERTY() TObjectPtr<AActor> Target;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat") TObjectPtr<class USphereComponent> HeadHitbox;
	UPROPERTY(VisibleAnywhere, Category="Combat") TObjectPtr<class UCapsuleComponent> BodyHitbox;
	UPROPERTY(EditAnywhere, Category="Combat", meta=(ClampMin="1")) float HeadshotMultiplier = 2;
private:
	void ChangeState(ETPSEnemyState NewState);
	bool HasLivingTarget() const;
	bool CanSeeTarget() const;
	void ChaseTarget();
	void StopMoving();
void FireRifle();
	float StateElapsed = 0;
	bool bAttackApplied = false;
	UPROPERTY() TObjectPtr<class UAnimSequence> HitAnimation;
	UPROPERTY() TObjectPtr<class UAnimSequence> WalkAnimation;
	UPROPERTY() TObjectPtr<class UAnimSequence> AttackAnimation;
	UPROPERTY() TObjectPtr<class UAnimSequence> DeathAnimation;
	UPROPERTY() TObjectPtr<class UAnimSequence> IdleAnimation;
	UPROPERTY() TObjectPtr<class UAnimSequence> ActiveAnimation;
	void PlayAnimation(UAnimSequence* Animation, bool bLoop);
	UPROPERTY() TObjectPtr<class UTextRenderComponent> HealthLabel;
	float NextMoveAt = 0;
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> RifleMesh;
	UPROPERTY() TObjectPtr<class UAnimSequence> RifleIdle;
	UPROPERTY() TObjectPtr<class UAnimSequence> RifleWalk;
	UPROPERTY() TObjectPtr<class USoundBase> RifleSound;
	UPROPERTY() TObjectPtr<class UParticleSystem> ShotEffect;
};
