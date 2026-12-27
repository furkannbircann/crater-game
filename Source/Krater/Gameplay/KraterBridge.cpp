#include "KraterBridge.h"
#include "KraterGameState.h"
#include "KraterSite.h"
#include "KraterSpeaker.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Where make_bridge.py put things, in metres: how high the deck is, half of its width, and how high its handrails go. */
	constexpr double DeckHigh = 6.62, DeckHalf = 0.74, RailHigh = 7.62;
	/** From how near the control post can be used. */
	constexpr double PostReach = 1.6;
	/** The switch and the button on it, and the way its panel looks. */
	const FVector SwitchAt(0.15, -0.038, 1.12), ButtonAt(-0.15, -0.038, 1.12), PanelOut(0, -0.6428, 0.7660);
}

AKraterBridge::AKraterBridge()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> HeadModel(TEXT("/Game/Krater/Machines/SM_BridgeHead.SM_BridgeHead"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SpanModel(TEXT("/Game/Krater/Machines/SM_BridgeSpan.SM_BridgeSpan"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FootModel(TEXT("/Game/Krater/Machines/SM_BridgeFoot.SM_BridgeFoot"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PostModel(TEXT("/Game/Krater/Machines/SM_BridgePanel.SM_BridgePanel"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> LeverModel(TEXT("/Game/Krater/Machines/SM_BridgeLever.SM_BridgeLever"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ButtonModel(TEXT("/Game/Krater/Machines/SM_BridgeButton.SM_BridgeButton"));
	Parts = { HeadModel.Object, SpanModel.Object, FootModel.Object, PostModel.Object, LeverModel.Object, ButtonModel.Object };
	Deck = CreateDefaultSubobject<USceneComponent>(TEXT("Deck"));
	Deck->SetupAttachment(RootComponent);
	constexpr double Far = FKraterBridgeWork::Long, Post = FKraterBridgeWork::PostSide, PostIn = FKraterBridgeWork::PostIn;
	UKraterShapes::AddWalls(this, {
		FBox(FVector(-DeckHalf, -0.9, DeckHigh - 0.14), FVector(DeckHalf, Far + 0.9, DeckHigh)),
		FBox(FVector(-DeckHalf - 0.06, -0.9, DeckHigh), FVector(-DeckHalf, Far + 0.9, RailHigh)),
		FBox(FVector(DeckHalf, -0.9, DeckHigh), FVector(DeckHalf + 0.06, Far + 0.9, RailHigh)),
		FBox(FVector(-1.08, Far - 1.1, 0), FVector(1.08, Far + 1.1, 4.7)), // the other foot
		FBox(FVector(Post - 0.33, PostIn - 0.2, 0), FVector(Post + 0.33, PostIn + 0.2, 1.3)),
	}, Deck);
	Wheels = CreateDefaultSubobject<UKraterSpeaker>(TEXT("Wheels"));
	Wheels->SetupAttachment(RootComponent);
	Wheels->SetReach(4, 40);
}

FKraterHoistPower AKraterBridge::GetPower() const
{
	return FKraterHoistPower::Bridge(GetWorld()->GetGameStateChecked<AKraterGameState>()->Upgrades.Level[EKraterUpgrade::Bridge], *GetDefault<UKraterTuning>());
}

FKraterHoistModel AKraterBridge::MakeModel()
{
	const auto Add = [this](USceneComponent* To, int32 Part, const FVector& Metres)
	{
		UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(this);
		Piece->SetupAttachment(To);
		Piece->SetStaticMesh(Parts[Part]);
		Piece->SetRelativeLocation(Metres * 100);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->RegisterComponent();
		return Piece;
	};
	Panel = Add(RootComponent, 3, FVector(FKraterBridgeWork::PostSide, FKraterBridgeWork::PostIn, 0));
	Switch = Add(Panel, 4, SwitchAt);
	Button = Add(Panel, 5, ButtonAt);
	Lamps = { UKraterShapes::Paint(this, FColor::FromHex("3dff7a"), 6, 0.5f), UKraterShapes::Paint(this, FColor::FromHex("17392a"), 0, 0.5f) };
	Panel->SetMaterial(1, Lamps[0]);
	Panel->SetMaterial(2, Lamps[1]);
	FKraterHoistModel Made = FKraterHoistModel::Build(RootComponent, FKraterBridgeWork::Long, MakeArrayView(Parts).Left(3));
	Wheels->AttachToComponent(Made.Trolley, FAttachmentTransformRules::KeepRelativeTransform);
	Wheels->SetRelativeLocation(FVector(0, 0, 530));
	return Made;
}

void AKraterBridge::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Turned = FMath::FInterpConstantTo(Turned, IsTurned() ? 1.f : 0.f, DeltaSeconds, 6);
	Pushed = WasStop > 0 && FMath::Abs(WasStop - GetStop()) > 0.1 ? 1.f : FMath::FInterpConstantTo(Pushed, 0.f, DeltaSeconds, 5);
	WasStop = GetStop();
	Switch->SetRelativeRotation(FQuat(PanelOut, UE_PI * FMath::SmoothStep(0.f, 1.f, Turned)));
	Button->SetRelativeLocation((ButtonAt - PanelOut * 0.022 * Pushed) * 100);
	Panel->SetMaterial(1, Lamps[IsTurned() ? 1 : 0]);
	Panel->SetMaterial(2, Lamps[IsTurned() ? 0 : 1]);
}

bool AKraterBridge::IsPanelAimed(const FVector& Eye, const FVector& Way) const
{
	return (((Switch->GetComponentLocation() + Button->GetComponentLocation()) / 2 - Eye).GetSafeNormal() | Way) > 0.87;
}

bool AKraterBridge::IsSwitchAimed(const FVector& Eye, const FVector& Way) const
{
	const auto Off = [&](const UStaticMeshComponent* Part) { return (Part->GetComponentLocation() - Eye).GetSafeNormal() | Way; };
	return Off(Switch) > Off(Button);
}

float AKraterBridge::Roll(float Share, float DeltaSeconds)
{
	Rolling = FMath::FInterpTo(Rolling, Share, DeltaSeconds, 5.f);
	Wheels->Run(EKraterSound::BridgeRoll, Rolling, 0.75f + 0.25f * Rolling);
	return 0;
}

bool AKraterBridge::IsAtPost(const FVector& Place) const
{
	return FVector::Dist2D(Place, FVector(FKraterBridgeWork::GetPost(Spot), 0) * 100) < PostReach * 100 && FMath::Abs(Place.Z) < 300;
}

bool AKraterBridge::Advance()
{
	const FKraterSite Site = GetWorld()->GetGameStateChecked<AKraterGameState>()->GetSite();
	return FKraterBridgeWork::Advance(Spot, Work, IsTurned(), *GetDefault<UKraterTuning>(), [&Site](const FVector2D& Place) { return Site.BucketProblem(Place) != nullptr; });
}
