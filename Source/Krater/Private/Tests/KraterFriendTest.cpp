#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterCheats.h"
#include "KraterGuest.h"
#include "KraterKeeper.h"
#include "KraterParty.h"
#include "KraterPitGameMode.h"
#include "KraterTuning.h"
#include "Components/BoxComponent.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "Misc/NetworkVersion.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemModule.h"

using KraterTest::FPit;

// Friends who go and come back: docs/superpowers/specs/2026-12-25-coop-design.md, "Kopma ve geri gelme"
namespace
{
	/** Something for a friend to have, and a place on the crater floor away from every start. */
	FKraterFriend MakeThings()
	{
		FKraterFriend Things;
		Things.Bag.Kg = 40;
		Things.Bag.Value = 90;
		Things.Bag.Ground[EKraterLayer::Clay] = 38;
		Things.Bag.Crystals[EKraterCrystal::Gold] = 2;
		Things.Place = FVector(900, -2700, 150);
		Things.View = FRotator(-30, 160, 0);
		Things.Fuel.Full = 0.4f;
		Things.Battery = { 0.7f, false };
		return Things;
	}

	/** Lets a friend in, as when their game has the ground. They hang in the air, as the host does in FPit::Join. */
	AKraterDigger& Welcome(const FPit& Pit, const TCHAR* Who)
	{
		AKraterPitGameMode* Mode = Pit.GetTestWorld()->GetAuthGameMode<AKraterPitGameMode>();
		AKraterPitController* Friend = CastChecked<AKraterPitController>(Mode->SpawnPlayerController(ROLE_SimulatedProxy, FString()));
		Mode->Welcome(*Friend, Who);
		AKraterDigger* Digger = CastChecked<AKraterDigger>(Friend->GetPawn());
		Digger->GetCharacterMovement()->DisableMovement();
		return *Digger;
	}

	void Give(AKraterDigger& Friend, const FKraterFriend& Things)
	{
		Friend.SetBag(Things.Bag);
		Friend.SetFuel(Things.Fuel);
		Friend.SetBattery(Things.Battery);
		Friend.SetActorLocation(Things.Place);
		Friend.GetController()->SetControlRotation(Things.View);
	}

	bool HasBag(const AKraterDigger& Friend, const FKraterFriend& Things)
	{
		const FKraterLoad& Bag = Friend.GetBag();
		return Bag.Kg == Things.Bag.Kg && Bag.Value == Things.Bag.Value && Bag.Ground[EKraterLayer::Clay] == Things.Bag.Ground[EKraterLayer::Clay] && Bag.Crystals[EKraterCrystal::Gold] == Things.Bag.Crystals[EKraterCrystal::Gold];
	}

	bool IsAt(const AKraterDigger& Friend, const FKraterFriend& Things)
	{
		return Friend.GetActorLocation().Equals(Things.Place, 1) && Friend.GetController()->GetControlRotation().Equals(Things.View, 0.1);
	}

	bool HasFuel(const AKraterDigger& Friend, const FKraterFriend& Things) { return Friend.GetFuel().Full == Things.Fuel.Full && Friend.GetBattery().Full == Things.Battery.Full && Friend.GetBattery().bOn == Things.Battery.bOn; }

