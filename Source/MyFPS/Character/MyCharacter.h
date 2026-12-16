#pragma once

#include "GameFramework/Character.h"
#include "MyCharacter.generated.h"

UCLASS(Abstract)
class MYFPS_API AMyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMyCharacter();
};
