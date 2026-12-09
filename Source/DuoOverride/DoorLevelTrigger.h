#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DoorLevelTrigger.generated.h"

class UBoxComponent;
class ULocalPlayer;
class SWidget;

UCLASS()
class DUOOVERRIDE_API ADoorLevelTrigger : public AActor
{
	GENERATED_BODY()

public:
	ADoorLevelTrigger();
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void RefreshPlayersInDoorway();
	void SetWaitingPlayer(ULocalPlayer* Player);

	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(EditAnywhere, Category = "Door")
	TSoftObjectPtr<UWorld> DestinationLevel;

	bool bTravelRequested = false;
	TWeakObjectPtr<ULocalPlayer> WaitingPlayer;
	TSharedPtr<SWidget> WaitingMessage;
};
