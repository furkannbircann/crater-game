#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "AudioDevice.h"
#include "AudioThread.h"
#include "Camera/PlayerCameraManager.h"
#include "KraterFurnace.h"
#include "KraterSite.h"
#include "KraterStock.h"
#include "KraterStation.h"
#include "KraterUpgrades.h"

using KraterTest::FPit;

// The teleport gate: docs/superpowers/specs/2026-12-26-gate-design.md
namespace
{
	/** Empties a room with a flat floor: from this corner to that one, in metres. */
	void HollowRoom(FKraterField& Field, const FBox& Room)
	{
		constexpr double Step = 0.5;
		for (double Z = Room.Max.Z - Step; Z > Room.Min.Z; Z -= Step)
		{
			for (double X = Room.Min.X + Step; X < Room.Max.X; X += Step)
			{
				for (double Y = Room.Min.Y + Step; Y < Room.Max.Y; Y += Step)
				{
					Field.Dig({ FVector(X, Y, Z), 0.6f, EKraterLayer::VoidGlass });
				}
			}
		}
	}

	/** A gate on the crater floor, whose front looks along X. */
	AKraterGate& PutUp(FPit& Pit)
	{
		FKraterStand Stand = FKraterStand::On(Pit.Ground().GetField(), FVector(4, 2, 1), FKraterGateWork::Bulk());
		Stand.Face = 0;
		return *Pit.Build(Pit.Crew().Gates, Stand);
	}

	/** Puts somebody in front of an end, or behind it, so many metres from its ring, with their eyes on it. */
	void PutBefore(FPit& Pit, AKraterDigger& Digger, const AKraterGate& Gate, int32 End, double Out)
	{
		const FTransform Foot = Gate.GetEnd(End);
		Digger.SetActorLocation(Foot.TransformPosition(FVector(0, Out * 100, 110)));
		Digger.GetController()->SetControlRotation(FRotator(0, (Foot.GetUnitAxis(EAxis::Y) * (Out > 0 ? -1 : 1)).Rotation().Yaw, 0));
		Pit.Run(0.2);
	}

	/** Lets somebody who stands at an end go to the other side of its ring. */
	void WalkThrough(FPit& Pit, AKraterDigger& Digger, const AKraterGate& Gate, int32 End)
	{
		const FTransform Foot = Gate.GetEnd(End);
		FVector To = Foot.InverseTransformPosition(Digger.GetActorLocation());
		To.Y *= -1;
		Digger.SetActorLocation(Foot.TransformPosition(To));
		Pit.Run(0.2);
	}

	bool IsAt(const AKraterDigger& Digger, const AKraterGate& Gate, int32 End) { return FVector::Dist2D(Digger.GetActorLocation(), Gate.GetEnd(End).GetLocation()) < 250; }

	/** Whether a body fits here, with its feet on this place. */
	bool HasRoom(const FKraterField& Field, const FVector& Feet)
	{
		return Field.Sample(Feet + FVector(0, 0, 0.6)) < 0 && Field.Sample(Feet + FVector(0, 0, 1.6)) < 0;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGateChargeTest, "Krater.Gate.TwoOpeningsAreReadyAndFillUpOneAfterTheOther", KraterTest::Kind)
bool FKraterGateChargeTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterGateWork Gate;
	Gate.Stored = Tune.GateStore;
	double Now = 100;
	TestFalse(TEXT("shut"), Gate.IsOpen(Now));
	TestTrue(TEXT("down it goes"), Gate.Open(Now, Tune));
	TestTrue(TEXT("open"), Gate.IsOpen(Now) && Gate.IsOpen(Now + Tune.GateOpen - 0.1));
	TestFalse(TEXT("an open one costs nothing more"), Gate.Open(Now + 1, Tune));
	TestEqual(TEXT("one is left"), Gate.Stored, Tune.GateStore - 1.0);
	Now += Tune.GateOpen + 0.1;
	TestFalse(TEXT("shut again"), Gate.IsOpen(Now));
	TestEqual(TEXT("ready at once"), Gate.GetWait(1, Tune), 0.0);
	TestTrue(TEXT("and up again"), Gate.Open(Now, Tune));

