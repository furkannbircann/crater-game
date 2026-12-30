#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterNestWork.h"
#include "KraterNest.h"
#include "KraterSite.h"
#include "KraterStock.h"
#include "KraterUpgrades.h"
#include "Algo/AnyOf.h"

using KraterTest::FPit;

// The drones' nest: docs/superpowers/specs/2026-12-26-nest-design.md
namespace
{
	/** A nest without a game around it: machines that are only a load, and a furnace that only counts. */
	struct FYard
	{
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		FKraterDronePower Power;
		FKraterNestWork Nest;
		FKraterNestWork::FPlaces Places;
		TArray<FKraterLoad> Loads;
		TArray<FKraterDroneSource> Sources;
		double Now = 100, Burnt = 0;
		int32 Sales = 0;

		explicit FYard(int32 Level)
		{
			Power = FKraterDronePower::At(Level, Tune);
			for (int32 N = 0; N < FKraterNestWork::Most; N++)
			{
				Places.Pads[N] = FVector(N * 1.5, 34, 1.5);
				Places.Fire[N] = FVector(0, -31.4, 0) + FKraterNestWork::GetFire(0, N);
			}
			Loads.Reserve(8);
			Nest.Start(Places);
		}
		/** One more machine, on the ground or down in the pit. */
		void Add(const FVector& Foot, double Kg, double Cap)
		{
			FKraterLoad& Load = Loads.AddDefaulted_GetRef();
			Load.Kg = Load.Value = Kg;
			Sources.Add({ .Id = 10 + Sources.Num(), .Hover = Foot + FVector(0, 0, FKraterNestWork::Height), .Mark = Foot + FVector(0, 0, 1.7), .Load = &Load, .Cap = Cap });
		}
		void Run(double Seconds, double Step = 0.1)
		{
			for (const double End = Now + Seconds; Now < End - Step / 2;)
			{
				Now += Step;
				for (FKraterDroneSource& Source : Sources)
				{
					Source.bTaken = Algo::AnyOf(Nest.Drones, [&](const FKraterDrone& Drone) { return Drone.IsBusyAt(Source.Id); });
				}
				Nest.Run(Now, Power, Places, Sources, [this](const FKraterLoad& Load) { Burnt += Load.Kg; Sales++; }, Tune);
			}
		}
		/** Runs until a drone does this. False when it does not in two minutes. */
		bool RunUntil(int32 Drone, uint8 State)
		{
			for (int32 N = 0; N < 1200 && Nest.Drones[Drone].State != State; N++)
			{
				Run(0.1);
			}
			return Nest.Drones[Drone].State == State;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestLevelTest, "Krater.Nest.EachLevelCarriesMoreAndThePricesAreThePlan", KraterTest::Kind)
bool FKraterNestLevelTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const int32 Counts[] = { 1, 1, 2, 2, 3, 3 }, Kilos[] = { 160, 192, 230, 276, 332, 398 }, Prices[] = { 20000, 50000, 125000, 312500, 781250 };
	const double Speeds[] = { 9, 9.9, 10.9, 12, 13.2, 14.5 };
	TestEqual(TEXT("levels"), FKraterUpgrades::Top(EKraterUpgrade::Nest, Tune), int32(UE_ARRAY_COUNT(Counts)));
	for (int32 Level = 1; Level <= UE_ARRAY_COUNT(Counts); Level++)
	{
		const FKraterDronePower Power = FKraterDronePower::At(Level, Tune);
		TestEqual(TEXT("drones"), Power.Count, Counts[Level - 1]);
		TestTrue(FString::Printf(TEXT("level %d: %.0f kg"), Level, Power.Cap), FMath::IsNearlyEqual(Power.Cap, double(Kilos[Level - 1]), 0.6));
		TestTrue(FString::Printf(TEXT("level %d: %.1f m/s"), Level, Power.Speed), FMath::IsNearlyEqual(Power.Speed, Speeds[Level - 1], 0.06));
		TestTrue(TEXT("no more than a nest has room for"), Power.Count <= FKraterNestWork::Most);
	}
	for (int32 Level = 1; Level <= UE_ARRAY_COUNT(Prices); Level++)
	{
		TestEqual(TEXT("its price"), FKraterUpgrades::Price(EKraterUpgrade::Nest, Level, Tune).Get(0), double(Prices[Level - 1]));
	}
	TestTrue(TEXT("sold with the machines"), FKraterUpgrades::IsForMachine(EKraterUpgrade::Nest));

