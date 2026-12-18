#pragma once

#include "UObject/Interface.h"
#include "MyEquipInterface.generated.h"

class AMyFieldItem;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UMyEquipInterface : public UInterface
{
	GENERATED_BODY()
};

class MYFPS_API IMyEquipInterface
{
	GENERATED_BODY()

public:
	virtual void RequestEquipItem(AMyFieldItem* InFieldItem) = 0;
};
