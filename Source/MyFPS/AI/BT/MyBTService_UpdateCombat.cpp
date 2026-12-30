#include "AI/BT/MyBTService_UpdateCombat.h"

#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"

#include "AI/MyAIBlackboardKeys.h"
#include "AI/MyAIController.h"
#include "Character/MyNPC.h"

UMyBTService_UpdateCombat::UMyBTService_UpdateCombat()
{
	NodeName = TEXT("Update Combat State");
	Interval = 0.2f;
	RandomDeviation = 0.04f;
	bCallTickOnSearchStart = true;
}

void UMyBTService_UpdateCombat::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AMyAIController* MyAICon = Cast<AMyAIController>(OwnerComp.GetAIOwner());
	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (MyAICon == nullptr || BlackboardComp == nullptr)
	{
		return;
	}

	const AMyNPC* ControlledNPC = Cast<AMyNPC>(MyAICon->GetPawn());
	if (ControlledNPC == nullptr || ControlledNPC->IsAlive() == false)
	{
		BlackboardComp->ClearValue(MyAIBlackboardKeys::TargetActor);
		BlackboardComp->SetValueAsBool(MyAIBlackboardKeys::HasLineOfSight, false);
		BlackboardComp->SetValueAsBool(MyAIBlackboardKeys::NeedsReload, false);
		MyAICon->ClearFocus(EAIFocusPriority::Gameplay);
		return;
	}

	bool bHasLineOfSight = false;
	AActor* BestTarget = MyAICon->SelectBestHostileTarget(bHasLineOfSight);

	BlackboardComp->SetValueAsObject(MyAIBlackboardKeys::TargetActor, BestTarget);
	BlackboardComp->SetValueAsBool(MyAIBlackboardKeys::HasLineOfSight, bHasLineOfSight);
	BlackboardComp->SetValueAsBool(
		MyAIBlackboardKeys::NeedsReload,
		ControlledNPC->NeedsWeaponReload() || ControlledNPC->IsReloadingWeapon());

	if (IsValid(BestTarget))
	{
		if (bHasLineOfSight)
		{
			const FVector KnownLoc = BestTarget->GetActorLocation();
			BlackboardComp->SetValueAsVector(MyAIBlackboardKeys::LastKnownTargetLocation, KnownLoc);
			MyAICon->SetFocus(BestTarget, EAIFocusPriority::Gameplay);
		}
		else
		{
			const FVector LastKnownLoc = MyAICon->GetLastKnownTargetLocation();
			if (LastKnownLoc.IsNearlyZero() == false)
			{
				BlackboardComp->SetValueAsVector(MyAIBlackboardKeys::LastKnownTargetLocation, LastKnownLoc);
				MyAICon->SetFocalPoint(LastKnownLoc, EAIFocusPriority::Gameplay);
			}
		}
	}
	else
	{
		MyAICon->ClearFocus(EAIFocusPriority::Gameplay);
	}
}
