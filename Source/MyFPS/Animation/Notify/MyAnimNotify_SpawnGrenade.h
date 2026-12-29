#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "MyAnimNotify_SpawnGrenade.generated.h"

UCLASS(meta = (DisplayName = "My Spawn Grenade"))
class MYFPS_API UMyAnimNotify_SpawnGrenade : public UAnimNotify
{
	GENERATED_BODY()

public:
	UMyAnimNotify_SpawnGrenade();

	virtual FString GetNotifyName_Implementation() const override;
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

#if WITH_EDITOR
	virtual bool CanBePlaced(UAnimSequenceBase* Animation) const override;
#endif
};
