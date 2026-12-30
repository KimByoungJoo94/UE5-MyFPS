#include "MyMultiGameMode.h"

#include "Engine/World.h"
#include "Math/UnrealMathUtility.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#include "Character/MyPlayerCharacter.h"
#include "GameMode/MyRespawnHelper.h"
#include "Player/MyPlayerController.h"
#include "Player/MyPlayerState.h"
#include "Respawn/MyRespawnPoint.h"

AMyMultiGameMode::AMyMultiGameMode()
{
	PlayerControllerClass = AMyPlayerController::StaticClass();
	PlayerStateClass = AMyPlayerState::StaticClass();
	DefaultPawnClass = AMyPlayerCharacter::StaticClass();

	static ConstructorHelpers::FClassFinder<AMyPlayerCharacter> PlayerPawnClass(TEXT("/Game/MyFPS/Character/BP_PlayerCharacter"));
	if (PlayerPawnClass.Succeeded())
	{
		DefaultPawnClass = PlayerPawnClass.Class;
	}
}

void AMyMultiGameMode::RestartPlayer(AController* NewPlayer)
{
	if (IsValid(NewPlayer) == false)
	{
		return;
	}

	if (AMyRespawnPoint* ChosenPoint = SelectRandomRespawnPointForController(NewPlayer, nullptr))
	{
		MyRespawnHelper::SpawnAndPossessPlayerAtTransform(
			*this,
			NewPlayer,
			nullptr,
			ChosenPoint->GetSpawnTransform(),
			CorpseLifeSpanAfterRespawn,
			false);
		return;
	}

	Super::RestartPlayer(NewPlayer);
}

void AMyMultiGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		for (TPair<TObjectKey<AController>, FTimerHandle>& Pair : PendingRespawnTimerMap)
		{
			TimerManager.ClearTimer(Pair.Value);
		}
	}
	PendingRespawnTimerMap.Reset();

	Super::EndPlay(EndPlayReason);
}

void AMyMultiGameMode::RequestPlayerRespawnAfterDeath(AController* InController, AMyPlayerCharacter* InDeadCharacter)
{
	UWorld* World = GetWorld();
	if (World == nullptr || IsValid(InController) == false)
	{
		return;
	}

	FTimerHandle& RespawnTimerHandle = PendingRespawnTimerMap.FindOrAdd(InController);
	World->GetTimerManager().ClearTimer(RespawnTimerHandle);

	const TWeakObjectPtr<AController> WeakController(InController);
	const TWeakObjectPtr<AMyPlayerCharacter> WeakDeadCharacter(InDeadCharacter);
	const float Delay = FMath::Max(0.5f, RespawnDelaySeconds);

	FTimerDelegate TimerDelegate;
	TimerDelegate.BindUObject(this, &ThisClass::ExecuteScheduledRespawn, WeakController, WeakDeadCharacter);
	World->GetTimerManager().SetTimer(RespawnTimerHandle, TimerDelegate, Delay, false);

	if (AMyPlayerController* MyPlayerController = Cast<AMyPlayerController>(InController))
	{
		MyPlayerController->NotifyRespawnCountdownStarted(Delay);
	}
}

AMyRespawnPoint* AMyMultiGameMode::SelectRandomRespawnPointForController(
	AController* InController, const AActor* InDeadCharacter) const
{
	EMyTeamId DesiredTeamId = EMyTeamId::FreeForAll;
	if (const AMyCharacter* DeadMyCharacter = Cast<AMyCharacter>(InDeadCharacter))
	{
		DesiredTeamId = DeadMyCharacter->GetTeamId();
	}
	else if (InController != nullptr)
	{
		if (const AMyCharacter* ExistingCharacter = Cast<AMyCharacter>(InController->GetPawn()))
		{
			DesiredTeamId = ExistingCharacter->GetTeamId();
		}
	}

	const UWorld* World = GetWorld();
	TArray<AMyRespawnPoint*> UsableRespawnPointArray;
	MyRespawnHelper::GatherUsableRespawnPoints(World, DesiredTeamId, UsableRespawnPointArray);
	if (UsableRespawnPointArray.IsEmpty())
	{
		return nullptr;
	}

	TArray<AMyRespawnPoint*> SafeRespawnPointArray;
	SafeRespawnPointArray.Reserve(UsableRespawnPointArray.Num());
	for (AMyRespawnPoint* CandidatePoint : UsableRespawnPointArray)
	{
		const FVector SpawnLoc = CandidatePoint->GetSpawnTransform().GetLocation();
		if (MyRespawnHelper::HasNearbyHostileCharacter(
				World, SpawnLoc, DesiredTeamId, InDeadCharacter, HostileAvoidanceRadius) == false)
		{
			SafeRespawnPointArray.Add(CandidatePoint);
		}
	}

	const TArray<AMyRespawnPoint*>& PoolArray = SafeRespawnPointArray.IsEmpty()
		? UsableRespawnPointArray
		: SafeRespawnPointArray;
	return PoolArray[FMath::RandHelper(PoolArray.Num())];
}

void AMyMultiGameMode::ExecuteScheduledRespawn(
	TWeakObjectPtr<AController> InWeakController, TWeakObjectPtr<AMyPlayerCharacter> InWeakDeadCharacter)
{
	AController* Controller = InWeakController.Get();
	if (IsValid(Controller) == false)
	{
		return;
	}

	PendingRespawnTimerMap.Remove(Controller);

	AMyPlayerCharacter* DeadCharacter = InWeakDeadCharacter.Get();
	AMyRespawnPoint* ChosenPoint = SelectRandomRespawnPointForController(Controller, DeadCharacter);
	const FTransform SpawnTransform = ChosenPoint
		? ChosenPoint->GetSpawnTransform()
		: MyRespawnHelper::ResolveFallbackSpawnTransform(*this, Controller);

	MyRespawnHelper::SpawnAndPossessPlayerAtTransform(
		*this,
		Controller,
		DeadCharacter,
		SpawnTransform,
		CorpseLifeSpanAfterRespawn,
		true);
}