	int32 CountBodies(const FPit& Pit)
	{
		int32 Bodies = 0;
		for (TActorIterator<AKraterDigger> It(Pit.GetTestWorld()); It; ++It)
		{
			Bodies++;
		}
		return Bodies;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFriendSaveTest, "Krater.Friend.WhatAFriendHasIsKeptWithTheDig", KraterTest::Kind)
bool FKraterFriendSaveTest::RunTest(const FString& Parameters)
{
	const KraterTest::FTrial Trial;
	const FKraterFriend Things = MakeThings();
	{
		FPit Pit;
		Pit.Join();
		Give(Welcome(Pit, TEXT("Ada")), Things); // who is still there when the game ends
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
	}
	AddExpectedMessagePlain(TEXT("Nobody takes what was kept of /Script/Krater.KraterDigger"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0); // the host joins later here
	FPit Pit;
	Pit.Join();
	const AKraterDigger& Other = Welcome(Pit, TEXT("Can"));
	TestTrue(TEXT("somebody new has nothing"), Other.GetBag().Kg == 0 && !IsAt(Other, Things));
	TestTrue(TEXT("but a full tank and battery"), Other.GetFuel().Full == 1 && Other.GetBattery().Full == 1);
	const AKraterDigger& Same = Welcome(Pit, TEXT("Ada"));
	TestTrue(TEXT("the friend has their bag"), HasBag(Same, Things));
	TestTrue(TEXT("and the rest of their fuel and battery"), HasFuel(Same, Things));
	TestTrue(TEXT("and is where they were"), IsAt(Same, Things));
	Pit.EndPlayInTestWorld();
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFriendLeaveTest, "Krater.Friend.WhoLeavesGoesOnWhereTheyWere", KraterTest::Kind)
bool FKraterFriendLeaveTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	Pit.Join();
	FKraterFriend Things = MakeThings();
	AKraterDigger& Friend = Welcome(Pit, TEXT("Ada"));
	Give(Friend, Things);
	Friend.GetController()->Destroy();
	TestEqual(TEXT("the body goes with them"), CountBodies(Pit), 1);
	AKraterDigger& Back = Welcome(Pit, TEXT("Ada"));
	TestTrue(TEXT("their bag"), HasBag(Back, Things));
	TestTrue(TEXT("their fuel and battery: going away does not fill it up"), HasFuel(Back, Things));
	TestTrue(TEXT("their place"), IsAt(Back, Things));

	Things.Bag = FKraterLoad(); // sold
	Back.SetBag(Things.Bag);
	Back.GetController()->Destroy();
	TestTrue(TEXT("nothing comes back twice"), HasBag(Welcome(Pit, TEXT("Ada")), Things));
	Pit.EndPlayInTestWorld();
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFriendBlockedTest, "Krater.Friend.WhosePlaceIsTakenStandsBesideIt", KraterTest::Kind)
bool FKraterFriendBlockedTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	Pit.Join();
	FKraterFriend Things = MakeThings();
	const FVector Start = Welcome(Pit, TEXT("Can")).GetActorLocation();
	/** The friend was where something solid is now, and comes back. */
	const auto Return = [&]() -> const AKraterDigger&
	{
		AKraterDigger& Friend = Welcome(Pit, TEXT("Ada"));
		Give(Friend, Things);
		Friend.GetController()->Destroy();
		const AKraterDigger& Back = Welcome(Pit, TEXT("Ada"));
		TestTrue(TEXT("they have their bag"), HasBag(Back, Things));
		TestFalse(TEXT("they are inside of nothing"), Pit.GetTestWorld()->EncroachingBlockingGeometry(&Back, Back.GetActorLocation(), Back.GetActorRotation()));
		return Back;
	};

	Pit.BuildOne(EKraterMachine::Shaker);
	const UBoxComponent* Wall = Pit.Crew().Shakers[0]->FindComponentByClass<UBoxComponent>();
	Things.Place = Wall->Bounds.Origin;
	const AKraterDigger& Beside = Return();
	TestTrue(TEXT("beside the machine"), FVector::Dist2D(Beside.GetActorLocation(), Things.Place) < 200);
	Beside.GetController()->Destroy();

