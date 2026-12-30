#include "AI/BT/MyBTTask_PatrolAroundHome.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"

#include "AI/MyAIBlackboardKeys.h"
#include "Character/MyNPC.h"
#include "Data/DataTable/MyNPCTableRowData.h"

UMyBTTask_PatrolAroundHome::UMyBTTask_PatrolAroundHome()
{
	NodeName = TEXT("Patrol Around Home");
	bNotifyTick = true;
}

EBTNodeResult::Type UMyBTTask_PatrolAroundHome::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AICon = OwnerComp.GetAIOwner();
	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	AMyNPC* ControlledNPC = AICon ? Cast<AMyNPC>(AICon->GetPawn()) : nullptr;
	if (AICon == nullptr || BlackboardComp == nullptr || ControlledNPC == nullptr || ControlledNPC->IsAlive() == false)
	{
		return EBTNodeResult::Failed;
	}

	const FVector HomeLocation = BlackboardComp->GetValueAsVector(MyAIBlackboardKeys::HomeLocation);
	const FMyNPCTableRowData* NPCData = ControlledNPC->ResolveNPCData();
	const EMyNPCCombatStyle CombatStyle = NPCData ? NPCData->CombatStyle : EMyNPCCombatStyle::Balanced;

	FVector GoalLocation = HomeLocation;
	if (CombatStyle == EMyNPCCombatStyle::HoldPosition)
	{
		if (FVector::Dist2D(ControlledNPC->GetActorLocation(), HomeLocation) <= AcceptanceRadius * 1.2f)
		{
			return EBTNodeResult::Succeeded;
		}
	}
	else
	{
		UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(ControlledNPC->GetWorld());
		if (NavSys == nullptr)
		{
			return EBTNodeResult::Succeeded;
		}

		FNavLocation RandomPoint;
		if (NavSys->GetRandomReachablePointInRadius(HomeLocation, PatrolRadius, RandomPoint))
		{
			GoalLocation = RandomPoint.Location;
		}
		else
		{
			return EBTNodeResult::Succeeded;
		}
	}

	FMyPatrolTaskMemory* TaskMemory = CastInstanceNodeMemory<FMyPatrolTaskMemory>(NodeMemory);
	TaskMemory->PatrolGoalLocation = GoalLocation;
	TaskMemory->ElapsedTime = 0.0f;

	const EPathFollowingRequestResult::Type MoveResult = AICon->MoveToLocation(
		GoalLocation,
		AcceptanceRadius,
		true,
		true,
		false,
		true);

	if (MoveResult == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		return EBTNodeResult::Succeeded;
	}

	return (MoveResult == EPathFollowingRequestResult::RequestSuccessful)
		? EBTNodeResult::InProgress
		: EBTNodeResult::Succeeded;
}

void UMyBTTask_PatrolAroundHome::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	AAIController* AICon = OwnerComp.GetAIOwner();
	const AMyNPC* ControlledNPC = AICon ? Cast<AMyNPC>(AICon->GetPawn()) : nullptr;
	if (AICon == nullptr || ControlledNPC == nullptr || ControlledNPC->IsAlive() == false)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	FMyPatrolTaskMemory* TaskMemory = CastInstanceNodeMemory<FMyPatrolTaskMemory>(NodeMemory);
	TaskMemory->ElapsedTime += DeltaSeconds;

	const UPathFollowingComponent* PathComp = AICon->GetPathFollowingComponent();
	if (PathComp == nullptr || PathComp->GetStatus() == EPathFollowingStatus::Idle || TaskMemory->ElapsedTime > 8.0f)
	{
		AICon->StopMovement();
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
	}
}

EBTNodeResult::Type UMyBTTask_PatrolAroundHome::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AAIController* AICon = OwnerComp.GetAIOwner())
	{
		AICon->StopMovement();
	}

	return EBTNodeResult::Aborted;
}