	FKraterStock Stock;
	double Money = 30000 + 35000 + 175000 + 875000;
	for (int32 N = 0; N < 4; N++)
	{
		TestTrue(TEXT("its lock, and three of it"), Stock.Buy(EKraterMachine::Nest, Money, Tune));
	}
	TestEqual(TEXT("paid to the last coin"), Money, 0.0);
	TestFalse(TEXT("there are no more"), Stock.Price(EKraterMachine::Nest, Tune).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestFlightTest, "Krater.Nest.ADroneGoesUpAcrossAndStraightDown", KraterTest::Kind)
bool FKraterNestFlightTest::RunTest(const FString& Parameters)
{
	constexpr double Pace = 12, Step = 0.02;
	const FKraterFlight Ways[] = {
		{ FVector(3, 38, 1.5), FVector(-8, 4, -30), 9 }, // from the nest down into the pit
		{ FVector(-8, 4, -30), FVector(0, -28, 4.6), 9.9 }, // and up to the furnace
		{ FVector(0, 0, -20), FVector(4, 0, -22), 9 }, // to a neighbour
		{ FVector(5, 5, -20), FVector(5, 5, -26), 9 } }; // after a machine that has come down with its ground
	for (const FKraterFlight& Way : Ways)
	{
		const double Seconds = Way.GetSeconds(Pace);
		TestTrue(TEXT("it begins at one end"), Way.At(0, Pace).Equals(Way.From, 0.001) && Way.At(-5, Pace).Equals(Way.From, 0.001));
		TestTrue(TEXT("and ends at the other"), Way.At(Seconds, Pace).Equals(Way.To, 0.001) && Way.At(Seconds + 100, Pace).Equals(Way.To, 0.001));
		const bool bHigh = FVector::Dist2D(Way.From, Way.To) > 1;
		double Fastest = 0, Highest = -100, Aside = 0, Turn = 0;
		FVector Was = Way.From, Did = FVector::ZeroVector;
		for (double Time = Step; Time < Seconds; Time += Step)
		{
			const FVector Is = Way.At(Time, Pace), Went = Is - Was;
			Fastest = FMath::Max(Fastest, Went.Size() / Step);
			Highest = FMath::Max(Highest, Is.Z);
			Turn = FMath::Max(Turn, (Went - Did).Size() / Step);
			const FVector& End = FVector::Dist2D(Is, Way.From) < FVector::Dist2D(Is, Way.To) ? Way.From : Way.To;
			if (Is.Z < 5)
			{
				Aside = FMath::Max(Aside, FVector::Dist2D(Is, End));
			}
			Was = Is;
			Did = Went;
		}
		AddInfo(FString::Printf(TEXT("%.0f m in %.1f s, at most %.1f m/s and %.1f m high"), Way.GetLength(), Seconds, Fastest, Highest));
		TestTrue(FString::Printf(TEXT("never faster than its pace: %.2f"), Fastest), Fastest < Pace + 0.05);
		TestTrue(TEXT("it gets up to it, on a long way"), Way.GetLength() < 20 || Fastest > Pace - 0.05);
		TestTrue(FString::Printf(TEXT("no jerks: %.2f m/s from one moment to the next"), Turn), Turn < 2.5);
		TestTrue(FString::Printf(TEXT("as high as it should: %.2f"), Highest), bHigh ? FMath::IsNearlyEqual(Highest, Way.Cruise, 0.01) : Highest <= Way.From.Z);
		TestTrue(FString::Printf(TEXT("where a shaft can be it goes straight up or down: %.3f m aside"), Aside), Aside < 0.001);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestTripTest, "Krater.Nest.ALoadComesFromADrillToTheFurnaceAndNothingIsLost", KraterTest::Kind)
bool FKraterNestTripTest::RunTest(const FString& Parameters)
{
	for (const double Step : { 0.02, 0.1, 40.0 }) // however slow the game runs
	{
		FYard Yard(1);
		Yard.Add(FVector(0, 0, -20), 200, 200);
		Yard.Run(200, Step);
		TestTrue(FString::Printf(TEXT("all that was in it is sold: %.1f kg"), Yard.Burnt), FMath::IsNearlyEqual(Yard.Burnt, 160.0, 0.001) && FMath::IsNearlyEqual(Yard.Loads[0].Kg, 40.0, 0.001));
		TestEqual(TEXT("in one go"), Yard.Sales, 1);
		TestEqual(TEXT("what is left is not worth the way: it rests"), Yard.Nest.Drones[0].State, uint8(FKraterDrone::Rests));
		TestTrue(TEXT("on its pad"), Yard.Nest.At(0, Yard.Now, Yard.Tune).Equals(Yard.Places.Pads[0], 0.001));
	}

	FYard Yard(1);
	Yard.Add(FVector(0, 0, -20), 1000, 1000);
	TestTrue(TEXT("it sets off"), Yard.RunUntil(0, FKraterDrone::Fetches));
	const double Began = Yard.Now;
	TestTrue(TEXT("it takes the load over the drill"), Yard.RunUntil(0, FKraterDrone::Takes) && FMath::IsNearlyEqual(Yard.Nest.Drones[0].Load.Kg, 160.0, 0.001) && Yard.Nest.At(0, Yard.Now, Yard.Tune).Equals(Yard.Sources[0].Hover, 0.001));
	TestTrue(TEXT("its light reaches to where the load comes out"), Yard.Nest.Drones[0].Mark.Equals(Yard.Sources[0].Mark));
	TestTrue(TEXT("it brings it"), Yard.RunUntil(0, FKraterDrone::Brings) && Yard.Burnt == 0);
	TestTrue(TEXT("and is paid when it begins to pour"), Yard.RunUntil(0, FKraterDrone::Pours) && FMath::IsNearlyEqual(Yard.Burnt, 160.0, 0.001) && Yard.Nest.Drones[0].Load.Kg == 0);
	TestTrue(TEXT("then it is off again at once"), Yard.RunUntil(0, FKraterDrone::Fetches) && Yard.Sales == 1);
	Yard.RunUntil(0, FKraterDrone::Pours);
	const double Kilos = Yard.Burnt / (Yard.Now - Began);
	AddInfo(FString::Printf(TEXT("%.1f kg a second from 20 m down, with one drone of level 1"), Kilos));
	TestTrue(TEXT("no better than a hoist of its own days, no worse than a drill's first levels"), Kilos > 5 && Kilos < 12);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestChoiceTest, "Krater.Nest.TheFullestComesFirstAndNoTwoDronesGoToOneMachine", KraterTest::Kind)
bool FKraterNestChoiceTest::RunTest(const FString& Parameters)
{
	FYard Yard(5);
	const double Cap = Yard.Power.Cap;
	TestEqual(TEXT("three drones"), Yard.Power.Count, 3);
	Yard.Add(FVector(0, 0, -10), Cap * 2, Cap * 4);
	Yard.Add(FVector(9, 0, -10), Cap * 3, Cap * 3);
	Yard.Add(FVector(0, 9, -10), 0.45 * Cap, Cap * 4);
	Yard.Add(FVector(9, 9, -10), 30, 50); // a small one holds less than a drone carries
	Yard.Run(1);
	TestEqual(TEXT("the full one first"), Yard.Nest.Drones[0].Source, 11);
	TestEqual(TEXT("then the one that is nearly there"), Yard.Nest.Drones[1].Source, 13);
	TestEqual(TEXT("then the next"), Yard.Nest.Drones[2].Source, 10);
	bool bMet = false;
	for (int32 N = 0; N < 600; N++)
	{
		Yard.Run(0.1);
		for (int32 One = 0; One < 3; One++)
		{
			for (int32 Other = 0; Other < One; Other++)
			{
				const FKraterDrone& Drone = Yard.Nest.Drones[One];
				bMet |= (Drone.State == FKraterDrone::Fetches || Drone.State == FKraterDrone::Takes) && Yard.Nest.Drones[Other].IsBusyAt(Drone.Source);
				bMet |= FVector::Dist(Yard.Nest.At(One, Yard.Now, Yard.Tune), Yard.Nest.At(Other, Yard.Now, Yard.Tune)) < 0.8;
			}
		}
	}
	TestFalse(TEXT("they never meet"), bMet);
	TestTrue(TEXT("not half a load: nobody comes for it"), FMath::IsNearlyEqual(Yard.Loads[2].Kg, 0.45 * Cap, 0.001));
	TestEqual(TEXT("the others are empty"), Yard.Loads[0].Kg + Yard.Loads[1].Kg + Yard.Loads[3].Kg, 0.0);

	Yard.Sources[2].bStopped = true;
	Yard.Run(60);
	TestEqual(TEXT("the rest of one that has stopped is fetched all the same"), Yard.Loads[2].Kg, 0.0);
	TestTrue(FString::Printf(TEXT("all of it is sold: %.1f"), Yard.Burnt), FMath::IsNearlyEqual(Yard.Burnt, Cap * 5.45 + 30, 0.01));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestGoneTest, "Krater.Nest.ADroneFollowsAMachineThatSinksAndGivesUpOneThatIsGone", KraterTest::Kind)
bool FKraterNestGoneTest::RunTest(const FString& Parameters)
{
	FYard Yard(1);
	Yard.Add(FVector(4, 4, -20), 200, 200);
	Yard.RunUntil(0, FKraterDrone::Fetches);
	Yard.Sources[0].Hover.Z -= 5;
	Yard.Sources[0].Mark.Z -= 5;
	TestTrue(TEXT("it goes down after it"), Yard.RunUntil(0, FKraterDrone::Takes) && Yard.Nest.At(0, Yard.Now, Yard.Tune).Equals(Yard.Sources[0].Hover, 0.001));

	FYard Other(1);
	Other.Add(FVector(4, 4, -20), 200, 200);
	Other.RunUntil(0, FKraterDrone::Fetches);
	Other.Sources.Empty();
	TestTrue(TEXT("nothing is there: it turns round"), Other.RunUntil(0, FKraterDrone::Returns) && Other.Nest.Drones[0].Load.Kg == 0);
	TestTrue(TEXT("and lands"), Other.RunUntil(0, FKraterDrone::Rests) && Other.Sales == 0);

	FYard Emptied(1);
	Emptied.Add(FVector(4, 4, -20), 200, 200);
	Emptied.RunUntil(0, FKraterDrone::Fetches);
	Emptied.Loads[0] = FKraterLoad();
	TestTrue(TEXT("a player was faster"), Emptied.RunUntil(0, FKraterDrone::Returns) && Emptied.Sales == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestAgainTest, "Krater.Nest.WhatWasInTheAirComesToTheFurnaceAfterANewStart", KraterTest::Kind)
bool FKraterNestAgainTest::RunTest(const FString& Parameters)
{
	FYard Yard(1);
	Yard.Add(FVector(4, 4, -20), 160, 200);
	Yard.RunUntil(0, FKraterDrone::Brings);
	FYard Next(1); // another clock, and only the load is known
	Next.Now = 5;
	Next.Nest.Drones[0].Load = Yard.Nest.Drones[0].Load;
	Next.Nest.Start(Next.Places);
	TestTrue(TEXT("from its pad"), Next.Nest.At(0, 5, Next.Tune).Equals(Next.Places.Pads[0], 0.001));
	Next.Run(0.6);
	TestEqual(TEXT("right to the furnace"), Next.Nest.Drones[0].State, uint8(FKraterDrone::Brings));
	Next.Run(20);
	TestTrue(TEXT("sold"), FMath::IsNearlyEqual(Next.Burnt, 160.0, 0.001) && Next.Sales == 1);

	Yard.Nest.TakeAll();
	TestEqual(TEXT("what is taken out of a nest is out of it"), Yard.Nest.TakeAll().Kg, 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestSkyTest, "Krater.Nest.ADroneComesDownOnlyWhereTheSkyIsOpen", KraterTest::Kind)
bool FKraterNestSkyTest::RunTest(const FString& Parameters)
{
	FKraterField Field = KraterTest::MakeGround();
	const auto Bore = [&](const FVector& Middle, float Radius, double Deep)
	{
		for (double Z = 0; Z > -Deep; Z -= 0.4)
		{
			Field.Dig({ Middle + FVector(0, 0, Z), Radius, EKraterLayer::VoidGlass });
		}
	};
	const auto Floor = [&](double X, double Y, double Below) { return FVector(X, Y, Field.TopAt(X, Y, Below)); };
	TestTrue(TEXT("on the surface"), FKraterNestWork::IsOpen(Field, Floor(10, 10, 1)));
	Bore(FVector(0, 0, 0), 2, 12);
	TestTrue(TEXT("down a drill's own shaft"), FKraterNestWork::IsOpen(Field, Floor(0, 0, 1)));
	Bore(FVector(0, 0, -11), 2, 1);
	for (double X = 0; X < 6; X += 0.5)
	{
		Field.Dig({ FVector(X, 0, -11), 2, EKraterLayer::VoidGlass });
	}
	TestTrue(TEXT("there is a floor under the roof"), Floor(6, 0, -10).Z < -11);
	TestFalse(TEXT("but no sky over it"), FKraterNestWork::IsOpen(Field, Floor(6, 0, -10)));
	Bore(FVector(-12, 0, 0), 0.6f, 8);
	TestFalse(TEXT("nor through a hole that is too narrow for a drone"), FKraterNestWork::IsOpen(Field, Floor(-12, 0, 1)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestSiteTest, "Krater.Nest.ItStandsBehindTheBeltsAndNotInTheCamp", KraterTest::Kind)
bool FKraterNestSiteTest::RunTest(const FString& Parameters)
{
	FKraterSite Site;
	const auto Problem = [&](double X, double Y) { return FString(Site.PlaceNest(FVector(X, Y, 0), FVector(0, 29, 1)).Problem); };
	const FKraterPlan Plan = Site.PlaceNest(FVector(5, 38, 0), FVector(5, 30, 1));
	TestTrue(TEXT("north of the pit"), !Plan.Problem && Plan.Stand.Foot.Equals(FVector(5, 38, 0)));
	TestEqual(TEXT("it looks at the pit"), FMath::RoundToInt32(FRotator::NormalizeAxis(Plan.Stand.Face)), -90);
	TestTrue(TEXT("on the other sides too"), Problem(38, 0).IsEmpty() && Problem(-38, 8).IsEmpty() && Problem(-38, -15).IsEmpty());
	TestTrue(TEXT("but not where the ring to the moon comes up"), Problem(-19, -37).Contains(TEXT("Kampa çok yakın")));
	TestTrue(TEXT("not in the pit"), Problem(5, 5).Contains(TEXT("bandın arkasına")));
	TestTrue(TEXT("nor over the belts"), Problem(5, 32).Contains(TEXT("bandın arkasına")));
	TestTrue(TEXT("nor on the crater's wall"), Problem(5, 57).Contains(TEXT("çukura yaklaş")));
	TestTrue(TEXT("nor among the shops"), Problem(6, -37).Contains(TEXT("Kampa")));
	TestTrue(TEXT("nor on a player"), FString(Site.PlaceNest(FVector(0, 38, 0), FVector(1, 37, 1)).Problem).Contains(TEXT("geri çekil")));
	Site.Nests.Add(FVector(0, 38, 0));
	TestTrue(TEXT("nor on another nest"), Problem(3, 38).Contains(TEXT("yuva")) && Problem(6, 38).IsEmpty());
	return true;
}

/** Where the first drone is and what it does, for the log. */
static FString TellDrone(const AKraterNest& Nest)
{
	const FKraterDrone& Drone = Nest.GetWork().Drones[0];
	return FString::Printf(TEXT("the first drone is at %s, does %d and carries %.0f kg"), *Nest.GetDronePlace(0).ToCompactString(), Drone.State, Drone.Load.Kg);
}

/** Whether a drone of any nest is on its way to a machine, or takes its load. */
static bool HasDrone(const FPit& Pit, const AActor& Machine)
{
	return Pit.Crew().Nests.ContainsByPredicate([&](const AKraterNest* Nest) { return Algo::AnyOf(Nest->GetWork().Drones, [&](const FKraterDrone& Drone) { return Drone.IsBusyAt(Machine.GetUniqueID()); }); });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestWorksTest, "Krater.Nest.ItsDroneSellsWhatADrillHasCutAndLeavesTheOneUnderAHoist", KraterTest::Kind)
bool FKraterNestWorksTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	Pit.BuildOne(EKraterMachine::Hoist);
	Pit.BuildOne(EKraterMachine::Belt);
	Pit.BuildOne(EKraterMachine::Bore); // under its bucket
	AKraterBore& Hoisted = *Pit.Crew().Bores[0];
	AKraterBore& Free = *Pit.Build(Pit.Crew().Bores, FKraterStand::On(Pit.Ground().GetField(), FVector(-9, 6, 1), {}));
	Pit.BuildOne(EKraterMachine::Nest);
	const AKraterNest& Nest = *Pit.Crew().Nests[0];
	TestTrue(TEXT("which of them it sees to"), AKraterNest::SeesTo(Pit.Crew(), Free) && !AKraterNest::SeesTo(Pit.Crew(), Hoisted));
	Hoisted.GetLoad().Kg = Free.GetLoad().Kg = 60;
	Free.GetLoad().Value = 500;
	const FVector Pad = Nest.GetDronePlace(0);
	bool bToHoisted = false, bToFree = false, bTook = false;
	for (int32 N = 0; N < 100; N++)
	{
		Pit.Run(0.5);
		bToHoisted |= HasDrone(Pit, Hoisted);
		bToFree |= HasDrone(Pit, Free);
		bTook |= Nest.GetWork().Drones[0].Load.Value >= 500;
	}
	AddInfo(TellDrone(Nest));
	TestTrue(TEXT("it goes to the free one"), bToFree);
	TestFalse(TEXT("not to the other"), bToHoisted);
	TestTrue(TEXT("it has its load in its claws"), bTook);
	TestTrue(FString::Printf(TEXT("and the furnace pays for it: %.0f"), Pit.Crew().Money), Pit.Crew().Money >= 500);
	TestFalse(TEXT("it has been away"), Pad.Equals(Nest.GetDronePlace(0), 1) && Nest.GetAway() == 0 && Pit.Crew().Money == 0);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestHopperTest, "Krater.Nest.AHopperIsEmptiedUntilABeltDoesIt", KraterTest::Kind)
bool FKraterNestHopperTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	Pit.BuildOne(EKraterMachine::Hoist);
	Pit.BuildOne(EKraterMachine::Nest);
	AKraterHoist& Hoist = *Pit.Crew().Hoists[0];
	Hoist.GetHopper().Kg = Hoist.GetHopper().Value = 100;
	const auto Comes = [&](double Seconds)
	{
		bool bComes = false;
		for (double Time = 0; Time < Seconds; Time += 0.5)
		{
			Pit.Run(0.5);
			bComes |= HasDrone(Pit, Hoist);
		}
		return bComes;
	};
	TestTrue(TEXT("a drone comes"), Comes(40));
	TestTrue(TEXT("and sells it"), Hoist.GetHopper().Kg < 1 && Pit.Crew().Money >= 100);
	Pit.BuildOne(EKraterMachine::Belt);
	Hoist.GetHopper().Kg = 1000;
	TestFalse(TEXT("over a belt it stays away"), Comes(8));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestRoofTest, "Krater.Nest.ADrillWithARoofWaitsUntilTheSkyIsOpen", KraterTest::Kind)
bool FKraterNestRoofTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterGround& Ground = Pit.Ground();
	for (const double X : { -9.0, -7.0, -5.0, -3.0 }) // a hall ten metres down
	{
		Ground.Dig({ FVector(X, 4, -10), 3, EKraterLayer::VoidGlass });
	}
	AKraterBore& Bore = *Pit.Build(Pit.Crew().Bores, FKraterStand::On(Ground.GetField(), FVector(-6, 4, Ground.GetField().TopAt(-6, 4, -10)), {}));
	Pit.BuildOne(EKraterMachine::Nest);
	Bore.GetLoad().Kg = 80;
	Pit.Run(20);
	TestTrue(TEXT("ground over it"), AKraterNest::IsRoofed(Pit.Crew(), Bore, Ground.GetField()));
	TestTrue(TEXT("nobody comes"), !HasDrone(Pit, Bore) && Pit.Crew().Money == 0 && Pit.Crew().Nests[0]->GetAway() == 0);
	const FVector Foot = Bore.GetStand().Foot;
	for (double Z = 1; Z > -10; Z -= 1)
	{
		Ground.Dig({ FVector(Foot.X, Foot.Y, Z), 2.2f, EKraterLayer::VoidGlass });
	}
	TestFalse(TEXT("none over it any more"), AKraterNest::IsRoofed(Pit.Crew(), Bore, Ground.GetField()));
	Pit.Run(3);
	TestTrue(TEXT("now one comes"), HasDrone(Pit, Bore));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestHaulTest, "Krater.Nest.ADrillThatIsToMoveComesBeforeAnyLoad", KraterTest::Kind)
bool FKraterNestHaulTest::RunTest(const FString& Parameters)
{
	FYard Yard(1);
	Yard.Add(FVector(4, 4, -5), 200, 200);
	Yard.Add(FVector(-8, 0, -20), 40, 200);
	const FVector Goal(9, -9, FKraterNestWork::Height - 3);
	Yard.Sources[1].Goal = Goal;
	const auto Where = [&Yard] { return Yard.Nest.At(0, Yard.Now, Yard.Tune); };
	TestTrue(TEXT("it hangs over the drill"), Yard.RunUntil(0, FKraterDrone::Lifts) && Where().Equals(Yard.Sources[1].Hover, 0.001) && Yard.Nest.Drones[0].IsBusyAt(Yard.Sources[1].Id));
	TestTrue(TEXT("and carries it off"), Yard.RunUntil(0, FKraterDrone::Hauls));
	Yard.Sources[1].Goal.Reset(); // the drill belongs to its new place by now
	double Highest = -100;
	const double Set = Yard.Now;
	while (Yard.Nest.Drones[0].State == FKraterDrone::Hauls && Yard.Now < Set + 60)
	{
		Highest = FMath::Max(Highest, Where().Z);
		Yard.Run(0.1);
	}
	TestTrue(FString::Printf(TEXT("what hangs under it comes over the camp: %.1f m"), Highest), Highest - FKraterNestWork::Height > Yard.Tune.DroneCruise - 0.2);
	TestTrue(TEXT("over the new place it lets go"), Yard.Nest.Drones[0].State == FKraterDrone::Sets && Where().Equals(Goal, 0.001));
	TestTrue(TEXT("the load of the drill is still in it, and nothing is sold"), Yard.Loads[1].Kg == 40 && Yard.Sales == 0);
	TestTrue(TEXT("then it goes for the loads again"), Yard.RunUntil(0, FKraterDrone::Takes) && Yard.Nest.Drones[0].Source == Yard.Sources[0].Id);

	FYard Gone(1);
	Gone.Add(FVector(-8, 0, -20), 0, 200);
	Gone.Sources[0].Goal = Goal;
	Gone.RunUntil(0, FKraterDrone::Lifts);
	Gone.Sources.Empty();
	TestTrue(TEXT("taken down under it: it turns round"), Gone.RunUntil(0, FKraterDrone::Returns));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestMoveTest, "Krater.Nest.ADrillThatHasStoppedIsCarriedAwayWithItsShaker", KraterTest::Kind)
bool FKraterNestMoveTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	KraterTest::Sink(Pit.Ground(), -10, 6, 30);
	const FKraterField& Field = Pit.Ground().GetField();
	const auto On = [&Field](double X, double Y, double Below) { return FKraterStand::On(Field, FVector(X, Y, Field.TopAt(X, Y, Below)), FKraterBoreWork::Bulk()); };
	AKraterBore& Bore = *Pit.Build(Pit.Crew().Bores, On(-10, 6, -20));
	AKraterShaker& Shaker = *Pit.Build(Pit.Crew().Shakers, Bore.GetDeck());
	AKraterBore& Works = *Pit.Build(Pit.Crew().Bores, On(10, 10, 1));
	AKraterDigger& Digger = Pit.Join();
	Pit.Run(1);
	TestTrue(TEXT("they stand on each other"), Bore.GetRider() == &Shaker && Bore.GetStand().Foot.Z < -20);
	for (int32 N = 0; N < 120 && !Bore.IsStuck(); N++)
	{
		Pit.Run(1);
	}
	TestTrue(TEXT("the ground is too hard for both"), Bore.IsStuck() && !Works.IsStuck());
	TestTrue(TEXT("the player is told"), Digger.GetNotice().Contains(TEXT("matkap durdu")));
	TestFalse(TEXT("without a nest nobody can move it"), Digger.CanMove(Bore));
	Pit.BuildOne(EKraterMachine::Nest);
	TestTrue(TEXT("with one they can, but not the one that works"), Digger.CanMove(Bore) && !Digger.CanMove(Works));

	Bore.GetLoad().Kg = 30;
	const FVector Was = Bore.GetStand().Foot;
	const FKraterStand Goal = On(-10, -10, 1);
	TestFalse(TEXT("the new place is free"), FString(Pit.Crew().GetSite().PlaceHauled(Field, Goal.Foot, FVector(-10, -6, 1), true).Problem).Len() > 0);
	Bore.Call(Goal);
	TestFalse(TEXT("nobody builds there from now on"), !Pit.Crew().GetSite().PlaceBore(Field, Goal.Foot, FVector(-10, -6, 1)).Problem);
	double Highest = -100, Apart = 0;
	bool bReached = false;
	for (int32 N = 0; N < 1200 && !(Bore.GetStand().Foot.Equals(Goal.Foot, 1) && !Bore.IsHeld()); N++)
	{
		Pit.Run(0.1);
		if (Bore.IsHeld())
		{
			Highest = FMath::Max(Highest, Bore.GetActorLocation().Z / 100);
			Apart = FMath::Max(Apart, FVector::Dist(Bore.GetDeck().Foot * 100, Shaker.GetActorLocation()));
			bReached |= Bore.IsInReach(Bore.GetActorLocation() + FVector(150, 0, 90)) || Shaker.IsInReach(Bore.GetActorLocation() + FVector(150, 0, 90));
		}
	}
	TestTrue(FString::Printf(TEXT("through the air: %.1f m up"), Highest), Highest > 5);
	TestTrue(FString::Printf(TEXT("never apart: %.1f cm"), Apart), Apart < 1);
	TestFalse(TEXT("nobody takes anything out of it up there"), bReached);
	TestTrue(TEXT("from there"), !Was.Equals(Bore.GetStand().Foot, 5));
	Pit.Run(0.3);
	TestTrue(TEXT("they stand on their new place, on each other"), Bore.GetActorLocation().Equals(Bore.GetStand().Foot * 100, 1) && Bore.GetRider() == &Shaker && FVector::Dist2D(Shaker.GetActorLocation(), Goal.Foot * 100) < 40);
	TestTrue(TEXT("with what was in it"), Bore.GetLoad().Kg >= 30);
	const double Kilos = Bore.GetLoad().Kg;
	Pit.Run(10);
	TestTrue(TEXT("and it cuts again"), !Bore.IsStuck() && !Bore.IsCalled() && Bore.GetLoad().Kg > Kilos);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestHighTest, "Krater.Nest.AStuckMachineGoesToTheNearestOfTheHighestPlaces", KraterTest::Kind)
bool FKraterNestHighTest::RunTest(const FString& Parameters)
{
	FKraterField Field = KraterTest::MakeGround();
	const TArray<float>& Depth = GetDefault<UKraterTuning>()->LayerDepth;
	for (double X = -18; X <= 6; X += 2) // a wide pit, with high ground left all round it
	{
		for (double Y = -12; Y <= 12; Y += 2)
		{
			for (double Z = 0; Z > -8; Z -= 1.5)
			{
				Field.Dig({ FVector(X, Y, Z), 2.4f, EKraterLayer::VoidGlass });
			}
		}
	}
	const FVector From(2, 0, -8);
	const FVector Away(0, 0, 1000);
	const auto Plan = [&](const FVector& Aim) { return FKraterSite().PlaceHauled(Field, Aim, Away, false); };
	const double Began = FPlatformTime::Seconds();
	const TOptional<FKraterStand> Found = FKraterSite::FindHighest(Field, From, EKraterLayer::Clay, Plan);
	TestTrue(TEXT("there is one"), Found.IsSet());
	if (Found)
	{
		AddInfo(FString::Printf(TEXT("it goes to %s"), *Found->Foot.ToString()));
		TestTrue(TEXT("out of the pit, on the near side"), Found->Foot.Z > -2 && Found->Foot.X > 5 && FVector::Dist2D(Found->Foot, From) < 11);
	}
	const TOptional<FKraterStand> Next = FKraterSite::FindHighest(Field, From, EKraterLayer::Clay, [&](const FVector& Aim) { return FKraterSite({ {}, { Found->Foot } }).PlaceHauled(Field, Aim, Away, false); });
	TestTrue(TEXT("a second one goes elsewhere"), Next && FVector::Dist2D(Next->Foot, Found->Foot) > 3 && Next->Foot.Z > -2);
	const FKraterField Bare = KraterTest::MakeGround();
	TestTrue(TEXT("nowhere, where all is too hard"), Depth[0] > 2 && !FKraterSite::FindHighest(Bare, From, -1, Plan));
	const double Middle = FPlatformTime::Seconds();
	FKraterSite::FindHighest(Field, From, EKraterLayer::Clay, [&](const FVector& Aim) { FKraterPlan None = Plan(Aim); None.Problem = TEXT("no"); return None; });
	AddInfo(FString::Printf(TEXT("%.1f ms to look at all but the last, %.1f ms when there is none"), (Middle - Began) * 1000 / 3, (FPlatformTime::Seconds() - Middle) * 1000));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestRescueTest, "Krater.Nest.StuckMachinesAreCarriedToNewGroundByThemselves", KraterTest::Kind)
bool FKraterNestRescueTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	KraterTest::Sink(Pit.Ground(), -10, 6, 30);
	KraterTest::Sink(Pit.Ground(), 8, 10, 30);
	KraterTest::Sink(Pit.Ground(), 10, -8, 60);
	const FKraterField& Field = Pit.Ground().GetField();
	const auto On = [&Field](double X, double Y, const FKraterBulk& Bulk) { return FKraterStand::On(Field, FVector(X, Y, Field.TopAt(X, Y)), Bulk); };
	AKraterBore& Bore = *Pit.Build(Pit.Crew().Bores, On(-10, 6, FKraterBoreWork::Bulk()));
	AKraterShaker& Shaker = *Pit.Build(Pit.Crew().Shakers, On(8, 10, FKraterShakerWork::Bulk()));
	AKraterShaker& Waits = *Pit.Build(Pit.Crew().Shakers, On(-10, -10, FKraterShakerWork::Bulk()));
	AKraterLaser& Laser = *Pit.Build(Pit.Crew().Lasers, On(10, -8, FKraterLaserWork::Bulk()));
	const TArray<AKraterRig*> Rigs = { &Bore, &Shaker, &Laser };
	const auto All = [&Rigs](auto&& Is) { return !Rigs.ContainsByPredicate([&](AKraterRig* Rig) { return !Is(*Rig); }); };
	for (int32 N = 0; N < 240 && !(All([](const AKraterRig& Rig) { return Rig.IsStuck(); }) && Waits.GetWork().bWaits); N++)
	{
		Pit.Run(1);
	}
	TestTrue(TEXT("the drill, the shaker and the laser are stuck"), All([](const AKraterRig& Rig) { return Rig.IsStuck(); }));
	TestTrue(TEXT("the shaker on soft ground only waits until somebody digs"), Waits.GetWork().bWaits && !Waits.IsStuck());
	const FVector Rests = Waits.GetStand().Foot;
	Pit.Run(5);
	TestTrue(TEXT("without a nest they stay"), All([](const AKraterRig& Rig) { return !Rig.IsCalled() && Rig.GetStand().Foot.Z < -15; }));
	Pit.BuildOne(EKraterMachine::Nest);
	for (int32 N = 0; N < 3000 && !All([](const AKraterRig& Rig) { return Rig.GetStand().Foot.Z > -4 && !Rig.IsHeld() && !Rig.IsCalled(); }); N++)
	{
		Pit.Run(0.1);
	}
	for (const AKraterRig* Rig : Rigs)
	{
		TestTrue(FString::Printf(TEXT("the %s stands high: %s"), *Rig->GetClass()->GetName(), *Rig->GetStand().Foot.ToString()), Rig->GetStand().Foot.Z > -4 && !Rig->IsHeld() && !Rig->IsStuck() && Rig->GetActorLocation().Equals(Rig->GetStand().Foot * 100, 60));
	}
	TestTrue(TEXT("away from the walls and the corners of the pit"), All([](const AKraterRig& Rig)
	{
		const FVector2D Foot = FVector2D(Rig.GetStand().Foot).GetAbs();
		return Foot.GetMax() < FKraterField::Edge - 4 && Foot.X + Foot.Y < 2 * FKraterField::Edge - 16;
	}));
	const int32 Firm = Field.CountFirm(Shaker.GetStand().Foot, 3, EKraterLayer::Clay);
	const double Laid = Laser.GetStand().Foot.Z, Kilos = Bore.GetLoad().Kg;
	Pit.Run(25);
	TestTrue(TEXT("the shaker strikes there"), Field.CountFirm(Shaker.GetStand().Foot, 3, EKraterLayer::Clay) < Firm || Shaker.GetWork().bWaits);
	TestTrue(TEXT("the laser burns there"), Laser.GetStand().Foot.Z < Laid && !Laser.IsStuck());
	TestTrue(TEXT("the drill cuts there"), Bore.GetLoad().Kg != Kilos && !Bore.IsStuck());
	TestTrue(TEXT("and the one that waited has not been touched"), Waits.GetStand().Foot.Equals(Rests, 0.5));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestDropTest, "Krater.Nest.TakenDownWhileItCarriesADrillLeavesThatAtItsNewPlace", KraterTest::Kind)
bool FKraterNestDropTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	const FKraterField& Field = Pit.Ground().GetField();
	AKraterBore& Bore = *Pit.Build(Pit.Crew().Bores, FKraterStand::On(Field, FVector(-10, 6, 1), FKraterBoreWork::Bulk()));
	Pit.BuildOne(EKraterMachine::Nest);
	AKraterNest* Nest = Pit.Crew().Nests[0];
	Pit.Run(1);
	const FKraterStand Goal = FKraterStand::On(Field, FVector(8, -8, 1), FKraterBoreWork::Bulk());
	Bore.Call(Goal);
	for (int32 N = 0; N < 600 && Nest->GetWork().Drones[0].State != FKraterDrone::Hauls; N++)
	{
		Pit.Run(0.1);
	}
	Pit.Run(1);
	TestTrue(TEXT("it hangs in the air, and a save has it at its new place"), Bore.IsHeld() && Bore.GetActorLocation().Z > 100 && Bore.GetStand().Foot.Equals(Goal.Foot, 0.01));
	Pit.Crew().Enlist(*Nest, false);
	Nest->Destroy();
	Pit.Run(1);
	TestTrue(TEXT("it stands there"), !Bore.IsHeld() && FVector::Dist(Bore.GetActorLocation(), Bore.GetStand().Foot * 100) < 1 && FVector::Dist2D(Bore.GetActorLocation(), Goal.Foot * 100) < 1);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestDownTest, "Krater.Nest.TakenDownItsLoadsGoToTheFurnace", KraterTest::Kind)
bool FKraterNestDownTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	Pit.BuildOne(EKraterMachine::Nest);
	AKraterNest* Nest = Pit.Crew().Nests[0];
	AKraterBore& Bore = *Pit.Build(Pit.Crew().Bores, FKraterStand::On(Pit.Ground().GetField(), FVector(-9, 6, 1), {}));
	Bore.GetLoad().Kg = 100;
	Bore.GetLoad().Value = 700;
	for (int32 N = 0; N < 60 && Nest->GetWork().Drones[0].State != FKraterDrone::Brings; N++)
	{
		Pit.Run(0.5);
	}
	TestTrue(TEXT("one is on its way with a load"), Nest->GetWork().Drones[0].Load.Kg > 90 && Pit.Crew().Money == 0);
	const FVector Foot = Nest->GetActorLocation();
	for (const FVector& Way : { FVector(1, 0, 0), FVector(-1, 0, 0), FVector(0, 1, 0), FVector(0, -1, 0) })
	{
		Digger.SetActorLocation(Foot + Way * 290 + FVector(0, 0, 90), false, nullptr, ETeleportType::TeleportPhysics);
		TestTrue(TEXT("in reach from every side"), Digger.GetNestInReach() == Nest);
	}
	Digger.TakeDown();
	TestTrue(TEXT("it is gone, and in the hand again"), Pit.Crew().Nests.IsEmpty() && Pit.Crew().Stock.Held[EKraterMachine::Nest] == 1);
	TestTrue(FString::Printf(TEXT("what was in the air is paid for: %.0f"), Pit.Crew().Money), Pit.Crew().Money >= 700);
	Digger.SetActorLocation(Foot + FVector(1000, 0, 90), false, nullptr, ETeleportType::TeleportPhysics);
	TestNull(TEXT("far away there is none"), Digger.GetNestInReach());
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestManyTest, "Krater.Nest.ThreeNestsShareTheMachinesAndKeepApart", KraterTest::Kind)
bool FKraterNestManyTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	Pit.Crew().Upgrades.Level[EKraterUpgrade::Nest] = FKraterUpgrades::Top(EKraterUpgrade::Nest, Tune);
	FKraterSite Site;
	for (const FVector& Aim : { FVector(-38, 8, 0), FVector(-38, 15, 0), FVector(38, 8, 0) })
	{
		const FKraterPlan Plan = Site.PlaceNest(Aim, FVector::ZeroVector);
		TestNull(TEXT("there is room"), Plan.Problem);
		Pit.Build(Pit.Crew().Nests, Plan.Stand);
		Site.Nests.Add(Plan.Stand.Foot);
	}
	for (const FVector& Aim : { FVector(-12, 6, 1), FVector(-4, 6, 1), FVector(4, 6, 1), FVector(12, 6, 1), FVector(-8, 15, 1), FVector(8, 15, 1) })
	{
		Pit.Build(Pit.Crew().Bores, FKraterStand::On(Pit.Ground().GetField(), Aim, {}));
	}
	TSet<int32> Slots;
	for (const AKraterNest* Nest : Pit.Crew().Nests)
	{
		Slots.Add(Nest->GetWork().Slot);
	}
	TestEqual(TEXT("each flies at heights of its own"), Slots.Num(), 3);
	int32 Twice = 0, Most = 0;
	double Closest = 1000;
	int32 Near = 0;
	FString Where;
	for (int32 N = 0; N < 600; N++)
	{
		for (AKraterBore* Bore : Pit.Crew().Bores)
		{
			Bore->GetLoad().Kg = FMath::Max(Bore->GetLoad().Kg, 200.0);
		}
		Pit.Run(0.1);
		TArray<int32> Busy;
		TArray<FVector> Flying;
		TArray<FString> Does;
		for (const AKraterNest* Nest : Pit.Crew().Nests)
		{
			for (int32 Drone = 0; Drone < FKraterNestWork::Most; Drone++)
			{
				const FKraterDrone& Its = Nest->GetWork().Drones[Drone];
				if (Its.State == FKraterDrone::Fetches || Its.State == FKraterDrone::Takes)
				{
					Twice += Busy.Contains(Its.Source);
					Busy.Add(Its.Source);
				}
				const FString Now = FString::Printf(TEXT("%d.%d does %d at %s"), Nest->GetWork().Slot, Drone, Its.State, *(Nest->GetDronePlace(Drone) / 100).ToCompactString());
				for (int32 Other = 0; Other < Flying.Num(); Other++)
				{
					const double Far = FVector::Dist(Flying[Other], Nest->GetDronePlace(Drone)) / 100;
					Near += Far < 1.1;
					Where = Far < Closest ? Does[Other] + TEXT(", ") + Now : Where;
					Closest = FMath::Min(Closest, Far);
				}
				Flying.Add(Nest->GetDronePlace(Drone));
				Does.Add(Now);
			}
		}
		Most = FMath::Max(Most, Busy.Num());
	}
	AddInfo(FString::Printf(TEXT("up to %d drones at machines at once, never closer than %.2f m to each other (%s), %d times nearer than they are wide in a minute"), Most, Closest, *Where, Near));
	TestEqual(TEXT("no two at one machine"), Twice, 0);
	TestTrue(TEXT("many work at once"), Most >= 4);
	TestTrue(TEXT("and they hardly ever meet in the air: only where one rises through the way of another"), Near < 600 / 50);
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterNestWallTest, "Krater.Nest.ItsDeckAndMastAreSolidAndItsDronesAreNot", KraterTest::Kind)
bool FKraterNestWallTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	Pit.BuildOne(EKraterMachine::Nest);
	Pit.Run(0.2);
	const AKraterNest& Nest = *Pit.Crew().Nests[0];
	const auto IsFull = [&](const FVector& At) // in its own place, in metres
	{
		return Pit.GetTestWorld()->OverlapBlockingTestByChannel(Nest.GetActorTransform().TransformPosition(At * 100), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(5));
	};
	TestTrue(TEXT("the deck"), IsFull(FVector(0, 1.2, 0.95)) && IsFull(FVector(1.5, 0, 0.95)));
	TestTrue(TEXT("the mast"), IsFull(FVector(0, 0, 2)));
	TestFalse(TEXT("not the drone over its pad"), IsFull(FVector(0, 1.25, 1.8)));
	TestTrue(TEXT("which is there"), FVector::Dist(Nest.GetDronePlace(0), Nest.GetActorTransform().TransformPosition(FVector(0, 125, 180))) < 10);
	Pit.ForwardErrorMessages(this);
	return true;
}

#endif
