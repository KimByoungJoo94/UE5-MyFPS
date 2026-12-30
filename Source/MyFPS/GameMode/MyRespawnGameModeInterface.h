#pragma once

#include "UObject/Interface.h"
#include "MyRespawnGameModeInterface.generated.h"

class AController;
class AMyPlayerCharacter;
class AMyRespawnPoint;

UINTERFACE(MinimalAPI)
class UMyRespawnGameModeInterface : public UInterface
{
	GENERATED_BODY()
};

class MYFPS_API IMyRespawnGameModeInterface
{
	GENERATED_BODY()

public:
	virtual void RequestPlayerRespawnAfterDeath(AController* InController, AMyPlayerCharacter* InDeadCharacter) = 0;
	virtual void NotifyCheckpointReached(AController* InController, AMyRespawnPoint* InRespawnPoint) {}
};
