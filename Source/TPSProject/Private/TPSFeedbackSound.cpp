#include "TPSFeedbackSound.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"

void PlayTPSFeedback(UObject* Context, ETPSFeedback Kind)
{
	const auto Pawn=Cast<APawn>(Context);
	if (!Pawn || !Pawn->IsLocallyControlled()) return;
	const int32 Rate=24000;
	const bool Hurt=Kind==ETPSFeedback::Hurt;
	const float Duration=Hurt ? .22f : Kind==ETPSFeedback::Upgrade ? .48f : .28f;
	TArray<int16> Samples;
	Samples.SetNumZeroed(FMath::CeilToInt(Rate*Duration));
	FRandomStream Noise(471);
	for (int32 I=0;I<Samples.Num();++I)
	{
		const float T=float(I)/Rate;
		float Value=0;
		if (Hurt)
			Value=(.65f*FMath::Sin(2*PI*(145*T-130*T*T))+.25f*Noise.FRandRange(-1.f,1.f))*FMath::Exp(-20*T)*FMath::Min(1.f,T/.003f);
		else
		{
			const float Step=Kind==ETPSFeedback::Upgrade ? .11f : .09f;
			const int32 Note=FMath::Min(int32(T/Step),Kind==ETPSFeedback::Upgrade ? 3 : 2);
			const float Local=T-Note*Step;
			const float Base=Kind==ETPSFeedback::Ammo ? 520.f : Kind==ETPSFeedback::Health ? 740.f : 660.f;
			const float Ratios[]={1.f,1.25f,1.5f,2.f};
			Value=.45f*FMath::Sin(2*PI*Base*Ratios[Note]*Local)*FMath::Exp(-18*Local)*FMath::Min(1.f,Local/.005f);
		}
		Samples[I]=int16(FMath::Clamp(Value,-1.f,1.f)*25000);
	}
	auto Sound=NewObject<USoundWaveProcedural>(Context);
	Sound->SetSampleRate(Rate); Sound->NumChannels=1; Sound->Duration=Duration; Sound->bLooping=false;
	Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
	if (auto Audio=UGameplayStatics::SpawnSound2D(Context,Sound,.65f)) Audio->FadeOut(Duration,0.f);
}
