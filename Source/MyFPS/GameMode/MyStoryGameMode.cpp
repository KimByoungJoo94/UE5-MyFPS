#include "MyStoryGameMode.h"

#include "UObject/ConstructorHelpers.h"

#include "Character/MyPlayerCharacter.h"
#include "Player/MyPlayerController.h"
#include "Player/MyPlayerState.h"

AMyStoryGameMode::AMyStoryGameMode()
{
	PlayerControllerClass = AMyPlayerController::StaticClass();
	PlayerStateClass = AMyPlayerState::StaticClass();
	DefaultPawnClass = AMyPlayerCharacter::StaticClass();

	static ConstructorHelpers::FClassFinder<AMyPlayerCharacter> PlayerPawnClass(TEXT("/Game/MyFPS/Character/BP_PlayerCharacter"));
	if (PlayerPawnClass.Succeeded())
	{
		DefaultPawnClass = PlayerPawnClass.Class;
	}
}

void AMyStoryGameMode::SetPlayerDefaults(APawn* PlayerPawn)
{
	Super::SetPlayerDefaults(PlayerPawn);

	if (AMyCharacter* MyCharacter = Cast<AMyCharacter>(PlayerPawn))
	{
		MyCharacter->SetTeamId(EMyTeamId::TeamA);
	}
}
