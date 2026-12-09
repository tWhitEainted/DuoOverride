#pragma once

#include "Components/StaticMeshComponent.h"
#include "AthleteBatComponent.generated.h"

class UAnimMontage;
class UAnimSequence;
class UBoxComponent;

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class DUOOVERRIDE_API UAthleteBatComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	UAthleteBatComponent();
	virtual void BeginPlay() override;
	virtual void TickComponent(float Delta, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
	UPROPERTY(EditDefaultsOnly, Category="Combat")
	TObjectPtr<UAnimSequence> SwingAnimation;
	UPROPERTY(Transient)
	TObjectPtr<UBoxComponent> AttackBox;
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> Swing;
	TSet<TWeakObjectPtr<AActor>> HitThisSwing;
	bool bWasAttacking = false;
	float PreviousPhase = 0.f;
};
