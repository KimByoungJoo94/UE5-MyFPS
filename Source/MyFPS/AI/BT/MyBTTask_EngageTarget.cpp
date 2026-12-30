#include "AI/BT/MyBTTask_EngageTarget.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "Engine/World.h"
#include "Math/UnrealMathUtility.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"

#include "AI/MyAIBlackboardKeys.h"
#include "AI/MyAIController.h"
#include "Character/MyNPC.h"
#include "Data/DataTable/MyNPCTableRowData.h"
#include "Weapon/MyWeapon.h"

namespace
{
	void MoveNPCTowardGoalWithFallback(AMyAIController& InAICon, AMyNPC& InNPC, const FVector& InGoalLocation, float InAcceptanceRadius)
	{
		const FVector Delta = InGoalLocation - InNPC.GetActorLocation();
		const float Dist2D = Delta.Size2D();
		if (Dist2D <= InAcceptanceRadius)
		{
			InAICon.StopMovement();
			return;
		}

		const EPathFollowingRequestResult::Type MoveResult = InAICon.MoveToLocation(
			InGoalLocation,
			InAcceptanceRadius,
			true,
			true,
			false,
			true);

		if (MoveResult == EPathFollowingRequestResult::Failed)
		{
			const FVector FlatDir = FVector(Delta.X, Delta.Y, 0.0f).GetSafeNormal();
			if (FlatDir.IsNearlyZero() == false)
			{
				InNPC.AddMovementInput(FlatDir, 1.0f);
			}
		}
	}
}

UMyBTTask_EngageTarget::UMyBTTask_EngageTarget()
{
	NodeName = TEXT("Engage Combat Target");
	bNotifyTick = true;
}

EBTNodeResult::Type UMyBTTask_EngageTarget::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AMyAIController* MyAICon = Cast<AMyAIController>(OwnerComp.GetAIOwner());
	AMyNPC* ControlledNPC = MyAICon ? Cast<AMyNPC>(MyAICon->GetPawn()) : nullptr;
	if (ControlledNPC == nullptr || ControlledNPC->IsAlive() == false)
	{
		return EBTNodeResult::Failed;
	}

	if (ControlledNPC->NeedsWeaponReload() || ControlledNPC->IsReloadingWeapon())
	{
		if (UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent())
		{
			BlackboardComp->SetValueAsBool(MyAIBlackboardKeys::NeedsReload, true);
		}
		return EBTNodeResult::Failed;
	}

	const UWorld* World = ControlledNPC->GetWorld();
	const float CurrentTime = World ? World->GetTimeSeconds() : 0.0f;

	FMyEngageTargetTaskMemory* TaskMemory = CastInstanceNodeMemory<FMyEngageTargetTaskMemory>(NodeMemory);
	TaskMemory->RemainingBurstShots = ControlledNPC->RollBurstShotCount();
	TaskMemory->NextShotWorldTime = CurrentTime + FMath::FRandRange(0.08f, 0.22f);
	TaskMemory->NextMoveUpdateWorldTime = 0.0f;
	TaskMemory->StrafeDirectionSign = FMath::RandBool() ? 1.0f : -1.0f;

	return EBTNodeResult::InProgress;
}

