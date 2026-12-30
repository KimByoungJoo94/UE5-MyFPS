#include "AI/BT/MyBTDecorator_BlackboardCondition.h"

#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Actor.h"

UMyBTDecorator_BlackboardCondition::UMyBTDecorator_BlackboardCondition()
{
	NodeName = TEXT("Check Blackboard Condition");
	FlowAbortMode = EBTFlowAbortMode::Both;
	BlackboardKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UMyBTDecorator_BlackboardCondition, BlackboardKey), AActor::StaticClass());
	BlackboardKey.AddBoolFilter(this, GET_MEMBER_NAME_CHECKED(UMyBTDecorator_BlackboardCondition, BlackboardKey));
}

void UMyBTDecorator_BlackboardCondition::ConfigureCondition(
	FName InKeyName,
	EMyBTBlackboardCheckMode InCheckMode,
	EBTFlowAbortMode::Type InFlowAbortMode,
	const FString& InNodeName)
{
	CheckMode = InCheckMode;
	FlowAbortMode = InFlowAbortMode;
	BlackboardKey.SelectedKeyName = InKeyName;

	if (InNodeName.IsEmpty() == false)
	{
		NodeName = InNodeName;
	}
}

bool UMyBTDecorator_BlackboardCondition::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	const UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (BlackboardComp == nullptr)
	{
		return false;
	}

	const FName KeyName = GetSelectedBlackboardKey();
	if (KeyName.IsNone())
	{
		return false;
	}

	switch (CheckMode)
	{
	case EMyBTBlackboardCheckMode::ObjectIsSet:
		return IsValid(BlackboardComp->GetValueAsObject(KeyName));
	case EMyBTBlackboardCheckMode::ObjectIsNotSet:
		return IsValid(BlackboardComp->GetValueAsObject(KeyName)) == false;
	case EMyBTBlackboardCheckMode::BoolIsTrue:
		return BlackboardComp->GetValueAsBool(KeyName);
	case EMyBTBlackboardCheckMode::BoolIsFalse:
		return BlackboardComp->GetValueAsBool(KeyName) == false;
	default:
		return false;
	}
}

EBlackboardNotificationResult UMyBTDecorator_BlackboardCondition::OnBlackboardKeyValueChange(
	const UBlackboardComponent& Blackboard, FBlackboard::FKey ChangedKeyID)
{
	if (UBehaviorTreeComponent* BehaviorComp = Cast<UBehaviorTreeComponent>(Blackboard.GetBrainComponent()))
	{
		BehaviorComp->RequestBranchEvaluation(*this);
	}

	return EBlackboardNotificationResult::ContinueObserving;
}

FString UMyBTDecorator_BlackboardCondition::GetStaticDescription() const
{
	const FString KeyDesc = GetSelectedBlackboardKey().ToString();
	switch (CheckMode)
	{
	case EMyBTBlackboardCheckMode::ObjectIsSet:
		return FString::Printf(TEXT("%s Is Set"), *KeyDesc);
	case EMyBTBlackboardCheckMode::ObjectIsNotSet:
		return FString::Printf(TEXT("%s Is Not Set"), *KeyDesc);
	case EMyBTBlackboardCheckMode::BoolIsTrue:
		return FString::Printf(TEXT("%s == true"), *KeyDesc);
	case EMyBTBlackboardCheckMode::BoolIsFalse:
		return FString::Printf(TEXT("%s == false"), *KeyDesc);
	default:
		return Super::GetStaticDescription();
	}
}
