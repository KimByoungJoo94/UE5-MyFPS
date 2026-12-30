#include "Component/MyInventoryComponent.h"

#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Net/UnrealNetwork.h"

#include "Data/DataTable/MyItemTableRowData.h"
#include "MyFPS.h"
#include "Subsystem/MyGameDataSubsystem.h"
#include "Subsystem/MyWeaponAttackSubsystem.h"
#include "Weapon/MyWeapon.h"

UMyInventoryComponent::UMyInventoryComponent()
{
	SetIsReplicatedByDefault(true);
}

void UMyInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(UMyInventoryComponent, ItemArray, COND_OwnerOnly);
}

const FMyInventoryItem* UMyInventoryComponent::FindItemById(int32 InInstanceId) const
{
	if (InInstanceId == INDEX_NONE)
	{
		return nullptr;
	}

	return ItemArray.FindByPredicate([InInstanceId](const FMyInventoryItem& InEntry)
	{
		return InEntry.InstanceId == InInstanceId;
	});
}

const FMyItemTableRowData* UMyInventoryComponent::FindItemRowData(int32 InInstanceId) const
{
	const FMyInventoryItem* FoundItem = FindItemById(InInstanceId);
	if (FoundItem == nullptr)
	{
		return nullptr;
	}

	return UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, FoundItem->ItemRowName);
}

int32 UMyInventoryComponent::GetItemCountByRowName(FName InItemRowName) const
{
	if (InItemRowName.IsNone())
	{
		return 0;
	}

	int32 TotalCount = 0;
	for (const FMyInventoryItem& Entry : ItemArray)
	{
		if (Entry.IsValid() && Entry.ItemRowName == InItemRowName)
		{
			TotalCount += Entry.StackCount;
		}
	}

	return TotalCount;
}

int32 UMyInventoryComponent::GetAmmoCountByWeaponType(const FGameplayTag& InWeaponTypeTag) const
{
	if (InWeaponTypeTag.IsValid() == false)
	{
		return 0;
	}

	int32 TotalAmmoCount = 0;
	for (const FMyInventoryItem& Entry : ItemArray)
	{
		if (Entry.IsValid() == false)
		{
			continue;
		}

		const FMyItemTableRowData* ItemRowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, Entry.ItemRowName);
		if (ItemRowData && ItemRowData->ItemType == EMyItemType::Ammo && ItemRowData->AmmoData.WeaponTypeTag == InWeaponTypeTag)
		{
			TotalAmmoCount += Entry.StackCount;
		}
	}

	return TotalAmmoCount;
}

int32 UMyInventoryComponent::GetTotalThrowableCount() const
{
	int32 TotalThrowableCount = 0;
	for (const FMyInventoryItem& Entry : ItemArray)
	{
		if (Entry.IsValid() == false)
		{
			continue;
		}

		const FMyItemTableRowData* ItemRowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, Entry.ItemRowName);
		if (ItemRowData && ItemRowData->ItemType == EMyItemType::Throwable)
		{
			TotalThrowableCount += Entry.StackCount;
		}
	}

	return TotalThrowableCount;
}

int32 UMyInventoryComponent::FindHighestPriorityThrowableItemId() const
{
	int32 BestInstanceId = INDEX_NONE;
	int32 BestPriority = MAX_int32;

	for (const FMyInventoryItem& Entry : ItemArray)
	{
		if (Entry.IsValid() == false)
		{
			continue;
		}

		const FMyItemTableRowData* ItemRowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, Entry.ItemRowName);
		if (ItemRowData == nullptr || ItemRowData->ItemType != EMyItemType::Throwable)
		{
			continue;
		}

		const int32 CandidatePriority = static_cast<int32>(ItemRowData->ThrowableData.AutoEquipPriority);
		if (BestInstanceId == INDEX_NONE || CandidatePriority < BestPriority)
		{
			BestPriority = CandidatePriority;
			BestInstanceId = Entry.InstanceId;
		}
	}

	return BestInstanceId;
}

