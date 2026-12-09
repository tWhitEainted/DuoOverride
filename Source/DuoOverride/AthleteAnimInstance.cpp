#include "AthleteAnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "GameFramework/Character.h"
#include "TwoBoneIK.h"
#include "UObject/UnrealType.h"

namespace
{
// Bone targets are in mannequin component space (Y forward, Z up), in centimetres.
class FAthletePoseProxy final : public FAnimInstanceProxy
{
public:
	using FAnimInstanceProxy::FAnimInstanceProxy;

	virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
		const ACharacter* Athlete = Cast<ACharacter>(Instance->TryGetPawnOwner());
		const FBoolProperty* Sliding = Athlete ? FindFProperty<FBoolProperty>(Athlete->GetClass(), TEXT("Sliding")) : nullptr;
		const bool bSliding = Sliding && Sliding->GetPropertyValue_InContainer(Athlete);
		LowWeight = FMath::FInterpConstantTo(LowWeight, (bSliding || (Athlete && Athlete->bIsCrouched)) ? 1.f : 0.f, DeltaSeconds, 7.f);
		SlideWeight = FMath::FInterpConstantTo(SlideWeight, bSliding ? 1.f : 0.f, DeltaSeconds, 7.f);
	}

	virtual bool Evaluate_WithRoot(FPoseContext& Output, FAnimNode_Base* Root) override
	{
		if (Root != GetRootNode() || LowWeight <= 0.f) return false;
		EvaluateAnimationNode_WithRoot(Output, Root);
		FCompactPose& Pose = Output.Pose;
		const FBoneContainer& Bones = Pose.GetBoneContainer();
		auto Index = [&Bones](FName Name)
		{
			return Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Bones.GetPoseBoneIndexForBoneName(Name)));
		};

		const FCompactPoseBoneIndex Pelvis = Index(TEXT("pelvis"));
		if (!Pelvis.IsValid()) return true;
		FCSPose<FCompactPose> Original;
		Original.InitPose(Pose);
		FTransform Hip = Original.GetComponentSpaceTransform(Pelvis);
		const FVector Offset(0, -6.f * LowWeight - 7.f * SlideWeight, -32.f * LowWeight - 19.f * SlideWeight);
		Hip.AddToTranslation(Offset);
		Pose[Pelvis] = Hip.GetRelativeTransform(Original.GetComponentSpaceTransform(Pose.GetParentBoneIndex(Pelvis)));

		auto PoseLeg = [&](FName ThighName, FName CalfName, FName FootName, float Side)
		{
			const auto Thigh = Index(ThighName), Calf = Index(CalfName), Foot = Index(FootName);
			if (!Thigh.IsValid() || !Calf.IsValid() || !Foot.IsValid()) return;
			FTransform Upper = Original.GetComponentSpaceTransform(Thigh);
			FTransform Lower = Original.GetComponentSpaceTransform(Calf);
			FTransform Ankle = Original.GetComponentSpaceTransform(Foot);
			const FVector StandingFoot = Ankle.GetTranslation();
			Upper.AddToTranslation(Offset);
			Lower.AddToTranslation(Offset);
			Ankle.AddToTranslation(Offset);
			const FVector SlideFoot(Side * 17.f, Side > 0 ? 55.f : -19.f, 10.f);
			const FVector Target = FMath::Lerp(StandingFoot, SlideFoot, SlideWeight);
			const FVector KneeGuide = Upper.GetTranslation() + FVector(Side * 18.f, 95.f, 0);
			AnimationCore::SolveTwoBoneIK(Upper, Lower, Ankle, KneeGuide, Target, false, 1., 1.);
			Pose[Thigh] = Upper.GetRelativeTransform(Hip);
			Pose[Calf] = Lower.GetRelativeTransform(Upper);
			Pose[Foot] = Ankle.GetRelativeTransform(Lower);
		};
		PoseLeg(TEXT("thigh_l"), TEXT("calf_l"), TEXT("foot_l"), 1.f);
		PoseLeg(TEXT("thigh_r"), TEXT("calf_r"), TEXT("foot_r"), -1.f);

		const auto Spine = Index(TEXT("spine_01"));
		if (Spine.IsValid())
		{
			FTransform Torso = Original.GetComponentSpaceTransform(Spine);
			Torso.AddToTranslation(Offset);
			const float Lean = -12.f * LowWeight + 30.f * SlideWeight;
			Torso.SetRotation(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Lean)) * Torso.GetRotation());
			Pose[Spine] = Torso.GetRelativeTransform(Hip);
		}
		return true;
	}

private:
	float LowWeight = 0.f;
	float SlideWeight = 0.f;
};
}

FAnimInstanceProxy* UAthleteAnimInstance::CreateAnimInstanceProxy()
{
	return new FAthletePoseProxy(this);
}

void UAthleteAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy)
{
	delete static_cast<FAthletePoseProxy*>(Proxy);
}
