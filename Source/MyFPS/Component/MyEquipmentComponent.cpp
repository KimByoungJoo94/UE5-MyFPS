#include "Component/MyEquipmentComponent.h"

#include "Abilities/GameplayAbilityTypes.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameplayAbilitySpec.h"
#include "Net/UnrealNetwork.h"

#include "Common/MyGameplayTags.h"
#include "Component/MyInventoryComponent.h"
#include "Data/DataTable/MyItemTableRowData.h"
#include "Weapon/MyWeapon.h"

UMyEquipmentComponent::UMyEquipmentComponent()
{
	SetIsReplicatedByDefault(true);
	WeaponSlotArray.Init(INDEX_NONE, MaxWeaponSlotCount);
}

void UMyEquipmentComponent::BeginPlay()
{
	Super::BeginPlay();

	const AActor* OwnerActor = GetOwner();
	if (OwnerActor && OwnerActor->HasAuthority())
	{
		if (UMyInventoryComponent* InventoryComponent = ResolveInventoryComponent())
		{
			BoundInventoryComponent = InventoryComponent;
			InventoryWeaponAddedHandle = InventoryComponent->OnWeaponItemAdded.AddUObject(
				this, &ThisClass::OnInventoryWeaponAdded);
			InventoryThrowableAddedHandle = InventoryComponent->OnThrowableItemAdded.AddUObject(
				this, &ThisClass::OnInventoryThrowableAdded);
			ServerInventoryChangedHandle = InventoryComponent->OnInventoryChanged.AddUObject(
				this, &ThisClass::OnServerInventoryChanged);
		}
	}
}

void UMyEquipmentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UMyInventoryComponent* InventoryComponent = BoundInventoryComponent.Get())
	{
		if (InventoryWeaponAddedHandle.IsValid())
		{
			InventoryComponent->OnWeaponItemAdded.Remove(InventoryWeaponAddedHandle);
		}
		if (InventoryThrowableAddedHandle.IsValid())
		{
			InventoryComponent->OnThrowableItemAdded.Remove(InventoryThrowableAddedHandle);
		}
		if (ServerInventoryChangedHandle.IsValid())
		{
			InventoryComponent->OnInventoryChanged.Remove(ServerInventoryChangedHandle);
		}
	}
	InventoryWeaponAddedHandle.Reset();
	InventoryThrowableAddedHandle.Reset();
	ServerInventoryChangedHandle.Reset();
	BoundInventoryComponent.Reset();

	const AActor* OwnerActor = GetOwner();
	if (EndPlayReason == EEndPlayReason::Destroyed && OwnerActor && OwnerActor->HasAuthority())
	{
		UnequipCurrentWeapon();
	}

	Super::EndPlay(EndPlayReason);
}

void UMyEquipmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(UMyEquipmentComponent, WeaponSlotArray, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UMyEquipmentComponent, ActiveSlotIndex, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UMyEquipmentComponent, ThrowableSlotRowName, COND_OwnerOnly);
	DOREPLIFETIME(UMyEquipmentComponent, EquippedWeapon);
}

int32 UMyEquipmentComponent::FindFirstEmptySlot() const
{
	for (int32 SlotIndex = 0; SlotIndex < WeaponSlotArray.Num(); ++SlotIndex)
	{
		if (WeaponSlotArray[SlotIndex] == INDEX_NONE)
		{
			return SlotIndex;
		}
	}

	return INDEX_NONE;
}

