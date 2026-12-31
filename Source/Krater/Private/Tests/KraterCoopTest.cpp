#if WITH_DEV_AUTOMATION_TESTS

#include "KraterMoonGround.h"
#include "KraterMoonPlace.h"
#include "KraterTestGround.h"
#include "KraterDigger.h"
#include "KraterHUD.h"
#include "GameFramework/PlayerState.h"
#include "KraterMachine.h"
#include "KraterStation.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"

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
			NextTelling = Time + 1 / TKraterEase<double>::Tellings + Random.FRandRange(0.f, 1 / 30.f);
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
#include "KraterCore.h"
#include "KraterMaze.h"
#include "KraterFuel.h"
#include "KraterFurnace.h"
#include "KraterGuest.h"
#include "KraterParty.h"
#include "SKraterMenu.h"
#include "OnlineSubsystemUtils.h"
#include "KraterKeeper.h"
#include "KraterMovement.h"
#include "KraterPitGameMode.h"
#include "KraterRobot.h"
#include "KraterLid.h"
#include "KraterSeal.h"
#include "KraterTool.h"
#include "KraterWire.h"
#include "EngineUtils.h"
#include "GameFramework/GameSession.h"

/** A host and friends, each with a world of their own in one editor. Checks docs/superpowers/specs/2026-12-25-coop-design.md. */
NETWORK_TEST_CLASS(Joining, "Krater.Coop")
{
	struct FGame : public FBasePIENetworkComponentState
	{
		AKraterGround& Ground() const { return KraterTest::GroundOf(*World); }
		uint64 Number() const { return Ground().GetField().Hash(); }
		AKraterGameState& Crew() const { return KraterTest::CrewOf(*World); }
		/** The machines that are in this game: all but the belts, which are lines of the crew. */
		int32 CountMachines() const
		{
			int32 Count = 0;
			for (TActorIterator<AKraterMachine> It(World); It; ++It)
			{
				Count++;
			}
			return Count;
		}
		bool HasOneOfEach() const { return Crew().Hoists.Num() == 2 && KraterTest::BridgeOf(Crew()) && Crew().Shakers.Num() == 1 && Crew().Bores.Num() == 1 && Crew().Moles.Num() == 1 && Crew().Gates.Num() == 1 && Crew().Nests.Num() == 1 && Crew().Catchers.Num() == 1 && Crew().Lasers.Num() == 1; }
		/** What the crew has, where each machine stands and what is in it. */
		TArray<double> Look() const
		{
			AKraterGameState& All = Crew();
			const AKraterBridge& Bridge = *KraterTest::BridgeOf(All);
			AKraterHoist& Hoist = *All.Hoists[All.Hoists[0] == &Bridge ? 1 : 0]; // the engine tells of them in any order
			TArray<double> Seen = { All.Money, All.Belt.Lines[0].GetReach(), All.Belt.Lines[1].GetReach(), Hoist.GetHopper().Kg, Hoist.GetSpot().Along, Bridge.GetStop(), double(Bridge.IsTurned()),
				All.Bores[0]->GetLoad().Kg, double(All.Bores[0]->GetWork().State), All.Moles[0]->GetHopper().Kg, All.Moles[0]->GetWork().Load.Kg, double(All.Moles[0]->GetWork().State), All.Gate.Stored, All.Gates[0]->GetDepth(),
				double(All.Nests[0]->GetWork().Drones[0].State), All.Nests[0]->GetWork().Drones[0].Load.Kg, double(All.Catchers[0]->GetWork().State), double(All.Lasers[0]->GetWork().State) };
			const TArray<FVector> Places = { Hoist.GetActorLocation(), Hoist.GetBucketPlace(), Bridge.GetActorLocation(), Bridge.GetBucketPlace(), All.Shakers[0]->GetActorLocation(), All.Bores[0]->GetActorLocation(), All.Moles[0]->GetActorLocation(), All.Moles[0]->GetFront(),
				All.Gates[0]->GetEnd(AKraterGate::InPit).GetLocation(), All.Gates[0]->GetEnd(AKraterGate::InCamp).GetLocation(), All.Nests[0]->GetActorLocation(), All.Nests[0]->GetWork().Drones[0].To * 100, All.Catchers[0]->GetActorLocation(), All.Lasers[0]->GetActorLocation() };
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
		/** The hands of the player whose game this is, for a machine. */
		UKraterBuilder& Hands() const { return *Digger()->FindComponentByClass<UKraterBuilder>(); }
		/** What the crew has, in numbers: any request that is refused has to leave them as they are. */
		TArray<double> Count() const
		{
			const AKraterGameState& All = Crew();
			TArray<double> Seen = { All.Money, double(CountMachines()), double(All.Belt.Lines[0].Ends.Num() + All.Belt.Lines[1].Ends.Num()) };
			for (const int32 Level : All.Upgrades.Level)
			{
				Seen.Add(Level);
			}
			for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
			{
				Seen.Append({ double(All.Stock.bOpen[Machine]), double(All.Stock.Owned[Machine]), double(All.Stock.Held[Machine]) });
			}
			for (AKraterHoist* Hoist : All.Hoists)
			{
				Seen.Add(Hoist->GetHopper().Kg);
			}
			Seen.Append({ double(All.Gear.Held[EKraterGear::Lamp]), double(All.Gear.Lamps.Num()) });
			return Seen;
		}
		/** Hangs one of the crew's lamps on top of the ground, in metres. */
		FKraterLamp HangAt(double X, double Y) const
		{
			const FKraterLamp Lamp{ FVector(X, Y, Ground().GetField().TopAt(X, Y, 1)), FVector::UpVector };
			Crew().Gear.Held[EKraterGear::Lamp]++;
			Crew().Gear.Hang(Lamp);
			return Lamp;
		}
		/** The Nth bite of a shaft by the start, each into firm ground. */
		void Bite(int32 N) const { Ground().Dig({ FVector(-1.5 + N % 4, -18.8 + N / 4 % 3, -0.2 - N * 0.1), 1.1f, EKraterLayer::VoidGlass }); }
	};
	FPIENetworkComponent<FGame> Network{ TestRunner, TestCommandBuilder, bInitializing };

	float CheckSeconds = 0, ShakerWind = 0, GroundShare = 0;
	/** The number of the host's ground, and the place of somebody in one game, to compare with those in another. */
	uint64 Number = 0;
	FVector Place = FVector::ZeroVector;
	/** Where the friend wanted the gate to end in the camp, as it is kept. */
	FVector Camp = FVector::ZeroVector;
	int32 Bites = 0;
	/** The drones' nest in the host's game, and the most centimetres that a friend saw its first drone from its place there. */
	TWeakObjectPtr<AKraterNest> HostNest;
	TWeakObjectPtr<AKraterCatcher> HostCatcher;
	double Farthest = 0;
	double Until = 0, Clock = 0;
	int32 Knots = 0;
	/** What FGame::Look saw in the host's game, and what was different in a friend's when that was looked at last. */
	TArray<double> Host;
	FString Differs;

	/** Holds a friend's game between two levels, as a slow computer would. */
	FDelegateHandle Halfway;

	/** Whether a level may follow another one without cutting the lines, which the editor does not let its games do by itself. */
	static void LetThemTravel(bool bLet) { IConsoleManager::Get().FindConsoleVariable(TEXT("net.AllowPIESeamlessTravel"))->Set(bLet); }

	BEFORE_EACH()
	{
		LetThemTravel(true);
		CheckSeconds = GetDefault<UKraterTuning>()->GroundCheckSeconds; // not where it is declared: the first of these objects is made while the module loads
		ShakerWind = GetDefault<UKraterTuning>()->ShakerWind;
		GroundShare = GetDefault<UKraterTuning>()->GroundShare;
		FNetworkComponentBuilder<FGame>().WithClients(1).AsListenServer().WithGameMode(AKraterPitGameMode::StaticClass()).WithGameInstanceClass(UGameInstance::StaticClass()).Build(Network);
	}

	AFTER_EACH()
	{
		LetThemTravel(false);
		FWorldDelegates::OnSeamlessTravelTransition.Remove(Halfway);
		GetMutableDefault<UKraterTuning>()->GroundCheckSeconds = CheckSeconds;
		GetMutableDefault<UKraterTuning>()->ShakerWind = ShakerWind;
		GetMutableDefault<UKraterTuning>()->GroundShare = GroundShare;
		if (!Differs.IsEmpty())
		{
			TestRunner->AddError(TEXT("The friend's game had something else:") + Differs);
		}
	}

	FPIENetworkComponent<FGame>& ThenAllAreIn()
	{
		return Network.UntilClients(TEXT("They have their ground and a body"), [](FGame& Friend) { return Friend.Digger() != nullptr; });
	}

	/**
	 * Puts the friend's body somewhere in both games, in centimetres, and lets it look this way.
	 * What they said of the old place is still on its way then, so it waits a moment. On a busy computer that comes later still and takes them back: then they go again.
	 */
	void PutFriend(const FVector& At, const FRotator& Way)
	{
		Network.ThenServer(TEXT("The friend stands there"), [At](FGame& Host) { Host.Digger(false)->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics); })
		.ThenClient(TEXT("In their own game too"), 0, [this, At, Way](FGame& Friend)
		{
			Friend.Digger()->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
			Friend.Digger()->GetController()->SetControlRotation(Way);
			Until = 0;
		})
		.UntilClient(0, [this](FGame& Friend) { return Wait(Friend, 0.5); })
		.UntilClient(0, [At](FGame& Friend)
		{
			const bool bThere = FVector::Dist2D(Friend.Digger()->GetActorLocation(), At) < 50;
			if (!bThere)
			{
				Friend.Digger()->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
			}
			return bThere;
		})
		.UntilServer(TEXT("And the host has them there"), [At](FGame& Host) { return FVector::Dist2D(Host.Digger(false)->GetActorLocation(), At) < 50; })
		.ThenClient(0, [this](FGame& Friend) { Until = 0; });
	}

	/** The way from the eyes of somebody who stands here to a place, both in centimetres. */
	static FRotator Toward(const FVector& At, const FVector& Place) { return (Place - At - FVector(0, 0, 72)).Rotation(); }

	/** From now on all that the host's game says comes late, so that two can want the same thing before either hears of the other. */
	static void BeSlow(const FGame& Game, int32 Milliseconds)
	{
		FPacketSimulationSettings Slow;
		Slow.PktLag = Milliseconds;
		Game.World->GetNetDriver()->SetPacketSimulationSettings(Slow);
	}

	/** Goes on when the friend has been told this. The line has to be a literal: it is the step's name too, which is not copied. */
	FPIENetworkComponent<FGame>& UntilTheyRead(const TCHAR* Line)
	{
		return Network.UntilClient(Line, 0, [Line](FGame& Friend) { return Friend.Digger()->GetNotice() == Line; });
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

	TEST_METHOD(LobbySeatsStayPutWhenAGuestLeaves)
	{
		ThenAllAreIn().ThenServer(TEXT("Only the host is ready"), [](FGame& Game)
		{
			Game.Digger()->SetLobby(true);
			Game.Digger()->ServerLobbyChoice(0,true);
			Game.Digger(false)->GetPlayerState()->SetPlayerName(TEXT("Ece"));
		})
		.ThenClientJoins()
		.UntilClients(TEXT("Both guests see the same host and named guest"), [](FGame& Game)
		{
			if (!Game.Digger() || !Game.World->GetGameState<AKraterGameState>()) { return false; }
			auto& Crew = Game.Crew();
			return Crew.LobbyMember(0) && Crew.LobbyMember(1) && Crew.LobbyMember(2)
				&& Crew.LobbyMember(1)->GetPlayerName() == TEXT("Ece")
				&& Crew.LobbyMember(0)->GetPawn<AKraterDigger>() && Crew.LobbyMember(0)->GetPawn<AKraterDigger>()->bLobbyReady;
		})
		.ThenClient(TEXT("The newcomer takes the third stand"),1,[this](FGame& Game)
		{
			ASSERT_THAT(IsTrue(Game.Crew().LobbyMember(2) == Game.Digger()->GetPlayerState()));
			ASSERT_THAT(IsFalse(Game.Digger()->bLobbyReady));
			Game.Digger()->ServerLobbyChoice(2,false);
			Game.Digger()->ServerLobbyChoice(2,true);
		})
		.UntilServer(TEXT("The third stand is ready"), [](FGame& Game)
		{
			auto* Pawn = Game.Crew().LobbyMember(2)->GetPawn<AKraterDigger>();
			return Pawn && Pawn->bLobbyReady && Pawn->LobbyPaint == 2;
		})
		.ThenServer([this](FGame& Game)
		{
			ASSERT_THAT(IsFalse(Game.Digger()->CanLaunch()));
			ASSERT_THAT(IsFalse(Game.Crew().LobbyMember(2)->GetPawn<AKraterDigger>()->CanLaunch()));
		})
		.ThenClient(TEXT("The unready player leaves"),0,[](FGame& Game){ GEngine->HandleDisconnect(Game.World, Game.World->GetNetDriver()); })
		.UntilServer(TEXT("The host can launch"), [](FGame& Game){ return !Game.Crew().LobbyMember(1) && Game.Digger()->CanLaunch(); })
		.UntilClient(TEXT("The remaining guest keeps the third stand and colour"),1,[](FGame& Game)
		{
			return !Game.Crew().LobbyMember(1) && Game.Crew().LobbyMember(2) == Game.Digger()->GetPlayerState()
				&& Game.Digger()->LobbyPaint == 2 && Game.Digger()->bLobbyReady;
		});
	}

	TEST_METHOD(LobbyLooksAreIndependent)
	{
		ThenAllAreIn().ThenServer(TEXT("Host looks left"), [](FGame& Game)
		{
			Game.Digger()->SetLobby(true);
			Game.Digger()->ServerLookInLobby(-31,12);
			Game.Digger()->ServerLobbyChoice(0,true);
		})
		.UntilClient(TEXT("The guest sees the room"),0,[](FGame& Game){ return Game.Crew().bInLobby; })
		.ThenClient(TEXT("The guest picks blue and looks right"),0,[](FGame& Game)
		{
			Game.Digger()->ServerLobbyChoice(3,true);
			Game.Digger()->ServerLookInLobby(38,-10);
		})
		.UntilServer(TEXT("The guest has a separate gaze"),[](FGame& Game)
		{
			return Game.Digger(false)->LobbyAim == FIntPoint(38,-10) && Game.Digger(false)->LobbyPaint == 3;
		})
		.ThenServer([this](FGame& Game)
		{
			ASSERT_THAT(IsTrue(Game.Digger()->LobbyAim == FIntPoint(-31,12)));
			ASSERT_THAT(IsFalse(Game.Digger()->CanLaunch()));
		})
		.ThenClient(TEXT("Ready after the change"),0,[](FGame& Game){ Game.Digger()->ServerLobbyChoice(3,true); })
		.UntilServer(TEXT("Both ready"),[](FGame& Game){ return Game.Digger()->CanLaunch(); })
		.ThenServer([this](FGame& Game)
		{
			auto* Keeper = AKraterKeeper::In(*Game.World);
			ASSERT_THAT(IsTrue(Keeper->LaunchLobby(false)));
			ASSERT_THAT(IsFalse(Keeper->LaunchLobby(false)));
		})
		.UntilClient(TEXT("Blue follows the guest into the dig"),0,[](FGame& Game)
		{
			return !Game.Crew().bInLobby && Game.Digger()->GetDesign() == 3;
		});
	}

	TEST_METHOD(AFriendCallsOneSharedSwarm)
	{
		ThenAllAreIn().ThenServer(TEXT("The collection is complete"), [](FGame& Game)
		{
			Game.Crew().Relics.Found = 63;
		});
		PutFriend(FVector(0,-1950,110), FRotator(-35,90,0));
		Network.ThenClient(TEXT("The friend summons the diggers"), 0, [](FGame& Friend)
		{
			Friend.Digger()->ServerSwarm(FRotator(-35,90,0).Vector());
		})
		.UntilClient(TEXT("The friend sees all the landings"), 0, [](FGame& Friend)
		{
			const FKraterSwarmWork& Team = Friend.Crew().Swarm;
			return Team.Feet.Num() == 12 && Team.Scored == 4095;
		})
		.ThenServer([this](FGame& Game)
		{
			ASSERT_THAT(AreEqual(4095, Game.Crew().Swarm.Scored));
			ASSERT_THAT(IsTrue(Game.Crew().Money > 0));
		});
	}

	TEST_METHOD(TheGalleryIsSharedWithLateArrivals)
	{
		Network.ThenServer(TEXT("The host digs up one relic"), [this](FGame& Host)
		{
			Place = Host.Crew().Relics.Places[0];
			Host.Ground().Dig({ Place, 1.1f, EKraterLayer::VoidGlass });
			ASSERT_THAT(AreEqual(1, Host.Crew().Relics.Found));
		})
		.ThenClientJoins();
		ThenAllAreIn().ThenClients(TEXT("Both see the same piece and place"), [this](FGame& Friend)
		{
			const FKraterRelics& Finds = Friend.Crew().Relics;
			ASSERT_THAT(AreEqual(1, Finds.Found));
			ASSERT_THAT(IsTrue(Finds.Places.Num() == Finds.Count && Finds.Places[0].Equals(Place, .01)));
		});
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

	TEST_METHOD(TheMoonIsTheSameForAllAndForWhoComesLater)
	{
		GetMutableDefault<UKraterTuning>()->GroundCheckSeconds = 1;
		const auto MoonOf = [](const FGame& Game) -> AKraterMoonGround& { return *AKraterMoonGround::Of(*Game.World); };
		const auto Cut = [MoonOf](const FGame& Game, double X) { MoonOf(Game).Dig({ FVector(X, 0, FKraterField::BallMiddle - 19.5), 1.2f, EKraterLayer::VoidGlass }); };
		ThenAllAreIn().ThenServer(TEXT("The ring comes up"), [](FGame& Host)
		{
			FKraterLoad Sold;
			Sold.Ground[EKraterLayer::Clay] = 500;
			Host.Crew().Moon.Add(Sold, *GetDefault<UKraterTuning>());
			Host.Crew().Ring.Rise(Host.Crew().GetServerWorldTimeSeconds());
		})
		.UntilServer(TEXT("The host's moon has its ground"), [this, MoonOf](FGame& Host)
		{
			Number = MoonOf(Host).GetField().Hash();
			return MoonOf(Host).GetField().IsMade();
		})
		.UntilClients(TEXT("The friend has the same moon"), [this, MoonOf](FGame& Friend) { return MoonOf(Friend).GetField().IsMade() && MoonOf(Friend).GetField().Hash() == Number; })
		.ThenServer(TEXT("It is dug"), [this, MoonOf, Cut](FGame& Host)
		{
			Host.Crew().Ring.State = FKraterMoonGateWork::Lit;
			Cut(Host, 1);
			Cut(Host, 2);
			Host.Bite(3);
			Host.Crew().Veins.Wake(4, Host.Crew().GetServerWorldTimeSeconds());
			Number = MoonOf(Host).GetField().Hash();
		})
		.UntilClients(TEXT("The friend sees that"), [this, MoonOf](FGame& Friend) { return MoonOf(Friend).GetField().Hash() == Number; })
		.UntilClients(TEXT("And the vein whose light runs"), [](FGame& Friend) { return Friend.Crew().Veins.IsAwake(4) && Friend.Crew().Veins.GetFlow(4, Friend.Crew().GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()) > 0; })
		.ThenClients(TEXT("Theirs goes wrong"), [this, MoonOf, Cut](FGame& Friend)
		{
			Cut(Friend, -2);
			ASSERT_THAT(AreNotEqual(Number, MoonOf(Friend).GetField().Hash()));
		})
		.UntilClients(TEXT("It is right again"), [this, MoonOf](FGame& Friend) { return MoonOf(Friend).GetField().Hash() == Number; })
		.ThenClientJoins();
		ThenAllAreIn().ThenClients(TEXT("Who comes later has it too"), [this, MoonOf](FGame& Friend) { ASSERT_THAT(AreEqual(Number, MoonOf(Friend).GetField().Hash())); ASSERT_THAT(IsTrue(Friend.Crew().Veins.IsAwake(4))); });
	}

	TEST_METHOD(TheBreakingMoonLetsNobodyBehind)
	{
		GetMutableDefault<UKraterTuning>()->QuakeLasts = 10;
		const auto CountUp = [](const FGame& Game)
		{
			int32 Up = 0;
			for (TActorIterator<AKraterDigger> It(Game.World); It; ++It)
			{
				Up += It->IsOnMoon();
			}
			return Up;
		};
		ThenAllAreIn().ThenServer(TEXT("Both are on the moon"), [](FGame& Host)
		{
			AKraterGameState& Crew = Host.Crew();
			FKraterLoad Sold;
			Sold.Ground[EKraterLayer::Clay] = 500;
			Crew.Moon.Add(Sold, *GetDefault<UKraterTuning>());
			Crew.Ring.State = FKraterMoonGateWork::Lit;
			int32 Nth = 0;
			for (TActorIterator<AKraterDigger> It(Host.World); It; ++It)
			{
				const FVector Up = FRotator(20, 40 * Nth++, 0).Vector(), Place = FKraterMoonPlace::GetMiddle() + Up * (FKraterMoonPlace::Radius * 100 + 130);
				It->PutAt(Place, FKraterMoonPlace::Stand(Place).Rotator());
			}
		})
		.UntilClients(TEXT("The friend sees both there"), [CountUp](FGame& Friend) { return CountUp(Friend) == 2; })
		.ThenServer(TEXT("The heart burns"), [](FGame& Host) { Host.Crew().Veins.bHeart = true; })
		.UntilClients(TEXT("It quakes for the friend as well"), [](FGame& Friend) { return Friend.Crew().Star.GetStrength(Friend.Crew().GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()) > 0.1f; })
		.ThenServer(TEXT("The host walks home, and that is not the end of it"), [this](FGame& Host)
		{
			for (TActorIterator<AKraterDigger> It(Host.World); It; ++It)
			{
				if (It->IsLocallyControlled())
				{
					It->PutAt(FVector(0, -1500, 100), FRotator::ZeroRotator);
				}
			}
			ASSERT_THAT(IsTrue(Host.Crew().Star.State == FKraterStarWork::Quakes));
		})
		.UntilServer(TEXT("Once the time is over the friend is fetched"), [CountUp](FGame& Host) { return Host.Crew().Star.State == FKraterStarWork::Empty && CountUp(Host) == 0; }, FTimespan::FromSeconds(15))
		.UntilClients(TEXT("And sees it so"), [CountUp](FGame& Friend) { return Friend.Crew().Star.State == FKraterStarWork::Empty && CountUp(Friend) == 0; });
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
			Game.Crew().Gate.Stored = 0; // so that it fills while this lasts
			Game.Crew().Moles[0]->GetHopper().Kg = 1000; // for the drone: it has no belt
			Game.Crew().Stock.Held[EKraterMachine::Hoist] = 1;
			Game.Digger()->FindComponentByClass<UKraterBuilder>()->Take(EKraterMachine::Hoist);
		})
		.UntilServer(TEXT("They work"), [this](FGame& Game) { return Wait(Game, 3); })
		.ThenServer([this](FGame& Game) { ASSERT_THAT(AreEqual(EKraterMachine::Count, Game.CountMachines())); })
		.ThenClientJoins();
		ThenAllAreIn().UntilClients(TEXT("Theirs stand, without the one in the hand"), [this](FGame& Friend) { return Friend.HasOneOfEach() && Friend.CountMachines() == EKraterMachine::Count - 1; })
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
			ASSERT_THAT(IsTrue(Game.Crew().Nests[0]->GetAway() > 0, TEXT("a drone has set off")));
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
			Crew.Gates.Empty();
			Crew.Nests.Empty();
			Crew.Catchers.Empty();
			Crew.Lasers.Empty();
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
			return Friend.CountMachines() == 0 && Crew.Hoists.IsEmpty() && Crew.Shakers.IsEmpty() && Crew.Bores.IsEmpty() && Crew.Moles.IsEmpty() && Crew.Gates.IsEmpty() && Crew.Nests.IsEmpty() && Crew.Catchers.IsEmpty() && Crew.Lasers.IsEmpty() && Crew.Belt.Lines[0].Ends.IsEmpty() && Crew.Belt.Lines[1].Ends.IsEmpty();
		});
	}

	TEST_METHOD(AFriendSendsTheBridgeCraneOn)
	{
		ThenAllAreIn().ThenServer(TEXT("There is a bridge crane"), [this](FGame& Game)
		{
			AKraterBridge* Bridge = KraterTest::BuildBridge(*Game.World);
			Until = Bridge->GetStop();
			const FVector2D Post = FKraterBridgeWork::GetPost(Bridge->GetSpot());
			Place = FVector(Post * 100, 110) + FVector(100, 0, 0);
		})
		.UntilClient(0, [](FGame& Friend) { return KraterTest::BridgeOf(Friend.Crew()) != nullptr; })
		.ThenServer([this](FGame& Game) { Game.Digger(false)->ServerMoveBridge(KraterTest::BridgeOf(Game.Crew()), false); })
		.ThenServer(TEXT("From far away it does not listen"), [this](FGame& Game) { ASSERT_THAT(IsNear(Until, KraterTest::BridgeOf(Game.Crew())->GetStop(), 0.01)); Game.Digger(false)->SetActorLocation(Place); })
		.UntilClient(0, [this](FGame& Friend) { return Friend.Digger()->GetPostInReach() != nullptr; })
		.ThenClient(TEXT("They press the button"), 0, [](FGame& Friend) { Friend.Digger()->ServerMoveBridge(KraterTest::BridgeOf(Friend.Crew()), false); })
		.UntilClient(TEXT("The bucket goes on there too"), 0, [this](FGame& Friend)
		{
			const AKraterBridge& Bridge = *KraterTest::BridgeOf(Friend.Crew());
			const double Step = GetDefault<UKraterTuning>()->BridgeStep;
			return FMath::IsNearlyEqual(Bridge.GetStop(), Until + Step, 0.01) && FMath::IsNearlyEqual(FVector::Dist2D(Bridge.GetBucketPlace(), Bridge.GetActorLocation()) / 100, Until + Step, 0.05);
		});
	}

	TEST_METHOD(AFriendSwingsTheBoomOfAHoist)
	{
		const FKraterHoistSpot Spot = FKraterHoistSpot::Plan(FVector2D(12, -31), 0, *GetDefault<UKraterTuning>()); // where BuildOne puts it
		ThenAllAreIn().ThenServer(TEXT("There is a hoist"), [this](FGame& Game) { ASSERT_THAT(IsTrue(KraterTest::BuildOne(*Game.World, EKraterMachine::Hoist))); })
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Hoists.Num() == 1; });
		PutFriend(FVector(Spot.Hopper, 1.1) * 100 + FVector(0, -190, 0), FRotator(0, 90, 0));
		Network.ThenClient(TEXT("They swing its boom"), 0, [](FGame& Friend) { Friend.Digger()->Swing(); })
		.UntilClient(TEXT("It goes to the side there too"), 0, [Spot](FGame& Friend)
		{
			const FKraterHoistSpot Next = FKraterHoistSpot::Plan(Spot.Hopper, 1, *GetDefault<UKraterTuning>());
			return FVector::Dist2D(Friend.Crew().Hoists[0]->GetBucketPlace(), FVector(Next.Bucket * 100, 0)) < 10;
		}, FTimespan::FromSeconds(20));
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
		PutFriend(FVector(500, -1500, 100), FRotator(-50, 90, 0));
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
		PutFriend(FVector(500, -1500, 100), FRotator(-50, 90, 0));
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
		PutFriend(FVector(500, -1500, 100), FRotator(0, 90, 0));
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

	/** How long each frame took in which Host got a number. */
	TArray<double> Frames;
	/** Where the friend's eye was in each. */
	TArray<double> Eyes;

	TEST_METHOD(AFriendWhoDigsUnderTheirFeetIsNotThrownAbout)
	{
		Network.ThenServer(TEXT("What the host sends comes late"), [](FGame& Game) { BeSlow(Game, 100); });
		ThenAllAreIn();
		PutFriend(FVector(500, -1500, 100), FRotator(-88, 90, 0));
		Network.UntilClient(TEXT("They dig straight down"), 0, [this](FGame& Friend)
		{
			AKraterDigger* Digger = Friend.Digger();
			Digger->SetDigging(true);
			Host.Add(Digger->GetActorLocation().Z);
			Eyes.Add(Digger->GetEye().Z);
			Frames.Add(Friend.World->GetDeltaSeconds());
			return Wait(Friend, 4);
		})
		.ThenClient(TEXT("They went down evenly"), 0, [this](FGame& Friend)
		{
			Friend.Digger()->SetDigging(false);
			int32 Jolts = 0;
			for (int32 N = 1; N < Host.Num(); N++)
			{
				const double Even = FMath::Max(8.0, 500 * Frames[N]), Down = Host[N - 1] - Host[N]; // a fall this short is slower than 5 m a second
				Jolts += FMath::Abs(Eyes[N] - Eyes[N - 1]) > Even;
				Jolts += Down < -Even || Down > GetDefault<UKraterTuning>()->StepUp * 100 + Even; // the legs may take a stair down at once, which the eye does not show
			}
			ASSERT_THAT(IsTrue(Host[0] - Host.Last() > 100, FString::Printf(TEXT("%.0f cm down"), Host[0] - Host.Last())));
			ASSERT_THAT(IsTrue(Jolts == 0, FString::Printf(TEXT("%d jolts"), Jolts)));
		});
	}

	/** A hollow twelve metres under the claim with the friend in it, and this much in their tank. */
	void PutFriendBelow(float Full)
	{
		static const FVector Hollow(2, -14, -12);
		ThenAllAreIn().ThenServer(TEXT("A hollow far down"), [this](FGame& Game)
		{
			Game.Ground().Dig({ Hollow, 3, EKraterLayer::VoidGlass });
			Number = Game.Number();
		})
		.UntilClient(TEXT("It is in the friend's game too"), 0, [this](FGame& Friend) { return Friend.Number() == Number; });
		PutFriend(Hollow * 100, FRotator(0, 0, 0));
		Network.ThenServer([Full](FGame& Game)
		{
			FKraterFuel Fuel;
			Fuel.Full = Full;
			Game.Digger(false)->SetFuel(Fuel);
			FKraterLoad Bag;
			Bag.Kg = 40;
			Game.Digger(false)->SetBag(Bag);
		});
	}

	TEST_METHOD(EachBurnsTheirOwnFuelAndTheJetpackMore)
	{
		PutFriendBelow(0.9f);
		Network.UntilClient(TEXT("They stand there"), 0, [this](FGame& Friend) { return Wait(Friend, 1); })
		.ThenServer([this](FGame& Game) { Place.X = Game.Digger(false)->GetFuel().Full; Until = 0; })
		.UntilServer([this](FGame& Game) { return Wait(Game, 1); })
		.ThenServer(TEXT("The host's game has burned some of it"), [this](FGame& Game)
		{
			Place.Y = Game.Digger(false)->GetFuel().Full;
			ASSERT_THAT(IsTrue(Place.Y < Place.X, FString::Printf(TEXT("%.4f and before that %.4f"), Place.Y, Place.X)));
			ASSERT_THAT(IsNear(1.f, Game.Digger()->GetFuel().Full, 0.0001f));
		})
		.ThenClient(TEXT("They fly"), 0, [this](FGame& Friend) { Friend.Digger()->SetJumping(true); Until = 0; })
		.UntilServer(TEXT("The host's game hears of it"), [](FGame& Game) { return Game.Digger(false)->GetLegs().IsJetting(); })
		.ThenServer([this](FGame& Game) { Place.Z = Game.Digger(false)->GetFuel().Full; })
		.UntilServer([this](FGame& Game) { return Wait(Game, 1); })
		.ThenServer(TEXT("That burns much more"), [this](FGame& Game)
		{
			const double Flying = Place.Z - Game.Digger(false)->GetFuel().Full, Standing = Place.X - Place.Y;
			ASSERT_THAT(IsTrue(Flying > Standing * 3, FString::Printf(TEXT("%.4f and standing %.4f"), Flying, Standing)));
			Place.X = Game.Digger(false)->GetFuel().Full;
		})
		.ThenClient(TEXT("Their own game shows it"), 0, [this](FGame& Friend)
		{
			Friend.Digger()->SetJumping(false);
			ASSERT_THAT(IsNear(Place.X, double(Friend.Digger()->GetFuel().Full), 0.02));
			ASSERT_THAT(IsTrue(Friend.Digger()->GetWayHome() > 0, TEXT("and what the way home takes")));
		});
	}

	TEST_METHOD(AFriendWhoRunsDryIsBroughtHomeAndStaysThere)
	{
		PutFriendBelow(0.02f);
		Network.ThenClient(TEXT("They dig, with a screen open"), 0, [this](FGame& Friend)
		{
			Friend.Digger()->SetDigging(true);
			Friend.Digger()->StepUp(EKraterShop::Friends);
			Until = 0;
		})
		.UntilClient(TEXT("They run dry"), 0, [](FGame& Friend) { return Friend.Digger()->GetFuel().IsOut(); })
		.UntilClient(0, [this](FGame& Friend) { return Wait(Friend, 0.3); })
		.ThenClient(TEXT("Their hands do nothing"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsFalse(Friend.Digger()->InputEnabled()));
			ASSERT_THAT(IsFalse(Friend.Digger()->GetLegs().Does(EKraterDoing::Digs)));
			ASSERT_THAT(IsTrue(Friend.Digger()->GetShop() == EKraterShop::None));
			ASSERT_THAT(IsTrue(Friend.Digger()->GetDepth() > 8));
		})
		.UntilClient(TEXT("They wake"), 0, [](FGame& Friend) { return !Friend.Digger()->GetFuel().IsOut(); })
		.ThenClient(TEXT("In front of the pump, with an empty tank and half of the bag"), 0, [this](FGame& Friend)
		{
			AKraterDigger* Digger = Friend.Digger();
			Place = Digger->GetActorLocation();
			ASSERT_THAT(IsTrue(Digger->GetDepth() == 0 && Digger->GetStationInReach(EKraterStation::Fuel) != nullptr, Place.ToString()));
			ASSERT_THAT(IsNear(129.0, FRotator::NormalizeAxis(Digger->GetControlRotation().Yaw) * -1, 25.0));
			ASSERT_THAT(IsNear(0.f, Digger->GetFuel().Full, 0.0001f));
			ASSERT_THAT(IsNear(20.0, Digger->GetBag().Kg, 0.01));
			Until = 0;
		})
		.UntilClient(TEXT("They walk on from there"), 0, [this](FGame& Friend) { return Walk(Friend.Digger()); })
		.ThenClient(0, [this](FGame& Friend)
		{
			const double Way = FVector::Dist2D(Friend.Digger()->GetActorLocation(), Place);
			ASSERT_THAT(IsTrue(Friend.Digger()->InputEnabled()));
			ASSERT_THAT(IsTrue(Way > 200 && Way < 800, FString::Printf(TEXT("%.0f cm"), Way)));
			Place = Friend.Digger()->GetActorLocation();
		})
		.ThenServer(TEXT("The host sees them there"), [this](FGame& Game)
		{
			ASSERT_THAT(IsTrue(FVector::Dist(Game.Digger(false)->GetActorLocation(), Place) < 20, Game.Digger(false)->GetActorLocation().ToString()));
			ASSERT_THAT(IsNear(1.f, Game.Digger()->GetFuel().Full, 0.0001f));
		});
	}

	/** Where the plugs of a station are that are not on their hook. */
	static TArray<FVector> PlugsInUse(const FGame& Game, int32 Kind)
	{
		TArray<FVector> Places;
		for (TActorIterator<AKraterStation> It(Game.World); It; ++It)
		{
			for (const FKraterHose& Hose : It->GetHoses())
			{
				if (It->GetKind() == Kind && Hose.Plug->IsVisible() && !Hose.Plug->GetComponentLocation().Equals(It->GetHook().GetLocation(), 5))
				{
					Places.Add(Hose.Plug->GetComponentLocation());
				}
			}
		}
		return Places;
	}

	TEST_METHOD(AFriendFillsTheirOwnTankAndBothSeeTheHose)
	{
		const FVector Middle(0, -2820, 110);
		ThenAllAreIn();
		PutFriend(Middle, FRotator(0, -90, 0));
		Network.ThenServer(TEXT("Both have used half of what they had, and the host is not at the stations"), [](FGame& Game)
		{
			for (AKraterDigger* Digger : { Game.Digger(), Game.Digger(false) })
			{
				FKraterFuel Fuel;
				Fuel.Full = 0.5f;
				Digger->SetFuel(Fuel);
				FKraterBattery Battery;
				Battery.Full = 0.5f;
				Digger->SetBattery(Battery);
			}
			Game.Digger()->SetActorLocation(FVector(0, -2300, 110));
		})
		.UntilClient(TEXT("Their own game knows"), 0, [](FGame& Friend) { return FMath::IsNearlyEqual(Friend.Digger()->GetFuel().Full, 0.5f) && FMath::IsNearlyEqual(Friend.Digger()->GetBattery().Full, 0.5f); })
		.ThenClient(TEXT("They turn to the pump"), 0, [](FGame& Friend) { Friend.Digger()->GetController()->SetControlRotation(FRotator(0, -155, 0)); })
		.UntilClient(0, [](FGame& Friend) { return Friend.Digger()->GetPlaceInSight() == Friend.Digger()->GetStationInReach(EKraterStation::Fuel); })
		.ThenClient(TEXT("They press the key, and turn to the charger"), 0, [](FGame& Friend) { Friend.Digger()->Use(); Friend.Digger()->GetController()->SetControlRotation(FRotator(0, -25, 0)); })
		.UntilClient(0, [](FGame& Friend) { return Friend.Digger()->GetPlaceInSight() == Friend.Digger()->GetStationInReach(EKraterStation::Charge); })
		.ThenClient(TEXT("And press it there"), 0, [this](FGame& Friend) { Friend.Digger()->Use(); Until = 0; })
		.UntilServer(TEXT("Both fill up"), [](FGame& Game) { return Game.Digger(false)->IsFilling(EKraterStation::Fuel) && Game.Digger(false)->IsFilling(EKraterStation::Charge); })
		.UntilServer([this](FGame& Game) { return Wait(Game, 0.7); })
		.ThenServer(TEXT("The host sees both in the friend's robot"), [this](FGame& Game)
		{
			for (int32 Kind = 0; Kind < EKraterStation::Count; Kind++)
			{
				const TArray<FVector> Plugs = PlugsInUse(Game, Kind);
				ASSERT_THAT(AreEqual(1, Plugs.Num()));
				ASSERT_THAT(IsTrue(FVector::Dist(Plugs[0], Game.Digger(false)->GetPort(Kind).GetLocation()) < 5 && FVector::Dist(Plugs[0], Game.Digger(false)->GetActorLocation()) < 80, Plugs[0].ToString()));
			}
			Until = 0;
		})
		.ThenClient(TEXT("And the friend their own"), 0, [this](FGame& Friend) { ASSERT_THAT(IsTrue(PlugsInUse(Friend, EKraterStation::Fuel).Num() == 1 && PlugsInUse(Friend, EKraterStation::Charge).Num() == 1)); })
		.UntilClient(TEXT("Both are full"), 0, [](FGame& Friend) { return Friend.Digger()->GetFuel().Full == 1 && Friend.Digger()->GetBattery().Full == 1; })
		.UntilClient(TEXT("The plugs go back"), 0, [this](FGame& Friend) { return PlugsInUse(Friend, EKraterStation::Fuel).IsEmpty() && PlugsInUse(Friend, EKraterStation::Charge).IsEmpty(); })
		.ThenServer(TEXT("The host's own have stayed as they were"), [this](FGame& Game)
		{
			ASSERT_THAT(IsNear(0.5f, Game.Digger()->GetFuel().Full, 0.0001f));
			ASSERT_THAT(IsNear(0.5f, Game.Digger()->GetBattery().Full, 0.0001f));
			ASSERT_THAT(IsTrue(PlugsInUse(Game, EKraterStation::Fuel).IsEmpty()));
		});
	}

	TEST_METHOD(AHeadLampThatIsTurnedOffIsDarkInBothGames)
	{
		const auto Shines = [](const AKraterDigger* Digger) { return Digger->FindComponentByClass<USpotLightComponent>()->IsVisible(); };
		PutFriendBelow(0.9f);
		Network.UntilServer([this](FGame& Game) { return Wait(Game, 1); })
		.ThenServer(TEXT("Lit, it takes from the battery"), [this, Shines](FGame& Game)
		{
			ASSERT_THAT(IsTrue(Shines(Game.Digger(false)) && Game.Digger(false)->GetBattery().Full < 1));
		})
		.ThenClient(TEXT("They turn it off"), 0, [this, Shines](FGame& Friend) { Friend.Digger()->SwitchLamp(); })
		.UntilServer(TEXT("The host sees it go out"), [Shines](FGame& Game) { return !Game.Digger(false)->GetBattery().bOn && !Shines(Game.Digger(false)); })
		.ThenServer([this](FGame& Game) { Place.X = Game.Digger(false)->GetBattery().Full; Until = 0; })
		.UntilServer([this](FGame& Game) { return Wait(Game, 1); })
		.ThenServer(TEXT("It takes nothing now, and the host's own is still lit"), [this, Shines](FGame& Game)
		{
			ASSERT_THAT(IsNear(Place.X, double(Game.Digger(false)->GetBattery().Full), 0.00001));
			ASSERT_THAT(IsTrue(Shines(Game.Digger())));
		})
		.ThenClient(TEXT("Off in their own game too, and on again"), 0, [this, Shines](FGame& Friend)
		{
			ASSERT_THAT(IsFalse(Shines(Friend.Digger())));
			Friend.Digger()->SwitchLamp();
		})
		.UntilServer(TEXT("The host sees it again"), [Shines](FGame& Game) { return Shines(Game.Digger(false)); });
	}

	TEST_METHOD(TwoWhoRunDryTogetherWakeBesideEachOther)
	{
		PutFriendBelow(0.001f);
		Network.ThenServer(TEXT("The host is down there too"), [this](FGame& Game)
		{
			Game.Digger()->SetActorLocation(Game.Digger(false)->GetActorLocation() + FVector(120, 0, 0), false, nullptr, ETeleportType::TeleportPhysics);
			Game.Digger()->SetFuel(Game.Digger(false)->GetFuel());
			Place.X = MAX_dbl;
		})
		.UntilServer(TEXT("Both run dry"), [](FGame& Game) { return Game.Digger()->GetFuel().IsOut() && Game.Digger(false)->GetFuel().IsOut(); })
		.UntilServer(TEXT("Both wake"), [this](FGame& Game)
		{
			if (Game.Digger()->GetDepth() == 0 && Game.Digger(false)->GetDepth() == 0)
			{
				Place.X = FMath::Min(Place.X, FVector::Dist2D(Game.Digger()->GetActorLocation(), Game.Digger(false)->GetActorLocation()));
			}
			return !Game.Digger()->GetFuel().IsOut() && !Game.Digger(false)->GetFuel().IsOut();
		})
		.UntilServer([this](FGame& Game) { return Wait(Game, 1); })
		.ThenServer(TEXT("Each has a place"), [this](FGame& Game)
		{
			const FVector One = Game.Digger()->GetActorLocation(), Other = Game.Digger(false)->GetActorLocation();
			ASSERT_THAT(IsTrue(Game.Digger()->GetStationInReach(EKraterStation::Fuel) && Game.Digger(false)->GetStationInReach(EKraterStation::Fuel)));
			ASSERT_THAT(IsTrue(Place.X >= GetDefault<UKraterTuning>()->BodyRadius * 200 - 1 && Place.X < 1000, FString::Printf(TEXT("%.0f cm apart at the nearest"), Place.X)));
			ASSERT_THAT(IsTrue(FMath::Abs(One.Z - Other.Z) < 50, TEXT("side by side and not on top")));
			Place = Other;
		})
		.ThenClient(TEXT("The friend is there in their own game"), 0, [this](FGame& Friend) { ASSERT_THAT(IsTrue(FVector::Dist(Friend.Digger()->GetActorLocation(), Place) < 20, Friend.Digger()->GetActorLocation().ToString())); });
	}

	TEST_METHOD(AFriendSellsForTheWholeCrew)
	{
		ThenAllAreIn().ThenServer(TEXT("The friend has a full bag"), [this](FGame& Game)
		{
			AKraterDigger* Digger = Game.Digger(false);
			FKraterLoad& Bag = *FindFProperty<FStructProperty>(AKraterDigger::StaticClass(), TEXT("Bag"))->ContainerPtrToValuePtr<FKraterLoad>(Digger); // nobody but the digging fills it in the game
			Bag = { 20, 100 };
			Bag.Ground[EKraterLayer::Clay] = 20;
			Place.X = Game.Crew().Money;
		});
		PutFriend(FVector(0, -2790, 110), FRotator(-8, -90, 0));
		Network.UntilClient(0, [this](FGame& Friend) { return Friend.Digger()->GetBag().Kg > 19 && Friend.Digger()->GetFurnaceInReach(); })
		.ThenClient(TEXT("They empty it into the furnace"), 0, [this](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilClient(TEXT("It is empty"), 0, [this](FGame& Friend) { return Friend.Digger()->GetBag().Kg == 0; })
		.UntilClient(TEXT("The crew's money is up"), 0, [this](FGame& Friend) { return FMath::IsNearlyEqual(Friend.Crew().Money, Place.X + 100 * Friend.Crew().GetSale(), 0.01); })
		.UntilClient(TEXT("And the clay is in the moon that both see"), 0, [](FGame& Friend)
		{
			const TArray<FKraterMoonBand>& Bands = Friend.Crew().Moon.Bands;
			return Bands.Num() == 1 && Bands[0].Layer == EKraterLayer::Clay && FMath::IsNearlyEqual(Bands[0].Kg, 20, 0.01);
		});
	}

	TEST_METHOD(TwoCannotSpendTheSameMoney)
	{
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		const double Tool = *FKraterUpgrades::Price(EKraterUpgrade::Tool, 1, Tune), Bag = *FKraterUpgrades::Price(EKraterUpgrade::Bag, 1, Tune), Enough = FMath::Max(Tool, Bag);
		ThenAllAreIn().ThenServer(TEXT("There is money for one thing"), [Enough](FGame& Game) { Game.Crew().Money = Enough; })
		.UntilClient(0, [Enough](FGame& Friend) { return Friend.Crew().Money == Enough; });
		PutFriend(FVector(720, -3300, 90), FRotator(-12, -127, 0));
		Network.ThenServer(TEXT("The host buys a tool"), [this](FGame& Game)
		{
			BeSlow(Game, 200);
			Game.Digger()->SetActorLocation(FVector(600, -3300, 90));
			Game.Digger()->GetController()->SetControlRotation(FRotator(-12,-90,0));
			Game.Digger()->Use();
			ASSERT_THAT(IsTrue(Game.Digger()->Buy(EKraterUpgrade::Tool)));
		})
		.ThenClient(TEXT("The friend buys a bag before they hear of that"), 0, [this, Enough](FGame& Friend)
		{
			ASSERT_THAT(IsNear(Enough, Friend.Crew().Money, 0.001));
			Friend.Digger()->Use();
			ASSERT_THAT(IsTrue(Friend.Digger()->Buy(EKraterUpgrade::Bag)));
		});
		UntilTheyRead(TEXT("Para az önce harcandı")).ThenServer(TEXT("Only the tool has been sold"), [this, Enough, Tool](FGame& Game)
		{
			ASSERT_THAT(AreEqual(2, Game.Crew().Upgrades.Level[EKraterUpgrade::Tool]));
			ASSERT_THAT(AreEqual(1, Game.Crew().Upgrades.Level[EKraterUpgrade::Bag]));
			ASSERT_THAT(IsNear(Enough - Tool, Game.Crew().Money, 0.001));
		});
	}

	TEST_METHOD(QuickBenchExitRestoresGuestHUD)
	{
		ThenAllAreIn();
		PutFriend(FVector(600, -3345, 90), FRotator(-25, -90, 0));
		Network.ThenClient(0, [this](FGame& Friend)
		{
			auto* Player = Friend.World->GetFirstPlayerController();
			for (int32 N = 0; N < 3; ++N)
			{
				Friend.Digger()->Use();
				ASSERT_THAT(IsTrue(Friend.Digger()->GetShop() == EKraterShop::Bench));
				ASSERT_THAT(IsFalse(AKraterHUD::IsGameplayView(*Friend.Digger(), *Player)));
				Friend.Digger()->LeaveShop();
				ASSERT_THAT(IsTrue(AKraterHUD::IsGameplayView(*Friend.Digger(), *Player)));
			}
		});
	}

	TEST_METHOD(TwoWhoBuyTheSameStepPayForItOnce)
	{
		constexpr double Rich = 1e6;
		const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
		const double Level = *FKraterUpgrades::Price(EKraterUpgrade::Hoist, 1, Tune), Lock = Tune.MachinePrice[EKraterMachine::Shaker].Open;
		ThenAllAreIn().ThenServer([](FGame& Game) { Game.Crew().Money = Rich; })
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Money == Rich; });
		PutFriend(FVector(1380, -3640, 110), FRotator(0, -90, 0));
		Network.ThenServer(TEXT("The host opens a lock, and makes the hoists better"), [this](FGame& Game)
		{
			BeSlow(Game, 200);
			Game.Digger()->SetActorLocation(FVector(1180, -3640, 110));
			Game.Digger()->GetController()->SetControlRotation(FRotator(-12,-90,0));
			Game.Digger()->Use();
			ASSERT_THAT(IsTrue(Game.Digger()->BuyMachine(EKraterMachine::Shaker) && Game.Digger()->Buy(EKraterUpgrade::Hoist)));
		})
		.ThenClient(TEXT("The friend opens the same lock"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsFalse(Friend.Crew().Stock.bOpen[EKraterMachine::Shaker] != 0));
			Friend.Digger()->Use();
			ASSERT_THAT(IsTrue(Friend.Digger()->BuyMachine(EKraterMachine::Shaker)));
		});
		UntilTheyRead(TEXT("Bu az önce alındı")).ThenClient(TEXT("And buys the level that they saw"), 0, [](FGame& Friend)
		{
			Friend.Digger()->Say(FString(), false);
			Friend.Digger()->ServerBuy(EKraterUpgrade::Hoist, 1);
		});
		UntilTheyRead(TEXT("Bu az önce alındı")).ThenServer(TEXT("Each has been paid for once"), [this, Level, Lock](FGame& Game)
		{
			ASSERT_THAT(AreEqual(0, Game.Crew().Stock.Owned[EKraterMachine::Shaker]));
			ASSERT_THAT(AreEqual(2, Game.Crew().Upgrades.Level[EKraterUpgrade::Hoist]));
			ASSERT_THAT(IsNear(Rich - Level - Lock, Game.Crew().Money, 0.001));
		});
	}

	TEST_METHOD(ASecondClickBeforeTheAnswerBuysNothingMore)
	{
		ThenAllAreIn().ThenServer([](FGame& Game) { BeSlow(Game, 200); Game.Crew().Money = 1e6; })
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Money == 1e6; });
		PutFriend(FVector(600, -3300, 90), FRotator(0, -90, 0));
		Network.ThenClient(TEXT("They click twice"), 0, [this](FGame& Friend)
		{
			Friend.Digger()->Use();
			ASSERT_THAT(IsTrue(Friend.Digger()->Buy(EKraterUpgrade::Bag)));
			ASSERT_THAT(IsFalse(Friend.Digger()->Buy(EKraterUpgrade::Bag)));
			Until = 0;
		})
		.UntilClient(TEXT("They have it, and nobody tells them that somebody was faster"), 0, [this](FGame& Friend) { return Friend.Crew().Upgrades.Level[EKraterUpgrade::Bag] == 2 && Wait(Friend, 0.5); })
		.ThenClient(TEXT("The next one can be bought then"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(AreEqual(FString(), Friend.Digger()->GetNotice()));
			ASSERT_THAT(IsTrue(Friend.Digger()->Buy(EKraterUpgrade::Bag)));
		})
		.UntilServer([](FGame& Game) { return Game.Crew().Upgrades.Level[EKraterUpgrade::Bag] == 3; });
	}

	TEST_METHOD(WhatWasRefusedCanBeAskedForAgain)
	{
		ThenAllAreIn().ThenServer([](FGame& Game) { BeSlow(Game, 200); Game.Crew().Money = 1e6; })
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Money == 1e6; });
		PutFriend(FVector(600, -3300, 90), FRotator(0, -90, 0));
		Network.ThenServer(TEXT("The money is gone"), [](FGame& Game) { Game.Crew().Money = 0; })
		.ThenClient(TEXT("The friend does not know yet"), 0, [this](FGame& Friend)
		{
			Friend.Digger()->Use();
			ASSERT_THAT(IsTrue(Friend.Digger()->Buy(EKraterUpgrade::Bag)));
		});
		UntilTheyRead(TEXT("Para az önce harcandı")).ThenServer(TEXT("There is money again"), [](FGame& Game) { Game.Crew().Money = 1e6; })
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Money == 1e6; })
		.ThenClient(0, [this](FGame& Friend) { ASSERT_THAT(IsTrue(Friend.Digger()->Buy(EKraterUpgrade::Bag))); })
		.UntilServer([](FGame& Game) { return Game.Crew().Upgrades.Level[EKraterUpgrade::Bag] == 2; });
	}

	TEST_METHOD(AFriendBuysAHoistAndLeavesWithItInTheHand)
	{
		const FKraterMachinePrice Price = GetDefault<UKraterTuning>()->MachinePrice[EKraterMachine::Hoist];
		ThenAllAreIn().ThenServer([](FGame& Game) { BeSlow(Game, 100); Game.Crew().Money = 1000; })
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Money == 1000; });
		PutFriend(FVector(1260, -3640, 110), FRotator(0, -90, 0));
		Network.ThenClient(TEXT("They open the lock"), 0, [this](FGame& Friend)
		{
			Friend.Digger()->Use();
			ASSERT_THAT(IsTrue(Friend.Digger()->BuyMachine(EKraterMachine::Hoist)));
		})
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Stock.bOpen[EKraterMachine::Hoist] != 0; })
		.ThenClient(TEXT("They buy one and leave at once"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(Friend.Digger()->BuyMachine(EKraterMachine::Hoist)));
			Friend.Digger()->LeaveShop();
			ASSERT_THAT(AreEqual(0, Friend.Crew().Stock.Held[EKraterMachine::Hoist], TEXT("their game has not heard of it yet")));
		})
		.UntilClient(TEXT("It is in their hand"), 0, [](FGame& Friend) { return Friend.Hands().GetInHand() == EKraterMachine::Hoist; })
		.ThenServer(TEXT("It has been paid for"), [this, Price](FGame& Game)
		{
			ASSERT_THAT(AreEqual(1, Game.Crew().Stock.Owned[EKraterMachine::Hoist]));
			ASSERT_THAT(IsNear(1000.0 - Price.Open - Price.First, Game.Crew().Money, 0.001));
		});
	}

	TEST_METHOD(AFriendBuildsEveryMachineWhereTheySawIt)
	{
		const FVector Bucket(FKraterHoistSpot::Plan(FVector2D(12, -31), 0, *GetDefault<UKraterTuning>()).Bucket * 100, 0);
		const struct { int32 Machine; FVector Stand, Aim; } Jobs[] = {
			{ EKraterMachine::Hoist, FVector(1200, -3460, 110), FVector(1200, -3100, 0) }, { EKraterMachine::Belt, FVector(1200, -3460, 110), FVector(1200, -3100, 0) },
			{ EKraterMachine::Shaker, FVector(-800, -400, 100), FVector(-800, 0, 0) }, { EKraterMachine::Bore, Bucket + FVector(400, 0, 100), Bucket }, { EKraterMachine::Mole, FVector(3450, 500, 110), FVector(3100, 500, 0) },
			{ EKraterMachine::Gate, FVector(-1000, 1200, -250), FVector(-1300, 1200, -370) }, { EKraterMachine::Nest, FVector(-3800, 100, 110), FVector(-3800, 700, 0) },
			{ EKraterMachine::Catcher, FVector(-3800, -100, 110), FVector(-3800, -700, 0) }, { EKraterMachine::Laser, FVector(-1200, -1900, 110), FVector(-1200, -1200, 0) }, { EKraterMachine::Bridge, FVector(3550, -500, 110), FVector(3100, -500, 0) } };
		ThenAllAreIn().ThenServer(TEXT("There is a hole that is deep enough for a gate"), [](FGame& Game)
		{
			for (int32 N = 0; N < 98; N++)
			{
				Game.Ground().Dig({ FVector(-15 + N % 7, 9 + N / 7 % 7, N < 49 ? -0.5 : -2), 1.8f, EKraterLayer::VoidGlass });
			}
		});
		for (const auto& Job : Jobs)
		{
			const int32 Machine = Job.Machine;
			if (Machine == EKraterMachine::Gate)
			{
				const FVector Yard(-1050, -3100, 110);
				PutFriend(Yard, Toward(Yard, FVector(-1000, -3550, 0)));
				Network.ThenServer(TEXT("A gate waits"), [](FGame& Game) { Game.Crew().Stock.Held[EKraterMachine::Gate] = 1; })
				.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Stock.Held[EKraterMachine::Gate] == 1; })
				.ThenClient(0, [this](FGame& Friend)
				{
					Friend.Hands().Take(EKraterMachine::Gate);
					Until = 0;
				})
				.UntilClient(0, [this](FGame& Friend) { return Wait(Friend, 0.2); })
				.ThenClient(TEXT("They build its ring on the surface first"), 0, [this](FGame& Friend)
				{
					ASSERT_THAT(AreEqual(FString(), Friend.Hands().GetProblem()));
					ASSERT_THAT(IsTrue(Friend.Hands().WantsCamp()));
					Friend.Digger()->Build();
				})
				.UntilServer(TEXT("Its first ring stands at once"), [this](FGame& Game)
				{
					Camp = Game.Crew().GetHalfGate() ? Game.Crew().GetHalfGate()->GetCamp() : FVector::ZeroVector;
					return !Camp.IsZero();
				})
				.UntilClients(TEXT("Everybody sees it"), [](FGame& Friend) { return Friend.Crew().GetHalfGate() && Friend.Crew().Stock.Held[EKraterMachine::Gate] == 1; })
				.UntilClient(0, [](FGame& Friend) { return Friend.Digger()->GetNotice().Contains(TEXT("ilk ucu kuruldu")); })
				.ThenClient(TEXT("And the other ring is in the hand"), 0, [this](FGame& Friend)
				{
					ASSERT_THAT(IsTrue(Friend.Hands().GetInHand() == EKraterMachine::Gate && !Friend.Hands().WantsCamp() && FVector::Dist(Friend.Crew().GetHalfGate()->GetCamp(), Camp) < 0.02));
					Friend.Digger()->Say(FString(), false); // or what they were told of this ring would count for the other
				});
			}
			PutFriend(Job.Stand, Toward(Job.Stand, Job.Aim));
			Network.ThenServer(TEXT("One waits to be built"), [Machine](FGame& Game) { Game.Crew().Stock.Held[Machine] = 1; })
			.UntilClient(0, [Machine](FGame& Friend) { return Friend.Crew().Stock.Held[Machine] == 1; })
			.ThenClient(TEXT("The friend takes it in the hand"), 0, [this, Machine](FGame& Friend)
			{
				if (!Friend.Hands().IsBuilding()) // the gate is in it already
				{
					Friend.Hands().Take(Machine);
				}
				Until = 0;
			})
			.UntilClient(0, [this](FGame& Friend) { return Wait(Friend, 0.2); })
			.ThenClient(TEXT("And builds it where it is shown"), 0, [this](FGame& Friend)
			{
				ASSERT_THAT(AreEqual(FString(), Friend.Hands().GetProblem()));
				for (TActorIterator<AKraterMachine> It(Friend.World); It; ++It)
				{
					Place = It->HasAuthority() ? It->GetActorLocation() : Place;
				}
				Friend.Digger()->Build();
				ASSERT_THAT(IsFalse(Friend.Hands().IsBuilding()));
			})
			.UntilClient(TEXT("They are told that it stands"), 0, [](FGame& Friend) { return Friend.Digger()->GetNotice().Contains(TEXT("kuruldu")); })
			.ThenServer(TEXT("It stands there in the host's game"), [this, Machine](FGame& Game)
			{
				ASSERT_THAT(AreEqual(0, Game.Crew().Stock.Held[Machine]));
				bool bThere = Machine == EKraterMachine::Belt;
				for (TActorIterator<AKraterMachine> It(Game.World); It; ++It)
				{
					bThere |= It->GetKind() == Machine && FVector::Dist2D(It->GetActorLocation(), Place) < 1;
				}
				ASSERT_THAT(IsTrue(bThere, FString::Printf(TEXT("machine %d at %s"), Machine, *Place.ToString())));
			})
			.ThenClient(0, [](FGame& Friend) { Friend.Digger()->Say(FString(), false); });
		}
		Network.ThenServer([this](FGame& Game) { ASSERT_THAT(IsTrue(Game.HasOneOfEach() && Game.Crew().GetHoppersWithoutBelt() == 2)); }) // the mole's and the bridge's, on the other side
		.ThenServer(TEXT("The gate's other end is where they wanted it"), [this](FGame& Game) { ASSERT_THAT(IsNear(0, FVector::Dist(Game.Crew().Gates[0]->GetCamp(), Camp), 0.02)); })
		.UntilClients(TEXT("They all stand in the friend's game too"), [this](FGame& Friend) { return Friend.HasOneOfEach() && FVector::Dist(Friend.Crew().Gates[0]->GetCamp(), Camp) < 0.02 && Friend.CountMachines() == EKraterMachine::Count - 1 && Friend.Crew().GetHoppersWithoutBelt() == 2; });
	}

	TEST_METHOD(AFriendSeesADroneFlyWhereTheHostHasItAndTakesItDownOnItsWay)
	{
		ThenAllAreIn().ThenServer(TEXT("A nest and a drill that is full, and the line is slow"), [this](FGame& Game)
		{
			AKraterGameState& Crew = Game.Crew();
			ASSERT_THAT(IsTrue(KraterTest::BuildOne(*Game.World, EKraterMachine::Nest)));
			AKraterBore* Bore = KraterTest::Build(Crew.Bores, *Game.World, FKraterStand::On(Game.Ground().GetField(), FVector(-14, 6, 1), {}));
			Bore->GetLoad().Kg = 100;
			Bore->GetLoad().Value = 1100; // two are paid two thirds of it
			HostNest = Crew.Nests[0];
			BeSlow(Game, 100);
		});
		for (const uint8 Does : { FKraterDrone::Fetches, FKraterDrone::Takes, FKraterDrone::Brings })
		{
			Network.UntilClient(TEXT("It does the next thing in the friend's game"), 0, [this, Does](FGame& Friend)
			{
				if (Friend.Crew().Nests.IsEmpty() || Friend.Crew().Bores.IsEmpty() || !HostNest.IsValid())
				{
					return false;
				}
				const AKraterNest& Nest = *Friend.Crew().Nests[0];
				Farthest = FMath::Max(Farthest, FVector::Dist(Nest.GetDronePlace(0), HostNest->GetDronePlace(0)));
				return Nest.GetWork().Drones[0].State == Does;
			}, FTimespan::FromSeconds(12));
		}
		Network.UntilClient(TEXT("With its load"), 0, [](FGame& Friend) { return Friend.Crew().Nests[0]->GetWork().Drones[0].Load.Kg > 90; });
		PutFriend(FVector(-3800, 520, 110), FRotator(0, 90, 0));
		Network.ThenClient(TEXT("It was never far from where the host has it"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(Farthest > 0 && Farthest < 250, FString::Printf(TEXT("%.0f cm"), Farthest)));
			ASSERT_THAT(IsNotNull(Friend.Digger()->GetNestInReach()));
			Friend.Digger()->TakeDown();
		})
		.UntilServer(TEXT("It is gone, and the load that was in the air is paid for"), [](FGame& Game) { return Game.Crew().Nests.IsEmpty() && Game.Crew().Stock.Held[EKraterMachine::Nest] == 1 && Game.Crew().Money >= 700; })
		.UntilClients(TEXT("In the friend's game too"), [](FGame& Friend) { return Friend.Crew().Nests.IsEmpty() && Friend.Crew().Money >= 700; });
	}

	TEST_METHOD(AFriendSeesTheStoneFallWhereTheHostHasItAndTheMoneyOfTheLaser)
	{
		ThenAllAreIn().ThenServer(TEXT("A catcher that waits no longer, a laser, and the line is slow"), [this](FGame& Game)
		{
			AKraterGameState& Crew = Game.Crew();
			ASSERT_THAT(IsTrue(KraterTest::BuildOne(*Game.World, EKraterMachine::Catcher) && KraterTest::BuildOne(*Game.World, EKraterMachine::Laser)));
			HostCatcher = Crew.Catchers[0];
			HostCatcher->Tick(0);
			HostCatcher->Tick(HostCatcher->GetWait() - GetDefault<UKraterTuning>()->CatchFall - 1); // twice in one moment, as the cheat hurries it
			BeSlow(Game, 100);
		});
		for (const uint8 Does : { FKraterCatcherWork::Falls, FKraterCatcherWork::Grinds })
		{
			Network.UntilClient(TEXT("It does the next thing in the friend's game"), 0, [this, Does](FGame& Friend)
			{
				if (Friend.Crew().Catchers.IsEmpty() || !HostCatcher.IsValid())
				{
					return false;
				}
				const AKraterCatcher& Catcher = *Friend.Crew().Catchers[0];
				if (Catcher.GetWork().State == FKraterCatcherWork::Falls && HostCatcher->GetWork().State == FKraterCatcherWork::Falls && Catcher.GetWait() < 3)
				{
					Farthest = FMath::Max(Farthest, FVector::Dist(Catcher.GetStonePlace(), HostCatcher->GetStonePlace()));
				}
				return Catcher.GetWork().State == Does;
			}, FTimespan::FromSeconds(12));
		}
		Network.UntilClient(TEXT("Its load is there, and the laser cuts and is paid for"), 0, [](FGame& Friend)
		{
			return Friend.Crew().Catchers[0]->GetWork().Hopper.Kg > 50 && Friend.Crew().Lasers[0]->GetWork().State == FKraterLaserWork::Cuts && Friend.Crew().Money > GetDefault<UKraterTuning>()->StartMoney + 1;
		}, FTimespan::FromSeconds(12))
		.ThenClient(TEXT("The stone was never far from where the host has it"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(Farthest > 0 && Farthest < 500, FString::Printf(TEXT("%.0f cm"), Farthest)));
		});
		PutFriend(FVector(-3800, -330, 110), FRotator(0, -90, 0));
		Network.ThenClient(TEXT("They empty its bin"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsNotNull(Friend.Digger()->GetCatcherInReach()));
			Friend.Digger()->Use();
		})
		.UntilServer(TEXT("It is in their bag"), [](FGame& Game) { return Game.Crew().Catchers[0]->GetWork().Hopper.Kg < 50; });
	}

	TEST_METHOD(AFriendMendsWhatTheWaveOfAirBroke)
	{
		const FKraterHoistSpot Spot = FKraterHoistSpot::Plan(FVector2D(12, -31), 0, *GetDefault<UKraterTuning>()); // where BuildOne puts it
		ThenAllAreIn().ThenServer(TEXT("The moon has burst, the wave is close, and the line is slow"), [this](FGame& Game)
		{
			const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
			ASSERT_THAT(IsTrue(KraterTest::BuildOne(*Game.World, EKraterMachine::Hoist) && KraterTest::BuildOne(*Game.World, EKraterMachine::Belt) && KraterTest::BuildOne(*Game.World, EKraterMachine::Laser)));
			Game.Crew().Star.State = FKraterStarWork::Empty;
			Game.Crew().Star.Since = Game.Crew().GetServerWorldTimeSeconds() - Tune.BurstWaits - FKraterStarWork::Still - Tune.BlastWaits - 2;
			BeSlow(Game, 100);
		})
		.UntilClient(TEXT("All three are broken in the friend's game as well"), 0, [](FGame& Friend) { return Friend.Crew().Star.bBlown && Friend.Crew().Star.Struck == 3 && Friend.Crew().CountBroken() == 3; }, FTimespan::FromSeconds(15));
		PutFriend(FVector(Spot.Hopper, 1.1) * 100 + FVector(0, -190, 0), FRotator(0, 90, 0));
		Network.ThenClient(TEXT("They take the wrench"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(Friend.Digger()->GetBrokenInReach().Machine == Friend.Crew().Hoists[0]));
			Friend.Digger()->Use();
		})
		.UntilClient(TEXT("They see it get better"), 0, [](FGame& Friend) { return FMath::IsWithin(Friend.Crew().Hoists[0]->GetDamage().Mended, 0.2f, 0.9f); })
		.UntilClient(TEXT("Until it runs again"), 0, [](FGame& Friend) { return !Friend.Crew().Hoists[0]->IsBroken() && Friend.Crew().CountBroken() == 2; }, FTimespan::FromSeconds(10))
		.ThenServer(TEXT("As it does for the host"), [this](FGame& Game) { ASSERT_THAT(IsTrue(!Game.Crew().Hoists[0]->IsBroken() && Game.Crew().Belt.Damage.bBroken && Game.Crew().Lasers[0]->IsBroken())); });
	}

	TEST_METHOD(ADroneCarriesADrillForAFriend)
	{
		ThenAllAreIn().ThenServer(TEXT("A drill with a shaker stands on ground that is too hard for both, and there is a nest"), [this](FGame& Game)
		{
			KraterTest::Sink(Game.Ground(), -10, 6, 30);
			const FKraterField& Field = Game.Ground().GetField();
			AKraterBore* Bore = KraterTest::Build(Game.Crew().Bores, *Game.World, FKraterStand::On(Field, FVector(-10, 6, Field.TopAt(-10, 6, -20)), FKraterBoreWork::Bulk()));
			KraterTest::Build(Game.Crew().Shakers, *Game.World, Bore->GetDeck());
			KraterTest::BuildOne(*Game.World, EKraterMachine::Nest);
			BeSlow(Game, 100);
		})
		.UntilClient(TEXT("The friend sees that it has stopped"), 0, [](FGame& Friend) { return Friend.Crew().Bores.Num() == 1 && Friend.Crew().Shakers.Num() == 1 && Friend.Crew().Nests.Num() == 1 && Friend.Digger()->CanMove(*Friend.Crew().Bores[0]); }, FTimespan::FromSeconds(90));
		PutFriend(FVector(-1000, -600, 110), FRotator(-30, -90, 0));
		Network.ThenClient(TEXT("They ask for it to be brought before them"), 0, [](FGame& Friend) { Friend.Digger()->ServerMoveBore(Friend.Crew().Bores[0], Friend.Digger()->GetActorLocation() + FVector(0, 0, 72), FRotator(-30, -90, 0).Vector()); });
		UntilTheyRead(TEXT("Dron matkabı almaya geliyor")).UntilClient(TEXT("In their game it hangs under the drone, with the shaker on top"), 0, [](FGame& Friend)
		{
			const AKraterBore& Bore = *Friend.Crew().Bores[0];
			return Bore.IsHeld() && Bore.GetActorLocation().Z > 300 && FVector::Dist(Bore.GetDeck().Foot * 100, Friend.Crew().Shakers[0]->GetActorLocation()) < 2;
		}, FTimespan::FromSeconds(60))
		.UntilClient(TEXT("And then stands before them"), 0, [](FGame& Friend)
		{
			const AKraterBore& Bore = *Friend.Crew().Bores[0];
			return !Bore.IsHeld() && !Bore.IsCalled() && FVector::Dist2D(Bore.GetActorLocation(), Friend.Digger()->GetActorLocation()) < 500 && Bore.GetRider() == Friend.Crew().Shakers[0] && FVector::Dist(Bore.GetDeck().Foot * 100, Friend.Crew().Shakers[0]->GetActorLocation()) < 5;
		}, FTimespan::FromSeconds(60))
		.ThenServer(TEXT("As in the host's"), [this](FGame& Game) { ASSERT_THAT(IsTrue(!Game.Crew().Bores[0]->IsHeld() && Game.Crew().Bores[0]->GetStand().Foot.Y < -5)); });
	}

	TEST_METHOD(AFriendOpensTheGateAndBothPassOnThatOpening)
	{
		static constexpr double Aside = 60;
		const auto IsUp = [](AKraterDigger* Digger) { return KraterTest::CrewOf(*Digger->GetWorld()).Gates[0]->FindEnd(Digger->GetActorLocation()) == AKraterGate::InCamp; };
		ThenAllAreIn().ThenServer(TEXT("A gate stands, and the line is slow"), [this](FGame& Game)
		{
			ASSERT_THAT(IsTrue(KraterTest::BuildOne(*Game.World, EKraterMachine::Gate)));
			BeSlow(Game, 100);
		})
		.UntilClient(TEXT("Its other end is in the friend's camp"), 0, [](FGame& Friend)
		{
			if (Friend.Crew().Gates.IsEmpty())
			{
				return false;
			}
			const FVector Foot = Friend.Crew().Gates[0]->GetEnd(AKraterGate::InCamp).GetLocation();
			FHitResult Hit;
			return Friend.World->LineTraceSingleByChannel(Hit, Foot + FVector(0, 0, 160), Foot, ECC_Visibility) && Hit.GetActor() == Friend.Crew().Gates[0];
		});
		PutFriend(FVector(180, 1400 - Aside, 110), FRotator(0, 180, 0));
		Network.ThenServer([](FGame& Game) { Game.Digger()->SetActorLocation(FVector(180, 1400 + Aside, 110), false, nullptr, ETeleportType::TeleportPhysics); })
		.ThenClient(TEXT("The friend opens it"), 0, [](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilClients(TEXT("It is open in every game"), [](FGame& Friend) { return Friend.Crew().Gates[0]->IsOpen(); })
		.UntilClient(TEXT("They walk through"), 0, [IsUp](FGame& Friend)
		{
			Friend.Digger()->AddMovementInput(FVector(-1, 0, 0));
			return IsUp(Friend.Digger());
		})
		.UntilServer(TEXT("The host walks after them"), [IsUp](FGame& Game)
		{
			Game.Digger()->AddMovementInput(FVector(-1, 0, 0));
			return IsUp(Game.Digger());
		})
		.ThenServer(TEXT("It has cost one opening, and it is still open"), [this](FGame& Game)
		{
			ASSERT_THAT(IsTrue(Game.Crew().Gate.Stored > 0.95 && Game.Crew().Gates[0]->IsOpen()));
			Until = 0;
		})
		.UntilServer([this](FGame& Game) { return Wait(Game, 1); })
		.ThenServer(TEXT("Both stand in the camp, beside each other"), [this, IsUp](FGame& Game)
		{
			const FVector One = Game.Digger()->GetActorLocation(), Other = Game.Digger(false)->GetActorLocation();
			ASSERT_THAT(IsTrue(IsUp(Game.Digger()) && IsUp(Game.Digger(false))));
			ASSERT_THAT(IsTrue(FVector::Dist2D(One, Other) >= GetDefault<UKraterTuning>()->BodyRadius * 200 - 1 && FMath::Abs(One.Z - Other.Z) < 50, One.ToString() + TEXT(" and ") + Other.ToString()));
			Place = Other;
		})
		.ThenClient(TEXT("The friend is there in their own game, and sees the host beside them"), 0, [this, IsUp](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(FVector::Dist(Friend.Digger()->GetActorLocation(), Place) < 20 && IsUp(Friend.Digger(false)), Friend.Digger()->GetActorLocation().ToString()));
		});
	}

	TEST_METHOD(TwoWhoOpenTheGateAtOnceSpendOneOpening)
	{
		ThenAllAreIn().ThenServer([](FGame& Game)
		{
			KraterTest::BuildOne(*Game.World, EKraterMachine::Gate);
			BeSlow(Game, 100);
		});
		PutFriend(FVector(180, 1340, 110), FRotator(0, 180, 0));
		Network.ThenServer(TEXT("The host stands beside them"), [](FGame& Game)
		{
			Game.Digger()->SetActorLocation(FVector(180, 1460, 110), false, nullptr, ETeleportType::TeleportPhysics);
			Game.Digger()->GetController()->SetControlRotation(FRotator(0, 180, 0));
		})
		.UntilServer([this](FGame& Game) { return Wait(Game, 0.3); })
		.ThenServer(TEXT("The host opens it"), [this](FGame& Game)
		{
			Game.Digger()->Use();
			ASSERT_THAT(IsTrue(Game.Crew().Gates[0]->IsOpen()));
		})
		.ThenClient(TEXT("So does the friend, who still sees it shut"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsFalse(Friend.Crew().Gates[0]->IsOpen()));
			Friend.Digger()->Use();
			Until = 0;
		})
		.UntilServer([this](FGame& Game) { return Wait(Game, 1); })
		.ThenServer(TEXT("One is left"), [this](FGame& Game) { ASSERT_THAT(IsTrue(Game.Crew().Gate.Stored > 0.95 && Game.Crew().Gates[0]->IsOpen())); })
		.UntilServer(TEXT("Both openings are spent"), [this](FGame& Game)
		{
			Game.Crew().Gate.Stored = 0;
			return !Game.Crew().Gates[0]->IsOpen();
		})
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Gate.Stored < 0.5 && !Friend.Crew().Gates[0]->IsOpen(); })
		.ThenClient(0, [](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilClient(TEXT("The friend reads how long it takes"), 0, [](FGame& Friend) { return Friend.Digger()->GetNotice().StartsWith(TEXT("Geçit doluyor: 4")); })
		.ThenServer([this](FGame& Game) { ASSERT_THAT(IsFalse(Game.Crew().Gates[0]->IsOpen())); });
	}

	static AKraterCore& CoreOf(const FGame& Game) { return *CastChecked<AKraterCore>(UGameplayStatics::GetActorOfClass(Game.World, AKraterCore::StaticClass())); }
	/** Where the shell of the core is drawn in a game, and whether it is drawn at all. */
	static TOptional<FVector> FindShell(const FGame& Game)
	{
		TInlineComponentArray<UStaticMeshComponent*> Parts(&CoreOf(Game));
		for (const UStaticMeshComponent* Part : Parts)
		{
			if (Part->GetFName() == TEXT("Bowl") && Part->IsVisible())
			{
				return Part->GetComponentLocation();
			}
		}
		return {};
	}

	/** The host has found the core, and both stand beside it, one on each side, and look at it. */
	void GoToCore(bool bBroken)
	{
		static const FVector HostAt(130, 0, -6630), FriendAt(-130, 0, -6630), Middle(0, 0, -6650);
		ThenAllAreIn().ThenServer(TEXT("The host comes near the core"), [bBroken](FGame& Game)
		{
			if (bBroken) { Game.Crew().Maze.Break(); }
			Game.Digger()->SetActorLocation(HostAt, false, nullptr, ETeleportType::TeleportPhysics);
			Game.Digger()->GetController()->SetControlRotation(Toward(HostAt, Middle));
		})
		.UntilServer(TEXT("Its room is there"), [](FGame& Game) { return Game.Crew().Core.State == FKraterCoreWork::Waits; })
		.UntilClient(TEXT("In the friend's game too"), 0, [](FGame& Friend) { return Friend.Crew().Core.State == FKraterCoreWork::Waits && Friend.Ground().GetField().Sample(FVector(0, 0, -66)) < 0; });
		PutFriend(FriendAt, Toward(FriendAt, Middle));
		Network.ThenServer([](FGame& Game) { Game.Digger()->SetActorLocation(HostAt, false, nullptr, ETeleportType::TeleportPhysics); })
		.UntilClient(TEXT("The friend sees the core"), 0, [](FGame& Friend) { return Friend.Digger()->GetCoreInSight() && FindShell(Friend); });
	}

	TEST_METHOD(TwoWalkTheStarLabyrinthTogether)
	{
		/** The place of a cell in the world, for somebody's middle. */
		static const auto CellOf = [](const FGame& Game, int32 Ring, int32 Cell) { return FKraterMazeShape::ToWorld(Game.Digger()->GetMaze()->GetShape().GetCell({ Ring, Cell }) + FVector(0, 0, 0.95)); };
		static const auto RingOf = [](const FGame& Game, int32 Ring) -> const FKraterMazeRing& { return Game.Digger()->GetMaze()->GetMaze().Ring[Ring]; };
		static const auto StartOf = [](const FGame& Game) { return Game.Digger()->GetMaze()->GetStart(1).GetLocation(); };
		/** Whether the first turquoise wall of the second ring stops somebody in this game. */
		static const auto IsShut = [](const FGame& Game)
		{
			const FKraterMazeRing& Mine = RingOf(Game, 1);
			const int32 First = Mine.Round.IndexOfByKey(FKraterMazeRing::Turquoise), At = First != INDEX_NONE ? First : Mine.Round.IndexOfByKey(FKraterMazeRing::Pink);
			const int32 Lane = At / Mine.Count;
			FHitResult Hit;
			const bool bHit = Game.World->LineTraceSingleByObjectType(Hit, CellOf(Game, 1, At), CellOf(Game, 1, Lane * Mine.Count + (At + 1) % Mine.Count), ECC_WorldStatic); // whoever stands there is no wall
			return At == First ? bHit : !bHit;
		};
		GoToCore(false);
		Network.ThenClient(TEXT("The friend goes in"), 0, [](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilClient(0, [](FGame& Friend) { return Friend.Digger()->IsInMaze(); })
		.ThenServer(TEXT("The host goes after them"), [this](FGame& Game)
		{
			ASSERT_THAT(IsTrue(Game.Digger(false)->IsInMaze() && !Game.Digger()->IsInMaze()));
			Game.Digger()->Use();
			ASSERT_THAT(IsTrue(Game.Digger()->IsInMaze()));
			Until = 0;
		})
		.UntilServer([this](FGame& Game) { return Wait(Game, 1); })
		.ThenServer(TEXT("Both stand on the first ring, beside each other"), [this](FGame& Game)
		{
			const FVector One = Game.Digger()->GetActorLocation();
			Place = Game.Digger(false)->GetActorLocation();
			ASSERT_THAT(IsTrue(FVector::Dist2D(One, Place) >= GetDefault<UKraterTuning>()->BodyRadius * 200 - 1 && FMath::Abs(One.Z - Place.Z) < 30, One.ToString() + TEXT(" and ") + Place.ToString()));
		})
		.ThenClient(TEXT("So it is in the friend's game"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(FVector::Dist(Friend.Digger()->GetActorLocation(), Place) < 20 && Friend.Digger(false)->IsInMaze()));
			ASSERT_THAT(IsFalse(IsShut(Friend)));
		})
		.ThenServer(TEXT("The host reaches the first door"), [](FGame& Game) { Game.Digger()->SetActorLocation(CellOf(Game, 0, RingOf(Game, 0).Door), false, nullptr, ETeleportType::TeleportPhysics); })
		.UntilClient(TEXT("It is open for the friend, and the host's cell is lit"), 0, [](FGame& Friend) { return Friend.Crew().Maze.Done == 1 && Friend.Crew().Maze.HasSeen(0, RingOf(Friend, 0).Door); });
		const FKraterMaze Plan = FKraterMaze::Make(*GetDefault<UKraterTuning>()); // the same in every game
		PutFriend(FKraterMazeShape::ToWorld(FKraterMazeShape(Plan, *GetDefault<UKraterTuning>()).GetCell({ 1, Plan.Ring[1].Switches[0] }) + FVector(0, 0, 0.95)), FRotator::ZeroRotator);
		Network.ThenClient(TEXT("The friend presses a switch of the second ring"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(Friend.Digger()->GetSwitchInReach().IsSet()));
			Friend.Digger()->Use();
		})
		.UntilServer(TEXT("The walls turn over in the host's game"), [](FGame& Game) { return Game.Crew().Maze.IsFlipped(1) && IsShut(Game); })
		.UntilClient(TEXT("And in the friend's"), 0, [](FGame& Friend) { return Friend.Crew().Maze.IsFlipped(1) && IsShut(Friend); })
		.ThenServer(TEXT("The host turns them back"), [this](FGame& Game)
		{
			Game.Digger()->SetActorLocation(CellOf(Game, 1, RingOf(Game, 1).Switches[0]), false, nullptr, ETeleportType::TeleportPhysics);
			Game.Digger()->Use();
			ASSERT_THAT(IsFalse(Game.Crew().Maze.IsFlipped(1)));
		})
		.UntilClient(0, [](FGame& Friend) { return !Friend.Crew().Maze.IsFlipped(1) && !IsShut(Friend); })
		.ThenClient(TEXT("The friend goes back to the start of the ring"), 0, [](FGame& Friend) { Friend.Digger()->TakeDown(); })
		.UntilClient(0, [](FGame& Friend) { return Friend.Digger()->IsAtMazeExit(); })
		.ThenClient(0, [this](FGame& Friend) { Until = 0; })
		.UntilClient(TEXT("They stand near by, where a wall may have shut before them"), 0, [this](FGame& Friend)
		{
			if (FVector::Dist2D(Friend.Digger()->GetActorLocation(), StartOf(Friend)) < 100) // what the host said last may still take them back
			{
				Friend.Digger()->SetActorLocation(StartOf(Friend) + FVector(0, 0, 95) + (CellOf(Friend, 1, RingOf(Friend, 1).Start + 1) - StartOf(Friend)).GetSafeNormal2D() * 130, false, nullptr, ETeleportType::TeleportPhysics);
				Until = 0;
			}
			return Wait(Friend, 0.5);
		})
		.ThenClient(TEXT("From there too"), 0, [](FGame& Friend) { Friend.Digger()->TakeDown(); })
		.UntilClient(TEXT("They stand at the start"), 0, [](FGame& Friend) { return FVector::Dist2D(Friend.Digger()->GetActorLocation(), StartOf(Friend)) < 30; })
		.ThenServer(TEXT("The crew breaks the seal"), [](FGame& Game) { Game.Crew().Maze.Break(); })
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Maze.IsSealBroken(); })
		.ThenClient(TEXT("The friend leaves alone"), 0, [](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilClient(TEXT("They are beside the core, and it opens for them"), 0, [](FGame& Friend) { return !Friend.Digger()->IsInMaze() && CoreOf(Friend).IsInReach(Friend.Digger()->GetActorLocation()) && CoreOf(Friend).GetOpen() == 1; })
		.ThenServer(TEXT("The host is still in, and has not seen it"), [this](FGame& Game) { ASSERT_THAT(IsTrue(Game.Digger()->IsInMaze() && !Game.Digger(false)->IsInMaze() && CoreOf(Game).GetOpen() == 0)); });
	}

	TEST_METHOD(TheSealWaitsForTheFriendAndBothComeOutUpright)
	{
		static const auto Heart = [](const FGame& Game, double Aside) { return FKraterMazeShape::ToWorld(FVector(Aside, 0, Game.Digger()->GetMaze()->GetShape().GetFloor(FKraterMaze::Rings) + 0.95)); };
		static const auto IsUpright = [](const AKraterDigger& Digger) { return !Digger.IsInMaze() && Digger.GetActorUpVector().Equals(FVector::UpVector, 0.01) && Digger.GetRobot().GetUpVector().Equals(FVector::UpVector, 0.01); };
		GoToCore(false);
		Network.ThenServer(TEXT("The host opens every door and comes to the heart"), [](FGame& Game)
		{
			Game.Crew().Maze.Done = FKraterMaze::Rings;
			Game.Digger()->Use();
			Game.Digger()->SetActorLocation(Heart(Game, 1), false, nullptr, ETeleportType::TeleportPhysics);
		})
		.UntilClient(TEXT("The friend's game counts one of two"), 0, [](FGame& Friend) { return Friend.Digger()->GetMaze()->CountAtHeart() == FIntPoint(1, 2); })
		.ThenClient(TEXT("The friend looks down at the core and goes in"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsFalse(Friend.Crew().Maze.IsSealBroken()));
			Friend.Digger()->GetController()->SetControlRotation(Friend.Digger()->GetControlRotation() + FRotator(-25, 0, 0));
			Until = 0;
		})
		.UntilClient(0, [this](FGame& Friend) { return Wait(Friend, 0.5); })
		.ThenClient(0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(Friend.Digger()->GetCoreInSight() != nullptr));
			Friend.Digger()->Use();
		})
		.UntilServer(TEXT("They begin at the first ring"), [](FGame& Game) { return Game.Digger(false)->IsInMaze() && !Game.Digger()->GetMaze()->IsAtHeart(Game.Digger(false)->GetActorLocation()); })
		.ThenServer(TEXT("They come to the heart"), [](FGame& Game) { Game.Digger(false)->GoToRing(FKraterMaze::Rings); })
		.UntilClient(TEXT("Now the seal breaks"), 0, [](FGame& Friend) { return Friend.Crew().Maze.IsSealBroken(); })
		.UntilClient(0, [](FGame& Friend) { return Friend.Digger()->IsAtMazeExit(); })
		.ThenClient(TEXT("The friend leaves"), 0, [](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilServer(TEXT("And stands upright before the host, who sees them look down"), [](FGame& Game) { return IsUpright(*Game.Digger(false)) && Game.Digger(false)->GetControlRotation().GetNormalized().Pitch < -10; })
		.ThenServer(TEXT("So does the host"), [](FGame& Game) { Game.Digger()->Use(); })
		.UntilClient(0, [](FGame& Friend) { return IsUpright(*Friend.Digger(false)) && IsUpright(*Friend.Digger()); })
		.ThenServer(TEXT("Whoever is put down looking at the ground stands upright at once, before their next move is heard"), [this](FGame& Game)
		{
			AKraterDigger& Other = *Game.Digger(false);
			Other.PutAt(Other.GetActorLocation(), FRotator(-40, 90, 0));
			ASSERT_THAT(IsTrue(IsUpright(Other)));
		});
	}

	TEST_METHOD(TwoWantTheCoreAndItGoesFromHandToHand)
	{
		GoToCore(true);
		Network.ThenServer(TEXT("The host takes it, and the line is slow"), [this](FGame& Game)
		{
			BeSlow(Game, 200);
			Game.Digger()->Use();
			ASSERT_THAT(IsTrue(Game.Digger()->IsCarrying()));
		})
		.ThenClient(TEXT("So does the friend, who still sees it hang"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(Friend.Crew().Core.State == FKraterCoreWork::Waits));
			Friend.Digger()->Use();
		});
		UntilTheyRead(TEXT("Çekirdeği az önce arkadaşın aldı"))
		.UntilClient(TEXT("They see it in the hands of the host"), 0, [](FGame& Friend)
		{
			const TOptional<FVector> Shell = FindShell(Friend);
			return Friend.Digger(false)->IsCarrying() && Shell && FVector::Dist(*Shell, Friend.Digger(false)->GetActorLocation()) < 130;
		})
		.ThenServer(TEXT("The host puts it down"), [this](FGame& Game)
		{
			BeSlow(Game, 0);
			Game.Digger()->Use();
			ASSERT_THAT(IsTrue(Game.Crew().Core.State == FKraterCoreWork::Lies));
		})
		.UntilClient(0, [](FGame& Friend)
		{
			Friend.Digger()->GetController()->SetControlRotation(Toward(Friend.Digger()->GetActorLocation(), CoreOf(Friend).GetMiddle()));
			return Friend.Crew().Core.State == FKraterCoreWork::Lies && Friend.Digger()->GetCoreInSight();
		})
		.ThenClient(TEXT("The friend takes it up"), 0, [](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilClient(0, [](FGame& Friend) { return Friend.Digger()->IsCarrying(); });
		static const FVector ByStand = AKraterCore::GetSeat() + FVector(0, 150, 0);
		PutFriend(ByStand, Toward(ByStand, AKraterCore::GetSeat()));
		Network.ThenServer(TEXT("The host, who is far down, knows where it is"), [this](FGame& Game)
		{
			const TOptional<FVector> Shell = FindShell(Game);
			ASSERT_THAT(IsTrue(Game.Digger(false)->IsCarrying() && Shell && FVector::Dist(*Shell, Game.Digger(false)->GetActorLocation()) < 130));
		})
		.ThenClient(TEXT("The friend puts it on its stand"), 0, [](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilClient(TEXT("There it is open, with a small robot for each of them"), 0, [](FGame& Friend)
		{
			const AKraterCore& Core = CoreOf(Friend);
			return Friend.Crew().Core.State == FKraterCoreWork::Stands && Core.GetOpen() == 1 && Core.GetTiny().IsThere() && Core.CountTinyRobots() == 2;
		})
		.UntilServer(TEXT("In the host's game too"), [](FGame& Game) { return CoreOf(Game).GetOpen() == 1 && CoreOf(Game).GetTiny().IsThere() && CoreOf(Game).CountTinyRobots() == 2; })
		.ThenServer(TEXT("Both see the same small world"), [this](FGame& Game) { Place.Z = CoreOf(Game).GetTiny().HeightAt(0, 0); })
		.ThenClient(0, [this](FGame& Friend) { ASSERT_THAT(IsNear(Place.Z, CoreOf(Friend).GetTiny().HeightAt(0, 0), 0.01)); });
	}

	TEST_METHOD(AFriendWhoLeavesWithTheCoreLetsItFall)
	{
		GoToCore(true);
		Network.ThenClient(TEXT("The friend takes it"), 0, [](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilClient(0, [](FGame& Friend) { return Friend.Digger()->IsCarrying(); });
		PutFriend(FVector(300, -2700, 110), FRotator::ZeroRotator);
		Network.ThenClient(TEXT("And leaves"), 0, [](FGame& Friend) { GEngine->HandleDisconnect(Friend.World, Friend.World->GetNetDriver()); })
		.UntilServer(TEXT("It lies where they were"), [](FGame& Game)
		{
			const FKraterCoreWork& Work = Game.Crew().Core;
			return !Game.Digger(false) && Work.State == FKraterCoreWork::Lies && FVector::Dist2D(Work.Place * 100, FVector(300, -2700, 0)) < 200 && Work.Place.Z > -2;
		});
	}

	TEST_METHOD(TwoCannotTakeDownTheSameMachine)
	{
		ThenAllAreIn().ThenServer(TEXT("A hoist and a belt stand, with a load"), [](FGame& Game)
		{
			KraterTest::BuildOne(*Game.World, EKraterMachine::Hoist);
			KraterTest::BuildOne(*Game.World, EKraterMachine::Belt);
			Game.Crew().Hoists[0]->GetHopper() = { 100, 500 };
			Game.Crew().Money = 0;
		});
		PutFriend(FVector(1200, -3290, 110), FRotator(0, 90, 0));
		Network.UntilClient(0, [](FGame& Friend) { return Friend.Digger()->GetHopperInReach() && Friend.Crew().GetHoppersWithoutBelt() == 0; })
		.ThenServer(TEXT("The host takes it down"), [this](FGame& Game)
		{
			BeSlow(Game, 200);
			Game.Digger()->SetActorLocation(FVector(1290, -3280, 110));
			Game.Digger()->TakeDown();
			ASSERT_THAT(IsTrue(Game.Crew().Hoists.IsEmpty()));
		})
		.ThenClient(TEXT("So does the friend, who still sees it"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsNotNull(Friend.Digger()->GetHopperInReach()));
			Friend.Digger()->TakeDown();
		});
		UntilTheyRead(TEXT("Bu makine az önce söküldü")).ThenServer(TEXT("There is one of each, and its load has been sold once"), [this](FGame& Game)
		{
			ASSERT_THAT(AreEqual(1, Game.Crew().Stock.Held[EKraterMachine::Hoist]));
			ASSERT_THAT(AreEqual(1, Game.Crew().Stock.Held[EKraterMachine::Belt]));
			ASSERT_THAT(IsNear(500 * Game.Crew().GetSale(), Game.Crew().Money, 0.01));
			ASSERT_THAT(AreEqual(0, Game.CountMachines()));
		})
		.UntilClients(TEXT("It is gone from the friend's game too"), [](FGame& Friend) { return Friend.CountMachines() == 0 && Friend.Crew().Hoists.IsEmpty() && Friend.Crew().Stock.Held[EKraterMachine::Hoist] == 1; });
	}

	TEST_METHOD(AFriendEmptiesAMachineAndTakesItDown)
	{
		ThenAllAreIn().ThenServer(TEXT("A hoist has more than a bag takes"), [](FGame& Game)
		{
			KraterTest::BuildOne(*Game.World, EKraterMachine::Hoist);
			Game.Crew().Hoists[0]->GetHopper() = { 250, 1000 };
			Game.Crew().Money = 0;
		});
		PutFriend(FVector(1200, -3290, 110), FRotator(0, 90, 0));
		Network.UntilClient(0, [](FGame& Friend) { return Friend.Digger()->GetHopperInReach() && Friend.Crew().Hoists[0]->GetHopper().Kg == 250; })
		.ThenClient(TEXT("They fill their bag"), 0, [](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilClient(TEXT("It is full, and the rest is still there"), 0, [](FGame& Friend) { return Friend.Digger()->GetBag().Kg == 100 && Friend.Crew().Hoists[0]->GetHopper().Kg == 150; })
		.ThenServer([this](FGame& Game) { ASSERT_THAT(IsNear(0.0, Game.Digger()->GetBag().Kg, 0.001)); })
		.ThenClient(TEXT("They take it down"), 0, [](FGame& Friend) { Friend.Digger()->TakeDown(); });
		UntilTheyRead(TEXT("Kovalı vinç söküldü: 4 ile yeniden kur")).ThenServer(TEXT("What was left in it is sold"), [this](FGame& Game)
		{
			ASSERT_THAT(IsNear(600 * Game.Crew().GetSale(), Game.Crew().Money, 0.01));
			ASSERT_THAT(AreEqual(1, Game.Crew().Stock.Held[EKraterMachine::Hoist]));
		})
		.UntilClient(0, [](FGame& Friend) { return Friend.CountMachines() == 0 && Friend.Crew().Stock.Held[EKraterMachine::Hoist] == 1; });
	}

	TEST_METHOD(AFriendSendsAMoleOutOfItsOldTunnels)
	{
		constexpr int32 Steps = 600; // more than one message takes
		ThenAllAreIn().ThenServer(TEXT("A mole has dug a long way"), [](FGame& Game)
		{
			AKraterMole* Mole = KraterTest::Build(Game.Crew().Moles, *Game.World, FKraterMoleSpot::Plan(FVector2D(31, 5)));
			TArray<FKraterMoleNode>& Nodes = FindFProperty<FStructProperty>(AKraterMole::StaticClass(), TEXT("Work"))->ContainerPtrToValuePtr<FKraterMoleWork>(Mole)->Nodes;
			const FVector Step(-0.05, 0, -0.011);
			while (Nodes.Num() < Steps)
			{
				Nodes.Add({ Nodes.Last().Place + Step, Nodes.Num() - 1, Nodes.Last().Way + Step.Size() });
			}
		});
		PutFriend(FVector(0, 0, 100), Toward(FVector(0, 0, 100), FVector(-500, 800, 0)));
		Network.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Moles.Num() == 1; })
		.ThenClient(TEXT("The friend shows it a place"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(Friend.Hands().Guide()));
			ASSERT_THAT(IsFalse(Friend.Crew().Moles[0]->GetWork().Mark.IsSet()));
		})
		.UntilClient(TEXT("Their game knows every step of its tunnels"), 0, [](FGame& Friend) { return Friend.Crew().Moles[0]->GetWork().Nodes.Num() == Steps && Friend.Hands().GetProblem().IsEmpty(); })
		.ThenClient(TEXT("They send it"), 0, [this](FGame& Friend)
		{
			Place = Friend.Hands().GetTarget();
			Host = { double(Friend.Crew().Moles[0]->Plan(Place).From), Friend.Crew().Moles[0]->Plan(Place).Metres };
			Friend.Digger()->Build();
			ASSERT_THAT(IsFalse(Friend.Hands().IsBuilding()));
		});
		UntilTheyRead(TEXT("Köstebek yola çıktı")).ThenServer(TEXT("It goes there, the way that the friend saw"), [this](FGame& Game)
		{
			const FKraterMoleWork& Work = Game.Crew().Moles[0]->GetWork();
			ASSERT_THAT(IsFalse(Work.bIdle));
			ASSERT_THAT(IsTrue(Work.Mark && FVector::Distance(*Work.Mark, Place) < 0.05, FString::Printf(TEXT("%s and not %s"), Work.Mark ? *Work.Mark->ToString() : TEXT("nowhere"), *Place.ToString())));
			const FKraterMoleWay Way = Game.Crew().Moles[0]->Plan(Place);
			ASSERT_THAT(IsNear(Host[0], double(Way.From), 1.0));
			ASSERT_THAT(IsNear(Host[1], Way.Metres, 0.05));
			ASSERT_THAT(IsTrue(Way.From > 400));
		})
		.UntilClient(TEXT("Their game knows its mark"), 0, [this](FGame& Friend)
		{
			const TOptional<FVector>& Mark = Friend.Crew().Moles[0]->GetWork().Mark;
			return Mark && FVector::Distance(*Mark, Place) < 0.05;
		});
	}

	TEST_METHOD(AFriendBuysALampAndHangsItWhereTheySawIt)
	{
		const double Each = GetDefault<UKraterTuning>()->GearPrice[EKraterGear::Lamp].Each;
		ThenAllAreIn().ThenServer([](FGame& Game) { BeSlow(Game, 100); Game.Crew().Money = 1000; })
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Money == 1000; });
		PutFriend(FVector(-640, -3300, 90), FRotator(0, -90, 0));
		Network.ThenClient(TEXT("They buy one at the gear shop, with a click too many"), 0, [this](FGame& Friend)
		{
			Friend.Digger()->Use();
			ASSERT_THAT(IsTrue(Friend.Digger()->GetShop() == EKraterShop::Gear));
			ASSERT_THAT(IsTrue(Friend.Digger()->BuyGear(EKraterGear::Lamp)));
			ASSERT_THAT(IsFalse(Friend.Digger()->BuyGear(EKraterGear::Lamp)));
		})
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Gear.Held[EKraterGear::Lamp] == 1; })
		.ThenServer(TEXT("It has been paid for once"), [this, Each](FGame& Game) { ASSERT_THAT(IsNear(1000 - Each, Game.Crew().Money, 0.001)); })
		.ThenClient(0, [](FGame& Friend) { Friend.Digger()->LeaveShop(); });
		PutFriend(FVector(900, -2700, 110), FRotator(-40, 90, 0));
		Network.ThenClient(TEXT("They take it in the hand"), 0, [this](FGame& Friend)
		{
			Friend.Digger()->TakeGear(EKraterGear::Lamp);
			Until = 0;
		})
		.UntilClient(0, [this](FGame& Friend) { return Wait(Friend, 0.2); })
		.ThenClient(TEXT("And hang it where it is shown"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(AreEqual(FString(), Friend.Hands().GetProblem()));
			FKraterLamp Lamp;
			const FVector Eye = Friend.Digger()->GetActorLocation() + FVector(0, 0, 72);
			ASSERT_THAT(AreEqual(FString(), FString(Friend.Hands().PlanGear(EKraterGear::Lamp, Eye, Friend.Digger()->GetControlRotation().Vector(), Friend.Ground(), Lamp))));
			Place = Lamp.Place;
			Friend.Digger()->Build();
		});
		UntilTheyRead(TEXT("Fener kalmadı: gereç dükkânından al")).ThenClient(0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsFalse(Friend.Hands().IsBuilding() || Friend.Digger()->IsNoticeBad()));
			ASSERT_THAT(AreEqual(1, Friend.Crew().Gear.Lamps.Num()));
		})
		.ThenServer(TEXT("It hangs there in the host's game"), [this](FGame& Game)
		{
			ASSERT_THAT(AreEqual(0, Game.Crew().Gear.Held[EKraterGear::Lamp]));
			ASSERT_THAT(AreEqual(1, Game.Crew().Gear.Lamps.Num()));
			ASSERT_THAT(IsTrue(FVector::Dist(Place, Game.Crew().Gear.Lamps[0].Place) < 0.05));
		});
	}

	TEST_METHOD(TwoCannotTakeOffTheSameLamp)
	{
		ThenAllAreIn().ThenServer([this](FGame& Game) { Place = Game.HangAt(9, -25).Place; });
		PutFriend(FVector(900, -2700, 110), Toward(FVector(900, -2700, 88), FVector(900, -2500, 0)));
		Network.UntilClient(TEXT("The friend looks at it"), 0, [](FGame& Friend) { return Friend.Digger()->GetLampInSight() == 0; })
		.ThenServer(TEXT("The host takes it off"), [this](FGame& Game)
		{
			BeSlow(Game, 200);
			Game.Digger()->SetActorLocation(FVector(1100, -2700, 110));
			Game.Digger()->ServerTakeLamp(Place);
			ASSERT_THAT(IsTrue(Game.Crew().Gear.Lamps.IsEmpty()));
		})
		.ThenClient(TEXT("So does the friend, who still sees it"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(AreEqual(0, Friend.Digger()->GetLampInSight()));
			Friend.Digger()->TakeDown();
		});
		UntilTheyRead(TEXT("Bu fener az önce söküldü")).ThenServer(TEXT("There is one of it"), [this](FGame& Game) { ASSERT_THAT(AreEqual(1, Game.Crew().Gear.Held[EKraterGear::Lamp])); })
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Gear.Lamps.IsEmpty() && Friend.Crew().Gear.Held[EKraterGear::Lamp] == 1; });
	}

	TEST_METHOD(ALampWhoseGroundIsDugComesBackForAll)
	{
		ThenAllAreIn().ThenServer([](FGame& Game) { Game.HangAt(5, -15); })
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Gear.Lamps.Num() == 1; })
		.ThenServer(TEXT("Somebody digs there"), [](FGame& Game) { Game.Ground().Dig({ Game.Crew().Gear.Lamps[0].Place, 1, EKraterLayer::VoidGlass }); });
		UntilTheyRead(TEXT("Bir fenerin zemini kazıldı: stoğa döndü")).ThenClient(0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(Friend.Crew().Gear.Lamps.IsEmpty()));
			ASSERT_THAT(AreEqual(1, Friend.Crew().Gear.Held[EKraterGear::Lamp]));
		});
	}

	TEST_METHOD(OneAtATimeTurnsAMirror)
	{
		ThenAllAreIn().ThenServer([this](FGame& Game)
		{
			FKraterGear& Gear = Game.Crew().Gear;
			Gear.Held[EKraterGear::Mirror] = 1;
			Gear.PutUp({ FVector(9, -25, Game.Ground().GetField().TopAt(9, -25, 1)), FVector::UpVector });
			Place = Gear.Mirrors[0].Place;
			BeSlow(Game, 200);
		});
		PutFriend(FVector(900, -2750, 110), Toward(FVector(900, -2750, 88), FVector(900, -2500, 75)));
		Network.UntilClient(TEXT("The friend looks at it"), 0, [](FGame& Friend) { return Friend.Digger()->GetMirrorInSight() == 0; })
		.ThenClient(TEXT("And takes hold of it"), 0, [](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilClient(0, [](FGame& Friend) { return Friend.Digger()->GetTurned() == 0; })
		.ThenServer(TEXT("The host cannot have it meanwhile"), [this](FGame& Game)
		{
			Game.Digger()->SetActorLocation(FVector(1100, -2700, 110));
			Game.Digger()->ServerTurn(Place, true, FVector::UpVector);
			ASSERT_THAT(IsTrue(Game.Crew().Gear.Mirrors[0].Hand == Game.Digger(false)));
			Game.Digger()->ServerTakeMirror(Place);
			ASSERT_THAT(AreEqual(1, Game.Crew().Gear.Mirrors.Num()));
		})
		.ThenClient(TEXT("The friend looks elsewhere"), 0, [this](FGame& Friend)
		{
			Friend.Digger()->GetController()->SetControlRotation(FRotator(40, 60, 0));
			Until = 0;
		})
		.UntilClient(0, [this](FGame& Friend) { return Wait(Friend, 0.7); })
		.ThenServer(TEXT("And its light follows"), [this](FGame& Game) { ASSERT_THAT(IsTrue((Game.Crew().Gear.Mirrors[0].Way | FRotator(40, 60, 0).Vector()) > 0.99)); })
		.ThenClient(TEXT("They let go of it"), 0, [](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilClient(0, [](FGame& Friend) { return Friend.Digger()->GetTurned() == INDEX_NONE; })
		.ThenServer(TEXT("Now it is the host's, and stays as it was"), [this](FGame& Game)
		{
			ASSERT_THAT(IsTrue((Game.Crew().Gear.Mirrors[0].Way | FRotator(40, 60, 0).Vector()) > 0.99));
			Game.Digger()->ServerTurn(Place, true, FVector::UpVector);
			ASSERT_THAT(IsTrue(Game.Crew().Gear.Mirrors[0].Hand == Game.Digger()));
		});
	}

	TEST_METHOD(TheSealWakesForBoth)
	{
		ThenAllAreIn().ThenServer(TEXT("The host leads the light down"), [this](FGame& Game)
		{
			UCheatManager* Cheats = Game.Digger()->GetController<APlayerController>()->CheatManager;
			ASSERT_THAT(IsTrue(Cheats && CastChecked<UKraterCheats>(Cheats)->Use(EKraterCheat::Seal)));
		})
		.UntilServer([](FGame& Game) { return Game.Crew().Seal.State == FKraterSealWork::Lit; })
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Seal.State == FKraterSealWork::Lit; })
		.ThenClient(0, [this](FGame& Friend) { Until = 0; })
		.UntilClient(TEXT("The lines are laid"), 0, [this](FGame& Friend) { return Wait(Friend, 1.5); })
		.ThenServer([this](FGame& Game) { Knots = CastChecked<AKraterSeal>(UGameplayStatics::GetActorOfClass(Game.World, AKraterSeal::StaticClass()))->CountKnots(); })
		.ThenClient(TEXT("The friend sees the same ones"), 0, [this](FGame& Friend)
		{
			const AKraterSeal* Seal = CastChecked<AKraterSeal>(UGameplayStatics::GetActorOfClass(Friend.World, AKraterSeal::StaticClass()));
			ASSERT_THAT(IsTrue(Knots > 500));
			ASSERT_THAT(IsTrue(FMath::Abs(Seal->CountKnots() - Knots) <= Knots / 100));
			ASSERT_THAT(AreEqual(4, Friend.Crew().Seal.Way.Num()));
		})
		.ThenServer(TEXT("The sky opens"), [this](FGame& Game)
		{
			ASSERT_THAT(IsTrue(CastChecked<UKraterCheats>(Game.Digger()->GetController<APlayerController>()->CheatManager)->Use(EKraterCheat::Sky)));
			Game.Crew().Seal.Since -= 14; // it has just begun to
			Game.Crew().ForceNetUpdate();
		})
		.UntilServer([](FGame& Game) { return CastChecked<AKraterLid>(UGameplayStatics::GetActorOfClass(Game.World, AKraterLid::StaticClass()))->IsGiantSeen(); })
		.UntilClient(TEXT("The friend sees the giant too"), 0, [](FGame& Friend) { return CastChecked<AKraterLid>(UGameplayStatics::GetActorOfClass(Friend.World, AKraterLid::StaticClass()))->IsGiantSeen(); })
		.ThenClient(TEXT("And it is as far open there"), 0, [this](FGame& Friend)
		{
			const FKraterSealWork& Own = Friend.Crew().Seal;
			ASSERT_THAT(IsTrue(Own.State == FKraterSealWork::Lit && Own.GetOpening(Friend.Crew().GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()) < 20));
		});
	}

	TEST_METHOD(OneTakesTheGiantsCrystalAndTheOtherGivesItOn)
	{
		ThenAllAreIn().ThenServer(TEXT("The host has taken it, and the small world is on its stand"), [](FGame& Game)
		{
			AKraterGameState& Crew = Game.Crew();
			Crew.Core.State = FKraterCoreWork::Stands;
			Crew.Giant.State = FKraterGiantWork::Given;
			Crew.Giant.Taker = Game.Digger();
			Crew.ForceNetUpdate();
		})
		.UntilClient(TEXT("The friend's game knows of it"), 0, [](FGame& Friend) { return Friend.Crew().Giant.HasCrystal() && Friend.Crew().Core.State == FKraterCoreWork::Stands; });
		PutFriend(AKraterCore::GetSeat() + FVector(0, 105, 0), FRotator(-20, -90, 0));
		Network.UntilClient(TEXT("The friend stands before it"), 0, [](FGame& Friend) { return Friend.Digger()->IsAtSmallWorld(); })
		.ThenClient(0, [](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilServer(TEXT("It is given on, by the friend"), [](FGame& Game) { return Game.Crew().Giant.bPassedOn && Game.Crew().Giant.Giver == Game.Digger(false); })
		.UntilClient(TEXT("They see that at the same time"), 0, [](FGame& Friend)
		{
			const FKraterGiantWork& Giant = Friend.Crew().Giant;
			return Giant.bPassedOn && Giant.Giver == Friend.Digger() && !Friend.Digger()->IsAtSmallWorld() && FMath::Abs(Giant.GetPassed(Friend.Crew().GetServerWorldTimeSeconds())) < 3;
		});
	}

	TEST_METHOD(AGameThatStoodStillIsSoonOnTimeAgain)
	{
		ThenAllAreIn().UntilClient(TEXT("They have the host's clock"), 0, [this](FGame& Friend) { return Wait(Friend, 2); })
		.ThenClient(TEXT("The friend's game stands still for a while"), 0, [this](FGame& Friend)
		{
			Friend.World->TimeSeconds -= 5;
			Until = 0;
		})
		.UntilClient(0, [this](FGame& Friend) { return Wait(Friend, 1); })
		.ThenServer([this](FGame& Game) { Clock = Game.Crew().GetServerWorldTimeSeconds(); })
		.ThenClient(TEXT("What it shows is not late"), 0, [this](FGame& Friend) { ASSERT_THAT(IsNear(Clock, Friend.Crew().GetServerWorldTimeSeconds(), 0.5)); });
	}

	TEST_METHOD(TheFriendTakesTheGiantsCrystal)
	{
		ThenAllAreIn().ThenServer(TEXT("The giant sees them"), [this](FGame& Game)
		{
			ASSERT_THAT(IsTrue(CastChecked<UKraterCheats>(Game.Digger()->GetController<APlayerController>()->CheatManager)->Use(EKraterCheat::Giant)));
		})
		.UntilClient(TEXT("The friend sees it come"), 0, [](FGame& Friend) { return Friend.Crew().Giant.State == FKraterGiantWork::Comes; })
		.ThenClient(TEXT("There is nothing to take yet"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsFalse(Friend.Digger()->IsAtGift()));
			Friend.Digger()->ServerTakeGift();
			Until = 0;
		})
		.UntilClient(TEXT("The host has got that"), 0, [this](FGame& Friend) { return Wait(Friend, 1); })
		.ThenServer(TEXT("The crystal lies there"), [this](FGame& Game)
		{
			ASSERT_THAT(IsTrue(Game.Crew().Giant.State == FKraterGiantWork::Comes));
			Game.Crew().Giant.Since -= 60;
			Game.Crew().ForceNetUpdate();
		});
		PutFriend(FKraterGiantWork().GetLanding(*GetDefault<UKraterTuning>()) * 100 + FVector(600, 0, 110), FRotator(0, 180, 0));
		Network.UntilClient(TEXT("The friend stands beside it"), 0, [](FGame& Friend) { return Friend.Digger()->IsAtGift(); })
		.ThenClient(0, [](FGame& Friend) { Friend.Digger()->Use(); })
		.UntilServer(TEXT("It is the crew's"), [](FGame& Game) { return Game.Crew().Giant.State == FKraterGiantWork::Given; })
		.ThenServer(TEXT("The host's player did not take it"), [this](FGame& Game)
		{
			ASSERT_THAT(IsTrue(Game.Crew().Giant.Taker && Game.Crew().Giant.Taker != Game.Digger()));
		})
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Giant.State == FKraterGiantWork::Given && Friend.Crew().Giant.Taker == Friend.Digger() && !Friend.Digger()->IsAtGift(); });
	}

	TEST_METHOD(WhatCannotBeIsRefused)
	{
		ThenAllAreIn().ThenServer(TEXT("There is money, a hoist and a lamp far away, and a shaker and a lamp in the hand"), [this](FGame& Game)
		{
			KraterTest::BuildOne(*Game.World, EKraterMachine::Hoist);
			Game.Crew().Hoists[0]->GetHopper() = { 50, 200 };
			Game.Crew().Money = 1e6;
			Game.Crew().Stock.Held[EKraterMachine::Shaker] = 1;
			Place = Game.HangAt(9, -25).Place;
			Game.Crew().Gear.Held[EKraterGear::Lamp] = 1;
			for (uint8& bOpen : Game.Crew().Stock.bOpen)
			{
				bOpen = 1;
			}
		});
		PutFriend(FVector(0, 0, 100), FRotator(-30, 90, 0));
		Network.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Hoists.Num() == 1 && Friend.Crew().Money == 1e6; })
		.ThenServer([this](FGame& Game) { Host = Game.Count(); })
		.ThenClient(TEXT("They ask for what is far away"), 0, [](FGame& Friend) { Friend.Digger()->ServerTakeFrom(Friend.Crew().Hoists[0]); });
		UntilTheyRead(TEXT("Daha yakına gel")).ThenClient(TEXT("For what there is none of"), 0, [](FGame& Friend) { Friend.Digger()->ServerBuild(EKraterMachine::Bore, 0, Friend.Digger()->GetActorLocation() + FVector(0, 0, 72), FRotator(-30, 90, 0).Vector()); });
		UntilTheyRead(TEXT("Bu makine az önce kuruldu")).ThenClient(TEXT("For what has no ground under it"), 0, [](FGame& Friend) { Friend.Digger()->ServerBuild(EKraterMachine::Shaker, 0, Friend.Digger()->GetActorLocation() + FVector(0, 0, 72), FVector::UpVector); });
		UntilTheyRead(TEXT("Kurmak için zemine bak")).ThenClient(TEXT("For a lamp on the sky"), 0, [](FGame& Friend) { Friend.Digger()->ServerHang(EKraterGear::Lamp, Friend.Digger()->GetActorLocation() + FVector(0, 0, 72), FVector::UpVector); });
		UntilTheyRead(TEXT("Duvara ya da zemine yaklaş")).ThenClient(TEXT("For a lamp that hangs far away"), 0, [this](FGame& Friend) { Friend.Digger()->ServerTakeLamp(Place); });
		UntilTheyRead(TEXT("Daha yakına gel")).ThenClient(TEXT("And for all that no honest game asks"), 0, [this](FGame& Friend)
		{
			AKraterDigger& Digger = *Friend.Digger();
			Digger.ServerTakeDown(Friend.Crew().Hoists[0]);
			Digger.ServerBuy(EKraterUpgrade::Bag, 1);
			Digger.ServerBuyMachine(EKraterMachine::Hoist, 1);
			Digger.ServerBuild(EKraterMachine::Shaker, 0, FVector(1500, 0, 172), FVector(0, 0.7, -0.7));
			Digger.ServerBuyGear(EKraterGear::Lamp, 2);
			Digger.ServerHang(EKraterGear::Lamp, FVector(1500, 0, 172), FVector(0, 0.7, -0.7));
			Digger.ServerHang(99, Digger.GetActorLocation() + FVector(0, 0, 72), FVector(0, 0.7, -0.7));
			Digger.ServerHang(EKraterGear::Mirror, Digger.GetActorLocation() + FVector(0, 0, 72), FVector(0, 0.7, -0.7));
			Digger.ServerTakeMirror(FVector(1, 2, -3));
			Digger.ServerTurn(FVector(1, 2, -3), true, FVector::ZeroVector);
			Digger.ServerPoint(FVector::ZeroVector);
			Digger.ServerBuyGear(EKraterGear::Mirror, 0); // there is no star yet
			Digger.ServerTakeLamp(FVector(1, 2, -3));
			for (const int32 Wrong : { -1, 99 })
			{
				Digger.ServerBuyGear(Wrong, 0);
				Digger.ServerBuy(Wrong, 1);
				Digger.ServerBuyMachine(Wrong, 1);
				Digger.ServerBuild(Wrong, 0, Digger.GetActorLocation() + FVector(0, 0, 72), FVector(0, 0.7, -0.7));
			}
			Digger.ServerTakeFrom(nullptr);
			Digger.ServerTakeDown(nullptr);
			Digger.ServerSend(nullptr, FVector(1, 2, -3));
			Digger.ServerMoveBore(nullptr, Digger.GetActorLocation(), FVector::DownVector);
			Until = 0;
		})
		.UntilServer([this](FGame& Game) { return Wait(Game, 0.5); })
		.ThenServer(TEXT("Nothing has changed"), [this](FGame& Game)
		{
			IsSame(Game.Count());
			ASSERT_THAT(IsNear(0.0, Game.Digger(false)->GetBag().Kg, 0.001));
		});
	}

	TEST_METHOD(TheHandEmptiesWhenSomebodyElseBuildsWhatIsInIt)
	{
		ThenAllAreIn().ThenServer([](FGame& Game) { Game.Crew().Stock.Held[EKraterMachine::Shaker] = 1; })
		.UntilClient(0, [](FGame& Friend) { return Friend.Crew().Stock.Held[EKraterMachine::Shaker] == 1; })
		.ThenClient(TEXT("The friend has the shaker in the hand"), 0, [this](FGame& Friend)
		{
			Friend.Hands().Take(EKraterMachine::Shaker);
			ASSERT_THAT(IsTrue(Friend.Hands().IsBuilding()));
		})
		.ThenServer(TEXT("The host builds it"), [](FGame& Game) { Game.Crew().Stock.Held[EKraterMachine::Shaker] = 0; });
		UntilTheyRead(TEXT("Bu makine az önce kuruldu")).ThenClient(0, [this](FGame& Friend) { ASSERT_THAT(IsFalse(Friend.Hands().IsBuilding())); });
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

	/** The friend's game itself, which goes on while its levels come and go, and the way back to the host's. */
	UGameInstance* Life = nullptr;
	FString Address, Name, LastTold;
	/** Weak, as a new level can get the very address of the old one, and would then be taken for it. */
	TWeakObjectPtr<UWorld> Left;

	/** The friend has 40 kilos and stands somewhere else than at the start. */
	void GiveFriend()
	{
		ThenAllAreIn();
		PutFriend(FVector(900, -2700, 110), FRotator(-30, 160, 0));
		Network.ThenServer(TEXT("The friend has something"), [](FGame& Host)
		{
			FKraterLoad Load;
			Load.Kg = Load.Ground[EKraterLayer::Clay] = 40;
			Host.Digger(false)->SetBag(Load);
		})
		.UntilClient(0, [](FGame& Friend) { return Friend.Digger()->GetBag().Kg == 40; })
		.ThenClient(TEXT("Their game is remembered"), 0, [this](FGame& Friend) { Follow(Friend); });
	}

	void Follow(const FGame& Friend)
	{
		Left = Friend.World;
		Life = Left->GetGameInstance();
		Address = Left->GetNetDriver()->ServerConnection->URL.ToString();
		Place = Friend.Digger() ? Friend.Digger()->GetActorLocation() : FVector::ZeroVector;
	}

	/** Goes on when the friend stands in a dig of their own. */
	FPIENetworkComponent<FGame>& UntilTheyAreAlone()
	{
		return Network.UntilClient(TEXT("The friend is in their own dig"), 0, [this](FGame& Friend)
		{
			Friend.World = Life->GetWorld();
			return Friend.World && Friend.World != Left && Friend.World->HasBegunPlay() && Friend.World->IsNetMode(NM_Standalone) && Friend.Digger();
		});
	}

	/** The friend's game goes to the host's once more. */
	FPIENetworkComponent<FGame>& ThenTheyComeBack()
	{
		return Network.ThenClient(TEXT("The friend joins again"), 0, [this](FGame& Friend)
		{
			Left = Life->GetWorld();
			Left->GetFirstPlayerController()->ClientTravel(Address, TRAVEL_Absolute);
		})
		.UntilClient(TEXT("The friend is back"), 0, [this](FGame& Friend) { return HasNewBody(Friend); });
	}

	/** Whether the friend has a body in another level than the last one, and that is the host's. */
	bool HasNewBody(FGame& Friend)
	{
		Friend.World = Life->GetWorld();
		if (Friend.World)
		{
			// Once in some twenty runs the body did not come (2026-12-27), and nothing told why: this does
			const FString Now = FString::Printf(TEXT("old level %d, line %d, crew %d, body %d, own body %d"), Friend.World == Left, Friend.World->GetNetDriver() != nullptr, Friend.World->GetGameState() != nullptr, Friend.World->GetFirstPlayerController() && Friend.World->GetFirstPlayerController()->GetPawn(), Friend.Digger() != nullptr);
			if (Now != LastTold)
			{
				UE_LOG(LogTemp, Display, TEXT("KraterTest: the friend has: %s"), *Now);
				LastTold = Now;
			}
		}
		return Friend.World && Friend.World != Left && Friend.World->GetNetDriver() && Friend.World->GetGameState() && Friend.Digger();
	}

	/** They are where they were in both games, look the same way and carry the same, and nobody else is left of them. */
	void ThenTheyGoOn(int32 Client = 0)
	{
		Network.UntilClient(TEXT("The friend has their bag"), Client, [](FGame& Friend) { return Friend.Digger()->GetBag().Kg == 40; })
		.ThenClient(TEXT("And stands where they were"), Client, [this](FGame& Friend)
		{
			ASSERT_THAT(IsNear(0.0, FVector::Dist2D(Friend.Digger()->GetActorLocation(), Place), 5.0));
			ASSERT_THAT(IsNear(-30.0, FRotator::NormalizeAxis(Friend.Digger()->GetControlRotation().Pitch), 0.5));
			ASSERT_THAT(IsNear(160.0, FRotator::NormalizeAxis(Friend.Digger()->GetControlRotation().Yaw), 0.5));
		})
		.ThenServer(TEXT("In the host's game too, once"), [this](FGame& Host)
		{
			int32 Bodies = 0;
			for (TActorIterator<AKraterDigger> It(Host.World); It; ++It)
			{
				Bodies++;
			}
			ASSERT_THAT(AreEqual(2, Bodies));
			ASSERT_THAT(IsNear(0.0, FVector::Dist2D(Host.Digger(false)->GetActorLocation(), Place), 5.0));
		});
	}

	TEST_METHOD(LobbyReturningGuestCanChooseAnotherRobot)
	{
		GiveFriend();
		Network.ThenServer([](FGame& Game)
		{
			PartyOf(Game.World->GetGameInstance()).Pretend({});
			Game.Digger(false)->SetDesign(2);
		})
		.ThenClient(0,[](FGame& Game){ GEngine->HandleDisconnect(Game.World, Game.World->GetNetDriver()); })
		.UntilServer([](FGame& Game){ return !Game.Digger(false); });
		UntilTheyAreAlone();
		ThenTheyComeBack()
		.UntilClient(TEXT("The returning player sees the previous purple robot"),0,[](FGame& Game)
		{
			auto* Pawn = Game.Digger();
			return Pawn && Pawn->GetShop() == EKraterShop::Front && Pawn->bChoosingForDig && Pawn->LobbyPaint == 2;
		})
		.ThenClient(0,[](FGame& Game)
		{
			auto Menu = SNew(SKraterMenu, Game.Digger(), EKraterShop::Front);
			Menu->Open();
			for (FKey Button : { EKeys::Right, EKeys::Enter })
			{
				const FKeyEvent Event(Button, FModifierKeysState(), 0, false, 0, 0);
				Menu->OnKeyDown(FGeometry(),Event);
				Menu->OnKeyUp(FGeometry(),Event);
			}
		})
		.UntilClient(TEXT("The guest chose blue and is playing again"),0,[](FGame& Game)
		{
			return Game.Digger()->GetDesign() == 3 && Game.Digger()->GetShop() == EKraterShop::None;
		});
		ThenTheyGoOn();
	}

	TEST_METHOD(AFriendWhoLeftComesBackToWhereTheyWere)
	{
		GiveFriend();
		Network.ThenClient(TEXT("The friend leaves"), 0, [](FGame& Friend) { GEngine->HandleDisconnect(Friend.World, Friend.World->GetNetDriver()); })
		.UntilServer(TEXT("They are gone from the host's game"), [](FGame& Host) { return !Host.Digger(false); });
		UntilTheyAreAlone();
		ThenTheyComeBack();
		ThenTheyGoOn();
	}

	TEST_METHOD(AFriendIsBackBeforeTheHostHasMissedThem)
	{
		TestRunner->AddExpectedMessagePlain(TEXT("UEngine::BroadcastNetworkFailure"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, 0);
		GiveFriend();
		Network.ThenServer(TEXT("The next ground comes slowly"), [](FGame& Host) { GetMutableDefault<UKraterTuning>()->GroundShare = 0.05f; })
		.ThenClientJoins()
		.ThenClient(TEXT("It is the same friend once more"), 1, [this](FGame& Again)
		{
			ASSERT_THAT(IsFalse(Again.World->GetFirstPlayerController<AKraterPitController>()->GetWire().IsReady()));
			Name = Again.World->GetGameInstance()->GetSubsystem<UKraterGuest>()->GetWho().ToString();
		})
		.ThenServer(TEXT("Whose first body is still there"), [this](FGame& Host)
		{
			ASSERT_THAT(IsNotNull(Host.Digger(false)));
			CastChecked<AKraterPitController>(Host.Digger(false)->GetController())->Who = Name;
			GetMutableDefault<UKraterTuning>()->GroundShare = GroundShare;
		})
		.UntilClient(1, [](FGame& Again) { return Again.Digger() != nullptr; });
		ThenTheyGoOn(1);
	}

	TEST_METHOD(ALineThatBreaksWhileTheGroundComesHarmsNobody)
	{
		Network.UntilClient(TEXT("Some of the ground is there"), 0, [](FGame& Friend)
		{
			const AKraterPitController* Player = Friend.World->GetFirstPlayerController<AKraterPitController>();
			return Player && Player->GetWire().GetShare() > 0.1f;
		})
		.ThenClient(TEXT("The friend leaves"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsFalse(Friend.World->GetFirstPlayerController<AKraterPitController>()->GetWire().IsReady()));
			Follow(Friend);
			GEngine->HandleDisconnect(Friend.World, Friend.World->GetNetDriver());
		})
		.UntilServer(TEXT("The host digs until they are gone, and a little longer"), [this](FGame& Host)
		{
			Host.Bite(Bites++);
			Number = Host.Number();
			return Host.World->GetNumPlayerControllers() == 1 && Bites > 30;
		});
		UntilTheyAreAlone();
		ThenTheyComeBack().ThenClient(TEXT("They have the same ground"), 0, [this](FGame& Friend) { ASSERT_THAT(AreEqual(Number, Friend.Number())); });
	}

	TEST_METHOD(TheFriendReadsThatTheHostHasLeft)
	{
		TestRunner->AddExpectedMessagePlain(TEXT("UEngine::BroadcastNetworkFailure"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, 0);
		ThenAllAreIn().ThenClient(0, [this](FGame& Friend) { Follow(Friend); })
		.ThenServer(TEXT("The host leaves"), [](FGame& Host) { GEngine->ShutdownWorldNetDriver(Host.World); });
		UntilTheyAreAlone();
		UntilTheyRead(TEXT("Oyunu kuran çıktı: kendi kazındasın"));
	}

	TEST_METHOD(AHostWhoLosesAFriendIsToldNothing)
	{
		TestRunner->AddExpectedMessagePlain(TEXT("UEngine::BroadcastNetworkFailure"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, 0);
		ThenAllAreIn().ThenServer([this](FGame& Host)
		{
			GEngine->BroadcastNetworkFailure(Host.World, Host.World->GetNetDriver(), ENetworkFailure::ConnectionTimeout, TEXT("as when a friend's line breaks"));
			ASSERT_THAT(IsTrue(Host.World->GetGameInstance()->GetSubsystem<UKraterGuest>()->TakeNews().IsEmpty()));
		});
	}

	TEST_METHOD(AFullGameSaysSo)
	{
		ThenAllAreIn().ThenServer([this](FGame& Host)
		{
			AGameModeBase& Mode = *Host.World->GetAuthGameMode();
			ASSERT_THAT(IsTrue(Mode.GameSession->ApproveLogin(FString()).IsEmpty(), TEXT("there is room")));
			Mode.GameSession->MaxPlayers = 2;
			const FString Said = UKraterGuest::Explain(ENetworkFailure::PendingConnectionFailure, false, Mode.GameSession->ApproveLogin(FString()));
			ASSERT_THAT(IsTrue(Said == TEXT("Oyun dolu"), Said));
		});
	}

	/** The test's own level is in no file, so no game could go to it again. */
	static void PlayInTheGamesLevel(const FGame& Game) { GEngine->GetWorldContextFromWorldChecked(Game.World).LastURL.Map = TEXT("/Engine/Maps/Entry"); }

	TEST_METHOD(AFriendWhoIsSlowToLoadComesAlongToo)
	{
		GetMutableDefault<UKraterTuning>()->GroundCheckSeconds = 0.2f; // some are due while they are between the two digs
		GiveFriend();
		Network.ThenServer(TEXT("The host has one of each machine"), [this](FGame& Host)
		{
			PlayInTheGamesLevel(Host);
			for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
			{
				ASSERT_THAT(IsTrue(KraterTest::BuildOne(*Host.World, Machine)));
			}
		})
		.UntilClient(TEXT("The friend sees them"), 0, [](FGame& Friend) { return Friend.HasOneOfEach() && Friend.Digger(false); })
		.ThenClient(TEXT("Their game is told to go, and gets halfway before the host's has gone"), 0, [this](FGame& Friend)
		{
			PlayInTheGamesLevel(Friend);
			Halfway = FWorldDelegates::OnSeamlessTravelTransition.AddLambda([this](UWorld* World)
			{
				if (World == Left)
				{
					World->SetSeamlessTravelMidpointPause(true);
				}
			});
			Left->SeamlessTravel(TEXT("/Engine/Maps/Entry"));
		})
		.UntilClient(TEXT("It has left the old one"), 0, [this](FGame& Friend)
		{
			Friend.World = Life->GetWorld();
			return Friend.World != Left;
		})
		.ThenClient(TEXT("No machine and no robot came along, which would look for the ground that is gone"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(AreEqual(0, Friend.CountMachines()));
			ASSERT_THAT(IsNull(Friend.Digger(false)));
		})
		.ThenServer(TEXT("The host starts over"), [this](FGame& Host)
		{
			ASSERT_THAT(IsTrue(CastChecked<UKraterCheats>(Host.World->GetFirstPlayerController()->CheatManager)->Use(EKraterCheat::StartOver)));
			HostLife = Host.World->GetGameInstance();
			HostLeft = Host.World;
			Until = 0;
		})
		.UntilServer(TEXT("The host plays on in a new one"), [this](FGame& Host)
		{
			Host.World = HostLife->GetWorld();
			return Host.World && Host.World != HostLeft && Host.World->HasBegunPlay() && Host.Digger() && Wait(Host, 1);
		}, FTimespan::FromSeconds(30))
		.ThenClient(TEXT("Then theirs has loaded too"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(Friend.World == Life->GetWorld() && Friend.World->IsInSeamlessTravel(), TEXT("it was on the way all this time")));
			Friend.World->SetSeamlessTravelMidpointPause(false);
		})
		.UntilClient(TEXT("The friend is there too"), 0, [this](FGame& Friend) { return HasNewBody(Friend) && Friend.Digger(false); }, FTimespan::FromSeconds(30))
		.ThenServer([this](FGame& Host) { Number = Host.Number(); })
		.ThenClient(TEXT("On the same ground, and nothing stands on it"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(AreEqual(Number, Friend.Number()));
			ASSERT_THAT(AreEqual(0, Friend.CountMachines()));
		});
	}

	TEST_METHOD(LobbyWaitsForFourMiners)
	{
		ThenAllAreIn().ThenServer([](FGame& Game)
		{
			Game.Digger()->SetLobby(true);
			Game.Digger()->ServerLobbyChoice(0,true);
			Game.Digger(false)->ServerLobbyChoice(0,true);
		})
		.ThenClientJoins()
		.UntilClient(1,[](FGame& Game){ return Game.Digger() && Game.Crew().bInLobby; })
		.ThenClientJoins()
		.UntilClients(TEXT("All four stands are occupied"),[](FGame& Game)
		{
			return Game.Digger() && Game.Crew().LobbyMember(3) && Game.Crew().LobbyMember(3)->GetPawn();
		})
		.ThenServer([this](FGame& Game)
		{
			auto* Keeper = AKraterKeeper::In(*Game.World);
			ASSERT_THAT(IsFalse(Keeper->LaunchLobby(false)));
			for (int32 I = 2; I < 4; ++I)
			{
				auto* Pawn = Game.Crew().LobbyMember(I)->GetPawn<AKraterDigger>();
				Pawn->ServerLobbyChoice(I,false);
				Pawn->ServerLobbyChoice(I,true);
			}
			ASSERT_THAT(IsTrue(Keeper->LaunchLobby(false)));
		})
		.UntilClients(TEXT("All guests start together"),[](FGame& Game){ return !Game.Crew().bInLobby; });
	}

	TEST_METHOD(LobbyNewDigKeepsRobotsAndConnection)
	{
		GiveFriend();
		Network.ThenClient(0, [this](FGame& Friend)
		{
			PlayInTheGamesLevel(Friend);
			Joint = Friend.World->GetNetDriver()->ServerConnection;
		})
		.ThenServer(TEXT("Start a fresh dig after both players confirm"), [this](FGame& Host)
		{
			PlayInTheGamesLevel(Host);
			HostLife = Host.World->GetGameInstance();
			HostLeft = Host.World;
			Host.Digger()->SetLobby(true);
			Host.Digger()->ServerLobbyChoice(2,false);
			Host.Digger()->ServerLobbyChoice(2,true);
			AKraterKeeper* Keeper = AKraterKeeper::In(*Host.World);
			ASSERT_THAT(IsFalse(Keeper->LaunchLobby(true)));
			Host.Digger(false)->ServerLobbyChoice(3,false);
			Host.Digger(false)->ServerLobbyChoice(3,true);
			ASSERT_THAT(IsTrue(Keeper->LaunchLobby(true)));
			ASSERT_THAT(IsFalse(Keeper->LaunchLobby(true)));
		})
		.UntilServer(TEXT("The host returns"), [this](FGame& Host)
		{
			Host.World = HostLife->GetWorld();
			return Host.World && Host.World != HostLeft && Host.World->HasBegunPlay() && Host.Digger();
		}, FTimespan::FromSeconds(30))
		.UntilClient(TEXT("The guest follows"),0,[this](FGame& Friend){ return HasNewBody(Friend); },FTimespan::FromSeconds(30))
		.ThenServer([this](FGame& Host)
		{
			ASSERT_THAT(IsTrue(Host.Digger()->GetDesign() == 2));
			ASSERT_THAT(IsTrue(Host.Digger(false)->GetDesign() == 3));
			ASSERT_THAT(IsFalse(Host.Crew().bInLobby));
		})
		.ThenClient(0,[this](FGame& Friend)
		{
			ASSERT_THAT(IsTrue(Joint.IsValid() && Joint == Friend.World->GetNetDriver()->ServerConnection));
			ASSERT_THAT(IsTrue(Friend.Digger()->GetBag().Kg == 0));
		});
	}

	TEST_METHOD(TheFriendsComeAlongToANewDig)
	{
		GiveFriend();
		Network.ThenClient(0, [this](FGame& Friend)
		{
			PlayInTheGamesLevel(Friend);
			Joint = Friend.World->GetNetDriver()->ServerConnection;
		})
		.ThenServer(TEXT("The host starts over"), [this](FGame& Host)
		{
			PlayInTheGamesLevel(Host);
			Host.Bite(0);
			UKraterCheats& Cheats = *CastChecked<UKraterCheats>(Host.World->GetFirstPlayerController()->CheatManager);
			ASSERT_THAT(IsTrue(Cheats.Use(EKraterCheat::StartOver)));
			ASSERT_THAT(IsFalse(Cheats.Use(EKraterCheat::GiveMoney), TEXT("nothing more is done to the old one")));
			HostLife = Host.World->GetGameInstance();
			HostLeft = Host.World;
		})
		.UntilServer(TEXT("The host is in a new one"), [this](FGame& Host)
		{
			Host.World = HostLife->GetWorld();
			return Host.World && Host.World != HostLeft && Host.World->HasBegunPlay() && Host.Digger();
		}, FTimespan::FromSeconds(30))
		.UntilClient(TEXT("The friend is there too"), 0, [this](FGame& Friend) { return HasNewBody(Friend); }, FTimespan::FromSeconds(30))
		.ThenServer([this](FGame& Host) { Number = Host.Number(); })
		.ThenClient(TEXT("With an empty bag, on ground that nobody has dug"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(AreEqual(Number, Friend.Number()));
			ASSERT_THAT(IsTrue(Friend.Digger()->GetBag().Kg == 0));
			ASSERT_THAT(IsTrue(Joint.IsValid() && Joint == Friend.World->GetNetDriver()->ServerConnection, TEXT("their line was never cut: over Steam nobody comes back from that")));
		})
		.ThenServer(TEXT("The host can go back to the old one"), [this](FGame& Host) { ASSERT_THAT(IsNotNull(Host.World->GetFirstPlayerController()->CheatManager.Get())); });
	}
	static UKraterParty& PartyOf(const UGameInstance* Game) { return *Game->GetSubsystem<UKraterParty>(); }

	TEST_METHOD(AnInvitationOpensTheDigAndBringsTheFriend)
	{
		TestRunner->AddExpectedMessagePlain(TEXT("UEngine::BroadcastNetworkFailure"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, 0);
		GiveFriend();
		Network.ThenServer(TEXT("The host closes the dig"), [this](FGame& Host)
		{
			HostLife = Host.World->GetGameInstance();
			ASSERT_THAT(IsTrue(PartyOf(HostLife).IsOpen()));
			PartyOf(HostLife).Use(TEXT("NULL")); // the engine's own service, which has all but the friends
			PartyOf(HostLife).Close();
			ASSERT_THAT(IsFalse(PartyOf(HostLife).IsOpen()));
			ASSERT_THAT(IsNull(Host.World->GetNetDriver(), TEXT("there is no door to the network")));
			ASSERT_THAT(IsFalse(GEngine->GetWorldContextFromWorldChecked(Host.World).LastURL.HasOption(TEXT("Listen")), TEXT("nor will the next dig have one")));
		});
		UntilTheyAreAlone();
		UntilTheyRead(TEXT("Oyunu kuran çıktı: kendi kazındasın"));
		Network.ThenServer(TEXT("The host invites somebody"), [this](FGame& Host)
		{
			ASSERT_THAT(IsNull(Host.Digger(false), TEXT("the friend has gone")));
			PartyOf(HostLife).Pretend({});
			PartyOf(HostLife).Invite({ TEXT("Ada"), TEXT("76561190000000001"), true });
		})
		.UntilServer(TEXT("The dig is open to them"), [this](FGame& Host) { return PartyOf(HostLife).IsOpen() && Online::GetSessionInterface(Host.World, TEXT("NULL"))->GetNamedSession(NAME_GameSession); })
		.ThenServer(TEXT("Only the invited Steam account is on the list"), [this](FGame& Host)
		{
			const auto& Settings = Online::GetSessionInterface(Host.World, TEXT("NULL"))->GetNamedSession(NAME_GameSession)->SessionSettings;
			ASSERT_THAT(IsFalse(Settings.bShouldAdvertise || Settings.bAllowJoinViaPresence || Settings.bAllowJoinViaPresenceFriendsOnly));
			ASSERT_THAT(IsTrue(Settings.bAllowInvites));
			ASSERT_THAT(IsTrue(PartyOf(HostLife).IsInvitedPeer(TEXT("76561190000000001"))));
			ASSERT_THAT(IsFalse(PartyOf(HostLife).IsInvitedPeer(TEXT("76561190000000002"))));
			ASSERT_THAT(IsFalse(PartyOf(HostLife).IsInvitedPeer(TEXT("127.0.0.1"))));
		})
		.ThenClient(TEXT("The friend's own dig is open too"), 0, [this](FGame& Friend)
		{
			PartyOf(Life).Use(TEXT("NULL"));
			PartyOf(Life).Invite({ TEXT("Can"), TEXT("76561190000000002"), true });
			ASSERT_THAT(IsTrue(PartyOf(Life).IsOpen()));
		})
		.ThenClient(TEXT("The friend accepts"), 0, [this](FGame& Friend)
		{
			Left = Life->GetWorld();
			FOnlineSessionSearchResult Found;
			Found.Session = *Online::GetSessionInterface(HostLife->GetWorld(), TEXT("NULL"))->GetNamedSession(NAME_GameSession);
			Online::GetSessionInterface(Left.Get(), TEXT("NULL"))->TriggerOnSessionUserInviteAcceptedDelegates(true, 0, nullptr, Found);
		})
		.UntilClient(TEXT("The friend is there"), 0, [this](FGame& Friend) { return HasNewBody(Friend); })
		.UntilClient(TEXT("The late guest sees the picker"),0,[](FGame& Friend)
		{
			return Friend.Digger()->bChoosingForDig && Friend.Digger()->GetShop() == EKraterShop::Front;
		})
		.ThenClient(0,[](FGame& Friend){ Friend.Digger()->ServerJoinDig(4); Friend.Digger()->ServerJoinDig(3); Friend.Digger()->ServerJoinDig(1); })
		.UntilServer(TEXT("Only the first valid choice applies"),[](FGame& Host)
		{
			return !Host.Crew().bInLobby && Host.Digger(false)->GetDesign() == 3 && !Host.Digger(false)->bChoosingForDig;
		})
		.UntilClient(TEXT("The guest joins without a ready check"),0,[](FGame& Friend)
		{
			return Friend.Digger()->GetShop() == EKraterShop::None && Friend.Digger()->GetDesign() == 3;
		});
		ThenTheyGoOn();
		Network.ThenClient(TEXT("The friend goes home"), 0, [this](FGame& Friend)
		{
			Left = Friend.World;
			ASSERT_THAT(IsNotNull(Online::GetSessionInterface(Left.Get(), TEXT("NULL"))->GetNamedSession(NAME_GameSession)));
			PartyOf(Life).GoHome();
		});
		UntilTheyAreAlone().ThenClient(TEXT("And can be invited again"), 0, [this](FGame& Friend)
		{
			ASSERT_THAT(IsNull(Online::GetSessionInterface(Friend.World, TEXT("NULL"))->GetNamedSession(NAME_GameSession)));
			ASSERT_THAT(IsTrue(Friend.Digger()->GetNotice().IsEmpty(), TEXT("they know that they went")));
		});
	}

	TEST_METHOD(AnInvitationThatLeadsNowhereSaysSo)
	{
		ThenAllAreIn().ThenClient(TEXT("It cannot be opened"), 0, [this](FGame& Friend)
		{
			Follow(Friend);
			PartyOf(Life).Use(TEXT("NULL"));
			Online::GetSessionInterface(Left.Get(), TEXT("NULL"))->TriggerOnSessionUserInviteAcceptedDelegates(false, 0, nullptr, FOnlineSessionSearchResult());
			ASSERT_THAT(IsTrue(Friend.Digger()->GetNotice() == TEXT("Davet açılamadı: oyun kapanmış ya da sürümleriniz farklı")));
			ASSERT_THAT(IsTrue(Life->GetWorld() == Left, TEXT("they stay where they are")));
		});
	}

	/** The friend's line to the host. */
	TWeakObjectPtr<UNetConnection> Joint;
	UGameInstance* HostLife = nullptr;
	TWeakObjectPtr<UWorld> HostLeft;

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
