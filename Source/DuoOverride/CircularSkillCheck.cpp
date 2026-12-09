#include "CircularSkillCheck.h"

void UCircularSkillCheck::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// Keep the full ten-percent window on the ring and give the player time to react.
	ZoneCenter = FMath::FRandRange(.20f, .90f);
	if (UWidget* Zone = GetWidgetFromName(TEXT("BottomSkillCheck")))
	{
		// The original texture centers its bright arc at six o'clock.
		Zone->SetRenderTransformAngle((ZoneCenter - .5) * 360.);
	}
}