bool UMyEquipmentComponent::AssignItemToSlot(int32 InSlotIndex, int32 InItemInstanceId)
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false || WeaponSlotArray.IsValidIndex(InSlotIndex) == false)
	{
		return false;
	}

	const UMyInventoryComponent* InventoryComponent = ResolveInventoryComponent();
	const FMyInventoryItem* InventoryItem = InventoryComponent ? InventoryComponent->FindItemById(InItemInstanceId) : nullptr;
	const FMyItemTableRowData* ItemRowData = InventoryComponent ? InventoryComponent->FindItemRowData(InItemInstanceId) : nullptr;
	if (InventoryItem == nullptr || ItemRowData == nullptr || ItemRowData->ItemType != EMyItemType::Weapon || ItemRowData->WeaponData.WeaponClass == nullptr)
	{
		return false;
	}

	if (WeaponSlotArray[InSlotIndex] == InItemInstanceId)
	{
		if (ActiveSlotIndex == INDEX_NONE && EquippedWeapon == nullptr)
		{
			RequestActivateSlot(InSlotIndex);
		}
		return true;
	}

	int32 PreviousSlotIndex = INDEX_NONE;
	for (int32 ExistingSlotIndex = 0; ExistingSlotIndex < WeaponSlotArray.Num(); ++ExistingSlotIndex)
	{
		if (ExistingSlotIndex != InSlotIndex && WeaponSlotArray[ExistingSlotIndex] == InItemInstanceId)
		{
			PreviousSlotIndex = ExistingSlotIndex;
			break;
		}
	}

	const int32 PreviousTargetItemId = WeaponSlotArray[InSlotIndex];
	if (PreviousSlotIndex != INDEX_NONE)
	{
		WeaponSlotArray[PreviousSlotIndex] = PreviousTargetItemId;
	}

	WeaponSlotArray[InSlotIndex] = InItemInstanceId;
	OnRep_WeaponSlotArray();

	if (ActiveSlotIndex == INDEX_NONE && EquippedWeapon == nullptr)
	{
		RequestActivateSlot(InSlotIndex);
	}
	else if (WeaponSlotArray.IsValidIndex(ActiveSlotIndex))
	{
		if (WeaponSlotArray[ActiveSlotIndex] == INDEX_NONE && PreviousSlotIndex == ActiveSlotIndex)
		{
			ActiveSlotIndex = InSlotIndex;
			OnRep_ActiveSlotIndex();
		}
		else if (WeaponSlotArray[ActiveSlotIndex] != EquippedItemInstanceId)
		{
			ActivateSlot(ActiveSlotIndex);
		}
	}

	return true;
}

bool UMyEquipmentComponent::ClearSlot(int32 InSlotIndex)
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false || WeaponSlotArray.IsValidIndex(InSlotIndex) == false)
	{
		return false;
	}

	if (WeaponSlotArray[InSlotIndex] == INDEX_NONE)
	{
		return true;
	}

	WeaponSlotArray[InSlotIndex] = INDEX_NONE;
	OnRep_WeaponSlotArray();

	if (ActiveSlotIndex == InSlotIndex)
	{
		ActivateSlot(INDEX_NONE);
	}

	return true;
}

void UMyEquipmentComponent::RequestAssignItemToSlot(int32 InSlotIndex, int32 InItemInstanceId)
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || WeaponSlotArray.IsValidIndex(InSlotIndex) == false || InItemInstanceId == INDEX_NONE)
	{
		return;
	}

	if (OwnerActor->HasAuthority())
	{
		AssignItemToSlot(InSlotIndex, InItemInstanceId);
	}
	else
	{
		ServerAssignItemToSlot(InSlotIndex, InItemInstanceId);
	}
}

void UMyEquipmentComponent::RequestClearSlot(int32 InSlotIndex)
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || WeaponSlotArray.IsValidIndex(InSlotIndex) == false)
	{
		return;
	}

	if (OwnerActor->HasAuthority())
	{
		ClearSlot(InSlotIndex);
	}
	else
	{
		ServerClearSlot(InSlotIndex);
	}
}

void UMyEquipmentComponent::ServerAssignItemToSlot_Implementation(int32 InSlotIndex, int32 InItemInstanceId)
{
	AssignItemToSlot(InSlotIndex, InItemInstanceId);
}

void UMyEquipmentComponent::ServerClearSlot_Implementation(int32 InSlotIndex)
{
	ClearSlot(InSlotIndex);
}