FMyInventoryItem* UMyInventoryComponent::FindMutableItemById(int32 InInstanceId)
{
	if (InInstanceId == INDEX_NONE)
	{
		return nullptr;
	}

	return ItemArray.FindByPredicate([InInstanceId](const FMyInventoryItem& InEntry)
	{
		return InEntry.InstanceId == InInstanceId;
	});
}

int32 UMyInventoryComponent::AddItem(FName InItemRowName, int32 InCount, int32 InInitialAmmo)
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false || InItemRowName.IsNone() || InCount <= 0)
	{
		return INDEX_NONE;
	}

	const FMyItemTableRowData* ItemRowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, InItemRowName);
	if (ItemRowData == nullptr)
	{
		UE_LOG(LogMyFPS, Warning, TEXT("UMyInventoryComponent::AddItem failed: Row '%s' not found in Item DataTable."),
			*InItemRowName.ToString());
		return INDEX_NONE;
	}

	if (ItemRowData->ItemType == EMyItemType::Weapon)
	{
		const AMyWeapon* WeaponDefaults = ItemRowData->WeaponData.WeaponClass
			? ItemRowData->WeaponData.WeaponClass.GetDefaultObject()
			: nullptr;
		if (WeaponDefaults == nullptr)
		{
			UE_LOG(LogMyFPS, Warning, TEXT("UMyInventoryComponent::AddItem failed: Weapon row '%s' has no valid WeaponClass."),
				*InItemRowName.ToString());
			return INDEX_NONE;
		}

		const int32 ResolvedAmmo = (InInitialAmmo >= 0)
			? FMath::Clamp(InInitialAmmo, 0, WeaponDefaults->GetMaxMagazineAmmo())
			: WeaponDefaults->GetMaxMagazineAmmo();

		TArray<int32, TInlineAllocator<4>> AddedWeaponIdArray;
		for (int32 Index = 0; Index < InCount; ++Index)
		{
			FMyInventoryItem NewEntry;
			NewEntry.InstanceId = NextInstanceId++;
			NewEntry.ItemRowName = InItemRowName;
			NewEntry.StackCount = 1;
			NewEntry.SavedAmmo = ResolvedAmmo;
			NewEntry.bHasSavedFireMode = true;
			NewEntry.SavedFireMode = WeaponDefaults->GetDefaultFireMode();

			ItemArray.Add(NewEntry);
			AddedWeaponIdArray.Add(NewEntry.InstanceId);
		}

		OnRep_ItemArray();

		for (const int32 AddedId : AddedWeaponIdArray)
		{
			OnWeaponItemAdded.Broadcast(AddedId);
		}

		return AddedWeaponIdArray.Num() > 0 ? AddedWeaponIdArray[0] : INDEX_NONE;
	}

	const int32 MaxStackCount = FMath::Max(1, ItemRowData->MaxStackCount);
	int32 RemainingCount = InCount;
	int32 ResultInstanceId = INDEX_NONE;

	if (MaxStackCount > 1)
	{
		for (FMyInventoryItem& ExistingEntry : ItemArray)
		{
			if (RemainingCount <= 0)
			{
				break;
			}

			if (ExistingEntry.ItemRowName == InItemRowName && ExistingEntry.StackCount < MaxStackCount)
			{
				const int32 SpaceInStack = MaxStackCount - ExistingEntry.StackCount;
				const int32 AmountToAdd = FMath::Min(SpaceInStack, RemainingCount);
				ExistingEntry.StackCount += AmountToAdd;
				RemainingCount -= AmountToAdd;

				if (ResultInstanceId == INDEX_NONE)
				{
					ResultInstanceId = ExistingEntry.InstanceId;
				}
			}
		}
	}

	while (RemainingCount > 0)
	{
		const int32 StackAmount = FMath::Min(MaxStackCount, RemainingCount);

		FMyInventoryItem NewEntry;
		NewEntry.InstanceId = NextInstanceId++;
		NewEntry.ItemRowName = InItemRowName;
		NewEntry.StackCount = StackAmount;
		ItemArray.Add(NewEntry);

		if (ResultInstanceId == INDEX_NONE)
		{
			ResultInstanceId = NewEntry.InstanceId;
		}

		RemainingCount -= StackAmount;
	}

	OnRep_ItemArray();

	if (ResultInstanceId != INDEX_NONE && ItemRowData->ItemType == EMyItemType::Throwable)
	{
		OnThrowableItemAdded.Broadcast(ResultInstanceId);
	}

	return ResultInstanceId;
}

