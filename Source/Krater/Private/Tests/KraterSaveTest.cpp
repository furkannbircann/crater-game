#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestGround.h"
#include "KraterBore.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterHoist.h"
#include "KraterMole.h"
#include "KraterSave.h"
#include "KraterShaker.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Tests/AutomationCommon.h"

namespace
{
	/** The game itself, without a player. */
	struct FPit : FTestWorldWrapper
	{
		FPit()
		{
			CreateTestWorld(EWorldType::Game);
			BeginPlayInTestWorld();
		}
		AKraterGameState& Crew() const { return *GetTestWorld()->GetGameStateChecked<AKraterGameState>(); }
		AKraterGround& Ground() const { return *CastChecked<AKraterGround>(UGameplayStatics::GetActorOfClass(GetTestWorld(), AKraterGround::StaticClass())); }
		template <typename T, typename P>
		T* Build(TArray<TObjectPtr<T>>& Among, const P& Place)
		{
			Among.Add(GetTestWorld()->SpawnActor<T>());
			Among.Last()->Start(Place);
			return Among.Last();
		}
		void Run(double Seconds)
		{
			for (double Time = 0; Time < Seconds; Time += 0.1)
			{
				TickTestWorld(0.1f);
			}
		}
		/** What has to come back: the crew, and every machine. */
		TArray<FKraterRecord> ReadAll() const
		{
			TArray<const UObject*> All = { &Crew() };
			All.Append(Crew().Hoists);
			All.Append(Crew().Shakers);
			All.Append(Crew().Bores);
			All.Append(Crew().Moles);
			TArray<FKraterRecord> Records;
			for (const UObject* Object : All)
			{
				Records.Add(FKraterCopy(*Object).Write());
			}
			return Records;
		}
	};