bool UMyEquipmentComponent::AssignThrowableToSlot(int32 InItemInstanceId)
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false || InItemInstanceId == INDEX_NONE)
	{
		return false;
	}

	const UMyInventoryComponent* InventoryComponent = ResolveInventoryComponent();
	const FMyInventoryItem* InventoryItem = InventoryComponent ? InventoryComponent->FindItemById(InItemInstanceId) : nullptr;
	const FMyItemTableRowData* ItemRowData = InventoryComponent ? InventoryComponent->FindItemRowData(InItemInstanceId) : nullptr;
	if (InventoryItem == nullptr || InventoryItem->IsValid() == false ||
		ItemRowData == nullptr || ItemRowData->ItemType != EMyItemType::Throwable)
	{
		return false;
	}

	if (ThrowableSlotRowName == InventoryItem->ItemRowName)
	{
		return true;
	}

	ThrowableSlotRowName = InventoryItem->ItemRowName;
	OnRep_ThrowableSlotRowName();
	return true;
}

bool UMyEquipmentComponent::ClearThrowableSlot()
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false)
	{
		return false;
	}

	if (ThrowableSlotRowName.IsNone())
	{
		return true;
	}

	ThrowableSlotRowName = NAME_None;
	OnRep_ThrowableSlotRowName();
	return true;
}

void UMyEquipmentComponent::RequestAssignThrowableToSlot(int32 InItemInstanceId)
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || InItemInstanceId == INDEX_NONE)
	{
		return;
	}

	if (OwnerActor->HasAuthority())
	{
		AssignThrowableToSlot(InItemInstanceId);
	}
	else
	{
		ServerAssignThrowableToSlot(InItemInstanceId);
	}
}

void UMyEquipmentComponent::RequestClearThrowableSlot()
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr)
	{
		return;
	}

	if (OwnerActor->HasAuthority())
	{
		ClearThrowableSlot();
	}
	else
	{
		ServerClearThrowableSlot();
	}
}

void UMyEquipmentComponent::ServerAssignThrowableToSlot_Implementation(int32 InItemInstanceId)
{
	AssignThrowableToSlot(InItemInstanceId);
}

void UMyEquipmentComponent::ServerClearThrowableSlot_Implementation()
{
	ClearThrowableSlot();
}

void UMyEquipmentComponent::ServerActivateSlot_Implementation(int32 InSlotIndex)
{
	if (WeaponSlotArray.IsValidIndex(InSlotIndex) == false || WeaponSlotArray[InSlotIndex] == INDEX_NONE)
	{
		return;
	}

	RequestActivateSlot(InSlotIndex);
}

void UMyEquipmentComponent::ServerToggleFireMode_Implementation()
{
	ToggleEquippedWeaponFireMode();
}

bool UMyEquipmentComponent::ToggleEquippedWeaponFireMode()
{
	AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false ||
		IsValid(EquippedWeapon) == false || EquippedWeapon->CanCycleFireMode() == false)
	{
		return false;
	}

	if (const UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerActor))
	{
		if (AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Equipping) ||
			AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Reloading))
		{
			return false;
		}
	}

	return EquippedWeapon->CycleFireMode();
}

void UMyEquipmentComponent::RequestToggleFireMode()
{
	AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || IsValid(EquippedWeapon) == false || EquippedWeapon->CanCycleFireMode() == false)
	{
		return;
	}

	if (const UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerActor))
	{
		if (AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Equipping) ||
			AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Reloading))
		{
			return;
		}
	}

	if (OwnerActor->HasAuthority())
	{
		ToggleEquippedWeaponFireMode();
	}
	else
	{
		ServerToggleFireMode();
	}
}

void UMyEquipmentComponent::SyncEquippedStateToInventory()
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false)
	{
		return;
	}

	SyncEquippedWeaponAmmoToInventory();
	SyncEquippedWeaponFireModeToInventory();
}

