#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterCheats.h"
#include "KraterCoreWork.h"
#include "KraterGear.h"
#include "KraterLid.h"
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
	TestEqual(TEXT("there is none before the core is found"), int32(Crew.Seal.State), int32(FKraterSealWork::Away));
	Player->EnableCheats();
	TestTrue(TEXT("the core is found"), CastChecked<UKraterCheats>(Player->CheatManager)->Use(EKraterCheat::Core));
	Pit.Run(1);
	const FVector Under = Crew.Seal.GetPlace(Digger.GetGround()->GetField()), Room = Crew.Seal.Room;
	TestEqual(TEXT("then it lies there and waits, long before the star"), int32(Crew.Seal.State), int32(FKraterSealWork::Waits));
	TestTrue(*FString::Printf(TEXT("right under the core, %.2f m lower"), Crew.Core.Place.Z - Under.Z), FVector::Dist2D(Under, Crew.Core.Place) < 0.01 && FMath::Abs(Crew.Core.Place.Z - Under.Z) < 0.5);
	TestEqual(TEXT("dark"), Crew.Seal.GetFill(Crew.GetServerWorldTimeSeconds(), Tune), 0.f);
	TestTrue(TEXT("pressed"), CastChecked<UKraterCheats>(Player->CheatManager)->Use(EKraterCheat::Seal));
	TestTrue(TEXT("it is the same one when the star is there"), Crew.Seal.Room == Room);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSealLandTest, "Krater.Seal.ItsLinesGoOverAllOfTheLandAndUpTheSky", KraterTest::Kind)
bool FKraterSealLandTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterSealWork Seal;
	FKraterMirror Mirror;
	FKraterField Field = MakeSealPit(Seal, Mirror);
	Field.Dig({ FVector(12, 8, 0), 3.f, EKraterLayer::VoidGlass }); // a pit in their way
	Seal.State = FKraterSealWork::Lit;
	Seal.Since = 100;
	Seal.Way = { Seal.GetPlace(Field), Mirror.GetGlass() };
	TArray<FKraterSealKnot> Knots, Land;
	int32 Off = 0, Early = 0, Torn = 0, InPit = 0;
	bool Sides[12] = {};
	double Farthest = 0;
	for (int32 Line = 0; Line < FKraterSealWork::Lines; Line++)
	{
		Seal.Follow(Field, Line, Knots);
		Seal.Scatter(Field, Line, Knots, Land);
		for (int32 N = 0; N < Land.Num(); N++)
		{
			const FVector& Place = Land[N].Place;
			Off += FMath::Abs(Field.Sample(Place)) > 0.1;
			Early += Land[N].Along < Knots.Last().Along - 0.01;
			Torn += N > 0 && !Land[N].bFirst && FVector::Dist(Place, Land[N - 1].Place) > 2.5;
			InPit += Place.Z < -1.6;
			Farthest = FMath::Max(Farthest, Land[N].Along);
			if (Place.Size2D() > 80)
			{
				Sides[FMath::Clamp(FMath::FloorToInt32((FMath::Atan2(Place.Y, Place.X) / UE_DOUBLE_TWO_PI + 0.5) * 12), 0, 11)] = true;
			}
		}
	}
	TestEqual(TEXT("all of it on the ground"), Off, 0);
	TestEqual(TEXT("none before the light has come up"), Early, 0);
	TestEqual(TEXT("none jumps"), Torn, 0);
	TestEqual(TEXT("none hangs over a pit"), InPit, 0);
	for (const bool bSide : Sides)
	{
		TestTrue(TEXT("up the mountains on every side"), bSide);
	}
	const double Opens = Seal.Since - Seal.GetOpening(Seal.Since, Tune);
	TestTrue(TEXT("the light has been everywhere when the sky opens"), Seal.GetFront(Opens, Tune) >= Farthest);
	TestTrue(TEXT("and up the sky, after the land"), Seal.GetRise(Opens, Tune) == 1 && Seal.GetRise(Opens - Tune.SealRises, Tune) == 0);
	Seal.State = FKraterSealWork::Waits;
	TestTrue(TEXT("a seal that sleeps opens nothing"), Seal.GetOpening(1e5, Tune) < 0 && Seal.GetRise(1e5, Tune) == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterLidTest, "Krater.Seal.TheSkyOpensBeforeTheGiantAndNotOverTheStar", KraterTest::Kind)
bool FKraterLidTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FVector Hinge = AKraterLid::GetHinge(Tune), Head = AKraterLid::GetHeadWay(Tune);
	TestTrue(TEXT("shut at first"), AKraterLid::GetAngle(-5, Tune) == 0 && AKraterLid::Covers(Head, Hinge, 0));
	TestTrue(TEXT("a crack, then all of it"), AKraterLid::GetAngle(2, Tune) > 1 && AKraterLid::GetAngle(2, Tune) < 8 && FMath::IsNearlyEqual(AKraterLid::GetAngle(1e4, Tune), double(Tune.SkyWide), 0.01));
	double Last = 0;
	for (double Seconds = 0; Seconds < Tune.SkyOpens + 2; Seconds += 0.1)
	{
		const double Angle = AKraterLid::GetAngle(Seconds, Tune);
		TestTrue(TEXT("it never falls back"), Angle >= Last - 1e-9);
		Last = Angle;
		for (double Up = Tune.MoonLow - 6; Up < Tune.MoonHigh + 12; Up += 3)
		{
			for (double Aside = -15; Aside <= 15; Aside += 5)
			{
				if (!AKraterLid::Covers(FRotator(Up, Tune.MoonHeading + Aside, 0).Vector(), Hinge, Angle))
				{
					AddError(FString::Printf(TEXT("the star is hidden at %.0f degrees, %.0f up and %.0f aside"), Angle, Up, Aside));
					return false;
				}
			}
		}
	}
	TestFalse(TEXT("the giant's head is seen"), AKraterLid::Covers(Head, Hinge, Tune.SkyWide));
	TestTrue(TEXT("high up"), Head.Z > 0.7 && Head.Z < 0.95);
	return true;
}

#endif
