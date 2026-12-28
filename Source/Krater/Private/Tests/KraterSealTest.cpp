#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterCheats.h"
#include "KraterCoreWork.h"
#include "KraterGear.h"
#include "KraterLight.h"
#include "KraterSeal.h"
#include "KraterSealWork.h"
#include "Components/CapsuleComponent.h"

/** Checks docs/superpowers/specs/2026-12-28-mirrors-design.md, "Oyuncu ne yaşar", 2. */

namespace
{
	/** The room of a seal with a shaft over it, up to a mirror in the open. */
	FKraterField MakeSealPit(FKraterSealWork& Seal, FKraterMirror& Mirror)
	{
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		FKraterField Field = KraterTest::MakeGround();
		Seal.State = FKraterSealWork::Waits;
		Seal.Room = FVector(2, -3, -20);
		Field.Dig(FKraterCoreWork::CutRoom(Seal.Room, Tune));
		for (double Z = Seal.Room.Z; Z < 2; Z += 0.7)
		{
			Field.Dig({ FVector(2, -3, Z), 1.7f, EKraterLayer::VoidGlass });
		}
		Mirror.Out = FVector::UpVector;
		Mirror.Place = FVector(2, -3, 1);
		Mirror.Way = FVector::DownVector;
		return Field;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSealRoomTest, "Krater.Seal.ItLiesWhereTheCoreHung", KraterTest::Kind)
bool FKraterSealRoomTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterField Field = KraterTest::MakeGround();
	TestEqual(TEXT("without a room, where the core's would be made"), FKraterSealWork::ChooseRoom(Field, {}, Tune), FKraterCoreWork::ChooseRoom({}, Tune));
	const FVector Room(-Tune.CoreAside, 0, -Tune.CoreDepth);
	Field.Dig(FKraterCoreWork::CutRoom(Room, Tune));
	TestEqual(TEXT("in the room that is there"), FKraterSealWork::ChooseRoom(Field, {}, Tune), Room);
	const TArray<FVector> Feet = { Room - FVector(0, 0, 2) };
	TestTrue(TEXT("not under a machine that stands in it"), FKraterSealWork::ChooseRoom(Field, Feet, Tune) != Room);
	FKraterSealWork Seal;
	Seal.Room = Room;
	const FVector Place = Seal.GetPlace(Field);
	TestTrue(TEXT("on its floor"), Place.Z < Room.Z - 2);
	Field = KraterTest::MakeGround();
	for (const FKraterBite& Bite : Seal.CutRoom(Field, Tune))
	{
		Field.Dig(Bite);
	}
	const FVector Flat = Seal.GetPlace(Field);
	for (double Turn = 0; Turn < 360; Turn += 30)
	{
		const FVector Rim = Flat + FVector(FKraterSealWork::Wide, 0, 0).RotateAngleAxis(Turn, FVector::UpVector);
		const double Under = Flat.Z - Field.TopAt(Rim.X, Rim.Y, Room.Z);
		TestTrue(*FString::Printf(TEXT("the ground is %.2f m under its rim: not over it, nor seen under it"), Under), Under > -0.05 && Under < 0.3);
	}
	TestTrue(TEXT("and as deep as the core's"), FMath::Abs(Flat.Z - Place.Z) < 0.5);
	Field.Dig({ Flat, 1.2f, EKraterLayer::VoidGlass });
	TestTrue(TEXT("and it sinks when that is dug"), Seal.GetPlace(Field).Z < Flat.Z - 0.2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSealWakeTest, "Krater.Seal.OnlyLightThatFallsOnItWakesIt", KraterTest::Kind)
bool FKraterSealWakeTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterSealWork Seal;
	FKraterMirror Mirror;
	const FKraterField Field = MakeSealPit(Seal, Mirror);
	const FVector Place = Seal.GetPlace(Field), Star = FVector(0.3, 0, 1).GetSafeNormal();
	const auto Lead = [&](const FVector& Way) { Mirror.Way = Way; return FKraterLight::Trace(Field, { Mirror }, Star, Tune.LightReach); };
	TestFalse(TEXT("not light on the wall"), Seal.Wake(Field, Lead(FVector(0.2, 0, -1).GetSafeNormal()), 5));
	TestFalse(TEXT("nor without a star"), Seal.Wake(Field, FKraterLight::Trace(Field, { Mirror }, {}, Tune.LightReach), 5));
	TestEqual(TEXT("it is dark"), Seal.GetFill(1000, Tune), 0.f);
	int32 To = 0;
	const FVector Eye = Mirror.GetGlass() + FVector(0.5, 0, 0.5);
	const FVector Way = FKraterLight::Aim(Field, { Mirror }, 0, Eye, (Place + FVector(0.4, 0.2, 0) - Eye).GetSafeNormal(), Tune.LightReach, To, Place);
	TestTrue(TEXT("looked at nearly, the light settles on it"), To == FKraterLight::OnSeal && Way.Equals((Place - Mirror.GetGlass()).GetSafeNormal(), 1e-6));

