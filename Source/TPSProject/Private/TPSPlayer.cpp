// Fill out your copyright notice in the Description page of Project Settings.


#include "Public/TPSPlayer.h"

#include "PlayerAnim.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWaveProcedural.h"
#include "TPSCombatComponent.h"
#include "Particles/ParticleSystem.h"
#include "PlayerMoveComp.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"


// Sets default values
ATPSPlayer::ATPSPlayer()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	
	// Mesh data 할당
	ConstructorHelpers::FObjectFinder<USkeletalMesh> TempMesh(TEXT("'/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple'"));
	if (TempMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(TempMesh.Object);
		GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -90.0f));
		GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	}
	
	// camera 관련 컴포넌트 추가 
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->SetRelativeLocation(FVector(0.0f, 0.0f, 60.0f));
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);
	
	SniperGunComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SniperGunComp"));
	SniperGunComp->SetupAttachment(GetMesh(), TEXT("hand_rSocket"));
	
	ConstructorHelpers::FObjectFinder<UStaticMesh> TempGun(TEXT("/Script/Engine.StaticMesh'/Game/SniperGun/sniper11.sniper11'"));
	if (TempGun.Succeeded())
	{
		SniperGunComp->SetStaticMesh(TempGun.Object);
		// 배치
		SniperGunComp->SetRelativeLocation(FVector(-33.475898,9.059893,-4.253204));
		SniperGunComp->SetRelativeRotation(FRotator(12.874484,81.148078,7.023060));
		SniperGunComp->SetRelativeScale3D(FVector(0.187500,0.187500,0.187500));
	}
	
	// UI load
	ConstructorHelpers::FClassFinder<UUserWidget> TempUI(TEXT("/Script/UMGEditor.WidgetBlueprint'/Game/UI/WBP_Crosshair.WBP_Crosshair_C'"));
	if (TempUI.Succeeded())
	{
		CrosshairUIWidget = TempUI.Class;
	}
	
	// 월드에 Instance로 등록하면 자동으로 PlayerController가
	// Possess 한다.
	AutoPossessPlayer = EAutoReceiveInput::Player0;
	
	// 몇단 점프까지 할지 지정
	JumpMaxCount = 2;
	ConstructorHelpers::FObjectFinder<UParticleSystem> Impact(TEXT("/Game/StarterContent/Particles/P_Sparks.P_Sparks"));
	if (Impact.Succeeded()) BulletEffect = Impact.Object;
	
	PlayerMoveComp = CreateDefaultSubobject<UPlayerMoveComp>(TEXT("PlayerMoveComp"));
	CombatComp = CreateDefaultSubobject<UTPSCombatComponent>(TEXT("CombatComp"));
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FirstPersonMesh"));
	FirstPersonMesh->SetupAttachment(Camera);
	FirstPersonMesh->SetRelativeLocation(FVector(25, 0, -175));
	FirstPersonMesh->SetRelativeRotation(FRotator(0, -90, 0));
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FirstPersonMesh->SetCastShadow(false);
	FirstPersonMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	FirstPersonMesh->SetVisibility(false);
	FirstPersonGun = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FirstPersonGun"));
	FirstPersonGun->SetupAttachment(FirstPersonMesh, TEXT("hand_rSocket"));
	FirstPersonGun->SetOnlyOwnerSee(true);
	FirstPersonGun->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FirstPersonGun->SetCastShadow(false);
	FirstPersonGun->SetVisibility(false);
	ConstructorHelpers::FObjectFinder<UAnimSequence> Equip(TEXT("/Game/Characters/Mannequins/Anims/Rifle/MM_Rifle_Equip.MM_Rifle_Equip"));
	ConstructorHelpers::FObjectFinder<UAnimSequence> Reload(TEXT("/Game/Characters/Mannequins/Anims/Rifle/MM_Rifle_Reload.MM_Rifle_Reload"));
	ConstructorHelpers::FObjectFinder<USoundBase> Shot(TEXT("/Game/SniperGun/Rifle.Rifle"));
	EquipAnimation = Equip.Object; ReloadAnimation = Reload.Object; ShotSound = Shot.Object;
}

