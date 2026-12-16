#include "TPSSprintAssetsCommandlet.h"
#include "Animation/BlendSpace.h"
#include "Animation/AnimSequence.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#include "Engine/World.h"
#include "Components/SkeletalMeshComponent.h"

#if WITH_EDITOR
int32 BuildTPSArena();
#endif
int32 UTPSSprintAssetsCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	if (FParse::Param(*Params, TEXT("BuildArena"))) return BuildTPSArena();
if (FParse::Param(*Params, TEXT("WeaponCalibration")))
	{
		UWorld* World=UWorld::CreateWorld(EWorldType::Game, false);
		auto Actor=World->SpawnActor<AActor>();
		auto Mesh=NewObject<USkeletalMeshComponent>(Actor);
		Actor->SetRootComponent(Mesh);
		Mesh->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
		Mesh->RegisterComponent();
		Mesh->SetWorldRotation(FRotator(0,-90,0));
		auto Idle=LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS.MF_Rifle_Idle_ADS"));
		Mesh->PlayAnimation(Idle, true);
		Mesh->TickAnimation(.1f, false);
		Mesh->RefreshBoneTransforms();
		const auto Socket=Mesh->GetSocketTransform(TEXT("hand_rSocket"));
		const auto CorrectRotation=Socket.GetRotation().Inverse();
		UE_LOG(LogTemp, Display, TEXT("CALIBRATION Socket=%s GripRotation=%s Right=%s Left=%s"), *Socket.ToString(), *CorrectRotation.Rotator().ToString(), *Mesh->GetSocketLocation(TEXT("hand_r")).ToString(), *Mesh->GetSocketLocation(TEXT("hand_l")).ToString());
		World->DestroyWorld(false);
		return 0;
	}
	auto Blend = LoadObject<UBlendSpace>(nullptr, TEXT("/Game/Animations/BS_PlayerMove.BS_PlayerMove"));
	if (!Blend) return 1;
	FVector Forward(0,1,0), Right(1,0,0);
	for (const auto& Sample : Blend->GetBlendSamples())
	{
		if (!Sample.Animation) continue;
		if (Sample.Animation->GetName() == TEXT("MF_Rifle_Walk_Fwd")) Forward = Sample.SampleValue.GetSafeNormal();
		if (Sample.Animation->GetName() == TEXT("MF_Rifle_Walk_Right")) Right = Sample.SampleValue.GetSafeNormal();
	}
	const TCHAR* Directions[] = {TEXT("Fwd"), TEXT("Bwd"), TEXT("Right"), TEXT("Left"), TEXT("Fwd_Right"), TEXT("Fwd_Left"), TEXT("Bwd_Right"), TEXT("Bwd_Left")};
	const FVector Vectors[] = {Forward, -Forward, Right, -Right, (Forward+Right).GetSafeNormal(), (Forward-Right).GetSafeNormal(), (-Forward+Right).GetSafeNormal(), (-Forward-Right).GetSafeNormal()};
	TArray<UAnimSequence*> Clips;
	for (const TCHAR* Gait : {TEXT("Walk"), TEXT("Jog")})
		for (const TCHAR* Direction : Directions)
		{
			const FString Name = FString::Printf(TEXT("MF_Rifle_%s_%s"), Gait, Direction);
			auto Clip = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Characters/Mannequins/Anims/Rifle/%s/%s.%s"), Gait, *Name, *Name));
			if (!Clip) return 2;
			Clips.Add(Clip);
		}
	auto Idle = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS.MF_Rifle_Idle_ADS"));
	if (!Idle) return 3;
	Blend->Modify();
	for (int32 Axis=0; Axis<2; ++Axis)
	{
		auto& Parameter = const_cast<FBlendParameter&>(Blend->GetBlendParameter(Axis));
		Parameter.Min=-650; Parameter.Max=650; Parameter.GridNum=26; Parameter.bSnapToGrid=false;
	}
	while (Blend->GetNumberOfBlendSamples()) Blend->DeleteSample(Blend->GetNumberOfBlendSamples()-1);
	if (Blend->AddSample(Idle, FVector::ZeroVector) == INDEX_NONE) return 4;
	for (int32 Index=0; Index<Clips.Num(); ++Index)
		if (Blend->AddSample(Clips[Index], Vectors[Index%8] * (Index<8 ? 300.f : 650.f)) == INDEX_NONE) return 5;
	Blend->ValidateSampleData();
	Blend->ResampleData();
	Blend->PostEditChange();
	Blend->MarkPackageDirty();
	FSavePackageArgs Save; Save.TopLevelFlags=RF_Public|RF_Standalone; Save.SaveFlags=SAVE_NoError;
	const FString Filename=FPackageName::LongPackageNameToFilename(Blend->GetOutermost()->GetName(), FPackageName::GetAssetPackageExtension());
	if (!UPackage::SavePackage(Blend->GetOutermost(), Blend, *Filename, Save)) return 6;
	UE_LOG(LogTemp, Display, TEXT("Sprint blend space saved with %d samples"), Blend->GetNumberOfBlendSamples());
	return 0;
#else
	return 1;
#endif
}
