#pragma once

#include "Blueprint/UserWidget.h"
#include "CircularSkillCheck.generated.h"

UCLASS()
class DUOOVERRIDE_API UCircularSkillCheck : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category="Skill Check")
	double GetZoneStart() const { return ZoneCenter - .05; }

	UFUNCTION(BlueprintPure, Category="Skill Check")
	double GetZoneEnd() const { return ZoneCenter + .05; }

protected:
	virtual void NativeOnInitialized() override;

private:
	double ZoneCenter = .5;
};