// Called when the game starts or when spawned
void ATPSPlayer::BeginPlay()
{
	Super::BeginPlay();
	
	// crosshair instance 생성
	CrosshairUI = CrosshairUIWidget ? CreateWidget(GetWorld(), CrosshairUIWidget) : nullptr;
	if (CrosshairUI) CrosshairUI->AddToViewport();
	// sniper instance 생성
	SniperUI = SniperUIWidget ? CreateWidget(GetWorld(), SniperUIWidget) : nullptr;
	FirstPersonMesh->SetSkeletalMesh(GetMesh()->GetSkeletalMeshAsset());
	FirstPersonMesh->SetAnimInstanceClass(GetMesh()->GetAnimClass());
	FirstPersonMesh->HideBoneByName(TEXT("head"), EPhysBodyOp::PBO_None);
	FirstPersonMesh->HideBoneByName(TEXT("thigh_l"), EPhysBodyOp::PBO_None);
	FirstPersonMesh->HideBoneByName(TEXT("thigh_r"), EPhysBodyOp::PBO_None);
	FirstPersonGun->SetStaticMesh(SniperGunComp->GetStaticMesh());
	FirstPersonGun->SetRelativeTransform(SniperGunComp->GetRelativeTransform());
	ThirdPersonCameraTransform = Camera->GetRelativeTransform();
	bThirdPersonCameraControlRotation = Camera->bUsePawnControlRotation;
	bThirdPersonControllerYaw = bUseControllerRotationYaw;
	bOriginalMeshOwnerNoSee = GetMesh()->bOwnerNoSee;
	bOriginalGunOwnerNoSee = SniperGunComp->bOwnerNoSee;
	RefreshWeaponView();
}

// Called every frame
void ATPSPlayer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
if (auto PC = Cast<APlayerController>(GetController())) { if (!PC->IsInputKeyDown(EKeys::LeftMouseButton)) StopFire(); }
if (bFireHeld && CombatComp->GetWeapon() && CombatComp->GetWeapon()->bAutomatic) Fire();
	// Reconcile held input after focus changes so zoom cannot remain latched.
	if (auto PC = Cast<APlayerController>(GetController()))
	{
		if (bAiming && (!PC->IsInputKeyDown(EKeys::RightMouseButton) || CombatComp->IsDead())) StopAim();
	}
	UpdateAimView();
}

// Called to bind functionality to input
void ATPSPlayer::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	
	// 입력 액션과 함수 바인딩
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &ATPSPlayer::Turn);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &ATPSPlayer::LookUp);
	PlayerInputComponent->BindAxis(TEXT("Horizontal"), this, &ATPSPlayer::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("Vertical"), this, &ATPSPlayer::MoveForward);
	PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &ATPSPlayer::PlayerJump);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &ATPSPlayer::StartFire);
PlayerInputComponent->BindAction(TEXT("Fire"), IE_Released, this, &ATPSPlayer::StopFire);
PlayerInputComponent->BindKey(EKeys::One, IE_Pressed, CombatComp, &UTPSCombatComponent::EquipRifle);
PlayerInputComponent->BindKey(EKeys::Two, IE_Pressed, CombatComp, &UTPSCombatComponent::EquipSniper);
PlayerInputComponent->BindKey(EKeys::F1, IE_Pressed, CombatComp, &UTPSCombatComponent::BuyDamage);
PlayerInputComponent->BindKey(EKeys::F2, IE_Pressed, CombatComp, &UTPSCombatComponent::BuyReload);
PlayerInputComponent->BindKey(EKeys::F3, IE_Pressed, CombatComp, &UTPSCombatComponent::BuyHealth);
PlayerInputComponent->BindKey(EKeys::Q, IE_Pressed, CombatComp, &UTPSCombatComponent::NextWeapon);
	// sniper 조준 모드
	PlayerInputComponent->BindAction(TEXT("Aim"), IE_Pressed, this, &ATPSPlayer::StartAim);
	PlayerInputComponent->BindAction(TEXT("Aim"), IE_Released, this, &ATPSPlayer::StopAim);
	PlayerInputComponent->BindKey(EKeys::V, IE_Pressed, this, &ATPSPlayer::TogglePerspective);
	PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, CombatComp, &UTPSCombatComponent::Reload);
	PlayerInputComponent->BindKey(EKeys::Enter, IE_Pressed, CombatComp, &UTPSCombatComponent::Restart);
}

void ATPSPlayer::Turn(float Value)
{
	// 마우스 좌우 입력값 받아서 회전시키기
	AddControllerYawInput(Value);
}

void ATPSPlayer::LookUp(float Value)
{
	// 상하 회전
	AddControllerPitchInput(Value);
}

void ATPSPlayer::MoveForward(float Value)
{
	if (!CombatComp->IsDead()) PlayerMoveComp->Move(Value, 0);
}

void ATPSPlayer::MoveRight(float Value)
{
	if (!CombatComp->IsDead()) PlayerMoveComp->Move(0, Value);
}

