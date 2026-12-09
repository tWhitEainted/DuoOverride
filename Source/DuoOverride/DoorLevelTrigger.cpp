#include "DoorLevelTrigger.h"
#include "Components/BoxComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

ADoorLevelTrigger::ADoorLevelTrigger()
{
	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	SetRootComponent(TriggerBox);
	TriggerBox->InitBoxExtent(FVector(45.f, 60.f, 110.f));
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerBox->SetGenerateOverlapEvents(true);
	TriggerBox->SetCanEverAffectNavigation(false);
}

void ADoorLevelTrigger::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	RefreshPlayersInDoorway();
}

void ADoorLevelTrigger::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);
	RefreshPlayersInDoorway();
}

void ADoorLevelTrigger::RefreshPlayersInDoorway()
{
	UGameInstance* Instance = GetGameInstance();
	if (!Instance || bTravelRequested || IsActorBeingDestroyed()) return;

	ULocalPlayer* FirstInside = nullptr;
	const auto& Players = Instance->GetLocalPlayers();
	for (int32 Index = 0; Index < FMath::Min(2, Players.Num()); ++Index)
	{
		ULocalPlayer* Player = Players[Index];
		APlayerController* Controller = Player->GetPlayerController(GetWorld());
		APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
		if (!Pawn || !TriggerBox->IsOverlappingActor(Pawn)) continue;

		if (FirstInside)
		{
			SetWaitingPlayer(nullptr);
			if (DestinationLevel.IsNull())
			{
				UE_LOG(LogTemp, Warning, TEXT("%s needs a Destination Level before it can travel."), *GetPathName());
				return;
			}
			bTravelRequested = true;
			UGameplayStatics::OpenLevelBySoftObjectPtr(this, DestinationLevel);
			return;
		}
		FirstInside = Player;
	}
	SetWaitingPlayer(FirstInside);
}

void ADoorLevelTrigger::SetWaitingPlayer(ULocalPlayer* Player)
{
	if (WaitingMessage && WaitingPlayer.Get() == Player && Player) return;
	if (ULocalPlayer* Previous = WaitingPlayer.Get())
	{
		if (Previous->ViewportClient && WaitingMessage)
		{
			Previous->ViewportClient->RemoveViewportWidgetForPlayer(Previous, WaitingMessage.ToSharedRef());
		}
	}
	WaitingPlayer.Reset();
	WaitingMessage.Reset();
	if (!Player || !Player->ViewportClient) return;

	WaitingPlayer = Player;
	WaitingMessage = SNew(SBox)
		.Visibility(EVisibility::HitTestInvisible)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(0.f, 0.f, 0.f, 40.f)
		[
			SNew(STextBlock)
			.Text(NSLOCTEXT("DoorLevelTrigger", "Waiting", "Waiting for other player..."))
			.ColorAndOpacity(FLinearColor::White)
			.ShadowColorAndOpacity(FLinearColor::Black)
			.ShadowOffset(FVector2D(1.f, 1.f))
		];
	Player->ViewportClient->AddViewportWidgetForPlayer(Player, WaitingMessage.ToSharedRef(), 10);
}

void ADoorLevelTrigger::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetWaitingPlayer(nullptr);
	Super::EndPlay(EndPlayReason);
}
