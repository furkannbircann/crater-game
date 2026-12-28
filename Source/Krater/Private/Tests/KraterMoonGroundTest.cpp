#include "KraterMoonGround.h"
#include "KraterMoonPlace.h"
#include "KraterTestPit.h"

#if WITH_DEV_AUTOMATION_TESTS

using KraterTest::FPit;

namespace
{
	const FVector BallMiddle(0, 0, FKraterField::BallMiddle);

	/** Clay in the middle, basalt round it and dust outside, as much of each. */
	TArray<FKraterMoonBand> SoldBands()
	{
		TArray<FKraterMoonBand> Bands;
		for (const uint8 Layer : { EKraterLayer::Clay, EKraterLayer::Basalt, EKraterLayer::Dust })
		{
			FKraterMoonBand& Band = Bands.AddDefaulted_GetRef();
			Band.Layer = Layer;
			Band.Kg = 100;
		}
		return Bands;
	}

	FKraterField MakeBall()
	{
		FKraterField Field;
		Field.ResetBall(*GetDefault<UKraterTuning>(), SoldBands());
		return Field;
	}

	/** Bites straight in from one side until nothing more comes. Gives how far from the middle that is. */
	double Sink(FKraterField& Field, const FVector& Way, int32 MaxLayer)
	{
		FVector Hit = BallMiddle + Way * FKraterField::Ball;
		for (int32 N = 0; N < 200; N++)
		{
			if (!Field.Ray(BallMiddle + Way * 23, -Way, 23, Hit) || Field.Dig({ Hit - Way * 0.4, 1, MaxLayer }).Volume < 0.03)
			{
				break;
			}
		}
		return FVector::Dist(Hit, BallMiddle);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBallTest, "Krater.MoonGround.ItIsABallOfWhatWasSold", KraterTest::Kind)
bool FKraterBallTest::RunTest(const FString& Parameters)
{
	const double Start = FPlatformTime::Seconds();
	FKraterField Field = MakeBall();
	AddInfo(FString::Printf(TEXT("made in %.0f ms"), (FPlatformTime::Seconds() - Start) * 1000));
	FRandomStream Random(5);
	double Low = 99, High = 0;
	for (int32 N = 0; N < 400; N++)
	{
		const FVector Way = Random.VRand();
		FVector Hit;
		if (!TestTrue(TEXT("there is ground on every side"), Field.Ray(BallMiddle + Way * 23, -Way, 20, Hit)))
		{
			return false;
		}
		Low = FMath::Min(Low, FVector::Dist(Hit, BallMiddle));
		High = FMath::Max(High, FVector::Dist(Hit, BallMiddle));
		TestTrue(TEXT("whose way out is away from the middle"), (Field.Slope(Hit) | Way) > 0.6);
	}
	TestTrue(FString::Printf(TEXT("nearly even, with shallow craters: %.2f to %.2f m"), Low, High), Low > FKraterField::Ball - 0.75 && High < FKraterField::Ball + 0.4 && High - Low > 0.2);
	TestTrue(TEXT("the sold first lies in the middle"), Field.LayerAt(BallMiddle + FVector(8, 0, 0)) == EKraterLayer::Clay && Field.LayerAt(BallMiddle + FVector(0, -16, 0)) == EKraterLayer::Basalt && Field.LayerAt(BallMiddle + FVector(0, 0, -19)) == EKraterLayer::Dust);
	TestEqual(TEXT("round the heart"), Field.LayerAt(BallMiddle), int32(EKraterLayer::Bedrock));
	TestTrue(TEXT("and it has no crystals"), Field.GetCrystals().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterBallDigTest, "Krater.MoonGround.EveryToolDigsDownToTheHeart", KraterTest::Kind)
bool FKraterBallDigTest::RunTest(const FString& Parameters)
{
	FKraterField Field = MakeBall();
	const uint64 Untouched = Field.Hash();
	for (const FVector& Way : { FVector(1, 0, 0), FVector(0, 0, -1), FVector(-0.6, 0.64, 0.48) })
	{
		const double Left = Sink(Field, Way, EKraterLayer::Dust);
		TestTrue(FString::Printf(TEXT("down to the heart: %.2f m"), Left), FMath::IsNearlyEqual(Left, FKraterField::Heart, 0.4));
	}
	const FKraterBiteResult Stopped = Field.Dig({ BallMiddle + FVector(FKraterField::Heart, 0, 0), 1, EKraterLayer::VoidGlass });
	TestTrue(TEXT("which is too hard for any"), Stopped.BlockedLayer == EKraterLayer::Bedrock);
	const FVector Top(0, 0, FKraterField::BallMiddle + FKraterField::Ball);
	for (int32 N = 0; N < 30; N++)
	{
		Field.Dig({ Top + FVector(3 * FMath::Cos(N * 1.0), 3 * FMath::Sin(N * 1.0), -0.3 * (N % 8)), 1.2f, EKraterLayer::VoidGlass });
	}
	TestTrue(TEXT("nobody digs the ring's ground away"), Field.Sample(Top - FVector(0, 0, 0.3)) > 0 && Field.Sample(Top + FVector(1.9, 0, -0.4)) > 0);

	FKraterField Later = KraterTest::MakeGround();
	TestTrue(TEXT("packed and unpacked it is the same to the bit"), Later.Unpack(Field.Pack()) && Later.IsBall() && Later.Hash() == Field.Hash() && Later.Hash() != Untouched);
	TestEqual(TEXT("of the same layers"), Later.LayerAt(BallMiddle + FVector(8, 0, 0)), int32(EKraterLayer::Clay));
	TestTrue(TEXT("a pit is still a pit"), Later.Unpack(KraterTest::MakeGround().Pack()) && !Later.IsBall());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMoonDugTest, "Krater.MoonGround.ItIsDugLikeThePitAndKept", KraterTest::Kind)
bool FKraterMoonDugTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const KraterTest::FTrial Trial;
	uint64 Dug = 0;
	{
		FPit Pit;
		AKraterDigger& Digger = Pit.Join();
		AKraterMoonGround& Moon = *AKraterMoonGround::Of(*Pit.GetTestWorld());
		Pit.Run(0.2);
		TestFalse(TEXT("no moon before the ring"), Moon.GetField().IsMade());
		TestTrue(TEXT("the pit's ground is another one"), &Pit.Ground() != &Moon && Digger.GetGround() == &Pit.Ground());
		Pit.Crew().Moon.Bands = SoldBands();
		Pit.Crew().Ring.Rise(Pit.Crew().GetServerWorldTimeSeconds());
		Pit.Run(0.2);
		TestTrue(TEXT("it is there with the ring, made of what was sold"), Moon.GetField().IsBall() && Moon.GetField().LayerAt(BallMiddle + FVector(8, 0, 0)) == EKraterLayer::Clay);
		const uint64 Untouched = Moon.GetField().Hash(), Camp = Pit.Ground().GetField().Hash();
		Pit.Crew().Moon.Bands[0].Kg = 1e6;
		Pit.Run(0.2);
		TestTrue(TEXT("what is sold later does not change it"), Moon.GetField().Hash() == Untouched);

		const FVector Side(0, 1, 0), Eye = FKraterMoonPlace::GetMiddle() + Side * 2160; // looks at the middle
		Digger.PutAt(FKraterMoonPlace::GetMiddle() + Side * 2095, FKraterMoonPlace::Stand(Eye).Rotator());
		FKraterLoad Full;
		Full.Kg = Full.Ground[EKraterLayer::Dust] = Digger.GetBagCap();
		Digger.SetBag(Full);
		Digger.GetController()->SetControlRotation((-Side).Rotation());
		Digger.SetDigging(true);
		Pit.Run(0.6);
		Digger.SetDigging(false);
		TestTrue(TEXT("a full bag does not matter there"), Digger.GetNotice() != TEXT("Çanta dolu: fırına boşalt"));
		TestTrue(TEXT("a bite is gone from the moon"), Moon.GetField().Hash() != Untouched);
		TestTrue(TEXT("and not from the pit"), Pit.Ground().GetField().Hash() == Camp);
		TestEqual(TEXT("nothing came into the bag"), Digger.GetBag().Kg, Full.Kg);
		TestEqual(TEXT("the hands are over the outer layer"), Digger.GetLayer(), int32(EKraterLayer::Dust));
		Digger.SetActorLocation(FKraterMoonPlace::GetMiddle() + Side * 1088);
		TestTrue(TEXT("depth is counted from its ground"), FMath::IsNearlyEqual(Digger.GetDepth(), 10, 0.3));
		TestTrue(TEXT("and is no record of the pit"), Pit.Crew().Deepest < 5);
		Dug = Moon.GetField().Hash();
		Pit.EndPlayInTestWorld();
		Pit.ForwardErrorMessages(this);
	}
	FPit Again;
	Again.Join();
	Again.Run(0.3);
	TestTrue(TEXT("the next game finds it as it was left"), AKraterMoonGround::Of(*Again.GetTestWorld())->GetField().Hash() == Dug);
	Again.EndPlayInTestWorld();
	Again.ForwardErrorMessages(this);
	return true;
}

#endif
