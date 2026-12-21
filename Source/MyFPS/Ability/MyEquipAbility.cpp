#include "MyEquipAbility.h"

#include "GameFramework/Actor.h"
#include "Math/UnrealMathUtility.h"

#include "Common/MyGameplayTags.h"
#include "Component/MyEquipmentComponent.h"

UMyEquipAbility::UMyEquipAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

	CancelAbilitiesWithTag.AddTag(MyGameplayTags::Ability_Weapon_Fire);

	FAbilityTriggerData& TriggerData = AbilityTriggers.AddDefaulted_GetRef();
	TriggerData.TriggerTag = MyGameplayTags::Event_Equipment_Equip;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
}

void UMyEquipAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	const AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	UMyEquipmentComponent* EquipmentComponent = AvatarActor ? AvatarActor->FindComponentByClass<UMyEquipmentComponent>() : nullptr;

	if (TriggerEventData == nullptr || EquipmentComponent == nullptr || CommitAbility(Handle, ActorInfo, ActivationInfo) == false)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}

	const int32 TargetSlotIndex = FMath::RoundToInt(TriggerEventData->EventMagnitude);
	const bool bActivated = EquipmentComponent->ActivateSlot(TargetSlotIndex);
	EndAbility(Handle, ActorInfo, ActivationInfo, false, bActivated == false);
}
