#pragma once

#include "GameFramework/PlayerController.h"
#include "MyTitlePlayerController.generated.h"

class UUserWidget;
class UWorld;

UCLASS(Config = Game)
class MYFPS_API AMyTitlePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMyTitlePlayerController();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnStoryButtonClicked();

	UFUNCTION()
	void OnMultiplayerButtonClicked();

	UFUNCTION()
	void OnQuitButtonClicked();

	void OpenTitleDestination(const TSoftObjectPtr<UWorld>& InLevel, const FText& InPendingText);

private:
	UPROPERTY(EditDefaultsOnly, Category = "Title")
	TSubclassOf<UUserWidget> TitleWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> TitleWidget;

	UPROPERTY(Config, EditDefaultsOnly, Category = "Title")
	TSoftObjectPtr<UWorld> StoryLevel;

	UPROPERTY(Config, EditDefaultsOnly, Category = "Title")
	TSoftObjectPtr<UWorld> MultiplayerLevel;
};
