#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterCore.h"
#include "KraterDigger.h"
#include "KraterField.h"
#include "KraterGear.h"
#include "KraterGiantHand.h"
#include "KraterEnding.h"
#include "KraterGiantWork.h"
#include "KraterGround.h"
#include "KraterHoistWork.h"
#include "KraterLid.h"
#include "KraterLight.h"
#include "KraterMoonGateWork.h"
#include "KraterScene.h"
#include "KraterSite.h"
#include "KraterTuning.h"

/** Checks docs/superpowers/specs/2026-12-28-mirrors-design.md, "Oyuncu ne yaşar", 5 and 6. */

namespace
{
	/** Light from a mirror in the crater to a place in the sky. */
	FKraterLight LightTo(const FVector& Target, double Beside = 0)
	{
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		FKraterMirror Mirror;
		Mirror.Place = FVector(16, -7, 0);
		Mirror.Out = FVector::UpVector;
		Mirror.Way = (Target - Mirror.GetGlass()).GetSafeNormal().RotateAngleAxis(Beside, FVector::UpVector);
		return FKraterLight::Trace(KraterTest::MakeGround(), { Mirror }, FVector(0.3, 0, 1).GetSafeNormal(), FKraterLight::SkyReach);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGiantLightTest, "Krater.Giant.LightOnItsShovelAndThenItsFaceBringsIt", KraterTest::Kind)
bool FKraterGiantLightTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterGiantWork Work;
	const FVector Shovel = *Work.GetTarget(0, Tune);
	const auto Shine = [&](const FKraterLight& Light, double Now) { bool bNew = false; for (int32 N = 0; N < 10; N++) { bNew |= Work.Step(Light, Now, 0.1f, Tune); } return bNew; };
	TestFalse(TEXT("not without light"), Shine({}, 1));
	TestFalse(TEXT("nor with light beside it"), Shine(LightTo(Shovel, 6), 2));
	TestFalse(TEXT("nor on its head while its back is turned"), Shine(LightTo(Work.GetPose(0, Tune).Head), 3));
	Work.Step(LightTo(Shovel), 4, 0.3f, Tune);
	Work.Step({}, 4, 0.3f, Tune);
	TestFalse(TEXT("it has to stay on it"), Work.Step(LightTo(Shovel), 4, 0.5f, Tune));
	TestTrue(TEXT("light on the shovel turns it"), Shine(LightTo(Shovel, 1), 5) && Work.State == FKraterGiantWork::Turns);
	TestFalse(TEXT("there is nothing to shine at while it turns"), Work.GetTarget(5 + Tune.GiantTurns / 2, Tune).IsSet());
	const double Turned = 5 + Tune.GiantTurns + 0.1;
	const FVector Head = Work.GetPose(Turned, Tune).Head;
	TestTrue(TEXT("then it looks at the crater"), (FRotator(0, Work.GetPose(Turned, Tune).Yaw, 0).Vector() | Head.GetSafeNormal2D()) < -0.99);
	TestFalse(TEXT("its shovel does not matter any more"), Shine(LightTo(Shovel), Turned));
	TestTrue(TEXT("light on its face shows it the player"), Shine(LightTo(Head), Turned) && Work.State == FKraterGiantWork::Comes);
	TestFalse(TEXT("and no more light is needed"), Shine(LightTo(Head), Turned + 60));

