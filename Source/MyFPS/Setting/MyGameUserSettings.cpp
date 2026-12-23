#include "Setting/MyGameUserSettings.h"

#include "Engine/Engine.h"
#include "Math/UnrealMathUtility.h"

UMyGameUserSettings::UMyGameUserSettings()
{
	SetToDefaults();
}

void UMyGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();

	MouseSensitivity = DefaultMouseSensitivity;
}

UMyGameUserSettings* UMyGameUserSettings::Get()
{
	return GEngine ? Cast<UMyGameUserSettings>(GEngine->GetGameUserSettings()) : nullptr;
}

void UMyGameUserSettings::SetMouseSensitivity(float InSensitivity)
{
	if (FMath::IsFinite(InSensitivity) == false)
	{
		return;
	}

	const float ClampedSensitivity = FMath::Clamp(InSensitivity, MinMouseSensitivity, MaxMouseSensitivity);
	if (FMath::IsNearlyEqual(MouseSensitivity, ClampedSensitivity))
	{
		return;
	}

	MouseSensitivity = ClampedSensitivity;
	SaveSettings();
}
