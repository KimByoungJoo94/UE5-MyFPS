#include "MyTitlePlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Manager/MyCheatManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "MyTitlePlayerController"

AMyTitlePlayerController::AMyTitlePlayerController()
{
	static const ConstructorHelpers::FClassFinder<UUserWidget> WidgetClass(TEXT("/Game/MyFPS/UI/Title/WBP_Title"));
	TitleWidgetClass = WidgetClass.Class;
#if UE_WITH_CHEAT_MANAGER
	CheatClass = UMyCheatManager::StaticClass();
#endif
}

void AMyTitlePlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController() == false || TitleWidgetClass == nullptr)
	{
		return;
	}

	TitleWidget = CreateWidget<UUserWidget>(this, TitleWidgetClass);
	if (TitleWidget == nullptr)
	{
		return;
	}

	UButton* StoryButton = Cast<UButton>(TitleWidget->GetWidgetFromName(TEXT("StoryButton")));
	if (StoryButton)
	{
		StoryButton->OnClicked.AddDynamic(this, &ThisClass::OnStoryButtonClicked);
	}

	if (UButton* MultiplayerButton = Cast<UButton>(TitleWidget->GetWidgetFromName(TEXT("MultiplayerButton"))))
	{
		MultiplayerButton->OnClicked.AddDynamic(this, &ThisClass::OnMultiplayerButtonClicked);
	}

	if (UButton* QuitButton = Cast<UButton>(TitleWidget->GetWidgetFromName(TEXT("QuitButton"))))
	{
		QuitButton->OnClicked.AddDynamic(this, &ThisClass::OnQuitButtonClicked);
	}

	TitleWidget->AddToViewport();
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(StoryButton ? StoryButton->TakeWidget() : TitleWidget->TakeWidget());
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
}

void AMyTitlePlayerController::OnStoryButtonClicked()
{
	OpenTitleDestination(StoryLevel, LOCTEXT("StoryPending", "Story level pending."));
}

void AMyTitlePlayerController::OnMultiplayerButtonClicked()
{
	OpenTitleDestination(MultiplayerLevel, LOCTEXT("MultiplayerPending", "Multiplayer level pending."));
}

void AMyTitlePlayerController::OnQuitButtonClicked()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void AMyTitlePlayerController::OpenTitleDestination(const TSoftObjectPtr<UWorld>& InLevel, const FText& InPendingText)
{
	if (InLevel.IsNull() == false)
	{
		SetInputMode(FInputModeGameOnly());
		SetShowMouseCursor(false);
		UGameplayStatics::OpenLevelBySoftObjectPtr(this, InLevel);
		return;
	}

	if (UTextBlock* StatusText = Cast<UTextBlock>(TitleWidget->GetWidgetFromName(TEXT("StatusText"))))
	{
		StatusText->SetText(InPendingText);
	}
}

#undef LOCTEXT_NAMESPACE
