#pragma once

#include "BehaviorTree/BTTaskNode.h"
#include "MyBTTask_ReloadWeapon.generated.h"

struct FMyReloadWeaponTaskMemory
{
	float ElapsedTime = 0.0f;
	bool bTriggeredReload = false;
};

UCLASS()
class MYFPS_API UMyBTTask_ReloadWeapon : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UMyBTTask_ReloadWeapon();

	virtual uint16 GetInstanceMemorySize() const override { return sizeof(FMyReloadWeaponTaskMemory); }
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};