	FKraterMirror Mirror;
	Mirror.Place = FVector(16, -7, 0);
	Mirror.Out = FVector::UpVector;
	const FKraterField Field = KraterTest::MakeGround();
	const FVector Eye = Mirror.GetGlass() + FVector(1, -1, 0.5);
	int32 To = 0;
	const FVector Look = (Head - Eye).GetSafeNormal().RotateAngleAxis(4, FVector::UpVector), Way = FKraterLight::Aim(Field, { Mirror }, 0, Eye, Look, FKraterLight::SkyReach, To, {}, Head);
	TestTrue(TEXT("looked at nearly, the light settles on it"), To == FKraterLight::OnGiant && Way.Equals((Head - Mirror.GetGlass()).GetSafeNormal(), 1e-6));
	FKraterLight::Aim(Field, { Mirror }, 0, Eye, Look.RotateAngleAxis(20, FVector::UpVector), FKraterLight::SkyReach, To, {}, Head);
	TestEqual(TEXT("and not from far beside it"), To, int32(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGiantPoseTest, "Krater.Giant.ItComesNearAndGoesBackWithoutAJump", KraterTest::Kind)
bool FKraterGiantPoseTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FVector Hinge = AKraterLid::GetHinge(Tune);
	FKraterGiantWork Work;
	const FKraterGiantPose First = Work.GetPose(0, Tune);
	TestTrue(TEXT("it digs, upright"), First.bDigs && First.Lean == 0 && First.Near == 0);
	const auto Follow = [&](double Seconds)
	{
		FKraterGiantPose Was = Work.GetPose(Work.Since, Tune);
		double Jump = 0, Turn = 0;
		for (double Now = 0; Now < Seconds; Now += 0.05)
		{
			const FKraterGiantPose Pose = Work.GetPose(Work.Since + Now, Tune);
			Jump = FMath::Max(Jump, FVector::Dist(Pose.Head, Was.Head));
			Turn = FMath::Max(Turn, FMath::Abs(Pose.Yaw - Was.Yaw));
			Was = Pose;
		}
		TestTrue(*FString::Printf(TEXT("it does not jump: %.1f m, %.1f degrees"), Jump, Turn), Jump < 14 && Turn < 3.5);
		return Was;
	};
	Work.State = FKraterGiantWork::Turns;
	Work.Since = 100;
	const FKraterGiantPose Turned = Follow(20);
	Work.State = FKraterGiantWork::Comes;
	const FKraterGiantPose Bent = Follow(30);
	TestTrue(TEXT("the way from one to the other is whole"), Work.GetPose(100, Tune).Head.Equals(Turned.Head, 0.1) && FMath::Abs(Work.GetPose(100, Tune).Yaw - Turned.Yaw) < 0.1);
	TestTrue(TEXT("its head is far nearer then"), Bent.Head.Size() < Turned.Head.Size() * 0.6 && Bent.Near == 1);
	TestTrue(TEXT("and it has drawn its hand back when the crystal lies there"), Bent.Gives == 0);
	TestTrue(TEXT("its shovel is stuck in the ground meanwhile, and no hand is on it"), First.Stuck == 0 && Turned.Stuck == 1 && Bent.Stuck == 1 && !Turned.bGrips && !Bent.bGrips);
	const FVector Hips = Bent.Feet.TransformPosition(FVector(0, 0, Tune.GiantTall * 0.5));
	TestTrue(TEXT("and its legs are behind the mountains"), Hips.Size2D() > 300 && Hips.Z < 0);
	for (const FVector& Place : { Bent.Head, Work.GetHand(Tune) })
	{
		TestFalse(TEXT("the open lid does not hide it"), AKraterLid::Covers(Place.GetSafeNormal(), Hinge, Tune.SkyWide));
	}
	TestTrue(TEXT("a save has it bent down, with the crystal on the ground"), [&] { FKraterGiantWork Kept; Kept.State = FKraterGiantWork::Comes; return Kept.GetPose(3, Tune).Near == 1 && Kept.IsLying(3, Tune); }());
	Work.State = FKraterGiantWork::Given;
	const FKraterGiantPose Back = Follow(40);
	TestTrue(TEXT("and at last it digs where it dug"), Back.bDigs && Back.Stuck == 0 && Back.Head.Equals(First.Head, 0.1) && FMath::IsNearlyEqual(Back.Yaw, First.Yaw, 0.1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGiantFingersTest, "Krater.Giant.ItsFingersHoldTheCrystalAndLetItGoBesideItsFace", KraterTest::Kind)
bool FKraterGiantFingersTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const auto Tip = [](const TArray<FTransform>& Joints, int32 Finger) { return Joints[Finger * UKraterGiantHand::Joints + UKraterGiantHand::Joints - 1].TransformPosition(FVector(4, 0, 0)); };
	TArray<FTransform> Joints;
	UKraterGiantHand::Bend(0, Joints);
	const double Closed = FVector::Dist(Tip(Joints, 0), Tip(Joints, 1));
	const FVector Middle = (Tip(Joints, 0) + Tip(Joints, 1)) / 2;
	TestTrue(*FString::Printf(TEXT("the thumb and the index finger hold it: %.1f cm apart, around %s"), Closed, *Middle.ToCompactString()), Closed < 3.5 && Middle.Equals(UKraterGiantHand::Pinch, 1));
	UKraterGiantHand::Bend(1, Joints);
	const double Open = FVector::Dist(Tip(Joints, 0), Tip(Joints, 1));
	TestTrue(*FString::Printf(TEXT("and open wide: %.1f cm"), Open), Open > 9);

	FVector Directions[UKraterGiantHand::Fingers * UKraterGiantHand::Joints];
	for (FVector& Way : Directions) { Way = FVector::ForwardVector; }
	Directions[4] = FVector::DownVector;
	UKraterGiantHand::Bend(0, Joints, Directions);
	TestTrue(TEXT("only the index middle joint bends"), Joints[4].GetUnitAxis(EAxis::X).Equals(FVector::DownVector)
		&& Joints[5].GetLocation().Equals(Joints[4].GetLocation() + FVector::DownVector * 4.2)
		&& Joints[7].GetUnitAxis(EAxis::X).Equals(FVector::ForwardVector));

	FKraterGiantWork Work;
	Work.State = FKraterGiantWork::Comes;
	Work.Since = 0;
	const double Falls = FKraterGiantWork::Starts + Tune.GiantComes + FKraterGiantWork::Holds;
	TestTrue(TEXT("closed until it falls, and open after it"), Work.GetPose(Falls - 0.1, Tune).Open == 0 && Work.GetPose(Falls + 0.6, Tune).Open == 1 && Work.GetPose(Falls, Tune).Gives == 1);
	const FVector Head = Work.GetPose(Falls, Tune).Head, Hand = Work.GetHand(Tune);
	for (int32 Turn = 0; Turn < 360; Turn += 30) // from all round the pit
	{
		const FVector Eye = FRotator(0, Turn, 0).Vector() * (FKraterField::Rim + 3) + FVector(0, 0, 2);
		const double Beside = FMath::RadiansToDegrees(FMath::Acos((Head - Eye).GetSafeNormal() | (Hand - Eye).GetSafeNormal()));
		TestTrue(*FString::Printf(TEXT("the hand is not before the face: %.0f degrees beside it"), Beside), Beside > 22);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGiantRoomTest, "Krater.Giant.ItsCrystalComesDownWhereNothingStands", KraterTest::Kind)
bool FKraterGiantRoomTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterGiantWork Work;
	const FVector Usual = Work.GetLanding(Tune);
	Work.FindLanding({}, Tune);
	TestTrue(TEXT("its usual place, when that is free"), Work.GetLanding(Tune).Equals(Usual, 0.1));

	const double Takes = FKraterSite::NestRound;
	TArray<FVector> Feet;
	for (int32 N = 0; N < 4; N++) // each time something stands where it would have come down
	{
		const FVector Was = Work.GetLanding(Tune);
		Feet.Emplace(Was.X, Was.Y, Takes);
		Work.FindLanding(Feet, Tune);
		const FVector Place = Work.GetLanding(Tune);
		double Nearest = 1e6;
		for (const FVector& Foot : Feet)
		{
			Nearest = FMath::Min(Nearest, FVector::Dist2D(Foot, Place));
		}
		TestTrue(*FString::Printf(TEXT("clear of %d nests at %s: %.1f m"), Feet.Num(), *Place.ToCompactString(), Nearest), Nearest > Takes + FKraterGiantWork::Wide);
		TestTrue(TEXT("behind the belts, inside the flags"), FVector2D(Place).GetAbsMax() > KraterRing::Half + 4.5 && Place.Size2D() < Tune.BorderRadius - 3);
		TestTrue(TEXT("and not in the camp, nor on the moon's gate"), !(Place.X > -18 - Work.Wide && Place.X < 20 + Work.Wide && Place.Y < 0) && FVector2D::Distance(FVector2D(Place), FKraterMoonGateWork::Foot) > 10);
	}
	for (int32 N = 0; N < 40; N++) // no room at all
	{
		const FVector Place = FRotator(0, N * 9, 0).Vector() * Usual.Size2D();
		Feet.Emplace(Place.X, Place.Y, Takes);
	}
	Work.FindLanding(Feet, Tune);
	TestTrue(TEXT("it still comes down behind the belts"), FVector2D(Work.GetLanding(Tune)).GetAbsMax() > KraterRing::Half + 4.5);

	Work = FKraterGiantWork();
	const FVector2D Beside = FVector2D(Usual) + FVector2D(0, 6);
	TestFalse(TEXT("one may build there while it digs"), Work.Needs(Beside, Takes, Tune));
	Work.State = FKraterGiantWork::Comes;
	TestTrue(TEXT("not from when it has seen the player"), Work.Needs(Beside, Takes, Tune) && !Work.Needs(Beside + FVector2D(0, 6), Takes, Tune));
	FKraterSite Site;
	const FVector Player(-20, 20, 1);
	TestNull(TEXT("a nest can stand there"), Site.PlaceNest(Usual, Player).Problem);
	Site.Crystal = Usual;
	TestNotNull(TEXT("but not in the crystal"), Site.PlaceNest(Usual, Player).Problem);
	TestNotNull(TEXT("nor a catcher"), Site.PlaceCatcher(Usual + FVector(0, -5, 0), Player).Problem);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGiantCrystalTest, "Krater.Giant.ItsCrystalFallsBesideThePitAndIsTakenOnce", KraterTest::Kind)
bool FKraterGiantCrystalTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterGiantWork Work;
	const FVector Hand = Work.GetHand(Tune), Landing = Work.GetLanding(Tune);
	double High = Hand.Z;
	for (double Now = 0; Now <= Tune.CrystalFalls; Now += 0.1)
	{
		const FVector Place = Work.GetFalling(Now, Hand, Tune);
		TestTrue(TEXT("it only goes down"), Place.Z <= High);
		High = Place.Z;
	}
	TestTrue(TEXT("and straight down, as seen from the crater"), (Hand.GetSafeNormal2D() | Landing.GetSafeNormal2D()) > 0.99);
	TestTrue(TEXT("from the hand"), Work.GetFalling(0, Hand, Tune).Equals(Hand));
	TestTrue(TEXT("to its place"), Work.GetFalling(Tune.CrystalFalls, Hand, Tune).Equals(Landing));
	TestTrue(TEXT("beside the pit, and inside the flags"), Landing.Size2D() > FKraterField::Rim + 6 && Landing.Size2D() < Tune.BorderRadius - 3);
	TestTrue(TEXT("and away from the camp"), Landing.Y > 0);
	AKraterDigger* Nobody = nullptr;
	TestFalse(TEXT("nothing to take before"), Work.Take(Nobody, 0, Tune));
	Work.State = FKraterGiantWork::Comes;
	Work.Since = 10;
	const double Lies = 10 + FKraterGiantWork::Starts + Tune.GiantComes + FKraterGiantWork::Holds + Tune.CrystalFalls + 0.01;
	TestFalse(TEXT("nor while it falls"), Work.IsInReach(Landing, Lies - 0.1, Tune) || Work.Take(Nobody, Lies - 0.1, Tune));
	TestTrue(TEXT("then it is in reach of who stands beside it"), Work.IsInReach(Landing + FVector(Tune.CrystalReach - 0.5, 0, 0.9), Lies, Tune));
	TestFalse(TEXT("and not from further away"), Work.IsInReach(Landing + FVector(Tune.CrystalReach + 0.5, 0, 0.9), Lies, Tune));
	TestTrue(TEXT("it is taken"), Work.Take(Nobody, Lies, Tune) && Work.State == FKraterGiantWork::Given);
	TestFalse(TEXT("once"), Work.Take(Nobody, Lies + 1, Tune));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGiantPassOnTest, "Krater.Giant.ItsCrystalIsPassedOnOnceAndEverybodyLooksUp", KraterTest::Kind)
bool FKraterGiantPassOnTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterGiantWork Work;
	for (const uint8 State : { FKraterGiantWork::Digs, FKraterGiantWork::Turns, FKraterGiantWork::Comes })
	{
		Work.State = State;
		TestFalse(TEXT("nobody has it yet"), Work.HasCrystal() || Work.PassOn(nullptr, 50));
	}
	Work.State = FKraterGiantWork::Given;
	Work.Since = 100;
	TestTrue(TEXT("the crew has it"), Work.HasCrystal());
	TestTrue(TEXT("nothing burns, and nobody looks"), Work.GetSmallFire(101) == 0 && Work.GetSmallGaze(101) == 0 && Work.GetWonder(1000, Tune) == 0);
	TestTrue(TEXT("it is given on"), Work.PassOn(nullptr, 102) && !Work.HasCrystal());
	TestFalse(TEXT("once"), Work.PassOn(nullptr, 103));
	const double Lands = 102 + FKraterGiantWork::SmallLands;
	TestTrue(TEXT("the fire waits for it"), Work.GetSmallFire(Lands) == 0 && Work.GetSmallGaze(Lands) == 0);
	TestTrue(TEXT("then it burns, and does not go out"), Work.GetSmallFire(Lands + 4) == 1 && Work.GetSmallFire(Lands + 1e5) == 1);
	TestTrue(TEXT("the small robots look up, and dig on"), Work.GetSmallGaze(Lands + 2) == 1 && Work.GetSmallGaze(Lands + 5) == 0);