	Now += Tune.GateOpen + 0.1;
	TestFalse(TEXT("then there is none"), Gate.Open(Now, Tune));
	TestFalse(TEXT("so it stays shut"), Gate.IsOpen(Now));
	TestEqual(TEXT("nothing is owed"), Gate.Stored, 0.0);
	TestTrue(TEXT("the wait"), FMath::IsNearlyEqual(Gate.GetWait(1, Tune), double(Tune.GateSeconds), 0.01));
	Gate.Fill(Tune.GateSeconds / 3, 1, Tune);
	TestTrue(TEXT("two thirds of it are left"), FMath::IsNearlyEqual(Gate.GetWait(1, Tune), Tune.GateSeconds * 2 / 3.0, 0.01));
	Gate.Fill(Tune.GateSeconds * 0.7, 1, Tune);
	TestTrue(TEXT("one is ready before the other"), Gate.GetWait(1, Tune) == 0 && Gate.Stored < 1.5);
	Gate.Fill(1000, 1, Tune);
	TestEqual(TEXT("no more than it stores"), Gate.Stored, double(Tune.GateStore));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGateLevelTest, "Krater.Gate.EachLevelFillsItFasterAndThePricesAreThePlan", KraterTest::Kind)
bool FKraterGateLevelTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const int32 Seconds[] = { 45, 31, 21, 15, 10, 7 }, Prices[] = { 8000, 24000, 72000, 216000, 648000 };
	TestEqual(TEXT("levels"), FKraterUpgrades::Top(EKraterUpgrade::Gate, Tune), int32(UE_ARRAY_COUNT(Seconds)));
	for (int32 Level = 1; Level <= UE_ARRAY_COUNT(Seconds); Level++)
	{
		const double Takes = FKraterGateWork::GetSeconds(Level, Tune);
		TestTrue(FString::Printf(TEXT("level %d: %.1f s"), Level, Takes), FMath::IsNearlyEqual(Takes, double(Seconds[Level - 1]), 0.6));
		TestTrue(TEXT("as many a minute as the shop says"), FMath::IsNearlyEqual(FKraterUpgrades::Give(EKraterUpgrade::Gate, Level, Tune), 60 / Takes, 0.001));
	}
	for (int32 Level = 1; Level <= UE_ARRAY_COUNT(Prices); Level++)
	{
		TestEqual(TEXT("its price"), FKraterUpgrades::Price(EKraterUpgrade::Gate, Level, Tune).Get(0), double(Prices[Level - 1]));
	}
	TestTrue(TEXT("sold with the machines"), FKraterUpgrades::IsForMachine(EKraterUpgrade::Gate) && !FKraterUpgrades::IsForMachine(EKraterUpgrade::Tank) && !FKraterUpgrades::IsForMachine(EKraterUpgrade::Charger));

	FKraterStock Stock;
	double Money = 40000;
	TestTrue(TEXT("its lock and itself for 40 000"), Stock.Buy(EKraterMachine::Gate, Money, Tune) && Stock.Buy(EKraterMachine::Gate, Money, Tune) && Money == 0);
	TestFalse(TEXT("there is only one"), Stock.Price(EKraterMachine::Gate, Tune).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGateCrossTest, "Krater.Gate.OnlyTheWayThroughTheRingCounts", KraterTest::Kind)