	/** A pit with some crystals out of it, and ground that a shaker has broken up beside it. */
	void DigSome(FKraterField& Field)
	{
		for (int32 N = 0; N < 60; N++)
		{
			Field.Dig({ FVector(-1.5 + N % 4, -18.8 + N / 4 % 3, -0.2 - N * 0.1), 1.1f, EKraterLayer::VoidGlass });
		}
		Field.Loosen(FVector(6, 4, 0), 3, EKraterLayer::BlueRock);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSaveGroundTest, "Krater.Save.TheGroundComesBackToTheBit", KraterTest::Kind)
bool FKraterSaveGroundTest::RunTest(const FString& Parameters)
{
	FKraterField Field = KraterTest::MakeGround();
	const int32 Untouched = Field.Pack().Num();
	DigSome(Field);
	const TArray<uint8> Packed = Field.Pack();
	AddInfo(FString::Printf(TEXT("%d bytes untouched, %d with a pit"), Untouched, Packed.Num()));
	TestTrue(TEXT("untouched ground takes hardly any room"), Untouched < 150000);

	// A later version of the game may lay a new dig out differently
	UKraterTuning* Later = DuplicateObject(GetDefault<UKraterTuning>(), GetTransientPackage());
	Later->Seed++;
	Later->CrystalDensity *= 2;
	FKraterField Opened;
	Opened.Reset(*Later);
	Opened.TakeDirty();
	TestTrue(TEXT("it opens"), Opened.Unpack(Packed));
	TestTrue(TEXT("every voxel is the same"), Opened.GetDensity() == Field.GetDensity());
	TestTrue(TEXT("loose ground is still loose"), Field.IsLoose(FVector(6, 4, -1)) && Opened.IsLoose(FVector(6, 4, -1)) && !Opened.IsLoose(FVector(-9, 9, -1)));
	TestEqual(TEXT("the crystals are those of this dig"), Opened.GetCrystals().Num(), Field.GetCrystals().Num());
	int32 Dug = 0;
	for (int32 N = 0; N < Field.GetCrystals().Num() && N < Opened.GetCrystals().Num(); N++)
	{
		const FKraterCrystal& Was = Field.GetCrystals()[N], &Is = Opened.GetCrystals()[N];
		Dug += Was.bDug;
		if (Was.Kind != Is.Kind || Was.bDug != Is.bDug || !Was.Place.Equals(Is.Place, 1e-5))
		{
			AddError(FString::Printf(TEXT("crystal %d is another one"), N));
			return false;
		}
	}
	TestTrue(TEXT("the ones that were dug stay dug"), Dug > 0);
	TestTrue(TEXT("kept again it is the same"), Opened.Pack() == Packed);
	TestEqual(TEXT("all of it is drawn again"), Opened.TakeDirty().Num(), FKraterField::NumChunks);
	const FKraterBite Bite = { FVector(0, -18, -7), 1.2f, EKraterLayer::VoidGlass };
	TestEqual(TEXT("and it digs on just the same"), Opened.Dig(Bite).Load.Value, Field.Dig(Bite).Load.Value);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSaveGroundBrokenTest, "Krater.Save.GroundThatIsNoneIsRefused", KraterTest::Kind)
bool FKraterSaveGroundBrokenTest::RunTest(const FString& Parameters)
{
	FKraterField Field = KraterTest::MakeGround();
	const TArray<uint8> Whole = Field.Pack();
	DigSome(Field);
	const TArray<uint8> Before = Field.Pack();
	TArray<uint8> Half = Whole;
	Half.SetNum(Whole.Num() / 2);
	TestFalse(TEXT("half of it"), Field.Unpack(Half));
	TestFalse(TEXT("nothing"), Field.Unpack({}));
	TestTrue(TEXT("the ground there was is not touched"), Field.Pack() == Before);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSaveFieldsTest, "Krater.Save.FieldsThatCameOrWentDoNotMatter", KraterTest::Kind)
bool FKraterSaveFieldsTest::RunTest(const FString& Parameters)
{
	AKraterGameState* Was = NewObject<AKraterGameState>();
	Was->Upgrades.Level[EKraterUpgrade::Bag] = 3;
	Was->Belt.Lines[1].Piles.AddDefaulted_GetRef().Load.Crystals[EKraterCrystal::Gold] = 4;
	FKraterRecord Record = FKraterCopy(*Was).Write();
	TestTrue(TEXT("the machines were kept"), Record.Fields.Remove(TEXT("Stock StructProperty")) == 1); // as if that game had none yet
	Record.Fields.Add(TEXT("Fuel DoubleProperty"), { 1, 2, 3 }); // and something that is gone since

	AKraterGameState* Is = NewObject<AKraterGameState>();
	Is->Money = 70;
	Is->Stock.Owned[EKraterMachine::Hoist] = 2;
	FKraterSave().Give(Record, *Is);
	TestEqual(TEXT("no money is kept as well"), Is->Money, 0.0);
	TestEqual(TEXT("a level"), Is->Upgrades.Level[EKraterUpgrade::Bag], 3);
	TestTrue(TEXT("what lies on the belt"), Is->Belt.Lines[1].Piles.Num() == 1 && Is->Belt.Lines[1].Piles[0].Load.Crystals[EKraterCrystal::Gold] == 4);
	TestEqual(TEXT("what was not kept stays as it is"), Is->Stock.Owned[EKraterMachine::Hoist], 2);

	Is->Money = 70;
	Record.Fields.Add(TEXT("Money ArrayProperty"), Record.Fields.FindAndRemoveChecked(TEXT("Money DoubleProperty")));
	FKraterSave().Give(Record, *Is);
	TestEqual(TEXT("and so does what was something else once"), Is->Money, 70.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSaveFileTest, "Krater.Save.ABrokenFileCostsOneSaveAtMost", KraterTest::Kind)
bool FKraterSaveFileTest::RunTest(const FString& Parameters)
{
	IFileManager& Files = IFileManager::Get();
	const FString Folder = FPaths::AutomationTransientDir() / TEXT("KraterSave"), File = Folder / TEXT("Dig.sav"), Before = Folder / TEXT("Dig.before.sav");
	Files.DeleteDirectory(*Folder, false, true);
	ON_SCOPE_EXIT { Files.DeleteDirectory(*Folder, false, true); };

	constexpr uint8 Misfit = 9;
	const auto Keep = [&](uint8 Dig)
	{
		FKraterSave Save;
		Save.Ground = { Dig };
		TestTrue(TEXT("it is written"), Save.Write(File));
	};
	const auto Expect = [&](const FString& Case, EKraterOpening Opening, const TArray<uint8>& Dig, int32 PutAside)
	{
		FKraterSave Save;
		TestEqual(Case + TEXT(": opening"), int32(Save.Open(File, [&Save] { return !Save.Ground.Contains(Misfit); })), int32(Opening));
		TestTrue(Case + TEXT(": the right dig"), Save.Ground == Dig);
		TArray<FString> Broken;
		Files.FindFiles(Broken, *(Folder / TEXT("*.broken")), true, false);
		TestEqual(Case + TEXT(": put aside"), Broken.Num(), PutAside);
		for (const FString& Name : Broken)
		{
			Files.Delete(*(Folder / Name));
		}
	};
	const auto Spoil = [&](const FString& Name, TFunctionRef<void(TArray<uint8>&)> How)
	{
		TArray<uint8> Bytes;
		TestTrue(TEXT("there is something to spoil"), FFileHelper::LoadFileToArray(Bytes, *Name));
		How(Bytes);
		FFileHelper::SaveArrayToFile(Bytes, *Name);
	};

	Expect(TEXT("no save yet"), EKraterOpening::None, {}, 0);
	Keep(1);
	Expect(TEXT("the first"), EKraterOpening::Last, { 1 }, 0);
	Keep(2);
	Keep(3);
	Expect(TEXT("the last of three"), EKraterOpening::Last, { 3 }, 0);

	const auto Half = [](TArray<uint8>& Bytes) { Bytes.SetNum(Bytes.Num() / 2); };
	const TPair<const TCHAR*, TFunction<void(TArray<uint8>&)>> Ways[] = {
		{ TEXT("half of it is missing"), Half },
		{ TEXT("nearly all of it is missing"), [](TArray<uint8>& Bytes) { Bytes.SetNum(5); } },
		{ TEXT("it is empty"), [](TArray<uint8>& Bytes) { Bytes.Reset(); } },
		{ TEXT("one bit is wrong"), [](TArray<uint8>& Bytes) { Bytes[Bytes.Num() / 2] ^= 1; } },
		{ TEXT("it is something else"), [](TArray<uint8>& Bytes) { Bytes[0]++; } },
		{ TEXT("a newer game wrote it"), [](TArray<uint8>& Bytes) { Bytes[4]++; } },
	};
	for (const auto& [Case, Way] : Ways)
	{
		Keep(4);
		Keep(5);
		Spoil(File, Way);
		Expect(Case, EKraterOpening::Before, { 4 }, 1);
	}
	Keep(4);
	Keep(Misfit);
	Expect(TEXT("its ground does not fit"), EKraterOpening::Before, { 4 }, 1);
	Expect(TEXT("only the one before is there"), EKraterOpening::Last, { 4 }, 0);

	Keep(5);
	Spoil(File, Half);
	Spoil(Before, Half);
	Expect(TEXT("both are broken"), EKraterOpening::Failed, {}, 2);
	Keep(6);
	Expect(TEXT("a new dig after that"), EKraterOpening::Last, { 6 }, 0);

	const TUniquePtr<IFileHandle> Held(FPlatformFileManager::Get().GetPlatformFile().OpenWrite(*File, true));
	Expect(TEXT("another program holds it"), EKraterOpening::Stuck, {}, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSaveDigTest, "Krater.Save.ADigGoesOnWhereItWasLeft", KraterTest::Kind)
bool FKraterSaveDigTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const TGuardValue<float> Rich(GetMutableDefault<UKraterTuning>()->StartMoney, 500.f);
	const FString Line = FCommandLine::Get(), File = FPaths::ProjectSavedDir() / TEXT("SaveGames/KraterTest.sav"), Before = FPaths::ProjectSavedDir() / TEXT("SaveGames/KraterTest.before.sav");
	const auto Forget = [&]
	{
		IFileManager::Get().Delete(*File);
		IFileManager::Get().Delete(*Before);
	};
	Forget();
	FCommandLine::Append(TEXT(" -KraterSave=KraterTest"));
	ON_SCOPE_EXIT
	{
		Forget();
		FCommandLine::Set(*Line);
	};

	TArray<FKraterRecord> Was;
	TArray<uint8> Dug;
	float Hour = 0;
	{
		FPit Pit;
		AKraterGameState& Crew = Pit.Crew();
		TestEqual(TEXT("a new dig begins with the money for it"), Crew.Money, 500.0);
		for (int32 Kind = 0; Kind < EKraterUpgrade::Count; Kind++)
		{
			Crew.Upgrades.Level[Kind] = FMath::Min(Kind + 2, FKraterUpgrades::Top(Kind, Tune));
		}
		const FKraterField& Field = Pit.Ground().GetField();
		const FKraterHoistSpot Spot = FKraterHoistSpot::Plan(FVector2D(12, -27), 0, Tune);
		for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
		{
			Crew.Stock.bOpen[Machine] = Machine % 2;
			Crew.Stock.Owned[Machine] = Machine + 2;
			Crew.Stock.Held[Machine] = Machine;
			switch (Machine)
			{
			case EKraterMachine::Hoist: Pit.Build(Crew.Hoists, Spot); break;
			case EKraterMachine::Belt: Crew.Belt.Lines[FKraterBelts::SideOf(Spot.Along)].Lay(FKraterBelts::WayOf(Spot.Along)); break;
			case EKraterMachine::Shaker: Pit.Build(Crew.Shakers, FKraterStand::On(Field, FVector(-8, 0, 1), {})); break;
			case EKraterMachine::Bore: Pit.Build(Crew.Bores, FKraterStand::On(Field, FVector(Spot.Bucket, 1), {})); break;
			case EKraterMachine::Mole:
			{
				AKraterMole* Mole = Pit.Build(Crew.Moles, FKraterMoleSpot::Plan(FVector2D(27, 5)));
				Mole->Send(Mole->Plan(FVector(12, 5, -7)));
				break;
			}
			default: AddError(TEXT("There is a machine that this test does not know: is it kept?"));
			}
		}
		Pit.Run(60);
		TestTrue(TEXT("it saved itself on the way"), IFileManager::Get().FileExists(*File));
		TestTrue(TEXT("the mole has dug"), Crew.Moles[0]->GetWork().Nodes.Num() > 10 && Crew.Moles[0]->GetWork().Load.Kg > 0);
		TestTrue(TEXT("the drill has dug"), Crew.Bores[0]->GetStand().Foot.Z < -0.5);
		TestTrue(TEXT("something is on the belt"), Crew.Belt.Lines[FKraterBelts::SideOf(Spot.Along)].Piles.Num() > 0);
		Crew.Money = 0;
		Was = Pit.ReadAll();
		Dug = Pit.Ground().GetField().Pack();
		Hour = Crew.GetDay().Hour;
		Pit.EndPlayInTestWorld();
		TestTrue(TEXT("the save before the last one is still there"), IFileManager::Get().FileExists(*Before));
		Pit.ForwardErrorMessages(this);
	}

	FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	const TArray<FKraterRecord> Is = Pit.ReadAll();
	if (!TestEqual(TEXT("as many machines"), Is.Num(), Was.Num()))
	{
		return false;
	}
	for (int32 N = 0; N < Was.Num(); N++)
	{
		TestEqual(TEXT("the machine"), Is[N].Class, Was[N].Class);
		for (const auto& [Name, Bytes] : Was[N].Fields)
		{
			const TArray<uint8>* Now = Is[N].Fields.Find(Name);
			TestTrue(FString::Printf(TEXT("%s of %s is the same"), *Name, *Was[N].Class), Now && *Now == Bytes);
		}
	}
	TestTrue(TEXT("the ground is the same"), Pit.Ground().GetField().Pack() == Dug);
	TestTrue(TEXT("so is the time of day"), FMath::IsNearlyEqual(Crew.GetDay().Hour, Hour, 0.01f));

	const int32 Tunnel = Crew.Moles[0]->GetWork().Nodes.Num();
	const double Foot = Crew.Bores[0]->GetStand().Foot.Z;
	Pit.Run(30);
	TestTrue(TEXT("the mole digs on"), Crew.Moles[0]->GetWork().Nodes.Num() > Tunnel);
	TestTrue(TEXT("the drill digs on"), Crew.Bores[0]->GetStand().Foot.Z < Foot);
	TestTrue(TEXT("the belt earns on"), Crew.Money > 0);
	Pit.EndPlayInTestWorld();
	Pit.ForwardErrorMessages(this);
	return true;
}

#endif
