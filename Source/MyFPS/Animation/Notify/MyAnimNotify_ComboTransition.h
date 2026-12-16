#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "MyAnimNotify_ComboTransition.generated.h"

UCLASS(meta = (DisplayName = "UMyAnimNotify_ComboTransition"))
class UMyAnimNotify_ComboTransition : public UAnimNotify
{
	GENERATED_BODY()

public:
	UMyAnimNotify_ComboTransition();

	virtual FString GetNotifyName_Implementation() const override;
	virtual void BranchingPointNotify(FBranchingPointNotifyPayload& BranchingPointPayload) override;

#if WITH_EDITOR
	virtual bool CanBePlaced(UAnimSequenceBase* Animation) const override;
#endif
};