bool FKraterGateCrossTest::RunTest(const FString& Parameters)
{
	const auto Crosses = [](FVector Was, FVector Is) { return FKraterGateWork::Crosses(Was, Is); };
	TestTrue(TEXT("in from the front"), Crosses(FVector(0, 0.2, 1), FVector(0, -0.1, 1)));
	TestTrue(TEXT("in from behind"), Crosses(FVector(0.3, -0.2, 1), FVector(0.2, 0.1, 1)));
	TestTrue(TEXT("a friend's jump from far on one side to the other"), Crosses(FVector(-1.5, 1.5, 1), FVector(1.5, -1.5, 1)));
	TestFalse(TEXT("not only up to it"), Crosses(FVector(0, 1, 1), FVector(0, 0.01, 1)));
	TestFalse(TEXT("nor beside it"), Crosses(FVector(1.4, 0.2, 1), FVector(1.4, -0.2, 1)));
	TestFalse(TEXT("nor over it"), Crosses(FVector(0, 0.2, 3), FVector(0, -0.2, 3)));
	TestFalse(TEXT("nor around it, though both ends are in line with it"), Crosses(FVector(0.5, 2, 1), FVector(3.5, -2, 1)));
	TestFalse(TEXT("nor by standing still"), Crosses(FVector(0, 0, 1), FVector(0, 0, 1)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGatePlaceTest, "Krater.Gate.ItStandsDeepWithRoomForItsRingAndLooksAtTheBuilder", KraterTest::Kind)
bool FKraterGatePlaceTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterField Field = KraterTest::MakeGround();
	const auto Floor = [&Field](double X, double Y, double Below) { return FVector(X, Y, Field.TopAt(X, Y, Below)); };
	const auto Place = [&](const FVector& Aim, const FVector& Player, const FKraterSite& Site = FKraterSite()) { return Site.PlaceGate(Field, Aim, Player, Tune); };
	TestNotNull(TEXT("not on the crater floor"), Place(Floor(0, 0, 1), Floor(4, 0, 1)).Problem);

	HollowRoom(Field, FBox(FVector(-3, -3, -8), FVector(3, 3, -4))); // a hall under the ground
	const FVector Middle = Floor(0, 0, -5), Player = Floor(2.4, 0, -5);
	const FKraterPlan Plan = Place(Middle, Player);
	AddInfo(FString::Printf(TEXT("the floor of the hall is at %.2f m"), Middle.Z));
	TestNull(TEXT("in a hall"), Plan.Problem);
	TestTrue(TEXT("on its floor"), FMath::Abs(Plan.Stand.Foot.Z - Middle.Z) < 0.4);
	TestTrue(TEXT("upright"), Plan.Stand.Lean.IsNearlyZero());
	TestTrue(TEXT("it looks at who builds it"), FMath::Abs(FMath::FindDeltaAngleDegrees(Plan.Stand.Face, 0.0)) < 1);
	TestNotNull(TEXT("not on them"), Place(Middle, Middle + FVector(0.8, 0, 0)).Problem);

	const FKraterSite Shaker({ { Middle + FVector(0, 1.8, 0) } }), Bore({ {}, { Middle + FVector(0, 2.6, 0) } }), Bucket({ {}, {}, { FVector2D(0, 1.5) } });
	TestNotNull(TEXT("not in a shaker"), Place(Middle, Player, Shaker).Problem);
	TestNotNull(TEXT("nor in a drill's arm"), Place(Middle, Player, Bore).Problem);
	TestNotNull(TEXT("nor under a bucket"), Place(Middle, Player, Bucket).Problem);
	const FKraterSite Taken({ {}, {}, {}, { Middle } });
	TestNotNull(TEXT("and none of them in it: a shaker"), Taken.PlaceShaker(Field, Middle + FVector(0, 1.6, 0), Player).Problem);
	TestNotNull(TEXT("a drill"), Taken.PlaceBore(Field, Middle + FVector(0, 1.8, 0), Player).Problem);
	TestNotNull(TEXT("a bucket"), Taken.BucketProblem(FVector2D(0, 1.5)));
	TestNull(TEXT("far away one can"), Taken.BucketProblem(FVector2D(8, 8)));

	// A tunnel that is high enough and too narrow for the ring, and one as wide as the ring that ends right behind it
	HollowRoom(Field, FBox(FVector(-3, 9.2, -8), FVector(3, 10.8, -4.5)));
	const FKraterPlan Narrow = Place(Floor(0, 10, -5), Floor(2.4, 10, -5));
	TestNotNull(TEXT("its ring would be in the walls"), Narrow.Problem);
	HollowRoom(Field, FBox(FVector(-3, -12, -8), FVector(3, -8, -4.5)));
	TestNull(TEXT("in a wider one there is room"), Place(Floor(0, -10, -5), Floor(2.4, -10, -5)).Problem);
	TestNotNull(TEXT("but nobody gets through it against the wall"), Place(Floor(-2.4, -10, -5), Floor(1, -10, -5)).Problem);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGateOutTest, "Krater.Gate.TheWayOutIsFreeWhateverWasDugAroundIt", KraterTest::Kind)
bool FKraterGateOutTest::RunTest(const FString& Parameters)
{
	const FKraterField Untouched = KraterTest::MakeGround();
	const auto Out = [](const FKraterField& Field, const FVector& Foot, double Face) { return FKraterGateWork::FindWayOut(Field, Foot, Face); };

	FKraterField Hall = Untouched;
	HollowRoom(Hall, FBox(FVector(-3, -3, -8), FVector(3, 3, -4)));
	const FVector Foot(0, 0, Hall.TopAt(0, 0, -5));
	for (const double Face : { 0.0, 90.0, 215.0 })
	{
		const FKraterWayOut Way = Out(Hall, Foot, Face);
		const FVector Ahead = FRotator(0, Face, 0).Vector();
		TestTrue(TEXT("in front of it"), ((Way.Feet - Foot) | Ahead) > 0.8 && FVector::Dist2D(Way.Feet, Foot) < 2);
		TestTrue(TEXT("on the floor, with room"), HasRoom(Hall, Way.Feet) && FMath::Abs(Way.Feet.Z - Hall.TopAt(Way.Feet.X, Way.Feet.Y, -5)) < 0.3);
		TestTrue(TEXT("with their back to it"), FMath::Abs(FMath::FindDeltaAngleDegrees(Way.Face, Face)) < 1);
	}

	FKraterField Behind = Untouched; // it came down in a shaft, whose wall is right in front of it now
	HollowRoom(Behind, FBox(FVector(-3, -1.6, -8), FVector(0.8, 1.6, -4)));
	const FVector Low(0, 0, Behind.TopAt(0, 0, -5));
	const FKraterWayOut Back = Out(Behind, Low, 0);
	TestTrue(TEXT("then behind it"), Back.Feet.X < -0.8 && HasRoom(Behind, Back.Feet));
	TestTrue(TEXT("looking that way"), FMath::Abs(FMath::FindDeltaAngleDegrees(Back.Face, 180.0)) < 1);

	FKraterField Pit = Untouched; // in front of it the ground goes down for metres
	HollowRoom(Pit, FBox(FVector(-3, -1.6, -8), FVector(0.9, 1.6, -4)));
	HollowRoom(Pit, FBox(FVector(0.9, -1.6, -14), FVector(3, 1.6, -4)));
	TestTrue(TEXT("nobody is dropped down a hole"), Out(Pit, FVector(0, 0, Pit.TopAt(0, 0, -5)), 0).Feet.X < 0);

	FKraterField Shaft = Untouched; // and here there is no room on either side
	HollowRoom(Shaft, FBox(FVector(-0.8, -1.5, -8), FVector(0.8, 1.5, -4)));
	const FVector Within(0, 0, Shaft.TopAt(0, 0, -5));
	const FKraterWayOut Ring = Out(Shaft, Within, 0);
	TestTrue(TEXT("within the ring there is always some"), FVector::Dist2D(Ring.Feet, Within) < 0.5 && Ring.Feet.Z >= Within.Z && HasRoom(Shaft, Ring.Feet));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGatePassTest, "Krater.Gate.WhoWalksThroughAnOpenRingComesOutOfTheOtherWithTheBag", KraterTest::Kind)
bool FKraterGatePassTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterGate& Gate = PutUp(Pit);
	AKraterDigger& Digger = Pit.Join();
	FKraterLoad Bag;
	Bag.Kg = 40;
	Digger.SetBag(Bag);
	PutBefore(Pit, Digger, Gate, AKraterGate::InPit, 1);
	WalkThrough(Pit, Digger, Gate, AKraterGate::InPit);
	TestTrue(TEXT("a shut ring is only a ring"), IsAt(Digger, Gate, AKraterGate::InPit));

	Digger.GetController()->SetControlRotation(FRotator(0, 0, 0)); // they are behind it now
	Pit.Run(0.5);
	Digger.Use();
	TestTrue(TEXT("one press opens it"), Gate.IsOpen());
	Pit.Run(0.5);
	WalkThrough(Pit, Digger, Gate, AKraterGate::InPit);
	TestTrue(TEXT("up in the camp"), IsAt(Digger, Gate, AKraterGate::InCamp));
	const FVector Local = Gate.GetEnd(AKraterGate::InCamp).InverseTransformPosition(Digger.GetActorLocation());
	TestTrue(TEXT("in front of the ring there"), Local.Y > 100 && FMath::Abs(Local.X) < 50 && Local.Z > 80 && Local.Z < 130);
	TestTrue(TEXT("looking away from it"), (Digger.GetControlRotation().Vector() | Gate.GetEnd(AKraterGate::InCamp).GetUnitAxis(EAxis::Y)) > 0.9);
	TestEqual(TEXT("with the bag"), Digger.GetBag().Kg, 40.0);
	Pit.Run(0.5);
	TestTrue(TEXT("and stays there"), IsAt(Digger, Gate, AKraterGate::InCamp));

	PutBefore(Pit, Digger, Gate, AKraterGate::InCamp, 1);
	WalkThrough(Pit, Digger, Gate, AKraterGate::InCamp);
	TestTrue(TEXT("back on the same opening"), IsAt(Digger, Gate, AKraterGate::InPit) && Pit.Crew().Gate.Stored > 0.9 && Pit.Crew().Gate.Stored < 1.5);
	const FKraterWayOut Out = FKraterGateWork::FindWayOut(Pit.Ground().GetField(), Gate.GetStand().Foot, Gate.GetStand().Face);
	TestTrue(TEXT("where there is room"), FVector::Dist(Digger.GetActorLocation() / 100, Out.Feet + FVector(0, 0, 0.88)) < 0.2);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGateShutTest, "Krater.Gate.ItShutsByItselfAndSaysWhenItIsReadyAgain", KraterTest::Kind)
