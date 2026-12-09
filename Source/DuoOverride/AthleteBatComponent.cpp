#include "AthleteBatComponent.h"
#include "EnemyStunComponent.h"
#include "PunchingBagSwing.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"

UAthleteBatComponent::UAthleteBatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	SetCollisionProfileName(TEXT("NoCollision"));
	SetCanEverAffectNavigation(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Bat(TEXT("/Game/ThirdPerson/Equipment/SM_AthleteBat"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Attack(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01"));
	SetStaticMesh(Bat.Object);
	SwingAnimation = Attack.Object;
}

void UAthleteBatComponent::BeginPlay()
{
	Super::BeginPlay();
	ACharacter* Athlete = CastChecked<ACharacter>(GetOwner());
	USkeletalMeshComponent* Body = Athlete->GetMesh();
	AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
	const FTransform Hand = Body->GetSocketTransform(TEXT("hand_r"));
	const FVector Index = Hand.InverseTransformPosition(Body->GetSocketLocation(TEXT("index_01_r")));
	const FVector Pinky = Hand.InverseTransformPosition(Body->GetSocketLocation(TEXT("pinky_01_r")));
	SetRelativeLocationAndRotation((Index + Pinky) * .5f, FRotationMatrix::MakeFromZ(Index - Pinky).Rotator());
	// Use the Blueprint's existing box, including its per-instance size and offset.
	TInlineComponentArray<UBoxComponent*> Boxes(Athlete);
	for (UBoxComponent* Box : Boxes)
	{
		if (Box->GetFName() == TEXT("AttackHitbox")) AttackBox = Box;
	}
}

void UAthleteBatComponent::TickComponent(float Delta, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	Super::TickComponent(Delta, TickType, TickFunction);
	ACharacter* Athlete = CastChecked<ACharacter>(GetOwner());
	UAnimInstance* Anim = Athlete->GetMesh()->GetAnimInstance();
	if (!Anim || !AttackBox || !SwingAnimation) return;

	// HandleAttack owns input and cooldown. Start the animation once per accepted attack.
	const FBoolProperty* Attacking = FindFProperty<FBoolProperty>(Athlete->GetClass(), TEXT("Attacking"));
	const bool bAttacking = Attacking && Attacking->GetPropertyValue_InContainer(Athlete);
	if (bAttacking && !bWasAttacking)
	{
		HitThisSwing.Reset();
		PreviousPhase = 0.f;
		Swing = Anim->PlaySlotAnimationAsDynamicMontage(SwingAnimation, TEXT("DefaultSlot"), .06f, .12f);
	}
	bWasAttacking = bAttacking;
	if (!Swing || !Anim->Montage_IsPlaying(Swing)) return;

	const float Phase = Anim->Montage_GetPosition(Swing) / Swing->GetPlayLength();
	const bool bInStrike = Phase >= .20f && PreviousPhase <= .60f;
	PreviousPhase = Phase;
	if (!bInStrike) return;
	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams Objects(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	GetWorld()->OverlapMultiByObjectType(Overlaps, AttackBox->GetComponentLocation(), AttackBox->GetComponentQuat(),
		Objects, FCollisionShape::MakeBox(AttackBox->GetScaledBoxExtent()),
		FCollisionQueryParams(SCENE_QUERY_STAT(AthleteBat), false, Athlete));
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!Target || HitThisSwing.Contains(Target)) continue;
		if (UEnemyStunComponent* Enemy = Target->FindComponentByClass<UEnemyStunComponent>())
		{
			HitThisSwing.Add(Target);
			Enemy->Stun();
		}
		else if (UPunchingBagSwing::TryStrike(Overlap.GetComponent(), Athlete->GetActorLocation()))
		{
			HitThisSwing.Add(Target);
		}
	}
}
