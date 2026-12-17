#include "MyPlayerController.h"

void AMyPlayerController::BeginPlayingState()
{
	Super::BeginPlayingState();

	if (GetLocalPlayer())
	{
		SetInputMode(FInputModeGameOnly());
		SetShowMouseCursor(false);
	}
}
