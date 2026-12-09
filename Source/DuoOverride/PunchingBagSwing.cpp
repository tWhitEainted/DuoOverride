#include "PunchingBagSwing.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"

UPunchingBagSwing::UPunchingBagSwing()
{
	PrimaryComponentTick.bCanEverTick = true;
}

bool UPunchingBagSwing::TryStrike(UPrimitiveComponent* Hit, const FVector& AttackerLocation)
{
	UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Hit);
	if (!Mesh || !Mesh->GetStaticMesh()) return false;
	const FName Package = Mesh->GetStaticMesh()->GetOutermost()->GetFName();
	if (Package != TEXT("/Game/Meshes/Props/SM_PunchinBag") &&
		Package != TEXT("/Game/Anzhelica/Meshes/Props/SM_PunchinBag")) return false;

	AActor* Owner = Mesh->GetOwner();
	UPunchingBagSwing* Swing = Owner->FindComponentByClass<UPunchingBagSwing>();
	if (!Swing)
	{
		Swing = NewObject<UPunchingBagSwing>(Owner);
		Swing->Bag = Mesh;
		Swing->Rest = Mesh->GetComponentTransform();
		const FBoxSphereBounds Bounds = Mesh->GetStaticMesh()->GetBounds();
		Swing->Pivot = Swing->Rest.TransformPosition(Bounds.Origin + FVector::UpVector * Bounds.BoxExtent.Z);
		Mesh->SetMobility(EComponentMobility::Movable);
		Swing->RegisterComponent();
	}
	const FVector Away = (Mesh->Bounds.Origin - AttackerLocation).GetSafeNormal2D();
	Swing->AngularVelocity += FVector::CrossProduct(FVector::DownVector, Away) * 1.2;
	Swing->SetComponentTickEnabled(true);
	return true;
}

void UPunchingBagSwing::TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	Super::TickComponent(Dt, TickType, TickFunction);
	// Exact damped pendulum step, with angular displacement stored as a rotation vector.
	constexpr double Frequency = 3.4;
	constexpr double Damping = 0.95;
	const double Decay = FMath::Exp(-Damping * Dt);
	const double Cos = FMath::Cos(Frequency * Dt);
	const double Sin = FMath::Sin(Frequency * Dt);
	const FVector B = (AngularVelocity + Damping * Angle) / Frequency;
	AngularVelocity = Decay * ((Frequency * B - Damping * Angle) * Cos - (Frequency * Angle + Damping * B) * Sin);
	Angle = Decay * (Angle * Cos + B * Sin);
	if (Angle.IsNearlyZero(.001) && AngularVelocity.IsNearlyZero(.003))
	{
		Bag->SetWorldTransform(Rest);
		Angle = AngularVelocity = FVector::ZeroVector;
		SetComponentTickEnabled(false);
		return;
	}
	const FQuat Rotation = FQuat::MakeFromRotationVector(Angle);
	Bag->SetWorldLocationAndRotation(Pivot + Rotation.RotateVector(Rest.GetLocation() - Pivot), Rotation * Rest.GetRotation());
}
