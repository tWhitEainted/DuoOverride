#pragma once

#include "Components/ActorComponent.h"
#include "PunchingBagSwing.generated.h"

class UStaticMeshComponent;

UCLASS()
class UPunchingBagSwing : public UActorComponent
{
	GENERATED_BODY()
public:
	UPunchingBagSwing();
	static bool TryStrike(UPrimitiveComponent* Hit, const FVector& AttackerLocation);
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Bag;
	FTransform Rest;
	FVector Pivot;
	FVector Angle = FVector::ZeroVector;
	FVector AngularVelocity = FVector::ZeroVector;
};
