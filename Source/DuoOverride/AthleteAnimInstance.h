#pragma once

#include "Animation/AnimInstance.h"
#include "AthleteAnimInstance.generated.h"

UCLASS()
class DUOOVERRIDE_API UAthleteAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};
