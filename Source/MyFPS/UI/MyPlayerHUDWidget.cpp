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

	const float HealthPercent = CachedCurrentHealth / CachedMaxHealth;
	BP_OnHealthChanged(CachedCurrentHealth, CachedMaxHealth, HealthPercent);
}

void UMyPlayerHUDWidget::UpdateAmmo(bool bInHasWeapon, int32 InCurrentAmmo, int32 InReserveAmmo)
{
	bCachedHasWeapon = bInHasWeapon;
	CachedCurrentAmmo = FMath::Max(0, InCurrentAmmo);
	CachedReserveAmmo = FMath::Max(0, InReserveAmmo);

	RefreshAmmoWidgets();

	BP_OnAmmoChanged(bCachedHasWeapon, CachedCurrentAmmo, CachedReserveAmmo);
}

void UMyPlayerHUDWidget::UpdateFireMode(bool bInHasWeapon, EMyWeaponFireMode InFireMode)
{
	bCachedHasWeapon = bInHasWeapon;
	CachedFireMode = InFireMode;

	RefreshFireModeWidgets();

	BP_OnFireModeChanged(bCachedHasWeapon, CachedFireMode);
}

void UMyPlayerHUDWidget::UpdateInteractionPrompt(bool bInVisible, const FText& InPromptText)
{
	bCachedInteractionVisible = bInVisible && InPromptText.IsEmpty() == false;
	CachedInteractionText = bCachedInteractionVisible ? InPromptText : FText::GetEmpty();

	RefreshInteractionWidgets();

	BP_OnInteractionPromptChanged(bCachedInteractionVisible, CachedInteractionText);
}

void UMyPlayerHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (HealthProgressBar == nullptr)
	{
		HealthProgressBar = Cast<UProgressBar>(GetWidgetFromName(TEXT("HealthProgressBar")));
	}

	if (HealthText == nullptr)
	{
		HealthText = Cast<UTextBlock>(GetWidgetFromName(TEXT("HealthText")));
	}

	if (AmmoContainer == nullptr)
	{
		AmmoContainer = GetWidgetFromName(TEXT("AmmoContainer"));
	}

	if (FireModeText == nullptr)
	{
		FireModeText = Cast<UTextBlock>(GetWidgetFromName(TEXT("FireModeText")));
	}

	if (AmmoText == nullptr)
	{
		AmmoText = Cast<UTextBlock>(GetWidgetFromName(TEXT("AmmoText")));
	}

	if (InteractionContainer == nullptr)
	{
		InteractionContainer = GetWidgetFromName(TEXT("InteractionContainer"));
	}

	if (InteractionPromptText == nullptr)
	{
		InteractionPromptText = Cast<UTextBlock>(GetWidgetFromName(TEXT("InteractionPromptText")));
	}

	RefreshHealthWidgets();
	RefreshAmmoWidgets();
	RefreshFireModeWidgets();
	RefreshInteractionWidgets();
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