void UMyEquipmentComponent::ReleaseEquippedWeaponForDeathCleanup()
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false)
	{
		return;
	}

	UnequipCurrentWeapon();
	ActiveSlotIndex = INDEX_NONE;
}

void UMyEquipmentComponent::RestoreSavedEquipmentState(
	const TArray<int32>& InSavedWeaponSlotArray,
	int32 InSavedActiveSlotIndex,
	FName InSavedThrowableRowName)
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false)
	{
		return;
	}

	const UMyInventoryComponent* InventoryComponent = ResolveInventoryComponent();
	WeaponSlotArray.Init(INDEX_NONE, MaxWeaponSlotCount);
	if (InventoryComponent != nullptr)
	{
		const int32 CopyCount = FMath::Min(MaxWeaponSlotCount, InSavedWeaponSlotArray.Num());
		for (int32 SlotIndex = 0; SlotIndex < CopyCount; ++SlotIndex)
		{
			const int32 CandidateInstanceId = InSavedWeaponSlotArray[SlotIndex];
			const FMyInventoryItem* FoundItem = InventoryComponent->FindItemById(CandidateInstanceId);
			const FMyItemTableRowData* RowData = InventoryComponent->FindItemRowData(CandidateInstanceId);
			if (FoundItem && FoundItem->IsValid() && RowData && RowData->ItemType == EMyItemType::Weapon)
			{
				WeaponSlotArray[SlotIndex] = CandidateInstanceId;
			}
		}
	}
	OnRep_WeaponSlotArray();

	ThrowableSlotRowName = NAME_None;
	if (InventoryComponent != nullptr)
	{
		if (InSavedThrowableRowName.IsNone() == false && InventoryComponent->GetItemCountByRowName(InSavedThrowableRowName) > 0)
		{
			ThrowableSlotRowName = InSavedThrowableRowName;
		}
		else
		{
			const int32 FallbackThrowableId = InventoryComponent->FindHighestPriorityThrowableItemId();
			if (const FMyInventoryItem* FallbackItem = InventoryComponent->FindItemById(FallbackThrowableId))
			{
				ThrowableSlotRowName = FallbackItem->ItemRowName;
			}
		}
	}
	OnRep_ThrowableSlotRowName();

	if (WeaponSlotArray.IsValidIndex(InSavedActiveSlotIndex) && WeaponSlotArray[InSavedActiveSlotIndex] != INDEX_NONE)
	{
		ActivateSlot(InSavedActiveSlotIndex);
	}
	else
	{
		ActivateSlot(INDEX_NONE);
	}
}

