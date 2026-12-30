#include "UI/MyPlayerHUDWidget.h"

#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Styling/SlateColor.h"

#include "Weapon/MyWeapon.h"

void UMyPlayerHUDWidget::UpdateHealth(float InCurrentHealth, float InMaxHealth)
{
	CachedMaxHealth = FMath::Max(1.0f, InMaxHealth);
	CachedCurrentHealth = FMath::Clamp(InCurrentHealth, 0.0f, CachedMaxHealth);

	RefreshHealthWidgets();
}

void UMyPlayerHUDWidget::UpdateAmmo(bool bInHasWeapon, int32 InCurrentAmmo, int32 InReserveAmmo)
{
	bCachedHasWeapon = bInHasWeapon;
	CachedCurrentAmmo = FMath::Max(0, InCurrentAmmo);
	CachedReserveAmmo = FMath::Max(0, InReserveAmmo);

	RefreshAmmoWidgets();
}

void UMyPlayerHUDWidget::UpdateFireMode(bool bInHasWeapon, EMyWeaponFireMode InFireMode)
{
	bCachedHasWeapon = bInHasWeapon;
	CachedFireMode = InFireMode;

	RefreshFireModeWidgets();
}

void UMyPlayerHUDWidget::UpdateThrowable(bool bInHasThrowable, const FText& InThrowableName, int32 InThrowableCount)
{
	bCachedHasThrowable = bInHasThrowable;
	CachedThrowableName = bInHasThrowable ? InThrowableName : FText::GetEmpty();
	CachedGrenadeCount = bInHasThrowable ? FMath::Max(0, InThrowableCount) : 0;

	RefreshGrenadeWidgets();
}

void UMyPlayerHUDWidget::UpdateInteractionPrompt(bool bInVisible, const FText& InPromptText)
{
	bCachedInteractionVisible = bInVisible && InPromptText.IsEmpty() == false;
	CachedInteractionText = bCachedInteractionVisible ? InPromptText : FText::GetEmpty();

	RefreshInteractionWidgets();
}

void UMyPlayerHUDWidget::UpdateCrosshair(bool bInVisible, float InOpacity)
{
	CachedCrosshairOpacity = FMath::Clamp(InOpacity, 0.0f, 1.0f);
	bCachedCrosshairVisible = bInVisible && CachedCrosshairOpacity > KINDA_SMALL_NUMBER;

	RefreshCrosshairWidgets();
}

void UMyPlayerHUDWidget::UpdateRespawnCountdown(bool bInVisible, float InRemainingSeconds)
{
	const bool bNewVisible = bInVisible && InRemainingSeconds > 0.0f;
	const int32 NewDisplaySeconds = bNewVisible ? FMath::Max(1, FMath::CeilToInt(InRemainingSeconds)) : 0;
	if (bCachedRespawnVisible == bNewVisible && CachedRespawnSeconds == NewDisplaySeconds)
	{
		return;
	}

	bCachedRespawnVisible = bNewVisible;
	CachedRespawnSeconds = NewDisplaySeconds;
	RefreshRespawnWidgets();
}

void UMyPlayerHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshHealthWidgets();
	RefreshAmmoWidgets();
	RefreshFireModeWidgets();
	RefreshGrenadeWidgets();
	RefreshInteractionWidgets();
	RefreshCrosshairWidgets();
	RefreshRespawnWidgets();
}

void UMyPlayerHUDWidget::RefreshHealthWidgets()
{
	const float SafeMaxHealth = FMath::Max(1.0f, CachedMaxHealth);
	const float HealthPercent = FMath::Clamp(CachedCurrentHealth / SafeMaxHealth, 0.0f, 1.0f);

	if (HealthProgressBar)
	{
		HealthProgressBar->SetPercent(HealthPercent);

		const FLinearColor FillColor = (HealthPercent <= 0.30f)
			? FLinearColor(0.88f, 0.22f, 0.22f, 1.0f)
			: FLinearColor(0.20f, 0.80f, 0.45f, 1.0f);
		HealthProgressBar->SetFillColorAndOpacity(FillColor);
	}

	if (HealthText)
	{
		const int32 RoundedCurrentHealth = FMath::CeilToInt(CachedCurrentHealth);
		const int32 RoundedMaxHealth = FMath::RoundToInt(SafeMaxHealth);
		HealthText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), RoundedCurrentHealth, RoundedMaxHealth)));
	}
}

