#include "AI/BT/MyBTTask_ReloadWeapon.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"

#include "AI/MyAIBlackboardKeys.h"
#include "Character/MyNPC.h"

UMyBTTask_ReloadWeapon::UMyBTTask_ReloadWeapon()
{
	NodeName = TEXT("Reload Equipped Weapon");
	bNotifyTick = true;
}

EBTNodeResult::Type UMyBTTask_ReloadWeapon::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AICon = OwnerComp.GetAIOwner();
	AMyNPC* ControlledNPC = AICon ? Cast<AMyNPC>(AICon->GetPawn()) : nullptr;
	if (ControlledNPC == nullptr || ControlledNPC->IsAlive() == false)
	{
		return EBTNodeResult::Failed;
	}

	FMyReloadWeaponTaskMemory* TaskMemory = CastInstanceNodeMemory<FMyReloadWeaponTaskMemory>(NodeMemory);
	TaskMemory->ElapsedTime = 0.0f;

	if (ControlledNPC->IsReloadingWeapon())
	{
		TaskMemory->bTriggeredReload = true;
		return EBTNodeResult::InProgress;
	}

	if (ControlledNPC->NeedsWeaponReload() == false)
	{
		if (UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent())
		{
			BlackboardComp->SetValueAsBool(MyAIBlackboardKeys::NeedsReload, false);
		}
		return EBTNodeResult::Succeeded;
	}

	AICon->StopMovement();
	TaskMemory->bTriggeredReload = ControlledNPC->TryReloadEquippedWeapon();
	return TaskMemory->bTriggeredReload ? EBTNodeResult::InProgress : EBTNodeResult::Failed;
}

void UMyBTTask_ReloadWeapon::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	AAIController* AICon = OwnerComp.GetAIOwner();
	AMyNPC* ControlledNPC = AICon ? Cast<AMyNPC>(AICon->GetPawn()) : nullptr;
	if (ControlledNPC == nullptr || ControlledNPC->IsAlive() == false)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	FMyReloadWeaponTaskMemory* TaskMemory = CastInstanceNodeMemory<FMyReloadWeaponTaskMemory>(NodeMemory);
	TaskMemory->ElapsedTime += DeltaSeconds;

	if (ControlledNPC->IsReloadingWeapon() == false)
	{
		if (UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent())
		{
			BlackboardComp->SetValueAsBool(MyAIBlackboardKeys::NeedsReload, ControlledNPC->NeedsWeaponReload());
		}

		FinishLatentTask(OwnerComp, ControlledNPC->NeedsWeaponReload() ? EBTNodeResult::Failed : EBTNodeResult::Succeeded);
		return;
	}

	if (TaskMemory->ElapsedTime > 5.0f)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
	}
}
