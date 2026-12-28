#include "Compression/OodleDataCompressionUtil.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestGround.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBagTakeTest, "Krater.Bag.EmptyingPaysExactlyWhatWasInIt", KraterTest::Kind)
bool FKraterBagTakeTest::RunTest(const FString& Parameters)
{
	FKraterLoad Bag = { 80, 200 };
	const FKraterLoad Part = Bag.Take(20);
	TestEqual(TEXT("a quarter of the kilos"), Part.Kg, 20.0);
	TestEqual(TEXT("is a quarter of the money"), Part.Value, 50.0);
	double Paid = Part.Value;
	for (int32 N = 0; N < 100 && Bag.Kg > 0; N++)
	{
		Paid += Bag.Take(1.7).Value;
	}
	TestEqual(TEXT("nothing is left"), Bag.Kg, 0.0);
	TestEqual(TEXT("small parts add up to the whole price"), Paid, 200.0, 0.001);
	TestEqual(TEXT("an empty bag pays nothing"), Bag.Take(10).Value, 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBagPackTest, "Krater.Bag.ClosesWhenFullButACrystalFits", KraterTest::Kind)
bool FKraterBagPackTest::RunTest(const FString& Parameters)
{
	FKraterLoad Bag = { 98, 30 };
	Bag.Pack({ 4, 1 }, false, 2);
	TestEqual(TEXT("ground fills it to the brim"), Bag.Kg, 100.0);
	TestEqual(TEXT("only what fits is paid for"), Bag.Value, 30.5);
	Bag.Pack({ 9, 46 }, true, 0);
	TestEqual(TEXT("a crystal goes in whole"), Bag.Kg, 109.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBagWorthTest, "Krater.Bag.DeeperGroundIsWorthMore", KraterTest::Kind)
bool FKraterBagWorthTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterField Field = KraterTest::MakeGround();
	double Last = 0;
	for (const double Z : { -1.0, -10.0, -19.0, -30.0, -42.0, -55.0 })
	{
		FKraterBiteResult Bite;
		double Kg = 0, Value = 0;
		Bite = Field.Dig({ FVector(5, 5, Z), 0.8f, EKraterLayer::VoidGlass });
		for (const int32 N : Bite.Crystals)
		{
			const FKraterCrystal& Crystal = Field.GetCrystals()[N];
			Kg += Tune.CrystalKg[Crystal.Kind];
			Value += Tune.CrystalValue[Crystal.Kind] * (1 - Crystal.Place.Z * Tune.DepthBonus);
		}
		TestEqual(TEXT("the ground weighs what its volume does"), Bite.Load.Kg - Kg, Bite.Volume * Tune.KgPerCubicMetre, 0.001);
		const double PerKilo = (Bite.Load.Value - Value) / (Bite.Load.Kg - Kg);
		AddInfo(FString::Printf(TEXT("%.0f m down a kilo is worth %.2f"), -Z, PerKilo));
		TestTrue(TEXT("a kilo is worth more than one from above"), PerKilo > Last);
		Last = PerKilo;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBagCrystalsTest, "Krater.Bag.EachCrystalIsDugOnceAndNoneFloats", KraterTest::Kind)
bool FKraterBagCrystalsTest::RunTest(const FString& Parameters)
{
	FKraterField Field = KraterTest::MakeGround();
	const TArray<FKraterCrystal> Same = KraterTest::MakeGround().GetCrystals();
	TestTrue(TEXT("one seed gives one layout"), Same.Num() > 1000 && Same.Num() == Field.GetCrystals().Num() && Same.Last().Place == Field.GetCrystals().Last().Place);

	TSet<int32> Got;
	FRandomStream Random(5);
	for (int32 N = 0; N < 900; N++)
	{
		const FKraterBite Bite = { FVector(Random.FRandRange(-9.f, 9.f), Random.FRandRange(-9.f, 9.f), -N * 0.022), 1.4f, EKraterLayer::Clay };
		for (const int32 Crystal : Field.Dig(Bite).Crystals)
		{
			TestFalse(TEXT("dug twice"), Got.Contains(Crystal));
			TestTrue(TEXT("a shovel leaves crystals in rock it cannot break"), Field.LayerAt(Field.GetCrystals()[Crystal].Place) <= EKraterLayer::Clay);
			Got.Add(Crystal);
		}
	}
	for (int32 N = 0; N < 2500; N++) // small holes everywhere leave thin ridges, which fall by themselves
	{
		Field.Dig({ FVector(Random.FRandRange(-20.f, 20.f), Random.FRandRange(-20.f, 20.f), 0.2 - Random.FRand() * 4), 0.8f, EKraterLayer::Clay });
	}
	int32 Floating = 0;
	for (const FKraterCrystal& Crystal : Field.GetCrystals())
	{
		Floating += !Crystal.bDug && Field.Sample(Crystal.Place) < 0;
	}
	AddInfo(FString::Printf(TEXT("%d of %d crystals dug"), Got.Num(), Field.GetCrystals().Num()));
	TestTrue(TEXT("crystals were found"), Got.Num() > 20);
	TestEqual(TEXT("crystals left in the air"), Floating, 0);

	// An older save in which none of them was taken out: the list is the last thing in it, and each ends with whether it is dug
	TArray<uint8> Bytes, Old;
	FOodleCompressedArray::DecompressToTArray(Bytes, Field.Pack());
	constexpr int32 Size = sizeof(FVector3f) + sizeof(uint8) + sizeof(uint32);
	for (int32 N = 0; N < Field.GetCrystals().Num(); N++)
	{
		FMemory::Memzero(&Bytes[Bytes.Num() - N * Size - sizeof(uint32)], sizeof(uint32));
	}
	FOodleCompressedArray::CompressTArray(Old, Bytes, FOodleDataCompression::ECompressor::Kraken, FOodleDataCompression::ECompressionLevel::Fast);
	TestTrue(TEXT("an older save opens"), Field.Unpack(Old));
	int32 Hanging = 0, Healed = 0;
	for (const FKraterCrystal& Crystal : Field.GetCrystals())
	{
		Hanging += !Crystal.bDug && Field.Sample(Crystal.Place) < 0;
		Healed += Crystal.bDug;
	}
	TestTrue(TEXT("it had some in the air"), Healed > 0);
	TestEqual(TEXT("which are gone when it opens"), Hanging, 0);
	return true;
}

#endif
