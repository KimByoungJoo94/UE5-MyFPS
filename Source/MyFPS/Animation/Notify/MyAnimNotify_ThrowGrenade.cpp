#include "Animation/Notify/MyAnimNotify_ThrowGrenade.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

#include "Ability/MyThrowGrenadeAbility.h"
#include "Character/MyCharacter.h"

UMyAnimNotify_ThrowGrenade::UMyAnimNotify_ThrowGrenade()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(240, 165, 75, 255);
	bShouldFireInEditor = false;
#endif
}

FString UMyAnimNotify_ThrowGrenade::GetNotifyName_Implementation() const
{
	return TEXT("ThrowGrenade");
}

void UMyAnimNotify_ThrowGrenade::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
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
				ThrowAbility->OnAnimNotifyThrowGrenade();
			}
		}
	}
}

#if WITH_EDITOR
bool UMyAnimNotify_ThrowGrenade::CanBePlaced(UAnimSequenceBase* Animation) const
{
	return Animation && Animation->IsA<UAnimMontage>();
}
#endif
