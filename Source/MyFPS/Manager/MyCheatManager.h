#pragma once

#include "GameFramework/CheatManager.h"
#include "MyCheatManager.generated.h"

UCLASS()
class MYFPS_API UMyCheatManager : public UCheatManager
{
	GENERATED_BODY()

public:
	UFUNCTION(Exec, Category = "Cheat|Setting")
	void SetLookSensitivity(float InSensitivity);

	UFUNCTION(Exec, Category = "Cheat|Setting")
	void GetLookSensitivity() const;

	UFUNCTION(Exec, Category = "Cheat|Setting")
	void ResetLookSensitivity();

private:
	void NotifyCheatMessage(const FString& InMessage) const;
};
