#include "MyStoryGameMode.h"

#include "Engine/World.h"
#include "Math/UnrealMathUtility.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#include "Character/MyPlayerCharacter.h"
#include "GameMode/MyRespawnHelper.h"
#include "Player/MyPlayerController.h"
#include "Player/MyPlayerState.h"
#include "Respawn/MyRespawnPoint.h"

AMyStoryGameMode::AMyStoryGameMode()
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

void AMyStoryGameMode::BeginPlay()
{
	Super::BeginPlay();

	ResolveOrInitializeActiveCheckpoint();
}

void AMyStoryGameMode::RestartPlayer(AController* NewPlayer)
{
	if (IsValid(NewPlayer) == false)
	{
		return;
	}

	if (AMyRespawnPoint* Checkpoint = ResolveOrInitializeActiveCheckpoint())
	{
		MyRespawnHelper::SpawnAndPossessPlayerAtTransform(
			*this,
			NewPlayer,
			nullptr,
			Checkpoint->GetSpawnTransform(),
			CorpseLifeSpanAfterRespawn,
			false);
		return;
	}

	Super::RestartPlayer(NewPlayer);
}

void AMyStoryGameMode::SetPlayerDefaults(APawn* PlayerPawn)
{
	Super::SetPlayerDefaults(PlayerPawn);

	if (AMyCharacter* MyCharacter = Cast<AMyCharacter>(PlayerPawn))
	{
		MyCharacter->SetTeamId(EMyTeamId::TeamA);
	}
}

void AMyStoryGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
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

void AMyStoryGameMode::RequestPlayerRespawnAfterDeath(AController* InController, AMyPlayerCharacter* InDeadCharacter)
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

void AMyStoryGameMode::NotifyCheckpointReached(AController* InController, AMyRespawnPoint* InRespawnPoint)
{
	ActivateCheckpoint(InRespawnPoint, false);
}

bool AMyStoryGameMode::ActivateCheckpoint(AMyRespawnPoint* InRespawnPoint, bool bInForce)
{
	if (IsValid(InRespawnPoint) == false || InRespawnPoint->IsUsableByTeam(EMyTeamId::TeamA) == false)
	{
		return false;
	}

	const int32 CandidateOrder = InRespawnPoint->GetCheckpointOrder();
	if (bInForce == false && ActiveCheckpoint.IsValid() && CandidateOrder < ActiveCheckpointOrder)
	{
		return false;
	}

	ActiveCheckpoint = InRespawnPoint;
	ActiveCheckpointOrder = CandidateOrder;
	return true;
}

bool AMyStoryGameMode::ActivateCheckpointByOrder(int32 InCheckpointOrder, bool bInForce)
{
	TArray<AMyRespawnPoint*> UsableRespawnPointArray;
	MyRespawnHelper::GatherUsableRespawnPoints(GetWorld(), EMyTeamId::TeamA, UsableRespawnPointArray);

	for (AMyRespawnPoint* CandidatePoint : UsableRespawnPointArray)
	{
		if (CandidatePoint->GetCheckpointOrder() == InCheckpointOrder)
		{
			return ActivateCheckpoint(CandidatePoint, bInForce);
		}
	}

	return false;
}

AMyRespawnPoint* AMyStoryGameMode::ResolveOrInitializeActiveCheckpoint()
{
	if (AMyRespawnPoint* ExistingCheckpoint = ActiveCheckpoint.Get())
	{
		if (ExistingCheckpoint->IsUsableByTeam(EMyTeamId::TeamA))
		{
			return ExistingCheckpoint;
		}
	}

	TArray<AMyRespawnPoint*> UsableRespawnPointArray;
	MyRespawnHelper::GatherUsableRespawnPoints(GetWorld(), EMyTeamId::TeamA, UsableRespawnPointArray);

	AMyRespawnPoint* LowestOrderPoint = nullptr;
	int32 LowestOrder = MAX_int32;
	for (AMyRespawnPoint* CandidatePoint : UsableRespawnPointArray)
	{
		const int32 CandidateOrder = CandidatePoint->GetCheckpointOrder();
		if (LowestOrderPoint == nullptr || CandidateOrder < LowestOrder)
		{
			LowestOrderPoint = CandidatePoint;
			LowestOrder = CandidateOrder;
		}
	}

	if (LowestOrderPoint != nullptr)
	{
		ActiveCheckpoint = LowestOrderPoint;
		ActiveCheckpointOrder = LowestOrder;
	}

	return LowestOrderPoint;
}

void AMyStoryGameMode::ExecuteScheduledRespawn(
	TWeakObjectPtr<AController> InWeakController, TWeakObjectPtr<AMyPlayerCharacter> InWeakDeadCharacter)
{
	AController* Controller = InWeakController.Get();
	if (IsValid(Controller) == false)
	{
		return;
	}

	PendingRespawnTimerMap.Remove(Controller);

	AMyPlayerCharacter* DeadCharacter = InWeakDeadCharacter.Get();
	AMyRespawnPoint* Checkpoint = ResolveOrInitializeActiveCheckpoint();
	const FTransform SpawnTransform = Checkpoint
		? Checkpoint->GetSpawnTransform()
		: MyRespawnHelper::ResolveFallbackSpawnTransform(*this, Controller);

	MyRespawnHelper::SpawnAndPossessPlayerAtTransform(
		*this,
		Controller,
		DeadCharacter,
		SpawnTransform,
		CorpseLifeSpanAfterRespawn,
		true);
}
