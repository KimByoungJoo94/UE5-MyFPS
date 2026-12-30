#pragma once

#include "BehaviorTree/BTTaskNode.h"
#include "MyBTTask_PatrolAroundHome.generated.h"

struct FMyPatrolTaskMemory
{
	FVector PatrolGoalLocation = FVector::ZeroVector;
	float ElapsedTime = 0.0f;
};

UCLASS()
class MYFPS_API UMyBTTask_PatrolAroundHome : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UMyBTTask_PatrolAroundHome();

	virtual uint16 GetInstanceMemorySize() const override { return sizeof(FMyPatrolTaskMemory); }
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

protected:
	UPROPERTY(EditAnywhere, Category = "Patrol", meta = (ClampMin = "100.0"))
	float PatrolRadius = 550.0f;

	UPROPERTY(EditAnywhere, Category = "Patrol", meta = (ClampMin = "25.0"))
	float AcceptanceRadius = 85.0f;
};
