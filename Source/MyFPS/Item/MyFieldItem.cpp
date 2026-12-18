#include "Item/MyFieldItem.h"

#include "Components/BoxComponent.h"

#include "Interface/MyEquipInterface.h"
#include "Weapon/MyWeapon.h"

AMyFieldItem::AMyFieldItem()
{
	bReplicates = true;
	WeaponClass = AMyWeapon::StaticClass();

	InteractionBoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionBoxComponent"));
	InteractionBoxComponent->SetupAttachment(RootSceneComponent);
	InteractionBoxComponent->InitBoxExtent(FVector(50.0f));
	InteractionBoxComponent->SetRelativeLocation(FVector(0.f, 0.f, 25.f));
	InteractionBoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionBoxComponent->SetCollisionObjectType(ECC_WorldDynamic);
	InteractionBoxComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionBoxComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractionBoxComponent->SetGenerateOverlapEvents(true);
	InteractionBoxComponent->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnInteractionBoxBeginOverlap);
}

void AMyFieldItem::OnInteractionBoxBeginOverlap(UPrimitiveComponent* InOverlappedComponent, AActor* InOtherActor, UPrimitiveComponent* InOtherComponent, int32 InOtherBodyIndex, bool InFromSweep, const FHitResult& InSweepResult)
{
	if (HasAuthority() == false)
	{
		return;
	}

	if (IMyEquipInterface* EquipTarget = Cast<IMyEquipInterface>(InOtherActor))
	{
		EquipTarget->RequestEquipItem(this);
	}
}