	double Rests = 0, Looks = 0, Told = 0;
	const FVector Digging = Work.GetPose(1e6, Tune).Feet.GetLocation();
	for (double Now = 102; Now < 200; Now += 0.1)
	{
		const FKraterGiantPose Pose = Work.GetPose(Now, Tune);
		Rests = Rests == 0 && Pose.bRests ? Now : Rests;
		Looks = Looks == 0 && Pose.Wonders > 0 ? Now : Looks;
		Told = Told == 0 && Work.GetOver(Now, Tune) >= 0 ? Now : Told;
		if (Pose.bRests)
		{
			TestTrue(TEXT("it stays upright where it digs: nothing but its head moves"), Pose.Near == 0 && Pose.Lean == 0 && !Pose.bDigs && Pose.Feet.GetRotation().Equals(FQuat::Identity) && Pose.Feet.GetLocation().Equals(Digging));
		}
		if (Pose.Wonders > 0)
		{
			TestTrue(TEXT("the giant looks up only when its shovel is stuck in the ground, and out of its hands"), Pose.Stuck == 1 && !Pose.bGrips);
			TestEqual(TEXT("and its body does not turn any more"), Pose.Yaw, Work.GetPose(Now + 5, Tune).Yaw, 0.01);
		}
	}
	TestTrue(TEXT("it goes back to its work first"), Rests > 100 + Tune.GiantComes && Work.GetPose(Rests - 0.2, Tune).bDigs);
	TestTrue(TEXT("the story is over while it looks up"), Looks > Rests + 2 && Told > Looks + 4 && Work.GetWonder(Told, Tune) == 1);
	TestFalse(TEXT("it does not come before that"), Work.Watch(true, Told - 0.2, Tune));
	TestFalse(TEXT("nor while somebody reads"), Work.Watch(false, Told + 30, Tune));
	TestTrue(TEXT("and it still looks up then"), Work.GetWonder(Told + 30, Tune) == 1);
	FKraterGiantWork Waits = Work;
	TestTrue(TEXT("nobody holds it up for ever"), Waits.Watch(false, Told + 100, Tune));

