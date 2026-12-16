#include "MyAnimNotify_ComboTransition.h"

#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "../../Character/MyPlayerCharacter.h"

UMyAnimNotify_ComboTransition::UMyAnimNotify_ComboTransition()
{
	bIsNativeBranchingPoint = true;
}

FString UMyAnimNotify_ComboTransition::GetNotifyName_Implementation() const
{
	return TEXT("UMyAnimNotify_ComboTransition");
}

void UMyAnimNotify_ComboTransition::BranchingPointNotify(FBranchingPointNotifyPayload& BranchingPointPayload)
{
	USkeletalMeshComponent* MeshComponent = BranchingPointPayload.SkelMeshComponent;
	if (MeshComponent == nullptr)
	{
		return;
	}

	AMyPlayerCharacter* PlayerCharacter = Cast<AMyPlayerCharacter>(MeshComponent->GetOwner());
	if (PlayerCharacter && PlayerCharacter->GetMesh() == MeshComponent)
	{
		PlayerCharacter->TryAdvanceUnarmedCombo(BranchingPointPayload.SequenceAsset, BranchingPointPayload.MontageInstanceID);
	}
}

#if WITH_EDITOR
bool UMyAnimNotify_ComboTransition::CanBePlaced(UAnimSequenceBase* Animation) const
{
	return Animation && Animation->IsA<UAnimMontage>();
}
#endif
