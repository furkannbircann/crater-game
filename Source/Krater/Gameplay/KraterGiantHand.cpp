#include "KraterGiantHand.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** The models are ten times as big as a robot's hand, and a joint of theirs so long, in centimetres of a robot. */
	constexpr double HandModel = 0.1, JointLong = 5, TipLong = 4;

	/** A finger in centimetres of a robot: its knuckle, how long and how thick it is, and the ways of its joints when it is closed and open. */
	struct FFinger
	{
		FVector Knuckle;
		double Long[UKraterGiantHand::Joints], Thick;
		FVector Closed[UKraterGiantHand::Joints], Open[UKraterGiantHand::Joints];
	};

	FFinger Curled(const FVector& Knuckle, double First, double Second, double Third, double Thick, double Aside, const FVector& Closed, const FVector& Open)
	{
		const auto Way = [Aside](double Down) { return FVector(FMath::Cos(FMath::DegreesToRadians(Down)), Aside, -FMath::Sin(FMath::DegreesToRadians(Down))).GetSafeNormal(); };
		return { Knuckle, { First, Second, Third }, Thick, { Way(Closed.X), Way(Closed.Y), Way(Closed.Z) }, { Way(Open.X), Way(Open.Y), Way(Open.Z) } };
	}

	const TArray<FFinger>& GetFingers()
	{
		static const TArray<FFinger> All = {
			{ FVector(4.2, 6, -1.6), { 5.7, 4.2, 4 }, 1.08, { FVector(0.32, -0.13, -0.936), FVector(0.62, -0.14, -0.77), FVector(0.916, -0.12, -0.37) }, { FVector(0.02, 0.32, -0.94), FVector(0.24, 0.26, -0.93), FVector(0.42, 0.16, -0.89) } },
			Curled(FVector(13.6, 4.8, 0), 5.7, 4.2, 4, 1, -0.04, FVector(48, 98, 132), FVector(14, 38, 60)),
			Curled(FVector(14.3, 1.6, 0), 6.4, 4.5, 4, 1, -0.02, FVector(36, 78, 108), FVector(18, 42, 62)),
			Curled(FVector(13.6, -1.6, 0), 6, 4.2, 4, 0.97, 0, FVector(34, 74, 102), FVector(20, 44, 64)),
			Curled(FVector(12.2, -4.7, 0), 5, 3.6, 3.6, 0.88, 0.02, FVector(30, 66, 94), FVector(20, 42, 62)) };
		return All;
	}
}

const FVector UKraterGiantHand::Pinch(13.1, 4.2, -11.4);

UKraterGiantHand::UKraterGiantHand()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Palm(TEXT("/Game/Krater/Giant/SM_GiantPalm.SM_GiantPalm")), Joint(TEXT("/Game/Krater/Giant/SM_GiantJoint.SM_GiantJoint")), Tip(TEXT("/Game/Krater/Giant/SM_GiantTip.SM_GiantTip"));
	PalmModel = Palm.Object;
	JointModel = Joint.Object;
	TipModel = Tip.Object;
}

void UKraterGiantHand::OnRegister()
{
	Super::OnRegister();
	if (!Parts.IsEmpty() || !GetWorld() || !GetWorld()->IsGameWorld())
	{
		return;
	}
	for (int32 N = 0; N <= Fingers * Joints; N++)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(GetOwner());
		Part->SetupAttachment(this);
		Part->SetStaticMesh(N == 0 ? PalmModel : N % Joints == 0 ? TipModel : JointModel);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetRelativeScale3D(FVector(HandModel));
		Part->RegisterComponent();
		Parts.Add(Part);
	}
	SetOpen(0.5);
}

void UKraterGiantHand::Bend(double Open, TArray<FTransform>& OutJoints, TConstArrayView<FVector> Directions)
{
	check(Directions.IsEmpty() || Directions.Num() == Fingers * Joints);
	OutJoints.Reset();
	for (const FFinger& Finger : GetFingers())
	{
		FVector Place = Finger.Knuckle;
		for (int32 N = 0; N < Joints; N++)
		{
			const FVector Way = Directions.IsEmpty() ? FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(Finger.Closed[N].GetSafeNormal(), Finger.Open[N].GetSafeNormal()), Open).RotateVector(Finger.Closed[N].GetSafeNormal())
				: Directions[OutJoints.Num()].GetSafeNormal();
			const double Along = Finger.Long[N] / (N + 1 < Joints ? JointLong : TipLong);
			OutJoints.Add(FTransform(FRotationMatrix::MakeFromXY(Way, FVector::RightVector).ToQuat(), Place, FVector(Along, Finger.Thick, Finger.Thick)));
			Place += Way * Finger.Long[N];
		}
	}
}

void UKraterGiantHand::SetOpen(double Open, TConstArrayView<FVector> Directions)
{
	TArray<FTransform> Bent;
	Bend(Open, Bent, Directions);
	for (int32 N = 0; N < Bent.Num() && Parts.IsValidIndex(N + 1); N++)
	{
		Bent[N].SetScale3D(Bent[N].GetScale3D() * HandModel);
		Parts[N + 1]->SetRelativeTransform(Bent[N]);
	}
}