bool FKraterGateShutTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	AKraterGate& Gate = PutUp(Pit);
	AKraterDigger& Digger = Pit.Join();
	PutBefore(Pit, Digger, Gate, AKraterGate::InPit, 1);
	Digger.Use();
	Pit.Run(Tune.GateOpen + 0.5);
	TestFalse(TEXT("shut"), Gate.IsOpen());
	WalkThrough(Pit, Digger, Gate, AKraterGate::InPit);
	TestTrue(TEXT("then nobody passes"), IsAt(Digger, Gate, AKraterGate::InPit));
	PutBefore(Pit, Digger, Gate, AKraterGate::InPit, 1);
	Digger.Use();
	TestTrue(TEXT("the second opening"), Gate.IsOpen());
	Pit.Run(Tune.GateOpen + 0.5);
	Digger.Use();
	TestFalse(TEXT("there is no third"), Gate.IsOpen());
	const int32 Wait = FMath::CeilToInt32(Gate.GetWait());
	TestTrue(FString::Printf(TEXT("%d s to wait"), Wait), Wait > Tune.GateSeconds - 2 * Tune.GateOpen - 4 && Wait < Tune.GateSeconds - 2 * Tune.GateOpen + 1);
	TestTrue(TEXT("the player reads how long: ") + Digger.GetNotice(), Digger.GetNotice().Contains(FString::FromInt(Wait)));
	Pit.Run(Wait + 1);
	Digger.Use();
	TestTrue(TEXT("then it opens"), Gate.IsOpen());
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGateMoveTest, "Krater.Gate.TakingItDownKeepsWhatItHasStoredAndClearsTheCamp", KraterTest::Kind)
bool FKraterGateMoveTest::RunTest(const FString& Parameters)
{
	const auto IsBlocked = [](const FPit& Pit) // the ring's foot in the camp, from its side
	{
		FHitResult Hit;
		return Pit.GetTestWorld()->LineTraceSingleByChannel(Hit, FVector(-610, -2905, 160), FVector(-610, -2905, 8), ECC_Visibility) && Cast<AKraterGate>(Hit.GetActor());
	};
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	TestFalse(TEXT("nothing in the camp before"), IsBlocked(Pit));
	AKraterGate& Gate = PutUp(Pit);
	Pit.Run(0.2);
	TestTrue(TEXT("its other end stands there"), IsBlocked(Pit));
	Pit.Crew().Gate.Stored = 0.3;
	PutBefore(Pit, Digger, Gate, AKraterGate::InCamp, 1);
	Digger.TakeDown();
	TestTrue(TEXT("taken down from the camp's end"), Pit.Crew().Gates.IsEmpty() && Pit.Crew().Stock.Held[EKraterMachine::Gate] == 1);
	const double Left = Pit.Crew().Gate.Stored;
	Pit.Run(20);
	TestFalse(TEXT("both ends are gone"), IsBlocked(Pit));
	TestTrue(TEXT("it fills only while it stands"), Pit.Crew().Gate.Stored == Left && Left < 0.4);
	PutUp(Pit);
	Pit.Run(5);
	TestTrue(TEXT("put up again it goes on from there"), Pit.Crew().Gate.Stored > Left && Pit.Crew().Gate.Stored < Left + 0.2);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGateKeyTest, "Krater.Gate.TheKeyIsForWhatThePlayerLooksAt", KraterTest::Kind)