bool UMyEquipmentComponent::ActivateSlot(int32 InSlotIndex)
{
	AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false)
	{
		return false;
	}

	if (InSlotIndex == INDEX_NONE)
	{
		if (ActiveSlotIndex == INDEX_NONE && EquippedWeapon == nullptr)
		{
			return true;
		}

		UnequipCurrentWeapon();
		ActiveSlotIndex = INDEX_NONE;
		OnRep_ActiveSlotIndex();
		OnRep_EquippedWeapon();
		return true;
	}

	if (WeaponSlotArray.IsValidIndex(InSlotIndex) == false)
	{
		return false;
	}

	const int32 TargetItemInstanceId = WeaponSlotArray[InSlotIndex];
	const UMyInventoryComponent* InventoryComponent = ResolveInventoryComponent();
	const FMyInventoryItem* InventoryItem = InventoryComponent ? InventoryComponent->FindItemById(TargetItemInstanceId) : nullptr;
	const FMyItemTableRowData* ItemRowData = InventoryComponent ? InventoryComponent->FindItemRowData(TargetItemInstanceId) : nullptr;
	if (InventoryItem == nullptr || ItemRowData == nullptr || ItemRowData->ItemType != EMyItemType::Weapon || ItemRowData->WeaponData.WeaponClass == nullptr)
	{
		return false;
	}

	if (ActiveSlotIndex == InSlotIndex && EquippedItemInstanceId == TargetItemInstanceId && IsValid(EquippedWeapon))
	{
		return true;
	}

	const AMyWeapon* WeaponDefaults = ItemRowData->WeaponData.WeaponClass.GetDefaultObject();
	const EMyWeaponFireMode InitialFireMode = InventoryItem->bHasSavedFireMode
		? InventoryItem->SavedFireMode
		: (WeaponDefaults ? WeaponDefaults->GetDefaultFireMode() : EMyWeaponFireMode::Single);

	AMyWeapon* NewWeapon = SpawnAndAttachWeapon(
		ItemRowData->WeaponData.WeaponClass,
		InventoryItem->ItemRowName,
		InventoryItem->SavedAmmo,
		InitialFireMode);
	if (IsValid(NewWeapon) == false)
	{
		return false;
	}

	UnequipCurrentWeapon();

	EquippedWeapon = NewWeapon;
	EquippedItemInstanceId = TargetItemInstanceId;
	ServerWeaponAmmoChangedHandle = NewWeapon->OnAmmoChanged.AddUObject(
		this, &ThisClass::OnServerWeaponAmmoChanged);
	ServerWeaponFireModeChangedHandle = NewWeapon->OnFireModeChanged.AddUObject(
		this, &ThisClass::OnServerWeaponFireModeChanged);
	GrantWeaponAbilities(NewWeapon);

	ActiveSlotIndex = InSlotIndex;
	OnRep_ActiveSlotIndex();
	OnRep_EquippedWeapon();
	return true;
}

void UMyEquipmentComponent::RequestActivateSlot(int32 InSlotIndex)
{
	AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr)
	{
		return;
	}

	if (InSlotIndex != INDEX_NONE)
	{
		if (WeaponSlotArray.IsValidIndex(InSlotIndex) == false || WeaponSlotArray[InSlotIndex] == INDEX_NONE)
		{
			return;
		}

		if (ActiveSlotIndex == InSlotIndex && IsValid(EquippedWeapon))
		{
			return;
		}
	}

	if (OwnerActor->HasAuthority() == false)
	{
		if (InSlotIndex != INDEX_NONE)
		{
			ServerActivateSlot(InSlotIndex);
		}
		return;
	}

	if (UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerActor))
	{
		FGameplayEventData EventData;
		EventData.EventTag = MyGameplayTags::Event_Equipment_Equip;
		EventData.Instigator = OwnerActor;
		EventData.Target = OwnerActor;
		EventData.EventMagnitude = static_cast<float>(InSlotIndex);
		if (AbilitySystemComponent->HandleGameplayEvent(EventData.EventTag, &EventData) > 0)
		{
			return;
		}
	}

	ActivateSlot(InSlotIndex);
}

void UMyEquipmentComponent::OnRep_EquippedWeapon()
{
	if (IsValid(EquippedWeapon))
	{
		if (ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner()))
		{
			EquippedWeapon->AttachMeshesToCharacter(OwnerCharacter);
		}
	}

	OnEquippedWeaponChanged.Broadcast();
}

void UMyEquipmentComponent::OnRep_WeaponSlotArray()
{
	OnWeaponSlotArrayChanged.Broadcast();
}

void UMyEquipmentComponent::OnRep_ActiveSlotIndex()
{
	OnWeaponSlotArrayChanged.Broadcast();
}

void UMyEquipmentComponent::OnRep_ThrowableSlotRowName()
{
	OnWeaponSlotArrayChanged.Broadcast();
}

void UMyEquipmentComponent::OnInventoryWeaponAdded(int32 InItemInstanceId)
{
	const int32 EmptySlotIndex = FindFirstEmptySlot();
	if (EmptySlotIndex == INDEX_NONE)
	{
		return;
	}

	if (AssignItemToSlot(EmptySlotIndex, InItemInstanceId) && ActiveSlotIndex == INDEX_NONE && EquippedWeapon == nullptr)
	{
		RequestActivateSlot(EmptySlotIndex);
	}
}