void UMyPlayerHUDWidget::RefreshAmmoWidgets()
{
	if (AmmoContainer)
	{
		AmmoContainer->SetVisibility(bCachedHasWeapon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (AmmoText)
	{
		AmmoText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), CachedCurrentAmmo, CachedReserveAmmo)));

		const FLinearColor TextColor = (CachedCurrentAmmo <= 0)
			? FLinearColor(0.92f, 0.28f, 0.28f, 1.0f)
			: FLinearColor::White;
		AmmoText->SetColorAndOpacity(FSlateColor(TextColor));
	}
}

void UMyPlayerHUDWidget::RefreshFireModeWidgets()
{
	if (FireModeText == nullptr)
	{
		return;
	}

	FireModeText->SetVisibility(bCachedHasWeapon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (bCachedHasWeapon == false)
	{
		return;
	}

	const bool bIsAutoMode = (CachedFireMode == EMyWeaponFireMode::Auto);
	FireModeText->SetText(FText::FromString(bIsAutoMode ? TEXT("AUTO") : TEXT("SINGLE")));

	const FLinearColor ModeColor = bIsAutoMode
		? FLinearColor(0.48f, 0.84f, 1.0f, 1.0f)
		: FLinearColor(0.84f, 0.88f, 0.94f, 1.0f);
	FireModeText->SetColorAndOpacity(FSlateColor(ModeColor));
}

void UMyPlayerHUDWidget::RefreshGrenadeWidgets()
{
	if (GrenadeContainer)
	{
		GrenadeContainer->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	if (GrenadeLabel)
	{
		const FString LabelString = (bCachedHasThrowable && CachedThrowableName.IsEmpty() == false)
			? FString::Printf(TEXT("%s [Q]"), *CachedThrowableName.ToString().ToUpper())
			: FString(TEXT("THROW [Q]"));
		GrenadeLabel->SetText(FText::FromString(LabelString));
	}

	if (GrenadeCountText)
	{
		GrenadeCountText->SetText(FText::AsNumber(CachedGrenadeCount));

		const FLinearColor CountColor = (bCachedHasThrowable == false || CachedGrenadeCount <= 0)
			? FLinearColor(0.55f, 0.60f, 0.68f, 1.0f)
			: FLinearColor::White;
		GrenadeCountText->SetColorAndOpacity(FSlateColor(CountColor));
	}
}

void UMyPlayerHUDWidget::RefreshInteractionWidgets()
{
	if (InteractionContainer)
	{
		InteractionContainer->SetVisibility(
			bCachedInteractionVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (InteractionPromptText)
	{
		InteractionPromptText->SetText(CachedInteractionText);
	}
}

void UMyPlayerHUDWidget::RefreshCrosshairWidgets()
{
	if (CrosshairContainer == nullptr)
	{
		return;
	}

	CrosshairContainer->SetVisibility(
		bCachedCrosshairVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (bCachedCrosshairVisible)
	{
		CrosshairContainer->SetRenderOpacity(CachedCrosshairOpacity);
	}
}

void UMyPlayerHUDWidget::RefreshRespawnWidgets()
{
	if (RespawnContainer)
	{
		RespawnContainer->SetVisibility(
			bCachedRespawnVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (RespawnCountdownText && bCachedRespawnVisible)
	{
		RespawnCountdownText->SetText(
			FText::FromString(FString::Printf(TEXT("%d초 후 부활"), CachedRespawnSeconds)));
	}
}