bool FKraterGateKeyTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterGate& Gate = PutUp(Pit);
	AKraterDigger& Digger = Pit.Join();
	FKraterFuel Fuel;
	Fuel.Full = 0.5f;
	Digger.SetFuel(Fuel);
	PutBefore(Pit, Digger, Gate, AKraterGate::InCamp, 1.5);
	Digger.GetController()->SetControlRotation(FRotator(0, Gate.GetEnd(AKraterGate::InCamp).GetUnitAxis(EAxis::Y).Rotation().Yaw, 0)); // as they come out
	Pit.Run(0.5);
	Digger.Use();
	TestTrue(TEXT("the first press at home is for the pump"), Digger.IsFilling(EKraterStation::Fuel) && !Gate.IsOpen());
	Digger.GetController()->SetControlRotation(FRotator(0, Gate.GetEnd(AKraterGate::InCamp).GetUnitAxis(EAxis::Y).Rotation().Yaw + 180, 0));
	Pit.Run(0.5);
	Digger.Use();
	TestTrue(TEXT("with the eyes on the ring it is for the gate"), Gate.IsOpen());
	WalkThrough(Pit, Digger, Gate, AKraterGate::InCamp);
	TestTrue(TEXT("nobody takes the hose along"), IsAt(Digger, Gate, AKraterGate::InPit) && !Digger.IsFilling(EKraterStation::Fuel));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGateVolumeTest, "Krater.Gate.PassingLeavesTheGameAsLoudAsThePlayerSetIt", KraterTest::Kind)
