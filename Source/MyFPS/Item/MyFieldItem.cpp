#include "Item/MyFieldItem.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

#include "Component/MyInventoryComponent.h"
#include "Data/DataTable/MyItemTableRowData.h"
#include "Subsystem/MyGameDataSubsystem.h"

#define LOCTEXT_NAMESPACE "MyFieldItem"

AMyFieldItem::AMyFieldItem()
{
	bReplicates = true;

	InteractionBoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionBoxComponent"));
	InteractionBoxComponent->SetupAttachment(RootSceneComponent);
	InteractionBoxComponent->InitBoxExtent(FVector(60.0f, 60.0f, 50.0f));
	InteractionBoxComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 30.0f));
	InteractionBoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionBoxComponent->SetCollisionObjectType(ECC_WorldDynamic);
	InteractionBoxComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionBoxComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractionBoxComponent->SetGenerateOverlapEvents(true);
}

void AMyFieldItem::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	RefreshItemVisual();
}

void AMyFieldItem::BeginPlay()
{
	Super::BeginPlay();

	RefreshItemVisual();
}

FText AMyFieldItem::GetInteractionPromptText() const
{
	const FMyItemTableRowData* ItemRowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, ItemRowName);
	const FText EffectiveName = (ItemRowData && ItemRowData->DisplayName.IsEmpty() == false)
		? ItemRowData->DisplayName
		: FText::FromName(ItemRowName);

	if (ItemCount > 1)
	{
		return FText::Format(
			LOCTEXT("InteractionPromptStackFormat", "[E] Pick Up {0} x{1}"),
			EffectiveName,
			FText::AsNumber(ItemCount));
	}

	return FText::Format(LOCTEXT("InteractionPromptSingleFormat", "[E] Pick Up {0}"), EffectiveName);
}

bool AMyFieldItem::CanInteract(const AActor* InInteractor) const
{
	if (bIsConsumed || IsActorBeingDestroyed() || IsValid(InInteractor) == false ||
		ItemRowName.IsNone() || ItemCount <= 0 || InteractionBoxComponent == nullptr)
	{
		return false;
	}

	if (InteractionBoxComponent->IsOverlappingActor(InInteractor) == false)
	{
		return false;
	}

	if (UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, ItemRowName) == nullptr)
	{
		return false;
	}

	return InInteractor->FindComponentByClass<UMyInventoryComponent>() != nullptr;
}

void AMyFieldItem::DoInteraction(AActor* InInteractor)
{
	if (HasAuthority() == false || CanInteract(InInteractor) == false)
	{
		return;
	}

	UMyInventoryComponent* InventoryComponent = InInteractor->FindComponentByClass<UMyInventoryComponent>();
	if (InventoryComponent == nullptr)
	{
		return;
	}

	bIsConsumed = true;
	if (InventoryComponent->AddItem(ItemRowName, ItemCount) != INDEX_NONE)
	{
		Destroy();
		return;
	}

	bIsConsumed = false;
}

void AMyFieldItem::RefreshItemVisual()
{
	if (ItemMeshComponent == nullptr)
	{
		return;
	}

	const FMyItemTableRowData* ItemRowData = ItemRowName.IsNone()
		? nullptr
		: UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, ItemRowName);
	if (ItemRowData == nullptr)
	{
		ItemMeshComponent->EmptyOverrideMaterials();
		return;
	}

	if (ItemRowData->FieldMesh.IsNull() == false)
	{
		if (UStaticMesh* LoadedMesh = ItemRowData->FieldMesh.LoadSynchronous())
		{
			ItemMeshComponent->SetStaticMesh(LoadedMesh);
		}
	}

	ItemMeshComponent->EmptyOverrideMaterials();
	if (ItemRowData->FieldMeshMaterial.IsNull() == false)
	{
		if (UMaterialInterface* LoadedMaterial = ItemRowData->FieldMeshMaterial.LoadSynchronous())
		{
			ItemMeshComponent->SetMaterial(0, LoadedMaterial);
		}
	}

	ItemMeshComponent->SetRelativeScale3D(ItemRowData->FieldMeshScale);
}

#undef LOCTEXT_NAMESPACE
