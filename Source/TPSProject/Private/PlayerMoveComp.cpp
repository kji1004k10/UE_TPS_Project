// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerMoveComp.h"
#include "GameFramework/Pawn.h"
#include "TPSPlayer.h"
#include "TPSCombatComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"


// Sets default values for this component's properties
UPlayerMoveComp::UPlayerMoveComp()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}

void UPlayerMoveComp::Move(float Forward, float Right)
{
	if (auto Pawn = Cast<APawn>(GetOwner()))
	{
		const FRotator Yaw(0, Pawn->GetControlRotation().Yaw, 0);
		Pawn->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Forward);
		Pawn->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Right);
	}
}


// Called when the game starts
void UPlayerMoveComp::BeginPlay()
{
	Super::BeginPlay();
	if (auto Player = Cast<ATPSPlayer>(GetOwner())) Player->GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;

	// ...
	
}


// Called every frame
void UPlayerMoveComp::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (auto Player = Cast<ATPSPlayer>(GetOwner()))
	{
		if (auto PC = Cast<APlayerController>(Player->GetController()))
			bSprintHeld = PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
		auto Movement = Player->GetCharacterMovement();
		const bool bCanSprint = bSprintHeld && !Player->bAiming && !Player->CombatComp->IsDead() && Movement->IsMovingOnGround();
		Movement->MaxWalkSpeed = bCanSprint ? FMath::Max(WalkSpeed, SprintSpeed) : WalkSpeed;
		bIsSprinting = bCanSprint && Player->GetVelocity().SizeSquared2D() > 100;
	}

	// ...
}

void UPlayerMoveComp::StartSprint() { bSprintHeld = true; }
void UPlayerMoveComp::StopSprint() { bSprintHeld = false; }

