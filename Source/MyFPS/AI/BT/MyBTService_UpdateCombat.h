#pragma once

#include "BehaviorTree/BTService.h"
#include "MyBTService_UpdateCombat.generated.h"

UCLASS()
class MYFPS_API UMyBTService_UpdateCombat : public UBTService
{
	GENERATED_BODY()

public:
	UMyBTService_UpdateCombat();

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};