	const double Shut = Told + 31, WasYaw = Work.GetPose(Shut, Tune).Yaw;
	TestTrue(TEXT("when all have read, it comes"), Work.Watch(true, Shut, Tune) && Work.State == FKraterGiantWork::Watches);
	TestFalse(TEXT("once"), Work.Watch(true, Shut + 1, Tune));
	FKraterGiantPose Last = Work.GetPose(Shut, Tune);
	TestTrue(TEXT("from where it stood"), Last.Wonders == 1 && Last.Near == 0 && Last.Feet.GetLocation().Equals(Digging) && FMath::IsNearlyEqual(Last.Yaw, WasYaw));
	for (double Now = Shut; Now < Shut + 40; Now += 0.1)
	{
		const FKraterGiantPose Pose = Work.GetPose(Now, Tune);
		TestTrue(TEXT("without a jump, and its shovel stays behind"), FVector::Dist(Pose.Head, Last.Head) < 40 && FMath::Abs(Pose.Yaw - Last.Yaw) < 8 && Pose.Stuck == 1 && !Pose.bGrips && !Pose.bDigs);
		TestTrue(TEXT("the end that a friend still reads does not go"), Work.GetOver(Now, Tune) >= 0);
		Last = Pose;
	}
	TestTrue(TEXT("it stays there, near us and with its eyes on us"), Last.Near == 1 && Last.Wonders == 0 && Work.GetPose(1e6, Tune).Near == 1);
	Work.Since = Work.PassedOn = -1e6;
	TestTrue(TEXT("in a save it still does"), Work.GetPose(0, Tune).Near == 1 && Work.GetSmallFire(0) == 1 && Work.GetSmallGaze(0) == 0 && Work.GetOver(0, Tune) > 1000);
	TestFalse(TEXT("and has nothing to give"), Work.HasCrystal() || Work.PassOn(nullptr, 5));
	Work.State = FKraterGiantWork::Given;
	TestTrue(TEXT("a save from before that lets it come"), Work.Watch(false, 0, Tune));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterEndingTest, "Krater.Giant.TheStoryEndsOnceWithACardAndTheDigGoesOn", KraterTest::Kind)
