#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterFurnace.h"
#include "KraterMazeShape.h"
#include "KraterCore.h"
#include "KraterMoon.h"
#include "KraterMoonWork.h"
#include "KraterRise.h"
#include "Camera/PlayerCameraManager.h"
#include "KraterTuning.h"

using KraterTest::FPit;

// The moon of all that was sold: docs/superpowers/specs/2026-12-27-moon-design.md, "Kurallar"
namespace
{
	FKraterLoad LoadOf(int32 Layer, float Kg)
	{
		FKraterLoad Load;
		Load.Kg = Load.Ground[Layer] = Kg;
		return Load;
	}
	double KgOf(const FKraterMoonWork& Moon, int32 Layer)
	{
		double Kg = 0;
		for (const FKraterMoonBand& Band : Moon.Bands)
		{
			Kg += Band.Layer == Layer ? Band.Kg : 0;
		}
		return Kg;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoonBandsTest, "Krater.Moon.TheLastSoldLiesOnTop", KraterTest::Kind)
bool FKraterMoonBandsTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterMoonWork Moon;
	TestEqual(TEXT("there is none before the first sale"), Moon.GetSize(Tune), 0.0);
	for (const int32 Layer : { EKraterLayer::Dust, EKraterLayer::Clay, EKraterLayer::Dust })
	{
		for (int32 N = 0; N < 100; N++) // a bag is emptied little by little
		{
			Moon.Add(LoadOf(Layer, 1), Tune);
		}
	}
	if (TestEqual(TEXT("three bands"), Moon.Bands.Num(), 3))
	{
		TestTrue(TEXT("dust, clay, dust"), Moon.Bands[0].Layer == EKraterLayer::Dust && Moon.Bands[1].Layer == EKraterLayer::Clay && Moon.Bands[2].Layer == EKraterLayer::Dust);
		TestTrue(TEXT("each as thick as it is heavy"), Moon.LayerAt(0) == EKraterLayer::Dust && Moon.LayerAt(0.3) == EKraterLayer::Dust && Moon.LayerAt(0.36) == EKraterLayer::Clay
			&& Moon.LayerAt(0.64) == EKraterLayer::Clay && Moon.LayerAt(0.7) == EKraterLayer::Dust && Moon.LayerAt(1) == EKraterLayer::Dust);
		TestTrue(TEXT("nothing is lost"), FMath::IsNearlyEqual(Moon.GetKg(), 300, 0.01));
	}

	FKraterMoonWork Mixed;
	FKraterLoad Both = LoadOf(EKraterLayer::Clay, 1);
	Both.Add(LoadOf(EKraterLayer::Basalt, 2));
	Mixed.Add(LoadOf(EKraterLayer::Dust, 1000), Tune);
	for (int32 N = 0; N < 200; N++)
	{
		Mixed.Add(Both, Tune);
	}
	TestTrue(FString::Printf(TEXT("a mixed bag gives few bands: %d"), Mixed.Bands.Num()), Mixed.Bands.Num() >= 3 && Mixed.Bands.Num() <= 14);
	FKraterMoonWork Once;
	Once.Add(Both, Tune);
	TestTrue(TEXT("sold at once, the deepest is on top"), Once.Bands.Num() == 2 && Once.Bands.Last().Layer == EKraterLayer::Basalt);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoonManyTest, "Krater.Moon.ItNeverHasTooManyBandsAndLosesNothing", KraterTest::Kind)
