#pragma once

#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "AITypes.h"
#include "EnemyStunComponent.generated.h"

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class DUOOVERRIDE_API UEnemyStunComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void Stun();

private:
	UPROPERTY(EditAnywhere, Category="Combat", meta=(ClampMin="0.1", Units="s"))
	float StunSeconds = 3.f;

	void Recover();
	FTimerHandle RecoveryTimer;
	FTransform MeshRelativeTransform;
	FCollisionResponseContainer MeshResponses;
	FName MeshProfile;
	ECollisionEnabled::Type MeshCollision;
	ECollisionEnabled::Type CapsuleCollision;
	TEnumAsByte<EMovementMode> MovementMode;
	uint8 CustomMode = 0;
	FAIRequestID PausedRequest;
};