void UMyEquipmentComponent::OnInventoryThrowableAdded(int32 InItemInstanceId)
{
	if (ThrowableSlotRowName.IsNone() == false)
	{
		return;
	}

	AssignThrowableToSlot(InItemInstanceId);
}

void UMyEquipmentComponent::OnServerInventoryChanged()
{
	if (ThrowableSlotRowName.IsNone())
	{
		return;
	}

	const UMyInventoryComponent* InventoryComponent = ResolveInventoryComponent();
	if (InventoryComponent == nullptr)
	{
		ClearThrowableSlot();
		return;
	}

	if (InventoryComponent->GetItemCountByRowName(ThrowableSlotRowName) <= 0)
	{
		const int32 NextThrowableId = InventoryComponent->FindHighestPriorityThrowableItemId();
		if (NextThrowableId == INDEX_NONE || AssignThrowableToSlot(NextThrowableId) == false)
		{
			ClearThrowableSlot();
		}
	}
}

void UMyEquipmentComponent::OnServerWeaponAmmoChanged(int32 InCurrentAmmo, int32 InMaxAmmo)
{
	SyncEquippedWeaponAmmoToInventory();
}

void UMyEquipmentComponent::OnServerWeaponFireModeChanged(EMyWeaponFireMode InFireMode)
{
	SyncEquippedWeaponFireModeToInventory();
}

void UMyEquipmentComponent::SyncEquippedWeaponAmmoToInventory()
{
	if (EquippedItemInstanceId == INDEX_NONE || IsValid(EquippedWeapon) == false)
	{
		return;
	}

	if (UMyInventoryComponent* InventoryComponent = ResolveInventoryComponent())
	{
		InventoryComponent->UpdateWeaponSavedAmmo(EquippedItemInstanceId, EquippedWeapon->GetCurrentAmmo());
	}
}

void UMyEquipmentComponent::SyncEquippedWeaponFireModeToInventory()
{
	if (EquippedItemInstanceId == INDEX_NONE || IsValid(EquippedWeapon) == false)
	{
		return;
	}

	if (UMyInventoryComponent* InventoryComponent = ResolveInventoryComponent())
	{
		InventoryComponent->UpdateWeaponSavedFireMode(EquippedItemInstanceId, EquippedWeapon->GetCurrentFireMode());
	}
}

AMyWeapon* UMyEquipmentComponent::SpawnAndAttachWeapon(
	TSubclassOf<AMyWeapon> InWeaponClass,
	FName InItemRowName,
	int32 InInitialAmmo,
	EMyWeaponFireMode InInitialFireMode)
{
	AActor* OwnerActor = GetOwner();
	const AMyWeapon* WeaponDefaults = InWeaponClass ? InWeaponClass.GetDefaultObject() : nullptr;
	ACharacter* OwnerCharacter = Cast<ACharacter>(OwnerActor);
	USkeletalMeshComponent* OwnerMeshComponent = OwnerCharacter ? OwnerCharacter->GetMesh() :
		(OwnerActor ? OwnerActor->FindComponentByClass<USkeletalMeshComponent>() : nullptr);
	if (OwnerActor == nullptr || WeaponDefaults == nullptr || OwnerMeshComponent == nullptr)
	{
		return nullptr;
	}

	const FName EquipSocketName = WeaponDefaults->GetEquipSocketName();
	if (OwnerMeshComponent->DoesSocketExist(EquipSocketName) == false)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = OwnerActor;
	SpawnParameters.Instigator = Cast<APawn>(OwnerActor);
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMyWeapon* NewWeapon = GetWorld()->SpawnActor<AMyWeapon>(
		InWeaponClass, OwnerActor->GetActorTransform(), SpawnParameters);
	if (IsValid(NewWeapon) == false)
	{
		return nullptr;
	}

	if (OwnerCharacter)
	{
		if (NewWeapon->AttachMeshesToCharacter(OwnerCharacter) == false)
		{
			NewWeapon->Destroy();
			return nullptr;
		}
	}
	else if (NewWeapon->AttachToComponent(OwnerMeshComponent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, EquipSocketName) == false)
	{
		NewWeapon->Destroy();
		return nullptr;
	}
	else
	{
		NewWeapon->SetActorRelativeTransform(NewWeapon->GetEquipRelativeTransform());
	}

	NewWeapon->InitializeItemRowName(InItemRowName);
	NewWeapon->InitializeAmmo(InInitialAmmo);
	NewWeapon->InitializeFireMode(InInitialFireMode);
	return NewWeapon;
}

