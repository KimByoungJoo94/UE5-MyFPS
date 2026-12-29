#include "Animation/Notify/MyAnimNotify_SpawnGrenade.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

#include "Ability/MyThrowGrenadeAbility.h"
#include "Character/MyCharacter.h"

UMyAnimNotify_SpawnGrenade::UMyAnimNotify_SpawnGrenade()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(110, 210, 120, 255);
	bShouldFireInEditor = false;
#endif
}

FString UMyAnimNotify_SpawnGrenade::GetNotifyName_Implementation() const
{
	return TEXT("SpawnGrenade");
}

void UMyAnimNotify_SpawnGrenade::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (MeshComp == nullptr)
	{
		return;
	}

	const UWorld* World = MeshComp->GetWorld();
	if (World == nullptr || World->IsGameWorld() == false)
	{
		return;
	}

	AMyCharacter* OwnerCharacter = Cast<AMyCharacter>(MeshComp->GetOwner());
	if (OwnerCharacter == nullptr || OwnerCharacter->GetMesh() != MeshComp)
	{
		return;
	}

	UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent();
	if (ASC == nullptr)
	{
		return;
	}

	if (FGameplayAbilitySpec* AbilitySpec = ASC->FindAbilitySpecFromClass(UMyThrowGrenadeAbility::StaticClass()))
	{
		if (UMyThrowGrenadeAbility* ThrowAbility = Cast<UMyThrowGrenadeAbility>(AbilitySpec->GetPrimaryInstance()))
		{
			if (ThrowAbility->IsActive())
			{
				ThrowAbility->OnAnimNotifySpawnGrenade();
			}
		}
	}
}

#if WITH_EDITOR
bool UMyAnimNotify_SpawnGrenade::CanBePlaced(UAnimSequenceBase* Animation) const
{
	return Animation && Animation->IsA<UAnimMontage>();
}
#endif
