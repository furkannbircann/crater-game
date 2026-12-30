#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterKeeper.h"
#include "Compression/OodleDataCompressionUtil.h"
#include "EngineUtils.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeExit.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

using KraterTest::FPit;

namespace
{
	/** A pit with some crystals out of it, and ground that a shaker has broken up beside it. */
	void DigSome(FKraterField& Field)
	{
		for (int32 N = 0; N < 60; N++)
		{
			Field.Dig({ FVector(-1.5 + N % 4, -22.8 + N / 4 % 3, -0.2 - N * 0.1), 1.1f, EKraterLayer::VoidGlass });
		}
		Field.Loosen(FVector(6, 4, 0), 3, EKraterLayer::BlueRock);
	}

	/** The field before 2026-12-30, 48 m wide and 70 m high: how many lattice points it had, and at which of today's it begins on each side and below. */
	constexpr int32 SmallXY = 97, SmallZ = 145, SmallSide = 8, SmallLow = 16;

	/** What the game packed then of the same ground: only the middle of it. */
	TArray<uint8> PackSmall(const FKraterField& Field)
	{
		TArray<uint8> Bytes, Out, Packed;
		FOodleCompressedArray::DecompressToTArray(Bytes, Field.Pack());
		TArray<float> Heights;
		TArray<uint32> Changes;
		TArray<uint8> Loose;
		TArray<FKraterCrystal> Crystals;
		TArray<FKraterShell> Shells;
		FMemoryReader In(Bytes);
		In << Heights << Changes << Loose << Crystals;
		if (Field.IsBall())
		{
			In << Shells;
		}
		const auto Cut = [](auto& All, int32 Tall)
		{
			auto Middle = All;
			Middle.Reset();
			for (int32 At = 0; At < SmallXY * SmallXY * Tall; At++)
			{
				Middle.Add(All[FKraterField::Index(At % SmallXY + SmallSide, At / SmallXY % SmallXY + SmallSide, At / (SmallXY * SmallXY) + (Tall > 1 ? SmallLow : 0))]);
			}
			All = Middle;
		};
		Cut(Changes, SmallZ);
		Cut(Loose, SmallZ);
		if (!Field.IsBall())
		{
			Cut(Heights, 1);
			Crystals.RemoveAll([](const FKraterCrystal& Crystal) { return FVector2D(Crystal.Place).GetAbsMax() > 22.2 || Crystal.Place.Z < -59.7; });
		}
		FMemoryWriter To(Out);
		To << Heights << Changes << Loose << Crystals;
		if (Field.IsBall())
		{
			To << Shells;
		}
		FOodleCompressedArray::CompressTArray(Packed, Out, FOodleDataCompression::ECompressor::Kraken, FOodleDataCompression::ECompressionLevel::Fast);
		return Packed;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSaveSmallGroundTest, "Krater.Save.TheSmallGroundLiesInTheMiddleOfTheWideOne", KraterTest::Kind)
bool FKraterSaveSmallGroundTest::RunTest(const FString& Parameters)
{
	FKraterField Pit = KraterTest::MakeGround(), Moon;
	for (int32 N = 0; N < 40; N++)
	{
		Pit.Dig({ FVector(-1.5 + N % 4, -18.8 + N / 4 % 3, -0.2 - N * 0.1), 1.1f, EKraterLayer::VoidGlass });
	}
	Pit.Dig({ FVector(3, 3, -61), 3, EKraterLayer::VoidGlass });
	Pit.Loosen(FVector(6, 4, 0), 3, EKraterLayer::BlueRock);
	Moon.ResetBall(*GetDefault<UKraterTuning>(), {});
	Moon.Dig({ FVector(8, 0, FKraterField::BallMiddle + 16), 3, EKraterLayer::VoidGlass });
	for (const FKraterField* Was : { &Pit, &Moon })
	{
		FKraterField Is = KraterTest::MakeGround();
		if (!TestTrue(TEXT("it opens"), Is.Unpack(PackSmall(*Was))))
		{
			return false;
		}
		int32 Other = 0, Rough = 0;
		for (int32 At = 0; At < Is.GetDensity().Num(); At++)
		{
			constexpr int32 N = FKraterField::NXY;
			const FVector P = FKraterField::PointAt(At % N, At / N % N, At / (N * N));
			const bool bMiddle = FVector2D(P).GetAbsMax() <= 24 && P.Z >= -70;
			Other += bMiddle && (Is.GetDensity()[At] != Was->GetDensity()[At] || Is.IsLoose(P) != Was->IsLoose(P));
			Rough += FVector2D(P).GetAbsMax() > 24 && !Is.IsBall() && Is.GetDensity()[At] != float(-P.Z);
		}
		TestEqual(TEXT("the ground that was there is the same to the bit"), Other, 0);
		TestEqual(TEXT("round it lies the floor of the crater, as level as it was"), Rough, 0);
		TestTrue(TEXT("and it is kept in the size of today"), KraterTest::MakeGround().Unpack(Is.Pack()));
	}
	FKraterField Is = KraterTest::MakeGround();
	Is.Unpack(PackSmall(Pit));
	int32 Dug = 0, New = 0;
	for (const FKraterCrystal& Crystal : Is.GetCrystals())
	{
		Dug += Crystal.bDug;
		New += FVector2D(Crystal.Place).GetAbsMax() > 22.2 || Crystal.Place.Z < -59.7;
	}
	TestTrue(FString::Printf(TEXT("%d crystals that were dug stay dug, and %d new ones lie in the new ground"), Dug, New), Dug > 0 && New > 1000);
	TestTrue(TEXT("one digs on into the new ground"), Is.Dig({ FVector(25.5, 0, -0.2), 1, EKraterLayer::VoidGlass }).Volume > 0.3 && Is.Dig({ FVector(3, 3, -65), 2, EKraterLayer::VoidGlass }).Volume > 0.3);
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
	const TGuardValue<bool> WithMole(GetMutableDefault<UKraterTuning>()->bMole, true);
	const KraterTest::FTrial Trial;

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
		for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
		{
			Crew.Stock.bOpen[Machine] = Machine % 2;
			Crew.Stock.Owned[Machine] = Machine + 2;
			Crew.Stock.Held[Machine] = Machine;
			TestTrue(TEXT("a machine that this test does not know: is it kept?"), Pit.BuildOne(Machine));
		}
		Crew.Gear.Held[EKraterGear::Lamp] = 4;
		Crew.Gear.Held[EKraterGear::Mirror] = 2;
		Crew.Gear.PutUp({ FVector(-18, 9, Pit.Ground().GetField().TopAt(-18, 9, 1)), FVector::UpVector });
		Crew.Gear.Mirrors[0].Way = FVector::ForwardVector;
		Crew.Seal.State = FKraterSealWork::Lit;
		Crew.Giant.State = FKraterGiantWork::Comes;
		Crew.Seal.Way = { FVector(0, 0, -61), FVector(1, 2, -30), FVector(3, 2, 1) };
		Crew.Gear.Hang({ FVector(-18, 6, Pit.Ground().GetField().TopAt(-18, 6, 1)), FVector::UpVector });
		Pit.Run(60);
		TestTrue(TEXT("it saved itself on the way"), Trial.Find(TEXT(".sav")).Num() == 1);
		TestTrue(TEXT("the mole has dug"), Crew.Moles[0]->GetWork().Nodes.Num() > 10 && Crew.Moles[0]->GetWork().Load.Kg > 0);
		TestTrue(TEXT("the drill has dug"), Crew.Bores[0]->GetStand().Foot.Z < -0.5);
		TestTrue(TEXT("something is on the belt"), Crew.Belt.Lines[FKraterBelts::SideOf(Crew.Hoists[0]->GetSpot().Along)].Piles.Num() > 0);
		Crew.Money = 0;
		Was = Pit.ReadAll();
		Dug = Pit.Ground().GetField().Pack();
		Hour = Crew.GetDay().Hour;
		Pit.EndPlayInTestWorld();
		TestTrue(TEXT("the save before the last one is still there"), Trial.Find(TEXT(".before.sav")).Num() == 1);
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
	TestTrue(TEXT("the giant is bent over the crater, and its crystal lies there"), Crew.Giant.IsLying(Crew.GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()));
	TestTrue(TEXT("the seal is awake, and has been for long"), Crew.Seal.State == FKraterSealWork::Lit && Crew.Seal.Way.Num() == 3 && Crew.Seal.Way[1] == FVector(1, 2, -30) && Crew.Seal.GetFill(Crew.GetServerWorldTimeSeconds(), *GetDefault<UKraterTuning>()) == 1);
	TestTrue(TEXT("a mirror stands as it was turned, and one waits"), Crew.Gear.Mirrors.Num() == 1 && Crew.Gear.Mirrors[0].Way == FVector::ForwardVector && Crew.Gear.Held[EKraterGear::Mirror] == 1);
	TestTrue(TEXT("a lamp hangs, and three wait"), Crew.Gear.Lamps.Num() == 1 && Crew.Gear.Held[EKraterGear::Lamp] == 3);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSaveNoMoleTest, "Krater.Save.MolesOfAnOldDigArePaidBack", KraterTest::Kind)
bool FKraterSaveNoMoleTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const TGuardValue<bool> Switch(GetMutableDefault<UKraterTuning>()->bMole, true);
	const KraterTest::FTrial Trial;
	constexpr int32 Mole = EKraterMachine::Mole, Belt = EKraterMachine::Belt;
	constexpr double Before = 1e6;
	double Money = Before, Carried = 0;
	TArray<uint8> Dug;
	{
		FPit Pit;
		AKraterGameState& Crew = Pit.Crew();
		for (int32 N = 0; N < 3; N++) // its lock and two of them
		{
			TestTrue(TEXT("bought"), Crew.Stock.Buy(Mole, Money, Tune));
		}
		TestTrue(TEXT("and made better"), Crew.Upgrades.Buy(EKraterUpgrade::Mole, Money, Tune) && Crew.Upgrades.Buy(EKraterUpgrade::Mole, Money, Tune));
		TestTrue(TEXT("one of them stands"), Pit.BuildOne(Mole));
		Crew.Stock.Held[Mole] = 1;
		const double Along = Crew.Moles[0]->GetSpot().Along;
		Crew.Belt.Lines[FKraterBelts::SideOf(Along)].Lay(FKraterBelts::WayOf(Along));
		Crew.Stock.Owned[Belt] = 1;
		Pit.Run(25);
		Carried = Crew.Moles[0]->GetWork().Load.Value;
		TestTrue(TEXT("it has dug and carries something"), Carried > 0);
		Crew.Money = Money;
		Dug = Pit.Ground().GetField().Pack();
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
	}

