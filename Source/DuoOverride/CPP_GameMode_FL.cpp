// Fill out your copyright notice in the Description page of Project Settings.


#include "CPP_GameMode_FL.h"
#include "MainMenuSubsystem.h"
#include "ObjectiveMarkerHUD.h"
#include "CPP_Character_FL.h"
#include "CPP_SplitGameState_FL.h"
#include "CPP_SplitPlayerState_FL.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"



ACPP_GameMode_FL::ACPP_GameMode_FL()
{
	// Set default pawn class to our character
	DefaultPawnClass = ACPP_Character_FL::StaticClass();
	HUDClass = AObjectiveMarkerHUD::StaticClass();
	static ConstructorHelpers::FClassFinder<APawn> Athlete(TEXT("/Game/ThirdPerson/Blueprints/BP_AthletePlayer"));
	static ConstructorHelpers::FClassFinder<APawn> Nerd(TEXT("/Game/ThirdPerson/Blueprints/BP_NerdPlayer"));
	AthletePawnClass = Athlete.Class;
	NerdPawnClass = Nerd.Class;
	
	GameStateClass = ACPP_SplitGameState_FL::StaticClass();
	PlayerStateClass = ACPP_SplitPlayerState_FL::StaticClass();
}

void ACPP_GameMode_FL::BeginPlay()
{
	Super::BeginPlay();
	if (!UMainMenuSubsystem::IsMenuWorld(*GetWorld()) && GetGameInstance()->GetNumLocalPlayers() == 1)
	{
		UGameplayStatics::CreatePlayer(GetWorld(), -1, true);
	}
}

UClass* ACPP_GameMode_FL::GetDefaultPawnClassForController_Implementation(AController* Controller)
{
	const APlayerController* Player = Cast<APlayerController>(Controller);
	const ULocalPlayer* LocalPlayer = Player ? Player->GetLocalPlayer() : nullptr;
	if (LocalPlayer)
	{
		const int32 Index = LocalPlayer->GetLocalPlayerIndex();
		if (Index == 0 && AthletePawnClass) return AthletePawnClass.Get();
		if (Index == 1 && NerdPawnClass) return NerdPawnClass.Get();
	}
	return Super::GetDefaultPawnClassForController_Implementation(Controller);
}
