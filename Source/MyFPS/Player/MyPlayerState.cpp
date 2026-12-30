#include "MyPlayerState.h"

#include "AbilitySystemComponent.h"

#include "Attribute/MyHealthAttributeSet.h"
#include "Character/MyPlayerCharacter.h"
#include "Component/MyEquipmentComponent.h"
#include "Component/MyInventoryComponent.h"

AMyPlayerState::AMyPlayerState()
{
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	HealthAttributeSet = CreateDefaultSubobject<UMyHealthAttributeSet>(TEXT("HealthAttributeSet"));

	SetNetUpdateFrequency(30.0f);
}

UAbilitySystemComponent* AMyPlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AMyPlayerState::SaveLoadoutFromCharacter(const AMyPlayerCharacter* InCharacter)
{
	if (HasAuthority() == false || InCharacter == nullptr)
	{
		return;
	}

	const UMyInventoryComponent* InventoryComponent = InCharacter->GetInventoryComponent();
	const UMyEquipmentComponent* EquipmentComponent = InCharacter->GetEquipmentComponent();
	if (InventoryComponent == nullptr || EquipmentComponent == nullptr)
	{
		return;
	}

	SavedPlayerLoadout.SavedItemArray = InventoryComponent->GetItemArray();
	SavedPlayerLoadout.SavedNextInstanceId = InventoryComponent->GetNextInstanceId();
	SavedPlayerLoadout.SavedWeaponSlotArray = EquipmentComponent->GetWeaponSlotArray();
	SavedPlayerLoadout.SavedActiveSlotIndex = EquipmentComponent->GetActiveSlotIndex();
	SavedPlayerLoadout.SavedThrowableSlotRowName = EquipmentComponent->GetThrowableSlotRowName();
	SavedPlayerLoadout.bHasSavedData = true;
}

void AMyPlayerState::ApplySavedLoadoutToCharacter(AMyPlayerCharacter* InCharacter) const
{
	if (HasAuthority() == false || InCharacter == nullptr || SavedPlayerLoadout.bHasSavedData == false)
	{
		return;
	}

	UMyInventoryComponent* InventoryComponent = InCharacter->GetInventoryComponent();
	UMyEquipmentComponent* EquipmentComponent = InCharacter->GetEquipmentComponent();
	if (InventoryComponent == nullptr || EquipmentComponent == nullptr)
	{
		return;
	}

	InventoryComponent->RestoreSavedItems(SavedPlayerLoadout.SavedItemArray, SavedPlayerLoadout.SavedNextInstanceId);
	EquipmentComponent->RestoreSavedEquipmentState(
		SavedPlayerLoadout.SavedWeaponSlotArray,
		SavedPlayerLoadout.SavedActiveSlotIndex,
		SavedPlayerLoadout.SavedThrowableSlotRowName);
}

void AMyPlayerState::ClearSavedLoadout()
{
	SavedPlayerLoadout = FMySavedPlayerLoadout{};
}

void AMyPlayerState::OnRep_Owner()
{
	Super::OnRep_Owner();

	if (AbilitySystemComponent->GetOwnerActor() == this)
	{
		AbilitySystemComponent->RefreshAbilityActorInfo();
	}
}