	Things.Place = FVector(900, -2700, 150);
	AActor* Block = Pit.GetTestWorld()->SpawnActor<AActor>();
	for (const double Side : { -30, 30 }) // the way out of the one leads into the other
	{
		UBoxComponent* Part = NewObject<UBoxComponent>(Block);
		Part->SetBoxExtent(FVector(100, 300, 300));
		Part->SetCollisionProfileName(TEXT("BlockAll"));
		Part->SetWorldLocation(Things.Place + FVector(Side, 0, 0));
		Part->RegisterComponent();
	}
	TestTrue(TEXT("with no room at all: where friends start"), FMath::Abs(Return().GetActorLocation().Y - Start.Y) < 1);
	Pit.EndPlayInTestWorld();
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFriendOverTest, "Krater.Friend.ANewDigBeginsWithEmptyBags", KraterTest::Kind)
bool FKraterFriendOverTest::RunTest(const FString& Parameters)
{
	const KraterTest::FTrial Trial;
	AddExpectedMessagePlain(TEXT("Nobody takes what was kept of /Script/Krater.KraterDigger"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0); // who joins later here
	const FKraterFriend Things = MakeThings();
	/** The host and the friend play until a cheat ends the dig. Says whether the friend had their bag when they came. */
	const auto Play = [&](int32 Cheat)
	{
		FPit Pit;
		AKraterDigger& Host = Pit.Join();
		AKraterDigger& Friend = Welcome(Pit, TEXT("Ada"));
		const bool bHad = HasBag(Friend, Things);
		if (Cheat == EKraterCheat::StartOver)
		{
			Give(Friend, Things);
		}
		TestTrue(TEXT("the host leaves the dig"), CastChecked<UKraterCheats>(CastChecked<APlayerController>(Host.GetController())->CheatManager)->Use(Cheat));
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
		return bHad;
	};
	TestFalse(TEXT("nothing at first"), Play(EKraterCheat::StartOver));
	TestFalse(TEXT("nothing in the new dig"), Play(EKraterCheat::GoBack));
	TestTrue(TEXT("what they had, back in the old one"), Play(EKraterCheat::StartOver));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFriendReasonTest, "Krater.Friend.EveryEndHasItsOwnReason", KraterTest::Kind)
bool FKraterFriendReasonTest::RunTest(const FString& Parameters)
{
	const auto Say = [](ENetworkFailure::Type Kind, bool bWasIn, const TCHAR* Said = TEXT("")) { return FString(UKraterGuest::Explain(Kind, bWasIn, Said)); };
	const FString Gone = Say(ENetworkFailure::ConnectionLost, true), Broke = Say(ENetworkFailure::ConnectionTimeout, true), Nobody = Say(ENetworkFailure::ConnectionTimeout, false), Version = Say(ENetworkFailure::OutdatedClient, false), Else = Say(ENetworkFailure::PendingConnectionFailure, false, TEXT("no"));
	TestEqual(TEXT("expired invitation"), Say(ENetworkFailure::PendingConnectionFailure, false, TEXT("InviteRequired")), TEXT("Davet geçersiz. Ev sahibinden yeni bir davet iste."));
	TestEqual(TEXT("full dig"), Say(ENetworkFailure::PendingConnectionFailure, false, TEXT("Server full.")), TEXT("Oyun dolu"));
	TestEqual(TEXT("the host left"), Gone, TEXT("Oyunu kuran çıktı: kendi kazındasın"));
	TestEqual(TEXT("the host left, as the engine tells first"), Say(ENetworkFailure::FailureReceived, true), Gone);
	TestEqual(TEXT("the line broke"), Broke, TEXT("Bağlantı koptu: kendi kazındasın"));
	TestEqual(TEXT("nobody answers"), Nobody, TEXT("Oyuna ulaşılamadı: açık olduğuna bak"));
	TestEqual(TEXT("another version"), Version, TEXT("Oyun sürümleriniz farklı: ikinizde de aynısı olmalı"));
	TestEqual(TEXT("another version, the host's older"), Say(ENetworkFailure::OutdatedServer, false), Version);
	TestEqual(TEXT("anything else"), Else, TEXT("Oyuna girilemedi"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFriendNewsTest, "Krater.Friend.TheFirstReasonIsToldInTheirOwnDigOnce", KraterTest::Kind)
bool FKraterFriendNewsTest::RunTest(const FString& Parameters)
{
	FPit Pit; // their own dig, as the game goes on in it
	UKraterGuest* Guest = Pit.GetTestWorld()->GetGameInstance()->GetSubsystem<UKraterGuest>();
	if (!TestNotNull(TEXT("a game has one"), Guest))
	{
		return false;
	}
	Guest->Leave(TEXT("one"));
	Guest->Leave(TEXT("two"));
	AddExpectedMessagePlain(TEXT("one"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Exact, 1);
	const AKraterDigger& Digger = Pit.Join();
	Pit.GetTestWorld()->SpawnActor<AKraterKeeper>(); // begins as with a new level
	Pit.Run(0.3);
	TestEqual(TEXT("they read it"), Digger.GetNotice(), TEXT("one"));
	TestTrue(TEXT("once"), Guest->TakeNews().IsEmpty());
	Pit.EndPlayInTestWorld();
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFriendVersionTest, "Krater.Friend.OtherValuesAreAnotherVersion", KraterTest::Kind)
bool FKraterFriendVersionTest::RunTest(const FString& Parameters)
{
	const UKraterTuning* Tune = GetDefault<UKraterTuning>();
	UKraterTuning* Other = DuplicateObject(Tune, GetTransientPackage());
	TestEqual(TEXT("the same values"), Other->Sum(), Tune->Sum());
	Other->DepthBonus *= 1.01f;
	TestNotEqual(TEXT("a number"), Other->Sum(), Tune->Sum());
	Other = DuplicateObject(Tune, GetTransientPackage());
	Other->LayerHardness[EKraterLayer::Clay]++;
	TestNotEqual(TEXT("one in a list"), Other->Sum(), Tune->Sum());
	Other = DuplicateObject(Tune, GetTransientPackage());
	Other->CrystalMix[EKraterLayer::Clay].Nebula += 0.01f;
	TestNotEqual(TEXT("one inside of something"), Other->Sum(), Tune->Sum());
	TestTrue(TEXT("the engine asks for it before two games meet"), FNetworkVersion::GetLocalNetworkVersionOverride.IsBound());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFriendAccountTest, "Krater.Friend.TheLineOverSteamSaysWhoTheyAre", KraterTest::Kind)
bool FKraterFriendAccountTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("over Steam"), UKraterParty::AccountOf(TEXT("76561190000000001")), TEXT("76561190000000001"));
	for (const TCHAR* Other : { TEXT("127.0.0.1"), TEXT("192.168.100.200:777"), TEXT("::1"), TEXT("7656119000000000a"), TEXT("") })
	{
		TestTrue(FString::Printf(TEXT("nobody by '%s'"), Other), UKraterParty::AccountOf(Other).IsEmpty());
	}
	TestEqual(TEXT("nor any other number"), UKraterParty::AccountOf(TEXT("7777")), FString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFriendOffTest, "Krater.Friend.WithoutSteamItIsAskedForOnlyOnce", KraterTest::Kind)
bool FKraterFriendOffTest::RunTest(const FString& Parameters)
{
	// Arrange: a service that cannot start, as Steam when it is not running
	struct FNobody : IOnlineFactory
	{
		int32 Tries = 0;
		virtual IOnlineSubsystemPtr CreateSubsystem(FName) override
		{
			Tries++;
			return nullptr;
		}
	} Nobody;
	const FName Name = TEXT("KRATERNOBODY");
	FOnlineSubsystemModule& Services = FModuleManager::GetModuleChecked<FOnlineSubsystemModule>(TEXT("OnlineSubsystem"));
	Services.RegisterPlatformService(Name, &Nobody);
	UKraterParty* Party = NewObject<UKraterParty>(NewObject<UGameInstance>(GEngine));

	// Act: the view asks in every frame
	Party->Use(Name);
	bool bHas = false;
	for (int32 Frame = 0; Frame < 100; Frame++)
	{
		bHas |= Party->HasService();
	}
	Services.UnregisterPlatformService(Name);

	// Assert
	TestFalse(TEXT("there is no service"), bHas);
	TestEqual(TEXT("the engine tried to start it once: each try costs a frame"), Nobody.Tries, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterFriendListTest, "Krater.Friend.WhoPlaysThisGameComesFirst", KraterTest::Kind)
bool FKraterFriendListTest::RunTest(const FString& Parameters)
{
	TArray<FKraterPal> All = { { TEXT("Can") }, { TEXT("zeynep"), FString(), true }, { TEXT("ada") }, { TEXT("Ece"), FString(), true } };
	UKraterParty::Arrange(All);
	FString Names;
	for (const FKraterPal& One : All)
	{
		Names += One.Name + TEXT(" ");
	}
	TestEqual(TEXT("each group by name"), Names, TEXT("Ece zeynep ada Can "));
	return true;
}

#endif
