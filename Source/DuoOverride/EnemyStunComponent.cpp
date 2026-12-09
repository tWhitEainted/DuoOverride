#include "EnemyStunComponent.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "TimerManager.h"

void UEnemyStunComponent::Stun()
{
	ACharacter* Enemy = Cast<ACharacter>(GetOwner());
	if (!Enemy || !Enemy->GetMesh()->GetPhysicsAsset()) return;
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	if (!Timers.IsTimerActive(RecoveryTimer))
	{
		UCharacterMovementComponent* Movement = Enemy->GetCharacterMovement();
		MovementMode = Movement->MovementMode;
		CustomMode = Movement->CustomMovementMode;
		if (AAIController* AI = Cast<AAIController>(Enemy->GetController()))
		{
			UPathFollowingComponent* Path = AI->GetPathFollowingComponent();
			if (Path && Path->GetStatus() == EPathFollowingStatus::Moving)
			{
				PausedRequest = Path->GetCurrentRequestId();
				Path->PauseMove(PausedRequest);
			}
		}
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
		USkeletalMeshComponent* Mesh = Enemy->GetMesh();
		MeshRelativeTransform = Mesh->GetRelativeTransform();
		MeshProfile = Mesh->GetCollisionProfileName();
		MeshCollision = Mesh->GetCollisionEnabled();
		MeshResponses = Mesh->GetCollisionResponseToChannels();
		CapsuleCollision = Enemy->GetCapsuleComponent()->GetCollisionEnabled();
		Enemy->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Mesh->SetCollisionProfileName(TEXT("Ragdoll"));
		Mesh->SetSimulatePhysics(true);
		Mesh->WakeAllRigidBodies();
	}
	Timers.SetTimer(RecoveryTimer, this, &UEnemyStunComponent::Recover, StunSeconds);
}

void UEnemyStunComponent::Recover()
{
	ACharacter* Enemy = CastChecked<ACharacter>(GetOwner());
	USkeletalMeshComponent* Mesh = Enemy->GetMesh();
	Mesh->SetSimulatePhysics(false);
	Mesh->SetCollisionProfileName(MeshProfile);
	Mesh->SetCollisionResponseToChannels(MeshResponses);
	Mesh->SetCollisionEnabled(MeshCollision);
	Mesh->AttachToComponent(Enemy->GetCapsuleComponent(), FAttachmentTransformRules::KeepWorldTransform);
	Mesh->SetRelativeTransform(MeshRelativeTransform, false, nullptr, ETeleportType::TeleportPhysics);
	Enemy->GetCapsuleComponent()->SetCollisionEnabled(CapsuleCollision);
	Enemy->GetCharacterMovement()->SetMovementMode(MovementMode, CustomMode);
	if (AAIController* AI = Cast<AAIController>(Enemy->GetController()))
	{
		if (UPathFollowingComponent* Path = AI->GetPathFollowingComponent(); Path && PausedRequest.IsValid())
		{
			Path->ResumeMove(PausedRequest);
		}
	}
	PausedRequest = FAIRequestID::InvalidRequest;
}