void ATPSPlayer::PlayerJump()
{
	if (!CombatComp->IsDead()) Jump();
}

// 사용자가 발사버튼을 누르면 총을 쏜다.
void ATPSPlayer::Fire()
{
	if (!CombatComp->ConsumeShot()) return;
	if (ShotSound) UGameplayStatics::PlaySound2D(this, ShotSound, .65f, CombatComp->GetWeapon()->bScope ? .8f : 1.f);
	if (auto FirstAnim = Cast<UPlayerAnim>(FirstPersonMesh->GetAnimInstance())) FirstAnim->PlayFireAnimation();
	// Animation 재생
	auto anim = Cast<UPlayerAnim>(GetMesh()->GetAnimInstance());
	if (anim)
	{
		anim->PlayFireAnimation();
	}
	
	FHitResult HitInfo;
	FVector StartLocation = Camera->GetComponentLocation();
	FVector EndLocation = StartLocation + Camera->GetForwardVector() * 50000;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	
	// 총을 쏜다.
	bool bHit = GetWorld()->LineTraceSingleByChannel(HitInfo, StartLocation, EndLocation, ECC_Visibility, Params);

	// 충돌했을 때
	if (bHit)
	{
		UGameplayStatics::ApplyPointDamage(HitInfo.GetActor(), CombatComp->ShotDamage, Camera->GetForwardVector(), HitInfo, GetController(), this, UDamageType::StaticClass());
		// Hit markers are issued only when an enemy accepts damage.
		// 파편 재생
		if (BulletEffect)
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), BulletEffect, HitInfo.Location);
		
		// 물체 날려 버리기
		// -> 부딪힌 물체가 Simulate Physics 활성화 돼있다면
		if (HitInfo.GetComponent() && HitInfo.GetComponent()->IsSimulatingPhysics())
		{
			HitInfo.GetComponent()->AddImpulseAtLocation(Camera->GetForwardVector() * 1000000, HitInfo.Location);
		}
	}
}

void ATPSPlayer::Aim()
{
	bAiming = !bAiming;
	UpdateAimView();
}

bool ATPSPlayer::IsRifleAiming() const
{
	return bAiming && CombatComp->GetWeapon() && !CombatComp->GetWeapon()->bScope
		&& !CombatComp->bReloading && !CombatComp->IsEquipping() && !CombatComp->IsDead();
}