bool FKraterMoonManyTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterMoonWork Moon;
	double Sold[EKraterLayer::VoidGlass + 1] = {};
	for (int32 N = 0; N < 600; N++)
	{
		const int32 Layer = (N * 7 + N / 5) % UE_ARRAY_COUNT(Sold);
		const float Kg = 50 + 37 * (N % 29);
		Moon.Add(LoadOf(Layer, Kg), Tune);
		Sold[Layer] += Kg;
		if (Moon.Bands.Num() > FKraterMoonWork::Most || Moon.Bands.Last().Kg <= 0)
		{
			AddError(FString::Printf(TEXT("%d bands after %d sales"), Moon.Bands.Num(), N + 1));
			return false;
		}
	}
	for (int32 Layer = 0; Layer < UE_ARRAY_COUNT(Sold); Layer++)
	{
		TestTrue(FString::Printf(TEXT("all of layer %d is there"), Layer), FMath::IsNearlyEqual(KgOf(Moon, Layer), Sold[Layer], 0.1));
	}
	for (int32 N = 1; N < Moon.Bands.Num(); N++)
	{
		TestTrue(TEXT("neighbours are never of one kind"), Moon.Bands[N].Layer != Moon.Bands[N - 1].Layer);
	}
	const double Before = Moon.GetKg();
	for (int32 N = 0; N < 4000; N++)
	{
		Moon.Add(LoadOf(EKraterLayer::VoidGlass, 5), Tune);
	}
	TestTrue(TEXT("a long sale lies on top, also when there were many bands"), Moon.Bands.Last().Layer == EKraterLayer::VoidGlass && Moon.Bands.Last().Kg > 0.9 * (Moon.GetKg() - Before));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoonSizeTest, "Krater.Moon.ItGrowsLikeABallUpToItsFullSize", KraterTest::Kind)
bool FKraterMoonSizeTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const auto SizeOf = [&Tune](double Share)
	{
		FKraterMoonWork Moon;
		Moon.Add(LoadOf(EKraterLayer::Dust, Share * Tune.MoonFull), Tune);
		return Moon.GetSize(Tune);
	};
	TestTrue(TEXT("an eighth of the ground is half as wide"), FMath::IsNearlyEqual(SizeOf(0.125), 0.5, 1e-4));
	TestTrue(TEXT("full"), FMath::IsNearlyEqual(SizeOf(1), 1, 1e-4));
	TestEqual(TEXT("and no wider"), SizeOf(3), 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoonSaleTest, "Krater.Moon.WhatTheFurnaceBurnsGoesIntoIt", KraterTest::Kind)