void UMyBTTask_EngageTarget::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	AMyAIController* MyAICon = Cast<AMyAIController>(OwnerComp.GetAIOwner());
	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	AMyNPC* ControlledNPC = MyAICon ? Cast<AMyNPC>(MyAICon->GetPawn()) : nullptr;
	if (MyAICon == nullptr || BlackboardComp == nullptr || ControlledNPC == nullptr || ControlledNPC->IsAlive() == false)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	if (ControlledNPC->NeedsWeaponReload() || ControlledNPC->IsReloadingWeapon())
	{
		BlackboardComp->SetValueAsBool(MyAIBlackboardKeys::NeedsReload, true);
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	AActor* TargetActor = Cast<AActor>(BlackboardComp->GetValueAsObject(MyAIBlackboardKeys::TargetActor));
	if (IsValid(TargetActor) == false)
	{
		MyAICon->StopMovement();
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	if (const AMyCharacter* TargetChar = Cast<AMyCharacter>(TargetActor))
	{
		if (TargetChar->IsAlive() == false)
		{
			BlackboardComp->ClearValue(MyAIBlackboardKeys::TargetActor);
			MyAICon->StopMovement();
			FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
			return;
		}
	}

	const UWorld* World = ControlledNPC->GetWorld();
	const float CurrentTime = World ? World->GetTimeSeconds() : 0.0f;
	FMyEngageTargetTaskMemory* TaskMemory = CastInstanceNodeMemory<FMyEngageTargetTaskMemory>(NodeMemory);

	const FMyNPCTableRowData* NPCData = ControlledNPC->ResolveNPCData();
	const EMyNPCCombatStyle CombatStyle = NPCData ? NPCData->CombatStyle : EMyNPCCombatStyle::Balanced;
	const float PreferredDistance = ControlledNPC->GetPreferredCombatDistance();
	const bool bHasLineOfSight = BlackboardComp->GetValueAsBool(MyAIBlackboardKeys::HasLineOfSight);

	const FVector NPCLocation = ControlledNPC->GetActorLocation();
	const FVector TargetLocation = TargetActor->GetActorLocation();
	const float DistanceToTarget = FVector::Dist(NPCLocation, TargetLocation);

	if (bHasLineOfSight == false)
	{
		if (CombatStyle != EMyNPCCombatStyle::HoldPosition)
		{
			const FVector LastKnownLoc = BlackboardComp->GetValueAsVector(MyAIBlackboardKeys::LastKnownTargetLocation);
			const FVector ChaseGoal = LastKnownLoc.IsNearlyZero() ? TargetLocation : LastKnownLoc;
			MoveNPCTowardGoalWithFallback(*MyAICon, *ControlledNPC, ChaseGoal, 140.0f);
		}
		else
		{
			MyAICon->StopMovement();
		}
		return;
	}

	MyAICon->SetFocus(TargetActor, EAIFocusPriority::Gameplay);

	if (CombatStyle == EMyNPCCombatStyle::HoldPosition)
	{
		MyAICon->StopMovement();
	}
	else if (CurrentTime >= TaskMemory->NextMoveUpdateWorldTime)
	{
		const float DesiredMaxDistance = (CombatStyle == EMyNPCCombatStyle::Aggressive)
			? PreferredDistance * 1.05f
			: PreferredDistance * 1.25f;
		const float DesiredMinDistance = (CombatStyle == EMyNPCCombatStyle::Aggressive)
			? 160.0f
			: PreferredDistance * 0.50f;

		if (DistanceToTarget > DesiredMaxDistance)
		{
			TaskMemory->NextMoveUpdateWorldTime = CurrentTime + 0.35f;
			MoveNPCTowardGoalWithFallback(*MyAICon, *ControlledNPC, TargetLocation, PreferredDistance * 0.80f);
		}
		else if (DistanceToTarget < DesiredMinDistance && CombatStyle == EMyNPCCombatStyle::Balanced)
		{
			TaskMemory->NextMoveUpdateWorldTime = CurrentTime + 0.75f;
			const FVector RetreatDir = (NPCLocation - TargetLocation).GetSafeNormal2D();
			const FVector RetreatGoal = NPCLocation + RetreatDir * 320.0f;
			MoveNPCTowardGoalWithFallback(*MyAICon, *ControlledNPC, RetreatGoal, 60.0f);
		}
		else
		{
			TaskMemory->StrafeDirectionSign = (FMath::FRand() < 0.65f)
				? -TaskMemory->StrafeDirectionSign
				: TaskMemory->StrafeDirectionSign;
			TaskMemory->NextMoveUpdateWorldTime = CurrentTime + FMath::FRandRange(1.25f, 2.25f);

			const FVector ToTargetDir = (TargetLocation - NPCLocation).GetSafeNormal2D();
			const FVector RightDir(-ToTargetDir.Y, ToTargetDir.X, 0.0f);
			FVector StrafeGoal = NPCLocation + RightDir * (TaskMemory->StrafeDirectionSign * FMath::FRandRange(180.0f, 320.0f));

			if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(ControlledNPC->GetWorld()))
			{
				FNavLocation ProjectedLoc;
				if (NavSys->ProjectPointToNavigation(StrafeGoal, ProjectedLoc, FVector(200.0f, 200.0f, 250.0f)))
				{
					StrafeGoal = ProjectedLoc.Location;
				}
			}

			MoveNPCTowardGoalWithFallback(*MyAICon, *ControlledNPC, StrafeGoal, 45.0f);
		}
	}

	const AMyWeapon* EquippedWeapon = ControlledNPC->GetEquippedWeapon();
	const float EffectiveWeaponRange = IsValid(EquippedWeapon) ? EquippedWeapon->GetMaxRange() : 3500.0f;
	if (DistanceToTarget <= EffectiveWeaponRange && CurrentTime >= TaskMemory->NextShotWorldTime)
	{
		if (ControlledNPC->TryFireEquippedWeapon())
		{
			const float ShotInterval = IsValid(EquippedWeapon)
				? FMath::Max(0.10f, EquippedWeapon->GetFireInterval())
				: 0.20f;

			--TaskMemory->RemainingBurstShots;
			if (TaskMemory->RemainingBurstShots <= 0)
			{
				TaskMemory->RemainingBurstShots = ControlledNPC->RollBurstShotCount();
				TaskMemory->NextShotWorldTime = CurrentTime + FMath::Max(ShotInterval, ControlledNPC->GetBurstCooldownSeconds());
			}
			else
			{
				TaskMemory->NextShotWorldTime = CurrentTime + ShotInterval;
			}
		}
		else
		{
			TaskMemory->NextShotWorldTime = CurrentTime + 0.12f;
		}
	}
}

EBTNodeResult::Type UMyBTTask_EngageTarget::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AAIController* AICon = OwnerComp.GetAIOwner())
	{
		AICon->StopMovement();
	}

	return EBTNodeResult::Aborted;
}
