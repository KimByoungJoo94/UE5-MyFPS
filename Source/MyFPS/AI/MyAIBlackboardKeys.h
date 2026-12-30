#pragma once

#include "UObject/NameTypes.h"

namespace MyAIBlackboardKeys
{
	inline const FName TargetActor(TEXT("TargetActor"));
	inline const FName HasLineOfSight(TEXT("HasLineOfSight"));
	inline const FName LastKnownTargetLocation(TEXT("LastKnownTargetLocation"));
	inline const FName HomeLocation(TEXT("HomeLocation"));
	inline const FName NeedsReload(TEXT("NeedsReload"));
}