bool FKraterMoonSaleTest::RunTest(const FString& Parameters)
{
	FPit Pit;
	AKraterGameState& Crew = Pit.Crew();
	FKraterLoad Load = LoadOf(EKraterLayer::Clay, 40);
	Load.Value = 10;
	const double Money = Crew.Money;
	CastChecked<AKraterFurnace>(UGameplayStatics::GetActorOfClass(Pit.GetTestWorld(), AKraterFurnace::StaticClass()))->Burn(Load);
	TestTrue(TEXT("it pays"), FMath::IsNearlyEqual(Crew.Money - Money, 10 * Crew.Give(EKraterUpgrade::Furnace), 1e-6));
	TestTrue(TEXT("by the furnace"), FMath::IsNearlyEqual(KgOf(Crew.Moon, EKraterLayer::Clay), 40, 1e-3));

	AKraterLaser* Laser = Pit.Build(Crew.Lasers, FKraterStand::On(Pit.Ground().GetField(), FVector(-12, -12, 1), FKraterLaserWork::Bulk()));
	Pit.Run(60);
	TestTrue(TEXT("and by the laser"), Laser && Crew.Moon.GetKg() > 41);
	Pit.EndPlayInTestWorld();
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoonSkyTest, "Krater.Moon.ItStandsInTheSkyFromTheFirstSaleOn", KraterTest::Kind)
bool FKraterMoonSkyTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	Pit.Run(0.3);
	const AKraterMoon& Moon = *CastChecked<AKraterMoon>(UGameplayStatics::GetActorOfClass(Pit.GetTestWorld(), AKraterMoon::StaticClass()));
	const auto IsSeen = [&Moon] { return Moon.GetRootComponent()->IsVisible(); };
	TestFalse(TEXT("none before the first sale"), IsSeen());
	Pit.Crew().Sell(LoadOf(EKraterLayer::Dust, 100));
	Pit.Run(0.3);
	const float Soon = Moon.GetWidth();
	Pit.Run(6);
	TestTrue(TEXT("it swells to its size"), IsSeen() && Soon > 0 && Soon < Moon.GetWidth() && FMath::IsNearlyEqual(Moon.GetWidth(), Tune.MoonWide * float(Pit.Crew().Moon.GetSize(Tune)), 0.01f));

	const FVector ToCrater = AKraterMoon::ToFace(-AKraterMoon::GetMiddle().GetSafeNormal());
	TestTrue(TEXT("a sun behind the crater lights all of its face"), ToCrater.Equals(FVector(0, 0, 1), 1e-3));
	TestTrue(TEXT("one overhead lights its top"), AKraterMoon::ToFace(FVector::UpVector).Y > 0.9);

	const auto LookFrom = [&Pit, &Digger](const FVector& Place) // a player without a screen has eyes that stay where they are
	{
		FMinimalViewInfo View;
		View.Location = Place;
		CastChecked<APlayerController>(Digger.GetController())->PlayerCameraManager->SetCameraCachePOV(View);
		Pit.Run(0.1);
	};
	LookFrom(FKraterMazeShape::ToWorld(FVector::ZeroVector));
	TestFalse(TEXT("the star labyrinth has a sky of its own"), IsSeen());
	LookFrom(FVector(0, -2390, 110));
	TestTrue(TEXT("back in the crater it is there"), IsSeen());
	Pit.EndPlayInTestWorld();
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoonRiseTest, "Krater.Moon.TheDustOfASaleFliesFromTheChimneyIntoIt", KraterTest::Kind)
bool FKraterMoonRiseTest::RunTest(const FString& Parameters)
{
	FKraterRise Rise;
	FKraterLoad Crystals;
	Crystals.Kg = 5;
	Crystals.Crystals[0] = 1;
	TestFalse(TEXT("crystals give no dust"), Rise.Feed(Crystals) || Rise.Left > 0);
	TestTrue(TEXT("it begins with the first ground"), Rise.Feed(LoadOf(EKraterLayer::Clay, 1)) && Rise.Left > 0);
	TestFalse(TEXT("and only once for a bag that is emptied little by little"), Rise.Feed(LoadOf(EKraterLayer::Clay, 1)));
	Rise.Left = -1;
	TestFalse(TEXT("a belt that feeds it now and then does not begin anew each time"), Rise.Feed(LoadOf(EKraterLayer::Clay, 1)));
	Rise.Left = -10;
	TestTrue(TEXT("but the next bag does"), Rise.Feed(LoadOf(EKraterLayer::Clay, 1)));
	for (const float Luck : { 0.f, 0.5f, 1.f })
	{
		TestEqual(TEXT("in the colour of what was sold"), Rise.Pick(Luck), int32(EKraterLayer::Clay));
	}
	for (int32 N = 0; N < 60; N++)
	{
		Rise.Feed(LoadOf(EKraterLayer::Basalt, 1));
		Rise.Pick(0.5f);
	}
	TestTrue(TEXT("a new colour soon takes over"), Rise.Pick(0.1f) == EKraterLayer::Basalt && Rise.Pick(1) == EKraterLayer::Basalt);

	const FVector Chimney(-90, -2766, 590), Moon = AKraterMoon::GetMiddle();
	TestTrue(TEXT("from the chimney"), FKraterRise::PlaceAt(Chimney, Moon, 0).Equals(Chimney, 1));
	TestTrue(TEXT("into the moon"), FVector::Dist(FKraterRise::PlaceAt(Chimney, Moon, 1), Moon) < 0.01 * Moon.Size());
	const FVector Soon = FKraterRise::PlaceAt(Chimney, Moon, 0.1f) - Chimney;
	TestTrue(TEXT("upwards at first"), Soon.Z > 2 * Soon.Size2D());
	double Last = -1;
	for (float Share = 0; Share <= 1; Share += 0.05f)
	{
		const double Far = FVector::Dist(FKraterRise::PlaceAt(Chimney, Moon, Share), Chimney);
		TestTrue(TEXT("always on"), Far > Last);
		Last = Far;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoonSeedTest, "Krater.Moon.TheSeedOfTheCoreFliesIntoItAndLightsIt", KraterTest::Kind)
bool FKraterMoonSeedTest::RunTest(const FString& Parameters)
{
	const KraterTest::FTrial Trial;
	const auto Find = [](const FPit& Pit, auto*& Found) { Found = CastChecked<std::remove_reference_t<decltype(*Found)>>(UGameplayStatics::GetActorOfClass(Pit.GetTestWorld(), std::remove_reference_t<decltype(*Found)>::StaticClass())); };
	AKraterCore* Core = nullptr;
	AKraterMoon* Moon = nullptr;
	{
		FPit Pit;
		Pit.Join();
		Find(Pit, Core);
		Find(Pit, Moon);
		Pit.Crew().Sell(LoadOf(EKraterLayer::Dust, 100));
		Pit.Run(1);
		TestTrue(TEXT("nothing flies while the core is far down"), Core->GetFlight() == 0 && Moon->GetHeart() == 0);
		Pit.Crew().Core.State = FKraterCoreWork::Stands;
		Pit.Run(3);
		TestTrue(TEXT("it waits until the lid is open and its words are read"), Core->GetOpen() == 1 && Core->GetFlight() == 0);
		Pit.Run(5);
		TestTrue(TEXT("it is on its way, and the moon is still dark"), Core->GetFlight() > 0 && Core->GetFlight() < 1 && Moon->GetHeart() == 0);
		Pit.Run(9);
		TestTrue(TEXT("it lights the moon when it is there"), Core->GetFlight() == 1 && Moon->GetHeart() == 1);
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
	}
	FPit Pit;
	Pit.Join();
	Find(Pit, Core);
	Find(Pit, Moon);
	Pit.Run(0.3);
	TestTrue(TEXT("a dig that is opened again has its light at once"), Core->GetFlight() == 1 && Moon->GetHeart() == 1);
	Pit.EndPlayInTestWorld();
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoonOldTest, "Krater.Moon.ADigFromBeforeItGetsOneFromItsPit", KraterTest::Kind)
bool FKraterMoonOldTest::RunTest(const FString& Parameters)
{
	KraterTest::FTrial Trial;
	FKraterLoad Dug;
	{
		FPit Pit;
		TestTrue(TEXT("a new dig has none, and need not be counted"), Pit.Crew().Moon.bCounted && Pit.Crew().Moon.Bands.IsEmpty());
		for (int32 N = 0; N < 12; N++)
		{
			Dug.Add(Pit.Ground().Dig({ FVector(0, 0, Pit.Ground().GetField().TopAt(0, 0)), 2.2f, 9 }).Load);
		}
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
	}
	const FString File = Trial.Name(TEXT(".sav"));
	{
		FKraterSave Save;
		TestTrue(TEXT("it was kept"), Save.Open(File, [] { return true; }) == EKraterOpening::Last);
		int32 Gone = 0;
		for (FKraterRecord& Record : Save.Records)
		{
			Gone += Record.Fields.Remove(TEXT("Moon StructProperty"));
		}
		TestEqual(TEXT("an older game knew of no moon"), Gone, 1);
		TestTrue(TEXT("written"), Save.Write(File));
	}
	double Was = 0;
	{
		FPit Pit;
		const FKraterMoonWork& Moon = Pit.Crew().Moon;
		TestTrue(TEXT("more than one layer was dug"), Dug.Ground[EKraterLayer::Clay] > 1);
		for (int32 Layer = 0; Layer < UE_ARRAY_COUNT(Dug.Ground); Layer++)
		{
			TestTrue(FString::Printf(TEXT("layer %d: %.1f of %.1f kg"), Layer, KgOf(Moon, Layer), Dug.Ground[Layer]), FMath::IsNearlyEqual(KgOf(Moon, Layer), Dug.Ground[Layer], 0.5));
		}
		for (int32 N = 1; N < Moon.Bands.Num(); N++)
		{
			TestTrue(TEXT("the deepest on top"), Moon.Bands[N].Layer > Moon.Bands[N - 1].Layer);
		}
		Pit.Crew().Moon.Add(LoadOf(EKraterLayer::Dust, 5), *GetDefault<UKraterTuning>());
		Was = Moon.GetKg();
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
	}
	FPit Pit;
	TestTrue(TEXT("it is counted once only"), Was > 5 && FMath::IsNearlyEqual(Pit.Crew().Moon.GetKg(), Was, 1e-6));
	Pit.EndPlayInTestWorld();
	Pit.ForwardErrorMessages(this);
	return true;
}

#endif