void UMyInventoryComponent::RestoreSavedItems(const TArray<FMyInventoryItem>& InSavedItemArray, int32 InNextInstanceId)
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false)
	{
		return;
	}

	ItemArray = InSavedItemArray;

	int32 ComputedNextId = FMath::Max(1, InNextInstanceId);
	for (const FMyInventoryItem& Entry : ItemArray)
	{
		if (Entry.InstanceId >= ComputedNextId)
		{
			ComputedNextId = Entry.InstanceId + 1;
		}
	}
	NextInstanceId = ComputedNextId;

	OnRep_ItemArray();
}

bool UMyInventoryComponent::RemoveItemById(int32 InInstanceId, int32 InCount)
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false || InInstanceId == INDEX_NONE || InCount <= 0)
	{
		return false;
	}

	const int32 ItemIndex = ItemArray.IndexOfByPredicate([InInstanceId](const FMyInventoryItem& InEntry)
	{
		return InEntry.InstanceId == InInstanceId;
	});
	if (ItemIndex == INDEX_NONE)
	{
		return false;
	}

	if (ItemArray[ItemIndex].StackCount > InCount)
	{
		ItemArray[ItemIndex].StackCount -= InCount;
	}
	else
	{
		ItemArray.RemoveAt(ItemIndex);
	}

	OnRep_ItemArray();
	return true;
}

bool UMyInventoryComponent::ConsumeItemByRowName(FName InItemRowName, int32 InCount)
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false || InItemRowName.IsNone() || InCount <= 0)
	{
		return false;
	}

	if (GetItemCountByRowName(InItemRowName) < InCount)
	{
		return false;
	}

	int32 RemainingToConsume = InCount;
	for (int32 ItemIndex = ItemArray.Num() - 1; ItemIndex >= 0 && RemainingToConsume > 0; --ItemIndex)
	{
		FMyInventoryItem& Entry = ItemArray[ItemIndex];
		if (Entry.IsValid() == false || Entry.ItemRowName != InItemRowName)
		{
			continue;
		}

		const int32 ConsumeAmount = FMath::Min(Entry.StackCount, RemainingToConsume);
		Entry.StackCount -= ConsumeAmount;
		RemainingToConsume -= ConsumeAmount;

		if (Entry.StackCount <= 0)
		{
			ItemArray.RemoveAt(ItemIndex);
		}
	}

	OnRep_ItemArray();
	return true;
}

int32 UMyInventoryComponent::ConsumeAmmoByWeaponType(const FGameplayTag& InWeaponTypeTag, int32 InMaxAmountToConsume)
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false ||
		InWeaponTypeTag.IsValid() == false || InMaxAmountToConsume <= 0)
	{
		return 0;
	}

	int32 RemainingToConsume = InMaxAmountToConsume;
	int32 TotalConsumed = 0;

	for (int32 ItemIndex = ItemArray.Num() - 1; ItemIndex >= 0 && RemainingToConsume > 0; --ItemIndex)
	{
		FMyInventoryItem& Entry = ItemArray[ItemIndex];
		if (Entry.IsValid() == false)
		{
			continue;
		}

		const FMyItemTableRowData* ItemRowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, Entry.ItemRowName);
		if (ItemRowData == nullptr || ItemRowData->ItemType != EMyItemType::Ammo ||
			ItemRowData->AmmoData.WeaponTypeTag != InWeaponTypeTag)
		{
			continue;
		}

		const int32 ConsumeAmount = FMath::Min(Entry.StackCount, RemainingToConsume);
		Entry.StackCount -= ConsumeAmount;
		RemainingToConsume -= ConsumeAmount;
		TotalConsumed += ConsumeAmount;

		if (Entry.StackCount <= 0)
		{
			ItemArray.RemoveAt(ItemIndex);
		}
	}

	if (TotalConsumed > 0)
	{
		OnRep_ItemArray();
	}

	return TotalConsumed;
}

