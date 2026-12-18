#include "MyEquipAbility.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "GameFramework/Actor.h"

#include "Common/MyGameplayTags.h"
#include "Component/MyEquipmentComponent.h"
#include "Item/MyFieldItem.h"

UMyEquipAbility::UMyEquipAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

	FAbilityTriggerData& TriggerData = AbilityTriggers.AddDefaulted_GetRef();
	TriggerData.TriggerTag = MyGameplayTags::Event_Equipment_Equip;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
}

void UMyEquipAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (TriggerEventData == nullptr)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}

	const TArray<AActor*> TargetActorArray = UAbilitySystemBlueprintLibrary::GetActorsFromTargetData(TriggerEventData->TargetData, 0);
	AMyFieldItem* FieldItem = TargetActorArray.Num() == 1 ? Cast<AMyFieldItem>(TargetActorArray[0]) : nullptr;
	const AActor* AvatarActor = ActorInfo->AvatarActor.Get();
	UMyEquipmentComponent* EquipmentComponent = AvatarActor ? AvatarActor->FindComponentByClass<UMyEquipmentComponent>() : nullptr;

	if (IsValid(FieldItem) == false || EquipmentComponent == nullptr || CommitAbility(Handle, ActorInfo, ActivationInfo) == false)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}

	const bool bEquipped = EquipmentComponent->EquipItem(FieldItem);
	EndAbility(Handle, ActorInfo, ActivationInfo, false, bEquipped == false);
}
