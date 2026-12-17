#include "MyTitleGameMode.h"

#include "Player/MyTitlePlayerController.h"

AMyTitleGameMode::AMyTitleGameMode()
{
	PlayerControllerClass = AMyTitlePlayerController::StaticClass();
	DefaultPawnClass = nullptr;
	SpectatorClass = nullptr;
	bStartPlayersAsSpectators = true;
}
