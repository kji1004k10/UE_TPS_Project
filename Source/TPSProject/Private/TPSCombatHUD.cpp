#include "TPSCombatHUD.h"
#include "TPSCombatComponent.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Font.h"
#include "Fonts/SlateFontInfo.h"
#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"
#include "GameFramework/PlayerController.h"

void ATPSCombatHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !PlayerOwner || !PlayerOwner->GetPawn()) return;
	auto Combat=PlayerOwner->GetPawn()->FindComponentByClass<UTPSCombatComponent>();
	if (!Combat) return;
	const float S=FMath::Max(.4f,FMath::Min(Canvas->ClipX/1280.f,Canvas->ClipY/720.f));
	const float W=Canvas->ClipX/S, H=Canvas->ClipY/S;
	const float Now=GetWorld()->GetTimeSeconds();
	const FLinearColor White(.96f,.98f,1.f), Muted(.65f,.73f,.82f), Cyan(.2f,.8f,1.f);
	const FLinearColor Red(1.f,.16f,.12f), Gold(1.f,.72f,.16f), Green(.22f,1.f,.58f);
	auto Rect=[&](FLinearColor Color,float X,float Y,float Width,float Height) { DrawRect(Color,X*S,Y*S,Width*S,Height*S); };
	auto Text=[&](const FString& Value,FLinearColor Color,float X,float Y,float Scale=1.f)
	{
		DrawText(Value,FLinearColor(0,0,0,.85f),(X+1)*S,(Y+1)*S,nullptr,Scale*S);
		DrawText(Value,Color,X*S,Y*S,nullptr,Scale*S);
	};
	auto Panel=[&](float X,float Y,float Width,float Height,FLinearColor Accent)
	{
		Rect(FLinearColor(.015f,.025f,.045f,.9f),X,Y,Width,Height);
		Rect(Accent,X,Y,4,Height);
	};
	// Engine-shipped fallback font includes Hangul; render at the final pixel size.
		if (!KoreanFont)
	{
		KoreanFont=NewObject<UFont>(this);
		KoreanFont->FontCacheType=EFontCacheType::Runtime;
		KoreanFont->LegacyFontSize=18;
		KoreanFont->GetMutableInternalCompositeFont()=FCompositeFont(NAME_None,FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
	}
auto Korean=[&](const FString& Value,FLinearColor Color,float PX,float PY,int32 Size)
		{
			const FSlateFontInfo Font(KoreanFont.Get(),FMath::Max(10,FMath::RoundToInt(Size*S)));
			FCanvasTextItem Item(FVector2D(PX*S,PY*S),FText::FromString(Value),Font,Color);
			Item.EnableShadow(FLinearColor::Black);
			Canvas->DrawItem(Item);
		};
		const float HealthFraction=FMath::Clamp(Combat->Health/FMath::Max(1.f,Combat->MaxHealth),0.f,1.f);
	const FLinearColor HealthColor=HealthFraction<=.3f ? Red : HealthFraction<=.6f ? Gold : Green;
	const bool LowAmmo=Combat->Ammo<=FMath::Max(1,FMath::CeilToInt(Combat->MagazineSize*.2f));
	const FLinearColor AmmoColor=LowAmmo ? (Combat->Ammo==0 ? Red : Gold) : White;
	const float Bottom=H-160;
	Panel(24,Bottom,300,136,HealthColor);
	Text(TEXT("HEALTH"),Muted,44,Bottom+12,1.1f);
	Text(FString::Printf(TEXT("%d"),FMath::CeilToInt(Combat->Health)),HealthColor,44,Bottom+31,3.6f);
	Text(FString::Printf(TEXT("/ %d HP"),FMath::CeilToInt(Combat->MaxHealth)),White,160,Bottom+55,1.25f);
	Rect(FLinearColor(.12f,.16f,.2f),44,Bottom+92,260,14);
	Rect(HealthColor,44,Bottom+92,260*HealthFraction,14);
	Text(HealthFraction<=.3f && !Combat->IsDead() ? TEXT("LOW HEALTH - FIND A HEALTH PICKUP") : TEXT("HEALTH STATUS"),HealthFraction<=.3f ? Red : Muted,44,Bottom+114,.85f);
	const float AmmoX=W-324;
	Panel(AmmoX,Bottom,300,136,LowAmmo ? AmmoColor : Cyan);
	Text(Combat->GetWeapon() ? Combat->GetWeapon()->Name.ToUpper() : TEXT("WEAPON"),Cyan,AmmoX+20,Bottom+12,1.1f);
	Text(FString::Printf(TEXT("%02d"),Combat->Ammo),AmmoColor,AmmoX+20,Bottom+31,3.6f);
	Text(FString::Printf(TEXT("/ %d"),Combat->MagazineSize),Muted,AmmoX+110,Bottom+57,1.2f);
	Text(TEXT("RESERVE"),Muted,AmmoX+207,Bottom+36,.85f);
	Text(FString::Printf(TEXT("%d"),Combat->Reserve),White,AmmoX+207,Bottom+56,1.7f);
	FString Status=TEXT("[R] RELOAD");
	if (Combat->bReloading) Status=TEXT("RELOADING...");
	else if (Combat->IsEquipping()) Status=TEXT("SWITCHING WEAPON...");
	else if (Combat->Ammo==0) Status=Combat->Reserve>0 ? TEXT("EMPTY - PRESS [R] TO RELOAD") : TEXT("OUT OF AMMO - FIND AMMO");
	else if (LowAmmo) Status=TEXT("LOW AMMO - PRESS [R] TO RELOAD");
	Text(Status,Combat->bReloading ? Cyan : LowAmmo ? AmmoColor : White,AmmoX+20,Bottom+92,1.f);
	Text(TEXT("[1] RIFLE   [2] SNIPER   [Q] SWITCH"),Muted,AmmoX+20,Bottom+114,.85f);
	Panel(24,24,294,90,Cyan);
	Text(FString::Printf(TEXT("WAVE %02d"),Combat->Wave),White,42,34,1.7f);
	Text(FString::Printf(TEXT("ENEMIES %d"),Combat->LivingEnemies()),Gold,178,41,1.1f);
	Text(FString::Printf(TEXT("KILLS %d    HEADSHOTS %d"),Combat->Kills,Combat->Headshots),Muted,42,68,1.f);
	if (!Combat->IsDead() && !Combat->bUpgradePhase && Combat->bEnableWaves && Combat->LivingEnemies()==0)
		Text(FString::Printf(TEXT("NEXT WAVE IN %d"),FMath::Max(0,FMath::CeilToInt(Combat->NextWaveAt-Now))),Cyan,42,91,.9f);
	Panel(W-234,24,210,54,Gold);
	Text(FString::Printf(TEXT("%d  CREDITS"),Combat->Credits),Gold,W-215,40,1.35f);
	const float X=W*.5f,Y=H*.5f;
	if (Now<Combat->HitMarkerUntil || Now<Combat->HeadshotMarkerUntil)
	{
		const bool Head=Now<Combat->HeadshotMarkerUntil;
		const FLinearColor Color=Head ? FLinearColor::Red : FLinearColor::Yellow;
		DrawLine((X-10)*S,(Y-10)*S,(X+10)*S,(Y+10)*S,Color,2*S);
		DrawLine((X-10)*S,(Y+10)*S,(X+10)*S,(Y-10)*S,Color,2*S);
		if (Head) Text(TEXT("HEADSHOT x2"),Color,X-55,Y-40);
	}
	if (Combat->bUpgradePhase && !Combat->IsDead())
	{
		const float Left=X-450,Top=Y-190;
		Panel(Left,Top,900,366,Gold);
		Korean(TEXT("웨이브 완료 · 증강 선택"),Gold,Left+24,Top+15,26);
		Korean(FString::Printf(TEXT("보유 크레딧  %d"),Combat->Credits),White,Left+620,Top+22,19);
		const TCHAR* Keys[]={TEXT("F1"),TEXT("F2"),TEXT("F3")};
		const TCHAR* Names[]={TEXT("공격력 강화"),TEXT("재장전 속도 강화"),TEXT("최대 체력 강화")};
		const TCHAR* Effects[]={TEXT("기본 공격력 +20%"),TEXT("기본 재장전 시간 -10%"),TEXT("최대 체력 +25 · 체력 25 회복")};
		const int32 Levels[]={Combat->DamageLevel,Combat->ReloadLevel,Combat->HealthLevel};
		for (int32 I=0;I<3;++I)
		{
			const float Row=Top+70+I*78;
			const bool Maxed=Levels[I]>=5;
			const bool Affordable=!Maxed && Combat->Credits>=Combat->UpgradeCost(I);
			const FLinearColor Accent=Affordable ? Cyan : Muted;
			Rect(FLinearColor(.055f,.08f,.115f,.96f),Left+20,Row,860,70);
			Rect(Accent,Left+20,Row,66,70);
			Korean(Keys[I],FLinearColor(.01f,.025f,.04f),Left+32,Row+17,25);
			Korean(Names[I],White,Left+108,Row+6,22);
			Korean(Effects[I],Muted,Left+108,Row+39,16);
			Korean(FString::Printf(TEXT("%d / 5 단계"),Levels[I]),Muted,Left+520,Row+22,18);
			const FString Cost=Maxed ? TEXT("최대 강화 완료") : FString::Printf(TEXT("%d 크레딧"),Combat->UpgradeCost(I));
			Korean(Cost,Affordable ? Gold : Muted,Left+680,Row+7,20);
			Korean(Maxed ? TEXT("구매 불가") : Affordable ? TEXT("키를 눌러 구매") : TEXT("크레딧 부족"),Affordable ? Cyan : Muted,Left+680,Row+39,15);
		}
		Korean(TEXT("Enter  다음 웨이브 시작"),Gold,Left+24,Top+316,22);
		Korean(TEXT("선택 없이 진행 가능 · 각 증강 최대 5단계"),Muted,Left+470,Top+323,15);
	}
	if (!Combat->IsDead() && Now<Combat->NoticeUntil)
	{
		Panel(X-230,H-68,460,40,Cyan);
		Korean(Combat->Notice,White,X-212,H-58,16);
	}
	if (Combat->IsDead())
	{
		Panel(X-230,Y-65,460,130,Red);
		Text(TEXT("GAME OVER"),Red,X-105,Y-46,2.f);
		Text(TEXT("[Enter] RESTART"),White,X-88,Y+12,1.3f);
	}
}
