#include "Item/MyFieldItem.h"
#include "Components/BoxComponent.h"
#include "Character/MyPlayerCharacter.h"

AMyFieldItem::AMyFieldItem()
{
	InteractionBoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionBoxComponent"));
	InteractionBoxComponent->SetupAttachment(RootSceneComponent);
	InteractionBoxComponent->InitBoxExtent(FVector(50.0f));
	InteractionBoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionBoxComponent->SetCollisionObjectType(ECC_WorldDynamic);
	InteractionBoxComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionBoxComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractionBoxComponent->SetGenerateOverlapEvents(true);
	InteractionBoxComponent->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnInteractionBoxBeginOverlap);
}

void AMyFieldItem::OnInteractionBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const AMyPlayerCharacter* PlayerCharacter = Cast<AMyPlayerCharacter>(OtherActor);
	if (PlayerCharacter == nullptr || GetAttachParentActor())
	{
		return;
	}

	USkeletalMeshComponent* PlayerMeshComponent = PlayerCharacter->GetMesh();
	if (PlayerMeshComponent == nullptr || PlayerMeshComponent->DoesSocketExist(EquipSocketName) == false)
	{
		return;
	}

	if (AttachToComponent(PlayerMeshComponent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, EquipSocketName))
	{
		InteractionBoxComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}