bool FKraterGateVolumeTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	Digger.SetVolume(0.25f, false);
	Digger.Dazzle();
	APlayerCameraManager& Eyes = *CastChecked<APlayerController>(Digger.GetController())->PlayerCameraManager;
	Eyes.StopCameraFade(); // the flash is over: the engine does this by itself for a player with a screen
	if (FAudioDevice* Device = Pit.GetTestWorld()->GetAudioDeviceRaw()) // there is none with -nosound
	{
		float Loud = -1;
		FAudioThread::RunCommandOnAudioThread([Device, &Loud] { Loud = Device->GetTransientPrimaryVolume(); });
		FAudioCommandFence Fence;
		Fence.BeginFence();
		Fence.Wait();
		TestEqual(TEXT("as loud as before"), Loud, 0.25f);
		Device->SetTransientPrimaryVolume(1);
	}
	else
	{
		TestTrue(TEXT("the engine leaves the volume to the game"), Eyes.OnAudioFadeChangeEvent.IsBound());
	}
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGateChosenTest, "Krater.Gate.TheFirstClickBuildsItsRingOnTheSurfaceAndTheSecondTheOther", KraterTest::Kind)
bool FKraterGateChosenTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	FKraterSite Site;
	const auto Problem = [&Site](const FVector& Aim, const FVector& Player) { return FString(Site.PlaceCamp(Aim, Player).Problem); };
	const FVector Player(-1, -40, 1);
	TestTrue(TEXT("among the shops"), Problem(FVector(1, -37.5, 0), Player).IsEmpty());
	TestTrue(TEXT("and on every other side of the pit"), Problem(FVector(3, 38, 0), FVector(3, 42, 1)).IsEmpty() && Problem(FVector(-40, 5, 0), FVector(-44, 5, 1)).IsEmpty() && Problem(FVector(40, -20, 0), FVector(44, -20, 1)).IsEmpty());
	TestTrue(TEXT("not in the pit"), !Problem(FVector(3, 0, 0), Player).IsEmpty());
	TestTrue(TEXT("nor over the belts"), !Problem(FVector(12, -31, 0), Player).IsEmpty());
	TestTrue(TEXT("nor where the crater rises"), !Problem(FVector(0, -53.5, 0), Player).IsEmpty());
	TestTrue(TEXT("nor on oneself"), Problem(FVector(-1, -39.5, 0), Player).Contains(TEXT("geri çekil")));
	TestTrue(TEXT("nor from down in the pit"), Problem(FVector(1, -37.5, 0), FVector(0, -20, -5)).Contains(TEXT("yukarı çık")));
	const FKraterPlan Edge = Site.PlaceCamp(FVector(-5, -29.4, 0), FVector(0, -23, 1));
	TestTrue(TEXT("between the pit and the belts it looks along the edge"), !Edge.Problem && Edge.Stand.Face == 0);
	TestTrue(TEXT("where it always was there is room"), !Digger.GetCampProblem(FVector(-6.1, -29.05, -8)));
	Site.Yard.Add(FVector(-40, 5, 0));
	TestTrue(TEXT("no nest is built onto it"), Site.PlaceNest(FVector(-40, 8, 0), FVector(-40, 20, 1)).Problem && !Site.PlaceNest(FVector(-40, 14, 0), FVector(-40, 24, 1)).Problem);
	TestTrue(TEXT("not before the bench, the shops and the altar"), Digger.GetCampProblem(FVector(6, -33, 90)) && Digger.GetCampProblem(FVector(-6.4, -33, 90)) && Digger.GetCampProblem(FVector(12.6, -36.5, 90)) && Digger.GetCampProblem(FVector(-12.6, -37, 90)));
	TestTrue(TEXT("nor in the furnace"), Digger.GetCampProblem(FVector(0, -32.4, 90)) != nullptr);

	const FVector Camp(-7, -40.5, 180);
	TestNull(TEXT("this place is free"), Digger.GetCampProblem(Camp));
	Pit.Crew().Stock.Held[EKraterMachine::Gate] = 1;
	Pit.Ground().Dig({ FVector(0, 4, 0), 4, EKraterLayer::VoidGlass });
	Pit.Ground().Dig({ FVector(0, 4, -2), 4, EKraterLayer::VoidGlass });
	Digger.SetActorLocation(FVector(0, 100, -150));
	Pit.Run(0.2);
	const FVector Eye = Digger.GetPawnViewLocation(), Way = (FVector(0, 450, -600) - Eye).GetSafeNormal();
	Digger.ServerBuild(EKraterMachine::Gate, 0, Eye, Way);
	TestTrue(TEXT("the first ring is none for the pit"), Pit.Crew().Gates.IsEmpty() && Pit.Crew().Stock.Held[EKraterMachine::Gate] == 1);
	const auto Surface = [&] // from three metres before the place, so that it looks along Camp
	{
		Digger.SetActorLocation(FVector(Camp.X * 100 - 300, Camp.Y * 100, 110));
		Pit.Run(0.2);
		const FVector From = Digger.GetPawnViewLocation();
		Digger.ServerBuild(EKraterMachine::Gate, 0, From, (FVector(Camp.X, Camp.Y, 0) * 100 - From).GetSafeNormal());
		return Pit.Crew().GetHalfGate();
	};
	AKraterGate* Half = Surface();
	if (!TestNotNull(FString::Printf(TEXT("it stands at once: %s"), *Digger.GetNotice()), Half))
	{
		return false;
	}
	Pit.Run(0.3);
	TestTrue(TEXT("where the click was, and the other ring is still to come"), FVector::Dist2D(Half->GetEnd(AKraterGate::InCamp).GetLocation(), FVector(-700, -4050, 0)) < 5 && Pit.Crew().Stock.Held[EKraterMachine::Gate] == 1);
	PutBefore(Pit, Digger, *Half, AKraterGate::InCamp, 1);
	Digger.Use();
	TestTrue(TEXT("alone it does not open"), !Half->IsOpen() && !Half->Open());
	{
		FPit Reloaded;
		AKraterGate& Same = *Reloaded.GetTestWorld()->SpawnActor<AKraterGate>();
		FKraterSave().Give(FKraterCopy(*Half).Write(), Same);
		TestTrue(TEXT("a save knows that it is alone"), Same.IsHalf());
	}
	Digger.TakeDown();
	TestTrue(TEXT("taken down, there is still one gate"), Pit.Crew().Gates.IsEmpty() && Pit.Crew().Stock.Held[EKraterMachine::Gate] == 1);
	Surface();
	Digger.SetActorLocation(FVector(0, 100, -150));
	Pit.Run(0.2);
	Digger.ServerBuild(EKraterMachine::Gate, 0, Eye, Way);
	TestTrue(TEXT("now it is whole"), !Pit.Crew().GetHalfGate() && Pit.Crew().Stock.Held[EKraterMachine::Gate] == 0);
	if (!TestTrue(FString::Printf(TEXT("it is built: %s"), *Digger.GetNotice()), Pit.Crew().Gates.Num() == 1))
	{
		return false;
	}
	AKraterGate& Gate = *Pit.Crew().Gates[0];
	Pit.Run(0.3);
	TestTrue(TEXT("its end is there"), Gate.GetEnd(AKraterGate::InCamp).GetLocation().Equals(FVector(-700, -4050, 0), 5));
	Digger.ServerOpen(&Gate);
	Pit.Crew().Gate.Open(Pit.Crew().GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>());
	PutBefore(Pit, Digger, Gate, AKraterGate::InPit, 1);
	WalkThrough(Pit, Digger, Gate, AKraterGate::InPit);
	TestTrue(FString::Printf(TEXT("and one comes out before it: %s"), *Digger.GetActorLocation().ToString()), FVector::Dist2D(Digger.GetActorLocation(), FVector(-850, -4050, 0)) < 12);

	FPit Later;
	FKraterRecord Kept = FKraterCopy(Gate).Write();
	AKraterGate& Same = *Later.GetTestWorld()->SpawnActor<AKraterGate>();
	FKraterSave().Give(Kept, Same);
	TestTrue(TEXT("a save keeps it"), Same.GetCamp().Equals(Gate.GetCamp(), 0.01) && !Same.IsHalf());
	for (auto It = Kept.Fields.CreateIterator(); It; ++It)
	{
		if (It.Key().StartsWith(TEXT("Camp ")) || It.Key().StartsWith(TEXT("bHalf ")))
		{
			It.RemoveCurrent();
		}
	}
	AKraterGate& Old = *Later.GetTestWorld()->SpawnActor<AKraterGate>();
	FKraterSave().Give(Kept, Old);
	Old.Start(Old.GetStand());
	TestTrue(TEXT("one from before has it beside the pump"), !Old.IsHalf() && Old.GetEnd(AKraterGate::InCamp).GetLocation().Equals(FVector(-610, -2905, 0), 1));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterGateCampTest, "Krater.Gate.ItsEndInTheCampStandsClearOfEverythingThere", KraterTest::Kind)