void ATPSPlayer::UpdateAimView()
{
	const bool bRifleADS = IsRifleAiming();
	const bool bCameraFirstPerson = bFirstPerson || bRifleADS;
	if (bCameraFirstPerson)
	{
		if (Camera->GetAttachParent()!=RootComponent)
			Camera->AttachToComponent(RootComponent,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		Camera->SetRelativeLocation(FirstPersonOffset);
		Camera->SetRelativeRotation(FRotator::ZeroRotator);
		Camera->bUsePawnControlRotation=true;
		bUseControllerRotationYaw=true;
	}
	else
	{
		if (Camera->GetAttachParent()!=SpringArm)
			Camera->AttachToComponent(SpringArm,FAttachmentTransformRules::SnapToTargetNotIncludingScale,USpringArmComponent::SocketName);
		Camera->SetRelativeTransform(ThirdPersonCameraTransform);
		Camera->bUsePawnControlRotation=bThirdPersonCameraControlRotation;
		bUseControllerRotationYaw=bThirdPersonControllerYaw;
	}
	GetMesh()->SetOwnerNoSee(bCameraFirstPerson || bOriginalMeshOwnerNoSee);
	SniperGunComp->SetOwnerNoSee(bCameraFirstPerson || bOriginalGunOwnerNoSee);
	const bool bScope=bAiming && CombatComp->GetWeapon() && CombatComp->GetWeapon()->bScope;
	const bool bShowArms=bCameraFirstPerson && !bScope;
	FirstPersonMesh->SetVisibility(bShowArms);
	FirstPersonGun->SetVisibility(bShowArms);
	if (bRifleADS)
	{
		// Align the complete arms rig, preserving the hand-to-gun grip.
		// Rifle local +X is forward; the front sight tip is at local Z=18.25 cm.
		const FTransform GunInArms=FirstPersonGun->GetRelativeTransform()
			* FirstPersonMesh->GetSocketTransform(TEXT("hand_rSocket"),RTS_Component);
		const FTransform DesiredGun(FQuat::Identity,FVector(28,0,-18.25f));
		FirstPersonMesh->SetRelativeTransform(GunInArms.Inverse()*DesiredGun);
	}
	else FirstPersonMesh->SetRelativeTransform(FTransform(FRotator(0,-90,0),FVector(25,0,-175)));
	Camera->SetFieldOfView(bAiming ? AimFOV : (bFirstPerson ? FirstPersonFOV : ThirdPersonFOV));
	if (bScope && SniperUI)
	{
		if (!SniperUI->IsInViewport()) SniperUI->AddToViewport();
	}
	else if (SniperUI && SniperUI->IsInViewport()) SniperUI->RemoveFromParent();
	if (bRifleADS || bScope)
	{
		if (CrosshairUI && CrosshairUI->IsInViewport()) CrosshairUI->RemoveFromParent();
	}
	else if (CrosshairUI && !CrosshairUI->IsInViewport()) CrosshairUI->AddToViewport();
}
void ATPSPlayer::StartAim()
{
	if (!CombatComp->IsDead() && !CombatComp->bUpgradePhase && !CombatComp->IsEquipping() && !bAiming) Aim();
}

void ATPSPlayer::StopAim()
{
	if (bAiming) Aim();
}

void ATPSPlayer::TogglePerspective()
{
	if (CombatComp->IsDead()) return;
	bFirstPerson = !bFirstPerson;
	UpdateAimView();
}
void ATPSPlayer::StartFire() { bFireHeld=true; Fire(); }
void ATPSPlayer::StopFire() { bFireHeld=false; }
void ATPSPlayer::RefreshWeaponView()
{
	if (const auto Weapon=CombatComp->GetWeapon())
	{
		AimFOV=FMath::Clamp(Weapon->ZoomFOV, 10.f, 120.f);
		if (Weapon->Mesh)
		{
			for (auto Gun : {SniperGunComp, FirstPersonGun})
			{
				Gun->SetStaticMesh(Weapon->Mesh);
				Gun->SetRelativeTransform(Weapon->GripTransform);
				Gun->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
		}
	}
	UpdateAimView();
}

void ATPSPlayer::PlayWeaponAnimation(UAnimSequence* Animation, float Duration)
{
	if (!Animation) return;
	const float Rate = Animation->GetPlayLength() / FMath::Max(.1f, Duration);
	for (auto MeshComponent : {GetMesh(), FirstPersonMesh})
		if (auto Anim = MeshComponent->GetAnimInstance())
			Anim->PlaySlotAnimationAsDynamicMontage(Animation, TEXT("DefaultSlot"), .12f, .12f, Rate);
}

void ATPSPlayer::CancelWeaponPresentation()
{
	if (ActionAudio) { ActionAudio->Stop(); ActionAudio = nullptr; }
	for (auto MeshComponent : {GetMesh(), FirstPersonMesh})
		if (auto Anim = MeshComponent->GetAnimInstance()) Anim->Montage_Stop(.1f);
}

void ATPSPlayer::PlayEquipPresentation()
{
	CancelWeaponPresentation();
	StopAim();
	PlayWeaponAnimation(EquipAnimation, .65f);
	PlayMechanicalSound(false);
}

void ATPSPlayer::PlayReloadPresentation(float Duration)
{
	CancelWeaponPresentation();
	PlayWeaponAnimation(ReloadAnimation, Duration);
	PlayMechanicalSound(true);
}

void ATPSPlayer::PlayMechanicalSound(bool bReload)
{
	// Short synthesized latch/slide sounds. No external audio files required.
	const int32 Rate = 22050;
	const float Duration = bReload ? .65f : .35f;
	const int32 Count = FMath::RoundToInt(Rate * Duration);
	TArray<int16> Samples; Samples.SetNumZeroed(Count);
	FRandomStream Random(1234);
	for (int32 Index=0; Index<Count; ++Index)
	{
		const float Time = static_cast<float>(Index)/Rate;
		float Value = 0;
		for (float Start : {0.f, bReload ? .22f : .12f})
		{
			const float T=Time-Start;
			if (T>=0 && T<.1f)
				Value += FMath::Exp(-T*65)*(Random.FRandRange(-.4f,.4f)+.35f*FMath::Sin(2*PI*1400*T));
		}
		Samples[Index]=static_cast<int16>(FMath::Clamp(Value,-1.f,1.f)*12000);
	}
	auto Sound=NewObject<USoundWaveProcedural>(this);
	Sound->SetSampleRate(Rate); Sound->NumChannels=1; Sound->Duration=Duration; Sound->bLooping=false;
	Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num()*sizeof(int16));
	ActionAudio=UGameplayStatics::SpawnSound2D(this, Sound, .7f);
	if (ActionAudio) ActionAudio->FadeOut(Duration, 0.f);
}
