#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestGround.h"
#include "KraterDigger.h"
#include "KraterMachine.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCoopEaseTest, "Krater.Coop.WhatIsToldNowAndThenIsShownEvenly", KraterTest::Kind)
bool FKraterCoopEaseTest::RunTest(const FString& Parameters)
{
	// Arrange: something that goes 1.5 m a second and then stops, told ten times a second and sometimes a little late
	constexpr double Speed = 1.5, Frame = 1.0 / 60, Stop = 3;
	FRandomStream Random(5);
	TKraterEase<double> Eased;
	double Told = 10, NextTelling = 0, Shown = Eased.Show(Told, Frame), Slowest = MAX_dbl, Fastest = 0, Behind = 0;
	TestEqual(TEXT("it begins where it is"), Shown, 10.0);

	// Act
	for (double Time = 0; Time < Stop + 1; Time += Frame)
	{
		const double Real = 10 + Speed * FMath::Min(Time, Stop);
		if (Time >= NextTelling)
		{
			Told = Real;
			NextTelling = Time + 1 / AKraterMachine::Tellings + Random.FRandRange(0.f, 1 / 30.f);
		}
		const double Was = Shown;
		Shown = Eased.Show(Told, Frame);
		if (Time > 0.5 && Time < Stop)
		{
			Slowest = FMath::Min(Slowest, (Shown - Was) / Frame);
			Fastest = FMath::Max(Fastest, (Shown - Was) / Frame);
			Behind = FMath::Max(Behind, (Real - Shown) / Speed);
		}
	}

	// Assert
	AddInfo(FString::Printf(TEXT("%.2f to %.2f m a second, at most %.2f s behind"), Slowest, Fastest, Behind));
	TestTrue(TEXT("it goes about as fast as it does"), Slowest > Speed * 0.75 && Fastest < Speed * 1.25);
	TestTrue(TEXT("not far behind"), Behind < 0.3);
	TestEqual(TEXT("and it comes to rest where it was told"), Shown, 10 + Speed * Stop, 0.05);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterCoopTempoTest, "Krater.Coop.AToolBitesNoFasterThanItCan", KraterTest::Kind)
bool FKraterCoopTempoTest::RunTest(const FString& Parameters)
{
	constexpr double Bite = 0.2, Slack = 0.4;
	const auto Count = [&](double Every, int32 Tries) // how many of them are allowed, from the hundredth second on
	{
		FKraterTempo Tempo;
		int32 Allowed = 0;
		for (int32 N = 0; N < Tries; N++)
		{
			Allowed += Tempo.Allow(100 + N * Every, Bite, Slack);
		}
		return Allowed;
	};
	TestEqual(TEXT("in time, all of them"), Count(0.2, 200), 200);
	TestEqual(TEXT("four times too often: a quarter, and what the slack is worth"), Count(0.05, 200), 52);
	FKraterTempo Held;
	Held.Allow(0, Bite, Slack);
	Held.Allow(0.2, Bite, Slack);
	int32 AtOnce = 0;
	for (int32 N = 0; N < 6; N++) // the connection held the next ones up, and then brings them together
	{
		AtOnce += Held.Allow(0.8, Bite, Slack);
	}
	TestEqual(TEXT("held up for 0.6 seconds, the three that belong there"), AtOnce, 3);
	return true;
}

#endif

#if WITH_EDITOR // the tool that plays a host and friends in one process

#include "Components/PIENetworkComponent.h"

#if ENABLE_PIE_NETWORK_TEST

#include "KraterTestPit.h"
#include "KraterBelt.h"
#include "KraterBuilder.h"
#include "KraterCheats.h"
#include "KraterFurnace.h"
#include "KraterMovement.h"
#include "KraterPitGameMode.h"
#include "KraterRobot.h"
#include "KraterTool.h"
#include "KraterWire.h"
#include "EngineUtils.h"

