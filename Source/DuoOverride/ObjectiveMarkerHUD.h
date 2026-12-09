#pragma once

#include "GameFramework/HUD.h"
#include "ObjectiveMarkerHUD.generated.h"

class UUserWidget;

UCLASS()
class DUOOVERRIDE_API AObjectiveMarkerHUD : public AHUD
{
	GENERATED_BODY()

public:
	AObjectiveMarkerHUD();

protected:
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	struct FMarker
	{
		TWeakObjectPtr<USceneComponent> Target;
		FText Label;
		FLinearColor Color;
	};
	TArray<FMarker> Markers;
	bool IsNearKeyboard() const;
	bool bInteractHeld = false;
	TWeakObjectPtr<USceneComponent> Keyboard;
	UPROPERTY()
	TSubclassOf<UUserWidget> SkillCheckClass;
	UPROPERTY()
	TObjectPtr<UUserWidget> SkillCheck;
};
