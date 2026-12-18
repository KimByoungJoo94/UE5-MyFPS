#include "MyItem.h"
#include "Components/StaticMeshComponent.h"

AMyItem::AMyItem()
{
	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	SetRootComponent(RootSceneComponent);
	
	ItemMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMeshComponent"));
	ItemMeshComponent->SetupAttachment(RootSceneComponent);
	ItemMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ItemMeshComponent->SetRelativeLocation(FVector(0.f, 0.f, 10.f));
}