bool FKraterEndingTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterGiantWork Work;
	TestTrue(TEXT("there is no end before the crystal is given on"), Work.GetOver(1e6, Tune) < 0);
	Work.State = FKraterGiantWork::Given;
	Work.Since = -1e6;
	Work.PassOn(nullptr, 100);
	TestTrue(TEXT("nor while the giant looks up"), Work.GetOver(115, Tune) < 0 && Work.GetWonder(115, Tune) > 0);
	const auto Watch = [](FKraterEnding& Ending, double From, double Giving, double Seconds, bool bPlaying, bool bShuts)
	{
		int32 Begins = 0;
		for (double Gone = 0; Gone < Seconds; Gone += 0.1) { Begins += Ending.Step(From + Gone, Giving, 0.1f, bPlaying, bShuts); }
		return Begins;
	};
	FKraterEnding Ending;
	TestTrue(TEXT("nothing before"), Watch(Ending, -5, 100, 4, true, false) == 0 && !Ending.GetShown());
	TestTrue(TEXT("nor behind a screen"), Watch(Ending, 0, 100, 5, false, false) == 0 && !Ending.GetShown());
	TestTrue(TEXT("it begins once, when they are back"), Watch(Ending, 5, 100, 2, true, true) == 1);
	TestTrue(TEXT("the word cannot be shut by chance"), Ending.GetStrength() == 1);
	Watch(Ending, 7, 100, 20, true, false);
	TestTrue(TEXT("the card waits"), Ending.GetStrength() == 1);
	Watch(Ending, 27, 100, 1, true, true);
	TestFalse(TEXT("until it is shut"), Ending.GetShown().IsSet());
	TestTrue(TEXT("and does not come back"), Watch(Ending, 28, 100, 100, true, false) == 0);
	TestTrue(TEXT("a second crystal has an end of its own"), Watch(Ending, -1, 900, 0.5, true, false) == 0 && Watch(Ending, 0, 900, 1, true, false) == 1);
	Watch(Ending, 1, 900, FKraterEnding::Stays + 1, true, false);
	TestFalse(TEXT("which goes by itself"), Ending.GetShown().IsSet());
	FKraterEnding Saved;
	TestTrue(TEXT("a save does not tell it again"), Watch(Saved, 1e6, -1e6, 5, true, false) == 0);

	const double Day = (Tune.DayMinutes + Tune.NightMinutes) * 60;
	const auto Alone = FKraterEnding::Count(Day * 11.5, 1234567, 96.7f, { TEXT("Ada") }, Tune);
	TestTrue(TEXT("one who digs alone sees three lines"), Alone.Num() == 3 && Alone[0].Value == TEXT("12 gün") && Alone[1].Value == TEXT("1.234 ton") && Alone[2].Value == TEXT("96 m"));
	const auto Two = FKraterEnding::Count(0, 940, 0, { TEXT("Ada"), TEXT("Can") }, Tune);
	TestTrue(TEXT("a crew sees its names"), Two.Num() == 4 && Two[0].Value == TEXT("1 gün") && Two[1].Value == TEXT("940 kg") && Two[3].Value == TEXT("Ada, Can"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGiantStandTest, "Krater.Giant.ItsCrystalGoesOnlyIntoTheSmallWorldOnItsStand", KraterTest::Kind)
bool FKraterGiantStandTest::RunTest(const FString& Parameters)
{
	KraterTest::FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	AKraterDigger& Digger = Pit.Join();
	Pit.Run(0.3);
	const FVector Before = AKraterCore::GetSeat() + FVector(0, 105, 0);
	const auto Stand = [&](const FVector& Place, double Turned) { Digger.PutAt(Place, FRotator(-20, (AKraterCore::GetSeat() - Before).Rotation().Yaw + Turned, 0)); Pit.Run(0.2); };
	Crew.Giant.State = FKraterGiantWork::Given;
	Stand(Before, 0);
	TestFalse(TEXT("the stand is empty"), Digger.IsAtSmallWorld());
	Digger.ServerPassOn();
	TestTrue(TEXT("so the crew keeps the crystal"), Crew.Giant.HasCrystal());
	Crew.Core.State = FKraterCoreWork::Stands;
	Stand(Before, 180);
	TestFalse(TEXT("they look away"), Digger.IsAtSmallWorld());
	Stand(Before + FVector(0, 60, 0), 0);
	Digger.ServerPassOn();
	TestTrue(TEXT("their arm is too short from there"), !Digger.IsAtSmallWorld() && Crew.Giant.HasCrystal());
	Stand(AKraterCore::GetSeat() - FVector(0, 105, 0), 180);
	Digger.ServerPassOn();
	TestTrue(TEXT("the lid is in between"), !Digger.IsAtSmallWorld() && Crew.Giant.HasCrystal());
	Stand(Before, 0);
	TestTrue(TEXT("now it can be given"), Digger.IsAtSmallWorld());
	const FKraterRecord Had = FKraterCopy(Crew).Write();
	Digger.Use();
	TestTrue(TEXT("it is given by this player"), Crew.Giant.bPassedOn && Crew.Giant.Giver == &Digger && !Digger.IsAtSmallWorld());

	const FKraterRecord Gave = FKraterCopy(Crew).Write();
	FKraterSave().Give(Had, Crew);
	TestTrue(TEXT("a save from before has the crystal"), Crew.Giant.HasCrystal());
	FKraterSave().Give(Gave, Crew);
	TestTrue(TEXT("a save from after does not"), Crew.Giant.State == FKraterGiantWork::Given && Crew.Giant.bPassedOn);
	Pit.EndPlayInTestWorld();
	Pit.ForwardErrorMessages(this);
	return true;
}

#endif