	GetMutableDefault<UKraterTuning>()->bMole = false;
	FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	int32 Standing = 0;
	for (TActorIterator<AKraterMole> It(Pit.GetTestWorld()); It; ++It)
	{
		Standing++;
	}
	TestTrue(TEXT("none is left, in the pit or in the hand"), Standing == 0 && Crew.Moles.IsEmpty() && !Crew.Stock.bOpen[Mole] && Crew.Stock.Owned[Mole] == 0 && Crew.Stock.Held[Mole] == 0);
	TestEqual(TEXT("nor its levels"), Crew.Upgrades.Level[EKraterUpgrade::Mole], 1);
	TestTrue(FString::Printf(TEXT("all that was paid is back, and its load is sold: %.2f and %.2f"), Crew.Money - Before, Carried), FMath::IsNearlyEqual(Crew.Money, Before + Carried, 0.01));
	TestTrue(TEXT("its belt is in the hand again"), !Crew.Belt.IsLaid() && Crew.Stock.Held[Belt] == 1);
	TestTrue(TEXT("its tunnel stays"), Pit.Ground().GetField().Pack() == Dug);
	const double Now = Crew.Money;
	Pit.EndPlayInTestWorld();
	Pit.ForwardErrorMessages(this);

	FPit Again;
	TestEqual(TEXT("it is paid back only once"), Again.Crew().Money, Now);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterSaveSmallDigTest, "Krater.Save.AnOldDigMovesOutWithTheCamp", KraterTest::Kind)
