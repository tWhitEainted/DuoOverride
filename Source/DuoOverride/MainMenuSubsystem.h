#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "MainMenuSubsystem.generated.h"

UCLASS()
class UMainMenuSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static bool IsMenuWorld(const UWorld& World);
	virtual void OnWorldBeginPlay(UWorld& World) override;

private:
	void FocusMenu();
	void RestoreGameInput(UWorld* World);
};
