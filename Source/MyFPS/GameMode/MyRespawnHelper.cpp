#include "GameMode/MyRespawnHelper.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"

#include "Character/MyPlayerCharacter.h"
#include "Player/MyPlayerState.h"
#include "Respawn/MyRespawnPoint.h"

namespace MyRespawnHelper
{
	void GatherUsableRespawnPoints(
		const UWorld* InWorld,
		EMyTeamId InTeamId,
		TArray<AMyRespawnPoint*>& OutRespawnPointArray)
	{
		OutRespawnPointArray.Reset();
		if (InWorld == nullptr)
		{
			return;
		}

		for (TActorIterator<AMyRespawnPoint> It(InWorld); It; ++It)
		{
			AMyRespawnPoint* RespawnPoint = *It;
			if (IsValid(RespawnPoint) && RespawnPoint->IsUsableByTeam(InTeamId))
			{
				OutRespawnPointArray.Add(RespawnPoint);
			}
		}
	}

	bool HasNearbyHostileCharacter(
		const UWorld* InWorld,
		const FVector& InLocation,
		EMyTeamId InRespawningTeamId,
		const AActor* InIgnoredActor,
		float InDangerRadius)
	{
		if (InWorld == nullptr || InDangerRadius <= 0.0f)
		{
			return false;
		}

		const float DangerRadiusSq = FMath::Square(InDangerRadius);
		const FGenericTeamId RespawnTeamGenericId(static_cast<uint8>(InRespawningTeamId));

		for (TActorIterator<AMyCharacter> It(InWorld); It; ++It)
		{
			const AMyCharacter* OtherChar = *It;
			if (IsValid(OtherChar) == false || OtherChar == InIgnoredActor || OtherChar->IsAlive() == false)
			{
				continue;
			}

			if (AMyCharacter::EvaluateAttitudeBetweenTeams(RespawnTeamGenericId, OtherChar->GetGenericTeamId()) != ETeamAttitude::Hostile)
			{
				continue;
			}

			if (FVector::DistSquared(InLocation, OtherChar->GetActorLocation()) <= DangerRadiusSq)
			{
				return true;
			}
		}

		return false;
	}

	FTransform ResolveFallbackSpawnTransform(AGameModeBase& InGameMode, AController* InController)
	{
		if (AActor* StartSpot = InGameMode.FindPlayerStart(InController))
		{
			return FTransform(StartSpot->GetActorRotation(), StartSpot->GetActorLocation(), FVector::OneVector);
		}

		return FTransform(FRotator::ZeroRotator, FVector(0.0f, 0.0f, 105.0f), FVector::OneVector);
	}

	AMyPlayerCharacter* SpawnAndPossessPlayerAtTransform(
		AGameModeBase& InGameMode,
		AController* InController,
		AMyPlayerCharacter* InDeadCharacter,
		const FTransform& InSpawnTransform,
		float InCorpseLifeSpan,
		bool bInRestoreSavedLoadout)
	{
		UWorld* World = InGameMode.GetWorld();
		if (World == nullptr || IsValid(InController) == false)
		{
			return nullptr;
		}

		if (IsValid(InDeadCharacter))
		{
			InDeadCharacter->PrepareCorpseBeforeRespawn(InCorpseLifeSpan);
			if (InController->GetPawn() == InDeadCharacter)
			{
				InController->UnPossess();
			}
		}
		else if (APawn* ExistingPawn = InController->GetPawn())
		{
			InController->UnPossess();
			ExistingPawn->Destroy();
		}

		UClass* PawnClass = InGameMode.GetDefaultPawnClassForController(InController);
		if (PawnClass == nullptr)
		{
			PawnClass = AMyPlayerCharacter::StaticClass();
		}

		const FRotator DesiredRotation(0.0f, InSpawnTransform.GetRotation().Rotator().Yaw, 0.0f);
		const FTransform CleanSpawnTransform(DesiredRotation, InSpawnTransform.GetLocation(), FVector::OneVector);

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		APawn* NewPawn = World->SpawnActor<APawn>(PawnClass, CleanSpawnTransform, SpawnParams);
		if (IsValid(NewPawn) == false)
		{
			return nullptr;
		}

		InController->SetControlRotation(DesiredRotation);
		InController->Possess(NewPawn);
		InGameMode.SetPlayerDefaults(NewPawn);

		if (APlayerController* PlayerController = Cast<APlayerController>(InController))
		{
			PlayerController->ClientSetRotation(DesiredRotation, true);
		}

		AMyPlayerCharacter* NewPlayerCharacter = Cast<AMyPlayerCharacter>(NewPawn);
		if (bInRestoreSavedLoadout && NewPlayerCharacter != nullptr)
		{
			if (const AMyPlayerState* MyPlayerState = InController->GetPlayerState<AMyPlayerState>())
			{
				MyPlayerState->ApplySavedLoadoutToCharacter(NewPlayerCharacter);
			}
		}

		return NewPlayerCharacter;
	}
}