bool FKraterSaveSmallDigTest::RunTest(const FString& Parameters)
{
	const KraterTest::FTrial Trial;
	constexpr int32 Hoist = EKraterMachine::Hoist, Belt = EKraterMachine::Belt, Bridge = EKraterMachine::Bridge;
	FVector Nest, Catcher, Bore, Camp;
	{
		FPit Pit;
		AKraterGameState& Crew = Pit.Crew();
		for (const int32 Machine : { Hoist, int32(EKraterMachine::Bore), int32(EKraterMachine::Gate), int32(EKraterMachine::Nest), int32(EKraterMachine::Catcher), Bridge })
		{
			TestTrue(TEXT("it stands"), Pit.BuildOne(Machine));
		}
		const double Along = Crew.Hoists[0]->GetSpot().Along;
		Crew.Belt.Lines[FKraterBelts::SideOf(Along)].Lay(FKraterBelts::WayOf(Along));
		for (int32& Held : Crew.Stock.Held)
		{
			Held = 0;
		}
		FKraterLoad Load;
		Load.Kg = 10;
		Load.Value = 50;
		Crew.Hoists[0]->GetHopper().Add(Load);
		Crew.Money = 100;
		Crew.Gear.Lamps = { { FVector(4, 5, -3) }, { FVector(-30, 2, 0) } };
		Crew.Core.State = FKraterCoreWork::Lies;
		Crew.Core.Place = FVector(5, -30, 0);
		Nest = Crew.Nests[0]->GetStand().Foot;
		Catcher = Crew.Catchers[0]->GetStand().Foot;
		Bore = Crew.Bores[0]->GetStand().Foot;
		Camp = FVector(-7, -36, 180);
		Crew.Gates[0]->SetCamp(Camp);
		FindFProperty<FBoolProperty>(AKraterKeeper::StaticClass(), TEXT("bWide"))->SetPropertyValue_InContainer(AKraterKeeper::In(Crew), false); // as if the pit had not grown yet
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
	}
	{
		FPit Pit;
		AKraterGameState& Crew = Pit.Crew();
		TestTrue(TEXT("the hoist, the bridge and the belt are in the hand again"), Crew.Hoists.IsEmpty() && !Crew.Belt.IsLaid() && Crew.Stock.Held[Hoist] == 1 && Crew.Stock.Held[Bridge] == 1 && Crew.Stock.Held[Belt] == 1);
		TestTrue(TEXT("what they held is sold"), FMath::IsNearlyEqual(Crew.Money, 100 + 50 * Crew.GetSale(), 0.01));
		TestTrue(TEXT("what stood behind the belts has gone out with them"), Crew.Nests[0]->GetStand().Foot.Size2D() > Nest.Size2D() + 3.9 && Crew.Catchers[0]->GetStand().Foot.Size2D() > Catcher.Size2D() + 3.9);
		TestTrue(TEXT("so have the end of the gate, the lamp and the core in the camp"), Crew.Gates[0]->GetCamp().Equals(Camp - FVector(0, 4, 0), 0.01) && Crew.Gear.Lamps[1].Place.Equals(FVector(-34, 2, 0)) && Crew.Core.Place.Equals(FVector(5, -34, 0), 0.5));
		TestTrue(TEXT("what is in the pit stays"), Crew.Bores[0]->GetStand().Foot.Equals(Bore, 0.01) && Crew.Gear.Lamps[0].Place.Equals(FVector(4, 5, -3)));
		TestEqual(TEXT("a copy of the old file is kept"), Trial.Find(TEXT(".sav.*.small")).Num(), 1);
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
	}
	FPit Again;
	TestTrue(TEXT("it moves only once"), Again.Crew().Gear.Lamps[1].Place.Equals(FVector(-34, 2, 0)) && Trial.Find(TEXT(".sav.*.small")).Num() == 1);
	return true;
}

#endif
