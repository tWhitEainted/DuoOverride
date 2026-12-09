#include "ObjectiveMarkerHUD.h"
#include "DoorLevelTrigger.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanelSlot.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"

AObjectiveMarkerHUD::AObjectiveMarkerHUD()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FClassFinder<UUserWidget> Check(TEXT("/Game/Blueprints/SkillCheckSystem/WBP_SkillCheckInterace"));
	SkillCheckClass = Check.Class;
}

void AObjectiveMarkerHUD::BeginPlay()
{
	Super::BeginPlay();
	const ULocalPlayer* Player = PlayerOwner ? PlayerOwner->GetLocalPlayer() : nullptr;
	if (!Player) return;
	const int32 Slot = Player->GetLocalPlayerIndex();
	if (Slot != 0 && Slot != 1) return;
	const bool bAthlete = Slot == 0;
	const FName PropName = bAthlete ? TEXT("SM_PunchinBag") : TEXT("SM_Keyboard1");
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		UStaticMeshComponent* Prop = It->GetStaticMeshComponent();
		if (Prop->GetStaticMesh() && Prop->GetStaticMesh()->GetFName() == PropName)
		{
			if (!bAthlete) Keyboard = Prop;
			Markers.Add({Prop, bAthlete ? NSLOCTEXT("Markers","Bag","Punching bag") : NSLOCTEXT("Markers","Keyboard","Keyboard"),
				bAthlete ? FLinearColor(1.f,.58f,.22f) : FLinearColor(.25f,.85f,1.f)});
		}
	}
	for (TActorIterator<ADoorLevelTrigger> It(GetWorld()); It; ++It)
	{
		Markers.Add({It->GetRootComponent(), NSLOCTEXT("Markers","Door","Exit"), FLinearColor(.55f,1.f,.65f)});
	}
}

bool AObjectiveMarkerHUD::IsNearKeyboard() const
{
	const APawn* Pawn = PlayerOwner ? PlayerOwner->GetPawn() : nullptr;
	return Keyboard.IsValid() && Pawn && Keyboard->Bounds.GetBox().ComputeSquaredDistanceToPoint(Pawn->GetActorLocation()) <= FMath::Square(160.f);
}

void AObjectiveMarkerHUD::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Keyboard.IsValid() || !PlayerOwner) return;
	if (SkillCheck && !SkillCheck->IsInViewport()) SkillCheck = nullptr;
	// In local split-screen Unreal normally sends the physical keyboard to player zero.
	const APlayerController* SharedKeyboard = GetWorld()->GetFirstPlayerController();
	const bool bDown = PlayerOwner->IsInputKeyDown(EKeys::Gamepad_FaceButton_Left) ||
		PlayerOwner->IsInputKeyDown(EKeys::F) || (SharedKeyboard && SharedKeyboard->IsInputKeyDown(EKeys::F));
	const bool bPressed = bDown && !bInteractHeld;
	bInteractHeld = bDown;
	if (!IsNearKeyboard())
	{
		if (SkillCheck) { SkillCheck->RemoveFromParent(); SkillCheck = nullptr; }
		return;
	}
	if (!bPressed) return;
	if (SkillCheck)
	{
		if (FBoolProperty* Press = FindFProperty<FBoolProperty>(SkillCheck->GetClass(), TEXT("isKeyPressed")))
			Press->SetPropertyValue_InContainer(SkillCheck, true);
		return;
	}
	SkillCheck = CreateWidget<UUserWidget>(PlayerOwner, SkillCheckClass);
	if (!SkillCheck) return;
	if (UTextBlock* Hint = Cast<UTextBlock>(SkillCheck->GetWidgetFromName(TEXT("TextBlock_0"))))
	{
		Hint->SetText(NSLOCTEXT("Markers","TimeCheckZone","F / X in the bright zone"));
		FSlateFontInfo Font = Hint->GetFont();
		Font.Size = 19;
		Hint->SetFont(Font);
		Hint->SetJustification(ETextJustify::Center);
		if (UCanvasPanelSlot* Slot = Cast<UCanvasPanelSlot>(Hint->Slot))
		{
			Slot->SetAnchors(FAnchors(.5f,.5f));
			Slot->SetAlignment(FVector2D(.5f,0));
			Slot->SetPosition(FVector2D(0,110));
			Slot->SetAutoSize(true);
		}
	}
	for (FName Name : {FName(TEXT("TopSkillCheck")), FName(TEXT("BottomSkillCheck"))})
	{
		UWidget* Ring = SkillCheck->GetWidgetFromName(Name);
		if (Ring) if (UCanvasPanelSlot* Slot = Cast<UCanvasPanelSlot>(Ring->Slot)) Slot->SetSize(FVector2D(210,210));
	}
	SkillCheck->AddToPlayerScreen(20);
}

void AObjectiveMarkerHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	if (SkillCheck) SkillCheck->RemoveFromParent();
	Super::EndPlay(Reason);
}

void AObjectiveMarkerHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !PlayerOwner || Markers.IsEmpty()) return;
	const FVector2D Center(Canvas->ClipX * .5f, Canvas->ClipY * .5f);
	FVector Eye;
	FRotator View;
	PlayerOwner->GetPlayerViewPoint(Eye, View);
	TArray<FBox2D, TInlineAllocator<4>> Drawn;
	for (const FMarker& Marker : Markers)
	{
		const USceneComponent* Target = Marker.Target.Get();
		if (!Target) continue;
		const FVector Anchor = Target->Bounds.Origin + FVector::UpVector * (Target->Bounds.BoxExtent.Z + 8.f);
		const FVector Local = View.UnrotateVector(Anchor - Eye);
		const FVector Screen = Canvas->Project(Anchor);
		const bool bKeyboard = Target == Keyboard.Get();
		if (bKeyboard && SkillCheck) continue;
		const FString Label = bKeyboard && IsNearKeyboard() ? TEXT("F / X: Use keyboard") : Marker.Label.ToString();
		float W, H;
		GetTextSize(Label, W, H, GEngine->GetSmallFont(), 1.f);
		const FVector2D Half(W * .5f + 8.f, H * .5f + 4.f);
		const FVector2D Limit = Center - Half - FVector2D(10.f, 12.f);
		if (Limit.X < 1.f || Limit.Y < 1.f) continue;
		FVector2D Delta = FVector2D(Screen.X, Screen.Y) - Center;
		const bool bOffscreen = Local.X <= 0 || FMath::Abs(Delta.X) > Limit.X || FMath::Abs(Delta.Y) > Limit.Y;
		if (bOffscreen)
		{
			if (Local.X <= 0) Delta = FVector2D(Local.Y, -Local.Z);
			if (Delta.IsNearlyZero()) Delta = FVector2D(0, 1);
			Delta /= FMath::Max(FMath::Abs(Delta.X)/Limit.X, FMath::Abs(Delta.Y)/Limit.Y);
		}
		FVector2D Pos = Center + Delta;
		for (const FBox2D& Other : Drawn)
		{
			if (Other.Intersect(FBox2D(Pos-Half, Pos+Half)))
			{
				const double Below = Other.Max.Y + Half.Y + 8.;
				Pos.Y = Below <= Center.Y + Limit.Y ? Below : Other.Min.Y - Half.Y - 8.;
			}
		}
		Drawn.Add(FBox2D(Pos-Half, Pos+Half));
		DrawRect(FLinearColor(.012f,.018f,.027f,.86f), Pos.X-Half.X, Pos.Y-Half.Y, Half.X*2, Half.Y*2);
		DrawText(Label, Marker.Color, Pos.X-W*.5f, Pos.Y-H*.5f, GEngine->GetSmallFont());
		const FVector2D Dir = bOffscreen ? Delta.GetSafeNormal() : FVector2D(0,1);
		const FVector2D Edge = Pos + Dir / FMath::Max(FMath::Abs(Dir.X)/Half.X, FMath::Abs(Dir.Y)/Half.Y);
		const FVector2D Tip = Edge + Dir*6.f, Side(-Dir.Y*3.f, Dir.X*3.f);
		DrawLine(Edge.X+Side.X, Edge.Y+Side.Y, Tip.X, Tip.Y, Marker.Color, 2.f);
		DrawLine(Edge.X-Side.X, Edge.Y-Side.Y, Tip.X, Tip.Y, Marker.Color, 2.f);
	}
}
