#pragma once

#include "InputModifiers.h"
#include "MyInputModifier_MouseSensitivity.generated.h"

UCLASS(NotBlueprintable, meta = (DisplayName = "My Mouse Sensitivity"))
class MYFPS_API UMyInputModifier_MouseSensitivity : public UInputModifier
{
	GENERATED_BODY()

protected:
	virtual FInputActionValue ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime) override;
};
