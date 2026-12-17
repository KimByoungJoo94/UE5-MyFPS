#include "MyItem.h"
#include "Components/StaticMeshComponent.h"

AMyItem::AMyItem()
{
	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	SetRootComponent(RootSceneComponent);
	
	ItemMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMeshComponent"));
	ItemMeshComponent->SetupAttachment(RootSceneComponent);
	ItemMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}


