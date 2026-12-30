#pragma once

#include "GameFramework/GameModeBase.h"
#include "GameMode/MyRespawnGameModeInterface.h"
#include "MyStoryGameMode.generated.h"

class AController;
class AMyPlayerCharacter;
class AMyRespawnPoint;

UCLASS()
class MYFPS_API AMyStoryGameMode : public AGameModeBase, public IMyRespawnGameModeInterface
{
	GENERATED_BODY()

public:
	AMyStoryGameMode();

	virtual void BeginPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void SetPlayerDefaults(APawn* PlayerPawn) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void RequestPlayerRespawnAfterDeath(AController* InController, AMyPlayerCharacter* InDeadCharacter) override;
	virtual void NotifyCheckpointReached(AController* InController, AMyRespawnPoint* InRespawnPoint) override;

	UFUNCTION(BlueprintCallable, Category = "Respawn|Story")
	bool ActivateCheckpoint(AMyRespawnPoint* InRespawnPoint, bool bInForce = false);

	UFUNCTION(BlueprintCallable, Category = "Respawn|Story")
	bool ActivateCheckpointByOrder(int32 InCheckpointOrder, bool bInForce = false);

	AMyRespawnPoint* GetActiveCheckpoint() const { return ActiveCheckpoint.Get(); }
	int32 GetActiveCheckpointOrder() const { return ActiveCheckpointOrder; }

private:
	AMyRespawnPoint* ResolveOrInitializeActiveCheckpoint();
	void ExecuteScheduledRespawn(TWeakObjectPtr<AController> InWeakController, TWeakObjectPtr<AMyPlayerCharacter> InWeakDeadCharacter);

private:
	UPROPERTY(EditDefaultsOnly, Category = "Respawn", meta = (ClampMin = "0.5", ClampMax = "30.0"))
	float RespawnDelaySeconds = 3.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Respawn", meta = (ClampMin = "0.5", ClampMax = "30.0"))
	float CorpseLifeSpanAfterRespawn = 4.0f;

	TWeakObjectPtr<AMyRespawnPoint> ActiveCheckpoint;
	int32 ActiveCheckpointOrder = MIN_int32;
	TMap<TObjectKey<AController>, FTimerHandle> PendingRespawnTimerMap;
};