void UMyEquipmentComponent::UnequipCurrentWeapon()
{
	SyncEquippedWeaponAmmoToInventory();
	SyncEquippedWeaponFireModeToInventory();

	if (IsValid(EquippedWeapon))
	{
		if (ServerWeaponAmmoChangedHandle.IsValid())
		{
			EquippedWeapon->OnAmmoChanged.Remove(ServerWeaponAmmoChangedHandle);
		}
		if (ServerWeaponFireModeChangedHandle.IsValid())
		{
			EquippedWeapon->OnFireModeChanged.Remove(ServerWeaponFireModeChangedHandle);
		}
	}
	ServerWeaponAmmoChangedHandle.Reset();
	ServerWeaponFireModeChangedHandle.Reset();

	ClearGrantedWeaponAbilities();

	if (IsValid(EquippedWeapon))
	{
		EquippedWeapon->DetachMeshesFromCharacter();
		EquippedWeapon->Destroy();
		EquippedWeapon = nullptr;
	}

	EquippedItemInstanceId = INDEX_NONE;
}

void UMyEquipmentComponent::GrantWeaponAbilities(AMyWeapon* InWeapon)
{
	AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false || IsValid(InWeapon) == false)
	{
		return;
	}

	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerActor);
	if (AbilitySystemComponent == nullptr)
	{
		return;
	}

	GrantedAbilitySystemComponent = AbilitySystemComponent;

	if (const TSubclassOf<UGameplayAbility> FireAbilityClass = InWeapon->GetFireAbilityClass())
	{
		FGameplayAbilitySpec FireAbilitySpec(FireAbilityClass, 1, INDEX_NONE, InWeapon);
		GrantedWeaponAbilityHandleArray.Add(AbilitySystemComponent->GiveAbility(FireAbilitySpec));
	}

	if (const TSubclassOf<UGameplayAbility> ReloadAbilityClass = InWeapon->GetReloadAbilityClass())
	{
		FGameplayAbilitySpec ReloadAbilitySpec(ReloadAbilityClass, 1, INDEX_NONE, InWeapon);
		GrantedWeaponAbilityHandleArray.Add(AbilitySystemComponent->GiveAbility(ReloadAbilitySpec));
	}
}

void UMyEquipmentComponent::ClearGrantedWeaponAbilities()
{
	if (UAbilitySystemComponent* AbilitySystemComponent = GrantedAbilitySystemComponent.Get())
	{
		for (const FGameplayAbilitySpecHandle& AbilityHandle : GrantedWeaponAbilityHandleArray)
		{
			if (AbilityHandle.IsValid())
			{
				AbilitySystemComponent->ClearAbility(AbilityHandle);
			}
		}
	}

	GrantedWeaponAbilityHandleArray.Reset();
	GrantedAbilitySystemComponent.Reset();
}

UMyInventoryComponent* UMyEquipmentComponent::ResolveInventoryComponent() const
{
	const AActor* OwnerActor = GetOwner();
	return OwnerActor ? OwnerActor->FindComponentByClass<UMyInventoryComponent>() : nullptr;
}
