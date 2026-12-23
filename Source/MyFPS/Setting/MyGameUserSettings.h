#pragma once

#include "GameFramework/GameUserSettings.h"
#include "MyGameUserSettings.generated.h"

UCLASS(Config = GameUserSettings, ConfigDoNotCheckDefaults)
class MYFPS_API UMyGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	static constexpr float DefaultMouseSensitivity = 1.0f;
	static constexpr float MinMouseSensitivity = 0.05f;
	static constexpr float MaxMouseSensitivity = 10.0f;

public:
	UMyGameUserSettings();

	virtual void SetToDefaults() override;

	static UMyGameUserSettings* Get();

	float GetMouseSensitivity() const { return MouseSensitivity; }
	void SetMouseSensitivity(float InSensitivity);

private:
	UPROPERTY(Config)
	float MouseSensitivity = DefaultMouseSensitivity;
};