bool UMyInventoryComponent::ConsumeFirstThrowable(FName& OutConsumedItemRowName)
{
	OutConsumedItemRowName = NAME_None;

	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false)
	{
		return false;
	}

	for (int32 ItemIndex = 0; ItemIndex < ItemArray.Num(); ++ItemIndex)
	{
		FMyInventoryItem& Entry = ItemArray[ItemIndex];
		if (Entry.IsValid() == false)
		{
			continue;
		}

		const FMyItemTableRowData* ItemRowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, Entry.ItemRowName);
		if (ItemRowData == nullptr || ItemRowData->ItemType != EMyItemType::Throwable)
		{
			continue;
		}

		OutConsumedItemRowName = Entry.ItemRowName;
		if (Entry.StackCount > 1)
		{
			--Entry.StackCount;
		}
		else
		{
			ItemArray.RemoveAt(ItemIndex);
		}

		OnRep_ItemArray();
		return true;
	}

	return false;
}

bool UMyInventoryComponent::UpdateWeaponSavedAmmo(int32 InInstanceId, int32 InSavedAmmo)
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false)
	{
		return false;
	}

	FMyInventoryItem* FoundEntry = FindMutableItemById(InInstanceId);
	if (FoundEntry == nullptr)
	{
		return false;
	}

	const FMyItemTableRowData* ItemRowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, FoundEntry->ItemRowName);
	if (ItemRowData == nullptr || ItemRowData->ItemType != EMyItemType::Weapon)
	{
		return false;
	}

	const int32 NewAmmo = FMath::Max(0, InSavedAmmo);
	if (FoundEntry->SavedAmmo == NewAmmo)
	{
		return true;
	}

	FoundEntry->SavedAmmo = NewAmmo;
	OnRep_ItemArray();
	return true;
}

bool UMyInventoryComponent::UpdateWeaponSavedFireMode(int32 InInstanceId, EMyWeaponFireMode InSavedFireMode)
{
	const AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false)
	{
		return false;
	}

	FMyInventoryItem* FoundEntry = FindMutableItemById(InInstanceId);
	if (FoundEntry == nullptr)
	{
		return false;
	}

	const FMyItemTableRowData* ItemRowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, FoundEntry->ItemRowName);
	if (ItemRowData == nullptr || ItemRowData->ItemType != EMyItemType::Weapon)
	{
		return false;
	}

	if (FoundEntry->bHasSavedFireMode && FoundEntry->SavedFireMode == InSavedFireMode)
	{
		return true;
	}

	FoundEntry->bHasSavedFireMode = true;
	FoundEntry->SavedFireMode = InSavedFireMode;
	OnRep_ItemArray();
	return true;
}

void UMyInventoryComponent::OnRep_ItemArray()
{
	if (UMyWeaponAttackSubsystem* AttackSubsystem = UMyWeaponAttackSubsystem::Get(this))
	{
		for (const FMyInventoryItem& Entry : ItemArray)
		{
			if (Entry.IsValid())
			{
				AttackSubsystem->PreloadItemAttackAssets(Entry.ItemRowName);
			}
		}
	}

	OnInventoryChanged.Broadcast();
}
