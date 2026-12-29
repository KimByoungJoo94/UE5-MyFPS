#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "MyAnimNotify_ThrowGrenade.generated.h"

UCLASS(meta = (DisplayName = "My Throw Grenade"))
class MYFPS_API UMyAnimNotify_ThrowGrenade : public UAnimNotify
{
	GENERATED_BODY()

public:
	UMyAnimNotify_ThrowGrenade();

	virtual FString GetNotifyName_Implementation() const override;
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

#if WITH_EDITOR
	virtual bool CanBePlaced(UAnimSequenceBase* Animation) const override;
#endif
};