	FKraterSealWork Early = Seal;
	Early.State = FKraterSealWork::Away;
	TestFalse(TEXT("not before it is there"), Early.Wake(Field, Lead(Way), 5));
	TestTrue(TEXT("that wakes it"), Seal.Wake(Field, Lead(Way), 5));
	TestTrue(TEXT("it knows the way of the light"), Seal.Way.Num() == 2 && Seal.Way[0].Equals(Place, 0.01) && Seal.Way[1].Equals(Mirror.GetGlass(), 0.01));
	TestFalse(TEXT("once"), Seal.Wake(Field, Lead(Way), 6));
	TestTrue(TEXT("it fills"), Seal.GetFill(5, Tune) == 0 && FMath::IsNearlyEqual(Seal.GetFill(5 + Tune.SealFills / 2, Tune), 0.5f, 0.01f) && Seal.GetFill(100, Tune) == 1);
	TestTrue(TEXT("the lines start late, and come to the end"), Seal.GetFront(5.1, Tune) == 0 && Seal.GetFront(5 + Tune.SealFills + Tune.SealClimbs, Tune) > Seal.GetLong());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSealLineTest, "Krater.Seal.ItsLinesLieOnTheGroundAllTheWayUp", KraterTest::Kind)
bool FKraterSealLineTest::RunTest(const FString& Parameters)
{
	FKraterSealWork Seal;
	FKraterMirror Mirror;
	const FKraterField Field = MakeSealPit(Seal, Mirror);
	TArray<FKraterSealKnot> Knots;
	Seal.Follow(Field, 0, Knots);
	TestTrue(TEXT("none without a way"), Knots.IsEmpty());
	Seal.State = FKraterSealWork::Lit;
	Seal.Way = { Seal.GetPlace(Field), Mirror.GetGlass() };
	int32 Off = 0, Back = 0, Torn = 0;
	for (int32 Line = 0; Line < FKraterSealWork::Lines; Line++)
	{
		Seal.Follow(Field, Line, Knots);
		if (!TestTrue(TEXT("there is a line"), Knots.Num() > 40))
		{
			return false;
		}
		TestTrue(TEXT("from the rim of the seal"), FMath::Abs(FVector::Dist2D(Knots[0].Place, Seal.Way[0]) - FKraterSealWork::Wide) < 0.4 && Knots[0].bFirst);
		TestTrue(TEXT("to the crater floor"), Knots.Last().Place.Z > -1.5);
		for (int32 N = 0; N < Knots.Num(); N++)
		{
			Off += FMath::Abs(Field.Sample(Knots[N].Place)) > 0.1;
			Back += N > 0 && Knots[N].Along < Knots[N - 1].Along;
			Torn += N > 0 && !Knots[N].bFirst && FVector::Dist(Knots[N].Place, Knots[N - 1].Place) > 1.3;
		}
	}
	TestEqual(TEXT("all of it on the ground"), Off, 0);
	TestEqual(TEXT("the light never runs backwards"), Back, 0);
	TestEqual(TEXT("and does not jump"), Torn, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSealPitTest, "Krater.Seal.TheStarsLightRunsDownAndGoldRunsUp", KraterTest::Kind)
bool FKraterSealPitTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	KraterTest::FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	AKraterGameState& Crew = Pit.Crew();
	const AKraterSeal* Seal = Cast<AKraterSeal>(UGameplayStatics::GetActorOfClass(Pit.GetTestWorld(), AKraterSeal::StaticClass()));
	APlayerController* Player = Digger.GetController<APlayerController>();
	if (!TestNotNull(TEXT("the seal"), Seal) || !TestNotNull(TEXT("the player"), Player))
	{
		return false;
	}
	Pit.Run(0.5);
	TestEqual(TEXT("there is none without a star"), int32(Crew.Seal.State), int32(FKraterSealWork::Away));
	Player->EnableCheats();
	TestTrue(TEXT("pressed"), CastChecked<UKraterCheats>(Player->CheatManager)->Use(EKraterCheat::Seal));
	TestEqual(TEXT("three mirrors stand"), Crew.Gear.Mirrors.Num(), 3);
	Pit.Run(1);
	TestEqual(TEXT("the light came all the way down"), int32(Crew.Seal.State), int32(FKraterSealWork::Lit));
	TestEqual(TEXT("over all of them"), Crew.Seal.Way.Num(), 4);
	TestTrue(TEXT("the lines go up to the crater floor"), Seal->CountKnots() > 500 && Seal->GetTop() > -1);
	TestEqual(TEXT("the player is told"), Digger.GetNotice(), FString(TEXT("Altın mühür uyandı!")));
	Digger.PutAt(Digger.GetGround()->GetActorTransform().TransformPosition((Crew.Seal.Way[0] + FVector(0.3, 0, 1.4)) * 100), FRotator::ZeroRotator);
	Pit.Run(1);
	const double Stands = Digger.GetGround()->ToField(Digger.GetActorLocation()).Z - Digger.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() / 100;
	TestTrue(*FString::Printf(TEXT("one stands on it, %.2f m over its foot, and not in it"), Stands - Crew.Seal.Way[0].Z), FMath::IsNearlyEqual(Stands, Crew.Seal.Way[0].Z + 0.15, 0.06));
	const FVector Way = Crew.Gear.Mirrors[2].Way;
	Crew.Gear.Mirrors[2].Way = FVector::UpVector;
	Pit.Run(0.5);
	TestTrue(TEXT("it stays awake when the light goes"), Crew.Seal.State == FKraterSealWork::Lit && Crew.Seal.GetFill(Crew.GetServerWorldTimeSeconds(), Tune) > 0);
	Crew.Gear.Mirrors[2].Way = Way;
	TestTrue(TEXT("pressed again"), CastChecked<UKraterCheats>(Player->CheatManager)->Use(EKraterCheat::Seal));
	Pit.Run(0.5);
	TestTrue(TEXT("it wakes once more, by the same mirrors"), Crew.Seal.State == FKraterSealWork::Lit && Crew.Gear.Mirrors.Num() == 3);
	Pit.ForwardErrorMessages(this);
	return true;
}

#endif
