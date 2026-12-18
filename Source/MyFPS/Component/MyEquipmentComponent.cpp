#include "MyEquipmentComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"

#include "Item/MyFieldItem.h"
#include "Weapon/MyWeapon.h"

UMyEquipmentComponent::UMyEquipmentComponent()
{
	SetIsReplicatedByDefault(true);
}

bool UMyEquipmentComponent::EquipItem(AMyFieldItem* InFieldItem)
{
	AActor* OwnerActor = GetOwner();
	if (OwnerActor == nullptr || OwnerActor->HasAuthority() == false || IsValid(InFieldItem) == false ||
		InFieldItem->IsActorBeingDestroyed())
	{
		return false;
	}

	const TSubclassOf<AMyWeapon> WeaponClass = InFieldItem->GetWeaponClass();
	const AMyWeapon* WeaponDefaults = WeaponClass.GetDefaultObject();
	const ACharacter* OwnerCharacter = Cast<ACharacter>(OwnerActor);
	USkeletalMeshComponent* OwnerMeshComponent = OwnerCharacter ? OwnerCharacter->GetMesh() :
		OwnerActor->FindComponentByClass<USkeletalMeshComponent>();
	if (WeaponDefaults == nullptr || OwnerMeshComponent == nullptr)
	{
		return false;
	}

	const FName EquipSocketName = WeaponDefaults->GetEquipSocketName();
	if (OwnerMeshComponent->DoesSocketExist(EquipSocketName) == false)
	{
		return false;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = OwnerActor;
	SpawnParameters.Instigator = Cast<APawn>(OwnerActor);
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AMyWeapon* NewWeapon = GetWorld()->SpawnActor<AMyWeapon>(
		WeaponClass, OwnerMeshComponent->GetSocketTransform(EquipSocketName), SpawnParameters);
	if (IsValid(NewWeapon) == false)
	{
		return false;
	}

	if (NewWeapon->AttachToComponent(OwnerMeshComponent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, EquipSocketName) == false)
	{
		NewWeapon->Destroy();
		return false;
	}

	NewWeapon->SetActorRelativeTransform(NewWeapon->GetEquipRelativeTransform());
	if (InFieldItem->Destroy() == false)
	{
		NewWeapon->Destroy();
		return false;
	}

	if (IsValid(EquippedWeapon))
	{
		EquippedWeapon->Destroy();
	}

	EquippedWeapon = NewWeapon;
	OnRep_EquippedWeapon();
	return true;
}

void UMyEquipmentComponent::OnRep_EquippedWeapon()
{
	OnEquippedWeaponChanged.Broadcast();
}

void UMyEquipmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UMyEquipmentComponent, EquippedWeapon);
}

void UMyEquipmentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	const AActor* OwnerActor = GetOwner();
	if (EndPlayReason == EEndPlayReason::Destroyed && OwnerActor && OwnerActor->HasAuthority() && IsValid(EquippedWeapon))
	{
		EquippedWeapon->Destroy();
	}

	Super::EndPlay(EndPlayReason);
}
