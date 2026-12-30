#pragma once

#include "CoreMinimal.h"
#include "Character/MyCharacter.h"

class AController;
class AGameModeBase;
class AMyPlayerCharacter;
class AMyRespawnPoint;
class UWorld;

namespace MyRespawnHelper
{
	void GatherUsableRespawnPoints(
		const UWorld* InWorld,
		EMyTeamId InTeamId,
		TArray<AMyRespawnPoint*>& OutRespawnPointArray);

	bool HasNearbyHostileCharacter(
		const UWorld* InWorld,
		const FVector& InLocation,
		EMyTeamId InRespawningTeamId,
		const AActor* InIgnoredActor,
		float InDangerRadius);

	FTransform ResolveFallbackSpawnTransform(AGameModeBase& InGameMode, AController* InController);

	AMyPlayerCharacter* SpawnAndPossessPlayerAtTransform(
		AGameModeBase& InGameMode,
		AController* InController,
		AMyPlayerCharacter* InDeadCharacter,
		const FTransform& InSpawnTransform,
		float InCorpseLifeSpan,
		bool bInRestoreSavedLoadout);
}