/** A host and friends, each with a world of their own in one editor. Checks docs/superpowers/specs/2026-12-25-coop-design.md. */
NETWORK_TEST_CLASS(Joining, "Krater.Coop")
{
	struct FGame : public FBasePIENetworkComponentState
	{
		AKraterGround& Ground() const { return KraterTest::GroundOf(*World); }
		uint64 Number() const { return Ground().GetField().Hash(); }
		AKraterGameState& Crew() const { return KraterTest::CrewOf(*World); }
		/** The machines that are in this game: hoists, shakers, drills and moles. */
		int32 CountMachines() const
		{
			int32 Count = 0;
			for (TActorIterator<AKraterMachine> It(World); It; ++It)
			{
				Count++;
			}
			return Count;
		}
		bool HasOneOfEach() const { return Crew().Hoists.Num() == 1 && Crew().Shakers.Num() == 1 && Crew().Bores.Num() == 1 && Crew().Moles.Num() == 1; }
		/** What the crew has, where each machine stands and what is in it. */
		TArray<double> Look() const
		{
			AKraterGameState& All = Crew();
			TArray<double> Seen = { All.Money, All.Belt.Lines[0].GetReach(), All.Belt.Lines[1].GetReach(), All.Hoists[0]->GetHopper().Kg, All.Hoists[0]->GetSpot().Along,
				All.Bores[0]->GetLoad().Kg, double(All.Bores[0]->GetWork().State), All.Moles[0]->GetHopper().Kg, All.Moles[0]->GetWork().Load.Kg, double(All.Moles[0]->GetWork().State) };
			const TArray<FVector> Places = { All.Hoists[0]->GetActorLocation(), All.Hoists[0]->GetBucketPlace(), All.Shakers[0]->GetActorLocation(), All.Bores[0]->GetActorLocation(), All.Moles[0]->GetActorLocation(), All.Moles[0]->GetFront() };
			for (const FVector& At : Places)
			{
				Seen.Append({ At.X, At.Y, At.Z });
			}
			return Seen;
		}
		/** The body of the player whose game this is, or that of another one. */
		AKraterDigger* Digger(bool bOwn = true) const
		{
			for (TActorIterator<AKraterDigger> It(World); It; ++It)
			{
				if (It->IsLocallyControlled() == bOwn)
				{
					return *It;
				}
			}
			return nullptr;
		}
		/** The Nth bite of a shaft by the start, each into firm ground. */
		void Bite(int32 N) const { Ground().Dig({ FVector(-1.5 + N % 4, -18.8 + N / 4 % 3, -0.2 - N * 0.1), 1.1f, EKraterLayer::VoidGlass }); }
	};
	FPIENetworkComponent<FGame> Network{ TestRunner, TestCommandBuilder, bInitializing };

	float CheckSeconds = 0, ShakerWind = 0;
	/** The number of the host's ground, and the place of somebody in one game, to compare with those in another. */
	uint64 Number = 0;
	FVector Place = FVector::ZeroVector;
	int32 Bites = 0;
	double Until = 0;
	/** What FGame::Look saw in the host's game, and what was different in a friend's when that was looked at last. */
	TArray<double> Host;
	FString Differs;

	BEFORE_EACH()
	{
		CheckSeconds = GetDefault<UKraterTuning>()->GroundCheckSeconds; // not where it is declared: the first of these objects is made while the module loads
		ShakerWind = GetDefault<UKraterTuning>()->ShakerWind;
		FNetworkComponentBuilder<FGame>().WithClients(1).AsListenServer().WithGameMode(AKraterPitGameMode::StaticClass()).WithGameInstanceClass(UGameInstance::StaticClass()).Build(Network);
	}

	AFTER_EACH()
	{
		GetMutableDefault<UKraterTuning>()->GroundCheckSeconds = CheckSeconds;
		GetMutableDefault<UKraterTuning>()->ShakerWind = ShakerWind;
		if (!Differs.IsEmpty())
		{
			TestRunner->AddError(TEXT("The friend's game had something else:") + Differs);
		}
	}

	FPIENetworkComponent<FGame>& ThenAllAreIn()
	{
		return Network.UntilClients(TEXT("They have their ground and a body"), [](FGame& Friend) { return Friend.Digger() != nullptr; });
	}

	/** Puts the friend's body somewhere in both games, in centimetres, and lets it look down that much. What they said of the old place is still on its way then, so it waits a moment. */
	void PutFriend(const FVector& At, double Pitch)
	{
		Network.ThenServer(TEXT("The friend stands there"), [At](FGame& Host) { Host.Digger(false)->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics); })
		.ThenClient(TEXT("In their own game too"), 0, [this, At, Pitch](FGame& Friend)
		{
			Friend.Digger()->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
			Friend.Digger()->GetController()->SetControlRotation(FRotator(Pitch, 90, 0));
			Until = 0;
		})
		.UntilClient(0, [this](FGame& Friend) { return Wait(Friend, 0.5); })
		.ThenClient(0, [this](FGame& Friend) { Until = 0; });
	}

	/** Walks somebody ahead for a second and lets them stand still for another. */
	bool Walk(AKraterDigger* Digger)
	{
		const double Now = Digger->GetWorld()->GetTimeSeconds();
		if (Until == 0)
		{
			Place = Digger->GetActorLocation();
			Until = Now + 2;
		}
		if (Now < Until - 1)
		{
			Digger->AddMovementInput(FVector(1, 0, 0));
		}
		return Now > Until;
	}

	TEST_METHOD(AFriendWhoComesLaterFindsTheSamePit)
	{
		Network.ThenServer(TEXT("The host digs and shakes"), [this](FGame& Host)
		{
			for (int32 N = 0; N < 40; N++)
			{
				Host.Bite(N);
			}
			Host.Ground().Loosen({ FVector(6, 4, -1), 3, EKraterLayer::BlueRock });
			Number = Host.Number();
		})
		.ThenClientJoins();
		ThenAllAreIn().ThenClients(TEXT("The one who was there and the one who came have it too"), [this](FGame& Friend) { ASSERT_THAT(AreEqual(Number, Friend.Number())); });
	}

	TEST_METHOD(WhatIsDoneWhileTheGroundIsOnItsWayIsInIt)
	{
		DigWhileSomebodyJoins();
	}

	TEST_METHOD(ABadConnectionBringsTheSameGround)
	{
		Network.ThenServer(TEXT("What the host sends comes late, in another order or not at all"), [](FGame& Game)
		{
			FPacketSimulationSettings Bad;
			Bad.PktLag = 100;
			Bad.PktLagVariance = 40;
			Bad.PktLoss = 5;
			Game.World->GetNetDriver()->SetPacketSimulationSettings(Bad);
		});
		DigWhileSomebodyJoins();
	}

	TEST_METHOD(AShakerStrikesInTheFriendsGameToo)
	{
		GetMutableDefault<UKraterTuning>()->ShakerWind = 1;
		const auto High = [](const FGame& Friend)
		{
			for (const UActorComponent* Part : Friend.Crew().Shakers[0]->GetComponents())
			{
				if (Part->GetName() == TEXT("Weight"))
				{
					return CastChecked<USceneComponent>(Part)->GetRelativeLocation().Z;
				}
			}
			return 0.0;
		};
		Network.ThenServer([](FGame& Game) { KraterTest::BuildOne(*Game.World, EKraterMachine::Shaker); })
		.UntilClients([this](FGame& Friend) { return Friend.Crew().Shakers.Num() == 1; })
		.UntilClients(TEXT("Its weight is wound up"), [High](FGame& Friend) { return High(Friend) > 95; })
		.UntilClients(TEXT("Its weight has come down"), [High](FGame& Friend) { return High(Friend) < 10; }, FTimespan::FromSeconds(10));
	}

	TEST_METHOD(AGroundThatDiffersIsSentAgain)
	{
		GetMutableDefault<UKraterTuning>()->GroundCheckSeconds = 1;
		ThenAllAreIn().ThenServer(TEXT("The host digs"), [this](FGame& Host)
		{
			Host.Bite(0);
			Number = Host.Number();
		})
		.UntilClients(TEXT("The friend's ground is the same"), [this](FGame& Friend) { return Friend.Number() == Number; })
		.ThenClients(TEXT("It goes wrong"), [this](FGame& Friend)
		{
			Friend.Bite(1);
			ASSERT_THAT(AreNotEqual(Number, Friend.Number()));
		})
		.UntilClients(TEXT("It is right again"), [this](FGame& Friend) { return Friend.Number() == Number; });
	}

	TEST_METHOD(TheMoneyAndWhatItBoughtAreShared)
	{
		ThenAllAreIn().ThenServer(TEXT("The host's crew has something"), [this](FGame& Host)
		{
			Host.Crew().Money = 1234;
			Host.Crew().Upgrades.Level[EKraterUpgrade::Bag] = 3;
			Host.Crew().Stock.Owned[EKraterMachine::Hoist] = 2;
		})
		.UntilClients(TEXT("The friend's game says the same"), [this](FGame& Friend)
		{
			return Friend.Crew().Money == 1234 && Friend.Crew().Upgrades.Level[EKraterUpgrade::Bag] == 3 && Friend.Crew().Stock.Owned[EKraterMachine::Hoist] == 2;
		})
		.ThenClients(TEXT("And only the host may cheat"), [this](FGame& Friend) { ASSERT_THAT(IsNull(Friend.World->GetFirstPlayerController()->CheatManager.Get())); })
		.ThenServer([this](FGame& Host) { ASSERT_THAT(IsNotNull(Host.World->GetFirstPlayerController()->CheatManager.Get())); });
	}

	bool IsSame(const TArray<double>& Other)
	{
		Differs.Reset();
		for (int32 N = 0; N < Host.Num(); N++)
		{
			if (!FMath::IsNearlyEqual(Host[N], Other[N], 0.01))
			{
				Differs += FString::Printf(TEXT(" number %d is %f and not %f"), N, Other[N], Host[N]);
			}
		}
		return Differs.IsEmpty();
	}

	/** The host digs while one friend more joins, and all have the same ground when they stand in it. */
	void DigWhileSomebodyJoins()
	{
		Network.ThenClientJoins()
		.UntilServer(TEXT("The host digs until the friends have a body"), [this](FGame& Game)
		{
			Game.Bite(Bites++);
			Number = Game.Number();
			int32 Bodies = 0;
			for (TActorIterator<AKraterDigger> It(Game.World); It; ++It)
			{
				Bodies++;
			}
			return Bodies == 3;
		})
		.UntilClients(TEXT("They have the same ground"), [this](FGame& Friend) { return Friend.Digger() && Friend.Number() == Number; });
	}

	/** Goes on when this many seconds of the game have passed. */
	bool Wait(const FGame& Game, double Seconds)
	{
		const double Now = Game.World->GetTimeSeconds();
		Until = Until == 0 ? Now + Seconds : Until;
		return Now > Until;
	}

	TEST_METHOD(EveryMachineIsThereAndDoesTheSame)
	{
		GetMutableDefault<UKraterTuning>()->ShakerWind = 1; // so that it strikes a few times while this lasts
		Network.ThenServer(TEXT("The host has one of each, and one more in the hand"), [this](FGame& Game)
		{
			for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
			{
				ASSERT_THAT(IsTrue(KraterTest::BuildOne(*Game.World, Machine)));
			}
			Game.Crew().Hoists[0]->GetHopper().Kg = Game.Crew().Hoists[0]->GetHopper().Value = 1000; // for the belt
			Game.Crew().Stock.Held[EKraterMachine::Hoist] = 1;
			Game.Digger()->FindComponentByClass<UKraterBuilder>()->Take(EKraterMachine::Hoist);
		})
		.UntilServer(TEXT("They work"), [this](FGame& Game) { return Wait(Game, 3); })
		.ThenServer([this](FGame& Game) { ASSERT_THAT(AreEqual(5, Game.CountMachines())); })
		.ThenClientJoins();
		ThenAllAreIn().UntilClients(TEXT("Theirs stand, without the one in the hand"), [this](FGame& Friend) { return Friend.HasOneOfEach() && Friend.CountMachines() == 4; })
		.UntilServer(TEXT("They work on"), [this](FGame& Game)
		{
			Until = Bites++ == 0 ? 0 : Until;
			return Wait(Game, 4);
		})
		.ThenServer(TEXT("All of it stops"), [this](FGame& Game)
		{
			for (TActorIterator<AActor> It(Game.World); It; ++It)
			{
				if (It->IsA<AKraterMachine>() || It->IsA<AKraterBelt>())
				{
					It->SetActorTickEnabled(false);
				}
			}
			Number = Game.Number();
			Host = Game.Look();
			ASSERT_THAT(IsTrue(Game.Crew().Shakers[0]->GetWork().Falls > 0, TEXT("the shaker has struck")));
			ASSERT_THAT(IsTrue(Game.Crew().Bores[0]->GetLoad().Kg + Game.Crew().Hoists[0]->GetHopper().Kg > 0, TEXT("the drill has cut")));
			ASSERT_THAT(IsTrue(Game.Crew().Money > GetDefault<UKraterTuning>()->StartMoney, TEXT("the belt has brought something to the furnace")));
		})
		.UntilClients(TEXT("Theirs are at the same place with the same load, and the ground is the same"), [this](FGame& Friend) { return Friend.Number() == Number && IsSame(Friend.Look()); });
	}

	TEST_METHOD(AMachineThatIsTakenDownIsGoneEverywhere)
	{
		Network.ThenServer([this](FGame& Game)
		{
			for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
			{
				KraterTest::BuildOne(*Game.World, Machine);
			}
		})
		.UntilClients(TEXT("They all stand"), [this](FGame& Friend) { return Friend.HasOneOfEach() && Friend.Crew().Belt.Lines[0].GetReach() + Friend.Crew().Belt.Lines[1].GetReach() > 0; })
		.ThenServer(TEXT("The host takes them down"), [this](FGame& Game)
		{
			AKraterGameState& Crew = Game.Crew();
			Crew.Hoists.Empty();
			Crew.Shakers.Empty();
			Crew.Bores.Empty();
			Crew.Moles.Empty();
			for (TActorIterator<AKraterMachine> It(Game.World); It; ++It)
			{
				It->Destroy();
			}
			FKraterLoad Left;
			Crew.Belt.Lines[0].TakeUp({}, Left);
			Crew.Belt.Lines[1].TakeUp({}, Left);
		})
		.UntilClients(TEXT("The friend's game has none left"), [this](FGame& Friend)
		{
			const AKraterGameState& Crew = Friend.Crew();
			return Friend.CountMachines() == 0 && Crew.Hoists.IsEmpty() && Crew.Shakers.IsEmpty() && Crew.Bores.IsEmpty() && Crew.Moles.IsEmpty() && Crew.Belt.Lines[0].Ends.IsEmpty() && Crew.Belt.Lines[1].Ends.IsEmpty();
		});
	}

	TEST_METHOD(AFriendWhoComesLaterFindsTheLoadOnTheBelt)
	{
		Network.ThenServer([this](FGame& Game)
		{
			FKraterBeltLine& Line = Game.Crew().Belt.Lines[0];
			Line.Lay(40);
			Line.Run = 100;
			for (int32 N = 0; N < 20; N++)
			{
				Line.Piles.AddDefaulted_GetRef().Slot = FMath::CeilToInt64((Line.Run + 20) / FKraterBeltLine::Gap) + N;
				Line.Piles.Last().Load.Kg = 1 + N;
			}
		})
		.ThenClientJoins();
		ThenAllAreIn().UntilClients(TEXT("Theirs has it too"), [this](FGame& Friend) { return Friend.Crew().Belt.Lines[0].Piles.Num() == 20; })
		.ThenServer([this](FGame& Game) { Place = FVector(Game.Crew().Belt.Lines[0].Run, 0, 0); })
		.ThenClients(TEXT("It has come about as far"), [this](FGame& Friend)
		{
			const FKraterBeltLine& Line = Friend.Crew().Belt.Lines[0];
			ASSERT_THAT(IsNear(Place.X, Line.Run, 1.0));
			ASSERT_THAT(IsNear(20.0, Line.Piles.Last().Load.Kg, 0.001));
		});
	}

	TEST_METHOD(AFriendWalksWhereTheHostSeesThem)
	{
		ThenAllAreIn().UntilClient(TEXT("The friend walks"), 0, [this](FGame& Friend) { return Walk(Friend.Digger()); })
		.ThenClient(TEXT("They have come as far as they should"), 0, [this](FGame& Friend)
		{
			const FVector Now = Friend.Digger()->GetActorLocation();
			ASSERT_THAT(IsTrue(FVector::Dist2D(Now, Place) > 400, FString::Printf(TEXT("%.0f cm"), FVector::Dist2D(Now, Place))));
			ASSERT_THAT(IsNull(Friend.Digger()->GetMovementBaseObject(), TEXT("they belong to nothing that the host's game does not know")));
			Place = Now;
		})
		.ThenServer(TEXT("They are there in the host's game too"), [this](FGame& Host)
		{
			const FVector Now = Host.Digger(false)->GetActorLocation();
			ASSERT_THAT(IsTrue(FVector::Distance(Now, Place) < 5, FString::Printf(TEXT("%s and not %s"), *Now.ToString(), *Place.ToString())));
		});
	}

	TEST_METHOD(TwoDigTheSamePitAndEachFillsTheirOwnBag)
	{
		GetMutableDefault<UKraterTuning>()->GroundCheckSeconds = 100; // or the ground would be mended behind our back
		ThenAllAreIn();
		PutFriend(FVector(500, -1500, 100), -50);
		Network.UntilClient(TEXT("The friend digs"), 0, [this](FGame& Friend)
		{
			Friend.Digger()->SetDigging(true);
			return Wait(Friend, 2);
		})
		.ThenClient(0, [this](FGame& Friend) { Friend.Digger()->SetDigging(false); Until = 0; })
		.UntilServer(TEXT("All of it is done"), [this](FGame& Game) { return Wait(Game, 0.5); })
		.ThenServer(TEXT("The host's game has dug it, and filled the friend's bag"), [this](FGame& Game)
		{
			Number = Game.Number();
			Place.X = Game.Digger(false)->GetBag().Kg;
			ASSERT_THAT(IsTrue(Place.X > 10, FString::Printf(TEXT("%.1f kg"), Place.X)));
			ASSERT_THAT(IsNear(0.0, Game.Digger()->GetBag().Kg, 0.001));
		})
		.UntilClients(TEXT("The friend has the same pit and the same bag"), [this](FGame& Friend) { return Friend.Number() == Number && FMath::IsNearlyEqual(Friend.Digger()->GetBag().Kg, Place.X, 0.001); });
	}

	TEST_METHOD(AFriendCannotDigFarFromTheirBodyNorTooFast)
	{
		ThenAllAreIn();
		PutFriend(FVector(500, -1500, 100), -50);
		Network.ThenServer([this](FGame& Game) { Number = Game.Number(); })
		.ThenClient(TEXT("They ask for a bite ten metres away"), 0, [this](FGame& Friend) { Friend.Digger()->ServerBite(FVector(1500, -1500, 172), FVector(0, 0, -1)); })
		.UntilServer([this](FGame& Game) { return Wait(Game, 0.5); })
		.ThenServer(TEXT("Nothing is dug"), [this](FGame& Game)
		{
			ASSERT_THAT(AreEqual(Number, Game.Number()));
			Game.Ground().OnChanged.AddLambda([this](const FKraterChange&) { Bites++; });
		})
		.ThenClient(TEXT("They ask for forty at once"), 0, [this](FGame& Friend)
		{
			for (int32 N = 0; N < 40; N++)
			{
				const FRotator Way(-60, N * 9, 0);
				Friend.Digger()->ServerBite(Friend.Digger()->GetActorLocation() + FVector(0, 0, 72), Way.Vector());
			}
			Until = 0;
		})
		.UntilServer([this](FGame& Game) { return Wait(Game, 0.5); })
		.ThenServer(TEXT("They get what the slack is worth"), [this](FGame& Game) { ASSERT_THAT(IsTrue(Bites >= 1 && Bites <= 3, FString::Printf(TEXT("%d bites"), Bites))); });
	}

	TEST_METHOD(AFriendRunsAndFliesAndTheHostSeesThemThere)
	{
		ThenAllAreIn();
		PutFriend(FVector(500, -1500, 100), 0);
		Network.UntilClient(TEXT("They run"), 0, [this](FGame& Friend)
		{
			Friend.Digger()->SetRunning(true);
			Friend.Digger()->AddMovementInput(FVector(1, 0, 0));
			return Wait(Friend, 1);
		})
		.ThenClient(0, [this](FGame& Friend)
		{
			const double Full = GetDefault<UKraterTuning>()->Walk * GetDefault<UKraterTuning>()->RunFactor * 100;
			ASSERT_THAT(IsNear(Full, Friend.Digger()->GetVelocity().Size2D(), 5.0));
			Friend.Digger()->SetRunning(false);
			Friend.Digger()->SetJumping(true);
			Until = 0;
		})
		.UntilClient(TEXT("They fly"), 0, [this](FGame& Friend) { return Wait(Friend, 1.5); })
		.ThenServer(TEXT("The host sees them up there, with the flame"), [this](FGame& Game)
		{
			AKraterDigger* Digger = Game.Digger(false);
			Place = Digger->GetActorLocation();
			ASSERT_THAT(IsTrue(Place.Z > 400, FString::Printf(TEXT("%.0f cm up"), Place.Z)));
			ASSERT_THAT(IsTrue(Digger->GetLegs().IsJetting()));
			ASSERT_THAT(IsTrue(Digger->GetRobot().Jet > 0.5f));
			ASSERT_THAT(IsTrue(FVector::Dist(Digger->GetRobot().Eye, Game.Digger()->GetActorLocation()) < 200, TEXT("it is turned to the host's eye")));
		})
		.ThenClient(TEXT("They are there in their own game too"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(FVector::Dist(Friend.Digger()->GetActorLocation(), Place) < 60, FString::Printf(TEXT("%s and not %s"), *Friend.Digger()->GetActorLocation().ToString(), *Place.ToString())));
			Friend.Digger()->SetJumping(false);
		});
	}

	TEST_METHOD(AFriendWhoDigsUnderTheirFeetIsNotThrownAbout)
	{
		Network.ThenServer(TEXT("What the host sends comes late"), [](FGame& Game)
		{
			FPacketSimulationSettings Slow;
			Slow.PktLag = 100;
			Game.World->GetNetDriver()->SetPacketSimulationSettings(Slow);
		});
		ThenAllAreIn();
		PutFriend(FVector(500, -1500, 100), -88);
		Network.UntilClient(TEXT("They dig straight down"), 0, [this](FGame& Friend)
		{
			AKraterDigger* Digger = Friend.Digger();
			Digger->SetDigging(true);
			const double Z = Digger->GetActorLocation().Z;
			Host.Add(Z);
			return Wait(Friend, 4);
		})
		.ThenClient(TEXT("They went down evenly"), 0, [this](FGame& Friend)
		{
			Friend.Digger()->SetDigging(false);
			int32 Jolts = 0;
			for (int32 N = 1; N < Host.Num(); N++)
			{
				Jolts += FMath::Abs(Host[N] - Host[N - 1]) > 8; // a fall this short goes 5 cm a frame
			}
			ASSERT_THAT(IsTrue(Host[0] - Host.Last() > 100, FString::Printf(TEXT("%.0f cm down"), Host[0] - Host.Last())));
			ASSERT_THAT(IsTrue(Jolts <= 1, FString::Printf(TEXT("%d jolts"), Jolts))); // the first bite is no deeper than a stair, which the legs take at once
		});
	}

	TEST_METHOD(AFriendSellsForTheWholeCrew)
	{
		ThenAllAreIn().ThenServer(TEXT("The friend has a full bag"), [this](FGame& Game)
		{
			AKraterDigger* Digger = Game.Digger(false);
			FKraterLoad& Bag = *FindFProperty<FStructProperty>(AKraterDigger::StaticClass(), TEXT("Bag"))->ContainerPtrToValuePtr<FKraterLoad>(Digger); // nobody but the digging fills it in the game
			Bag = { 20, 100 };
			Place.X = Game.Crew().Money;
		});
		PutFriend(FVector(0, -2390, 110), 0);
		Network.UntilClient(0, [this](FGame& Friend) { return Friend.Digger()->GetBag().Kg > 19 && Friend.Digger()->GetFurnaceInReach(); })
		.ThenClient(TEXT("They empty it into the furnace"), 0, [this](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilClient(TEXT("It is empty"), 0, [this](FGame& Friend) { return Friend.Digger()->GetBag().Kg == 0; })
		.UntilClient(TEXT("The crew's money is up"), 0, [this](FGame& Friend) { return FMath::IsNearlyEqual(Friend.Crew().Money, Place.X + 100 * Friend.Crew().Give(EKraterUpgrade::Furnace), 0.01); });
	}

	TEST_METHOD(EachSeesTheRobotOfTheOther)
	{
		const auto Check = [this](FGame& Game)
		{
			const AKraterDigger& Other = *Game.Digger(false);
			ASSERT_THAT(IsTrue(Other.GetRobot().IsReady(), TEXT("the other has a robot")));
			ASSERT_THAT(IsFalse(Game.Digger()->GetRobot().IsReady(), TEXT("nobody sees their own")));
			ASSERT_THAT(IsNear(-40.0, double(Other.GetRobot().Motion.Pitch), 1.0));
			ASSERT_THAT(IsTrue(Other.GetLegs().Does(EKraterDoing::Digs)));
			ASSERT_THAT(IsTrue(Other.GetRobot().Motion.bHolds));
		};
		ThenAllAreIn().ThenServer([](FGame& Game) { Game.Digger()->GetController()->SetControlRotation(FRotator(-40, 90, 0)); Game.Digger()->SetDigging(true); })
		.ThenClients([](FGame& Friend) { Friend.Digger()->GetController()->SetControlRotation(FRotator(-40, 90, 0)); Friend.Digger()->SetDigging(true); })
		.UntilServer(TEXT("They look down and dig"), [this](FGame& Game) { return Wait(Game, 1); })
		.ThenServer(TEXT("The host sees the friend"), Check)
		.ThenClients(TEXT("The friend sees the host"), Check)
		.ThenServer(TEXT("The host puts on a design that this game does not know"), [](FGame& Game) { Game.Digger()->SetDesign(7); })
		.UntilClients(TEXT("The friend is told"), [](FGame& Friend) { return Friend.Digger(false)->GetDesign() == 7; })
		.UntilServer([this](FGame& Game) { Until = Bites++ == 0 ? 0 : Until; return Wait(Game, 0.3); })
		.ThenClients(TEXT("And sees the first one"), [this](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(Friend.Digger(false)->GetRobot().GetSkinnedAsset() == UKraterRobot::FindDesign(0)));
			ASSERT_THAT(IsTrue(Friend.Digger(false)->GetRobot().IsReady()));
		});
	}

	TEST_METHOD(TheHostWalksInTheFriendsGameToo)
	{
		ThenAllAreIn().UntilServer(TEXT("The host walks"), [this](FGame& Host) { return Walk(Host.Digger()); })
		.ThenServer([this](FGame& Host)
		{
			Place = Host.Digger()->GetActorLocation();
			ASSERT_THAT(IsNull(Host.Digger()->GetMovementBaseObject(), TEXT("they belong to nothing that the friend's game does not know")));
		})
		.ThenClients(TEXT("They are there in the friend's game"), [this](FGame& Friend)
		{
			const FVector Now = Friend.Digger(false)->GetActorLocation();
			ASSERT_THAT(IsTrue(FVector::Distance(Now, Place) < 5, FString::Printf(TEXT("%s and not %s"), *Now.ToString(), *Place.ToString())));
		});
	}
};

#endif
#endif
