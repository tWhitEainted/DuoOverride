#include "MainMenuSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

bool UMainMenuSubsystem::IsMenuWorld(const UWorld& World)
{
	return UGameplayStatics::GetCurrentLevelName(&World) == TEXT("MainMenuMap");
}

void UMainMenuSubsystem::OnWorldBeginPlay(UWorld& World)
{
	if (IsMenuWorld(World) && World.GetNetMode() != NM_DedicatedServer)
	{
		// The level Blueprint creates its widgets during the actors' BeginPlay.
		World.OnWorldBeginPlay.AddUObject(this, &UMainMenuSubsystem::FocusMenu);
	}
}

void UMainMenuSubsystem::FocusMenu()
{
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Player || !Player->IsLocalController()) return;

	const TSubclassOf<UUserWidget> MenuClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/MainMenu.MainMenu_C"));
	if (!ensure(MenuClass)) return;

	TArray<UUserWidget*> Menus;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Menus, MenuClass, true);
	UUserWidget* Menu = Menus.IsEmpty() ? CreateWidget<UUserWidget>(Player, MenuClass) : Menus[0];
	if (!ensure(Menu)) return;
	if (!Menu->IsInViewport()) Menu->AddToViewport();

	Menu->SetIsFocusable(true);
	Player->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Menu->TakeWidget()));
	Player->SetShowMouseCursor(true);
	FWorldDelegates::OnWorldBeginTearDown.AddUObject(this, &UMainMenuSubsystem::RestoreGameInput);
}

void UMainMenuSubsystem::RestoreGameInput(UWorld* World)
{
	if (World != GetWorld()) return;
	if (APlayerController* Player = World->GetFirstPlayerController())
	{
		Player->SetInputMode(FInputModeGameOnly());
		Player->SetShowMouseCursor(false);
	}
	FWorldDelegates::OnWorldBeginTearDown.RemoveAll(this);
}
