#pragma once

#include "BehaviorTree/Decorators/BTDecorator_BlackboardBase.h"
#include "MyBTDecorator_BlackboardCondition.generated.h"

UENUM(BlueprintType)
enum class EMyBTBlackboardCheckMode : uint8
{
	ObjectIsSet UMETA(DisplayName = "Object Is Set"),
	ObjectIsNotSet UMETA(DisplayName = "Object Is Not Set"),
	BoolIsTrue UMETA(DisplayName = "Bool Is True"),
	BoolIsFalse UMETA(DisplayName = "Bool Is False")
};

UCLASS()
class MYFPS_API UMyBTDecorator_BlackboardCondition : public UBTDecorator_BlackboardBase
{
	GENERATED_BODY()

public:
	UMyBTDecorator_BlackboardCondition();

	void ConfigureCondition(
		FName InKeyName,
		EMyBTBlackboardCheckMode InCheckMode,
		EBTFlowAbortMode::Type InFlowAbortMode,
		const FString& InNodeName);

	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	virtual EBlackboardNotificationResult OnBlackboardKeyValueChange(
		const UBlackboardComponent& Blackboard, FBlackboard::FKey ChangedKeyID) override;
	virtual FString GetStaticDescription() const override;

protected:
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	EMyBTBlackboardCheckMode CheckMode = EMyBTBlackboardCheckMode::ObjectIsSet;
};
