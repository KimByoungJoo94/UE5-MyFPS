#pragma once

#include "GameFramework/GameModeBase.h"
#include "MyStoryGameMode.generated.h"

UCLASS()
class MYFPS_API AMyStoryGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMyStoryGameMode();

	virtual void SetPlayerDefaults(APawn* PlayerPawn) override;
};
