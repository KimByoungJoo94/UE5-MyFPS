#include "Setting/MyInputModifier_MouseSensitivity.h"

#include "Math/UnrealMathUtility.h"
#include "Setting/MyGameUserSettings.h"

FInputActionValue UMyInputModifier_MouseSensitivity::ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime)
{
	const EInputActionValueType ValueType = CurrentValue.GetValueType();
	if (ValueType == EInputActionValueType::Boolean)
	{
		return CurrentValue;
	}

	const UMyGameUserSettings* UserSettings = UMyGameUserSettings::Get();
	if (UserSettings == nullptr)
	{
		return CurrentValue;
	}

	const float Sensitivity = FMath::Clamp(UserSettings->GetMouseSensitivity(), UMyGameUserSettings::MinMouseSensitivity, UMyGameUserSettings::MaxMouseSensitivity);

	if (ValueType == EInputActionValueType::Axis1D)
	{
		return FInputActionValue(CurrentValue.Get<float>() * Sensitivity);
	}

	if (ValueType == EInputActionValueType::Axis2D)
	{
		const FVector2D Value2D = CurrentValue.Get<FVector2D>();
		return FInputActionValue(FVector2D(Value2D.X * Sensitivity, Value2D.Y * Sensitivity));
	}

	const FVector Value3D = CurrentValue.Get<FVector>();
	return FInputActionValue(FVector(Value3D.X * Sensitivity, Value3D.Y * Sensitivity, Value3D.Z));
}
