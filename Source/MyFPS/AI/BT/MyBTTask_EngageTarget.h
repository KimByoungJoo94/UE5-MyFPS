#pragma once

#include "BehaviorTree/BTTaskNode.h"
#include "MyBTTask_EngageTarget.generated.h"

struct FMyEngageTargetTaskMemory
{
	float NextShotWorldTime = 0.0f;
	float NextMoveUpdateWorldTime = 0.0f;
	float StrafeDirectionSign = 1.0f;
	int32 RemainingBurstShots = 0;
};

UCLASS()
class MYFPS_API UMyBTTask_EngageTarget : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UMyBTTask_EngageTarget();

	virtual uint16 GetInstanceMemorySize() const override { return sizeof(FMyEngageTargetTaskMemory); }
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