bool FKraterGateCampTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterGate& Gate = PutUp(Pit);
	Pit.Run(0.2);
	const FTransform Foot = Gate.GetEnd(AKraterGate::InCamp);
	const auto IsFree = [&](const FVector& At, const FVector& Half)
	{
		FCollisionQueryParams Without;
		Without.AddIgnoredActor(&Gate);
		Without.AddIgnoredActor(&Pit.Ground());
		return !Pit.GetTestWorld()->OverlapBlockingTestByChannel(Foot.TransformPosition(At), Foot.GetRotation(), ECC_Pawn, FCollisionShape::MakeBox(Half), Without);
	};
	TestTrue(TEXT("nothing stands in it"), IsFree(FVector(0, 0, 140), FVector(125, 50, 110)));
	TestTrue(TEXT("nor in front of it"), IsFree(FVector(0, 150, 110), FVector(60, 80, 90)));
	TestTrue(TEXT("nor behind it"), IsFree(FVector(0, -110, 110), FVector(50, 50, 90)));
	const double Ground = Pit.Ground().GetField().TopAt(Foot.GetLocation().X / 100, Foot.GetLocation().Y / 100, 1);
	TestTrue(FString::Printf(TEXT("on the ground, which is at %.2f m"), Ground), FMath::Abs(Foot.GetLocation().Z / 100 - Ground) < 0.1);
	Pit.ForwardErrorMessages(this);
	return true;
}

#endif
