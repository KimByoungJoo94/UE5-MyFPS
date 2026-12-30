#pragma once

#include "GameFramework/GameMode.h"
#include "GameMode/MyRespawnGameModeInterface.h"
#include "MyMultiGameMode.generated.h"

class AController;
class AMyPlayerCharacter;
class AMyRespawnPoint;

UCLASS()
class MYFPS_API AMyMultiGameMode : public AGameMode, public IMyRespawnGameModeInterface
{
	GENERATED_BODY()

public:
	AMyMultiGameMode();

	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void RequestPlayerRespawnAfterDeath(AController* InController, AMyPlayerCharacter* InDeadCharacter) override;

private:
	AMyRespawnPoint* SelectRandomRespawnPointForController(AController* InController, const AActor* InDeadCharacter) const;
	void ExecuteScheduledRespawn(TWeakObjectPtr<AController> InWeakController, TWeakObjectPtr<AMyPlayerCharacter> InWeakDeadCharacter);

private:
	UPROPERTY(EditDefaultsOnly, Category = "Respawn", meta = (ClampMin = "0.5", ClampMax = "30.0"))
	float RespawnDelaySeconds = 3.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Respawn", meta = (ClampMin = "0.5", ClampMax = "30.0"))
	float CorpseLifeSpanAfterRespawn = 4.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Respawn", meta = (ClampMin = "0.0"))
	float HostileAvoidanceRadius = 450.0f;

	TMap<TObjectKey<AController>, FTimerHandle> PendingRespawnTimerMap;
};
