#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "KraterTestPit.h"
#include "KraterGear.h"
#include "KraterGearShop.h"
#include "KraterLight.h"
#include "KraterMirrors.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "KraterStar.h"

/** Checks docs/superpowers/specs/2026-12-28-mirrors-design.md, "Aynanın kuralları". */

namespace
{
	/** A star right over a shaft, and a room at its bottom. */
	const FVector Shaft(2, -14, 0), Overhead = FVector::UpVector;
	constexpr double ShaftDeep = 12;

	FKraterField MakeShaft()
	{
		FKraterField Field = KraterTest::MakeGround();
		for (double Z = 1; Z >= -ShaftDeep; Z -= 0.7)
		{
			Field.Dig({ Shaft + FVector(0, 0, Z), 1.6f, EKraterLayer::VoidGlass });
		}
		for (double Y = 0; Y <= 8; Y += 0.7) // a tunnel to the side
		{
			Field.Dig({ Shaft + FVector(0, Y, -ShaftDeep), 1.6f, EKraterLayer::VoidGlass });
		}
		return Field;
	}

	/** A mirror whose glass is at this place. */
	FKraterMirror GlassAt(const FVector& Glass, const FVector& Way)
	{
		FKraterMirror Mirror;
		Mirror.Out = FVector::UpVector;
		Mirror.Place = Glass - Mirror.Out * FKraterMirror::Tall;
		Mirror.Way = Way;
		return Mirror;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMirrorTraceTest, "Krater.Mirror.LightGoesDownAShaftAndRoundTheCorner", KraterTest::Kind)
bool FKraterMirrorTraceTest::RunTest(const FString& Parameters)
{
	const FKraterField Field = MakeShaft();
	const double Reach = GetDefault<UKraterTuning>()->LightReach;
	const FVector Bottom = Shaft - FVector(0, 0, ShaftDeep), End = Bottom + FVector(0, 6, 0);
	TArray<FKraterMirror> Mirrors = { GlassAt(End, FVector::LeftVector), GlassAt(Bottom, FVector::RightVector) };

	FKraterLight Light = FKraterLight::Trace(Field, Mirrors, Overhead, Reach);
	TestTrue(TEXT("the one under the sky is lit from the star"), Light.IsLit(1) && Light.In[1].Equals(-Overhead, 1e-6));
	TestTrue(TEXT("the one round the corner is lit by it"), Light.IsLit(0) && Light.In[0].Equals(FVector::RightVector, 1e-3));
	TestEqual(TEXT("three pieces, though the last mirror throws it back to the first"), Light.Rays.Num(), 3);
	TestEqual(TEXT("how deep it comes"), Light.GetDepth(), ShaftDeep, 0.05);

	Light = FKraterLight::Trace(Field, Mirrors, {}, Reach);
	TestTrue(TEXT("no star, no light"), Light.Rays.IsEmpty() && !Light.IsLit(0) && !Light.IsLit(1) && Light.GetDepth() == 0);

	Mirrors[1].Way = FVector::LeftVector;
	Light = FKraterLight::Trace(Field, Mirrors, Overhead, Reach);
	TestTrue(TEXT("turned to the wall it ends there"), !Light.IsLit(0) && Light.Rays.Num() == 2 && Light.Rays[1].bGround && Light.Rays[1].Mirror == INDEX_NONE);
	Mirrors[1].Way = Overhead;
	Light = FKraterLight::Trace(Field, Mirrors, Overhead, Reach);
	TestTrue(TEXT("back to the sky it fades"), !Light.Rays[1].bGround && FMath::IsNearlyEqual(FVector::Dist(Light.Rays[1].From, Light.Rays[1].To), Reach, 1e-3));
	Mirrors[1].Way = FVector::RightVector;
	Light = FKraterLight::Trace(Field, Mirrors, Overhead, 4);
	TestTrue(TEXT("it does not reach a mirror that is too far"), !Light.IsLit(0) && !Light.Rays[1].bGround);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMirrorAimTest, "Krater.Mirror.LightGoesWhereOneLooksAndSettlesOnAMirror", KraterTest::Kind)
bool FKraterMirrorAimTest::RunTest(const FString& Parameters)
{
	const FKraterField Field = MakeShaft();
	const double Reach = GetDefault<UKraterTuning>()->LightReach;
	const FVector Bottom = Shaft - FVector(0, 0, ShaftDeep), Eye = Bottom + FVector(0.8, -0.8, 0.6);
	const TArray<FKraterMirror> Mirrors = { GlassAt(Bottom, Overhead), GlassAt(Bottom + FVector(0, 6, 0), Overhead) };
	const auto Aim = [&](const FVector& Look, double Far, int32& OutTo) { return FKraterLight::Aim(Field, Mirrors, 0, Eye, Look.GetSafeNormal(), Far, OutTo); };
	int32 To = 0;

	const FVector Beside = Bottom + FVector(0.35, 6, 0) - Eye;
	TestTrue(TEXT("a little beside the other mirror is on it"), Aim(Beside, Reach, To).Equals(FVector::RightVector, 1e-3) && To == 1);
	Aim(Beside, 4, To);
	TestEqual(TEXT("not when the light does not reach it"), To, int32(INDEX_NONE));
	FVector Hit;
	const FVector Wall(0.2, -1, 0.1);
	TestTrue(TEXT("there is a wall"), Field.Ray(Eye, Wall.GetSafeNormal(), 10, Hit));
	TestTrue(TEXT("the light goes to the point that is looked at"), Aim(Wall, Reach, To).Equals((Hit - Bottom).GetSafeNormal(), 1e-3) && To == INDEX_NONE);
	TestTrue(TEXT("and into the sky"), (Aim(Overhead, Reach, To) | Overhead) > 0.99);

	const FVector Face = FKraterLight::Face(FVector::DownVector, FVector::RightVector);
	TestTrue(TEXT("the dish looks half way between where light comes from and where it goes"), Face.Equals(FVector(0, 1, 1).GetSafeNormal(), 1e-6));
	TestTrue(TEXT("light that goes straight on has no such way, and it still looks somewhere"), FKraterLight::Face(Overhead, Overhead).IsNormalized());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMirrorStandTest, "Krater.Mirror.AMirrorStandsWhereItHasRoomAndComesBackWhenDug", KraterTest::Kind)
bool FKraterMirrorStandTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	FKraterField Field = MakeShaft();
	FKraterGear Gear;
	FKraterLamp Place;
	const FVector Eye = Shaft - FVector(0, 0, ShaftDeep);
	const auto Plan = [&](const FVector& Way) { return FString(Gear.Plan(EKraterGear::Mirror, Field, Eye, Way, Tune, Place)); };
	TestEqual(TEXT("without one"), Plan(FVector::DownVector), FString(TEXT("Ayna kalmadı: gereç dükkânından al")));
	Gear.Held[EKraterGear::Lamp] = 1;
	Gear.Held[EKraterGear::Mirror] = 2;
	TestEqual(TEXT("on the floor"), Plan(FVector::DownVector), FString());
	Gear.PutUp(Place);
	TestTrue(TEXT("the lamps are not touched"), Gear.Held[EKraterGear::Mirror] == 1 && Gear.Held[EKraterGear::Lamp] == 1 && Gear.GetOwned(EKraterGear::Mirror) == 2);
	TestEqual(TEXT("not on top of the other"), Plan(FVector::DownVector), FString(TEXT("Başka bir aynaya çok yakın")));
	TestEqual(TEXT("one looks at its glass"), Gear.FindMirror(Field, Eye + FVector(0, 3, 0), (Gear.Mirrors[0].GetGlass() - Eye - FVector(0, 3, 0)).GetSafeNormal(), Tune), 0);
	TestEqual(TEXT("and not behind the back"), Gear.FindMirror(Field, Eye + FVector(0, 3, 0), FVector::RightVector, Tune), int32(INDEX_NONE));

	FKraterField Crack = KraterTest::MakeGround();
	Crack.Dig({ Eye, 0.5f, EKraterLayer::VoidGlass });
	FKraterGear Fresh;
	Fresh.Held[EKraterGear::Mirror] = 1;
	TestEqual(TEXT("not in a crack"), FString(Fresh.Plan(EKraterGear::Mirror, Crack, Eye, FVector::DownVector, Tune, Place)), FString(TEXT("Aynanın döneceği yer yok")));

	TestEqual(TEXT("none falls by itself"), Gear.ShedMirrors(Field, Tune), 0);
	Field.Dig({ Gear.Mirrors[0].Place, 0.8f, EKraterLayer::VoidGlass });
	TestEqual(TEXT("its ground is gone"), Gear.ShedMirrors(Field, Tune), 1);
	TestTrue(TEXT("it can be put up again"), Gear.Mirrors.IsEmpty() && Gear.Held[EKraterGear::Mirror] == 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMirrorPitTest, "Krater.Mirror.ItIsSoldWithTheStarAndTurnedByHand", KraterTest::Kind)
bool FKraterMirrorPitTest::RunTest(const FString& Parameters)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	KraterTest::FPit Pit;
	AKraterDigger& Digger = Pit.Join();
	AKraterGameState& Crew = Pit.Crew();
	const AActor* Shop = UGameplayStatics::GetActorOfClass(Pit.GetTestWorld(), AKraterGearShop::StaticClass());
	const AKraterMirrors* Mirrors = AKraterMirrors::Of(*Pit.GetTestWorld());
	if (!TestNotNull(TEXT("the shop"), Shop) || !TestNotNull(TEXT("the mirrors"), Mirrors))
	{
		return false;
	}
	Crew.Money = 1e6;
	Digger.SetActorLocation(Shop->GetActorLocation() + FVector(0, 160, 110));
	Digger.ServerBuyGear(EKraterGear::Mirror, 0);
	TestEqual(TEXT("not before there is a star"), Crew.Gear.GetOwned(EKraterGear::Mirror), 0);
	Crew.Ring.State = FKraterMoonGateWork::Lit;
	Crew.Star.State = FKraterStarWork::Empty;
	Crew.Star.Since = Crew.GetServerWorldTimeSeconds() - 1000;
	Digger.ServerBuyGear(EKraterGear::Mirror, 0);
	TestEqual(TEXT("then it is"), Crew.Gear.GetOwned(EKraterGear::Mirror), 1);
	TestEqual(TEXT("for its price"), Crew.Money, 1e6 - Tune.GearPrice[EKraterGear::Mirror].Each, 1e-3);

	const TOptional<FVector> Star = AKraterStar::GetWay(Crew);
	TestTrue(TEXT("the star is over the edge of the crater"), Star && Star->Z > 0.15 && Star->Z < 0.7);
	const FKraterField& Field = Pit.Ground().GetField();
	Crew.Gear.PutUp({ FVector(4, -15, Field.TopAt(4, -15, 1)), FVector::UpVector });
	Pit.Run(0.2);
	TestTrue(TEXT("in the open it catches the light"), Mirrors->GetLight().IsLit(0));

	const FVector Glass = Pit.Ground().GetActorTransform().TransformPosition(Crew.Gear.Mirrors[0].GetGlass() * 100);
	Digger.SetActorLocation(Glass + FVector(-200, 0, 0));
	Digger.ServerTurn(Crew.Gear.Mirrors[0].Place, true, FVector::UpVector);
	TestEqual(TEXT("it is in the hands"), Digger.GetTurned(), 0);
	Digger.ServerPoint(FVector::ForwardVector);
	TestTrue(TEXT("and follows them"), Crew.Gear.Mirrors[0].Way.Equals(FVector::ForwardVector, 1e-3));
	Digger.SetActorLocation(Glass + FVector(-3400, 0, 500));
	Pit.Run(0.1);
	TestEqual(TEXT("who walks away lets go"), Digger.GetTurned(), int32(INDEX_NONE));
	Digger.ServerTurn(Crew.Gear.Mirrors[0].Place, true, FVector::UpVector);
	TestEqual(TEXT("and cannot take hold from there"), Digger.GetTurned(), int32(INDEX_NONE));

	Pit.Ground().Dig({ Crew.Gear.Mirrors[0].Place, 1, EKraterLayer::VoidGlass });
	Pit.Run(0.2);
	TestTrue(TEXT("dug out it is back"), Crew.Gear.Mirrors.IsEmpty() && Crew.Gear.Held[EKraterGear::Mirror] == 1);
	TestEqual(TEXT("the player is told"), Digger.GetNotice(), FString(TEXT("Bir aynanın zemini kazıldı: stoğa döndü")));
	Pit.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKraterMirrorPreviewTest, "Krater.Mirror.OneInTheHandKeepsItsGlassWhenMemoryIsCleaned", KraterTest::Kind)
bool FKraterMirrorPreviewTest::RunTest(const FString& Parameters)
{
	KraterTest::FPit Pit;
	AKraterMirrors* Mirrors = Pit.GetTestWorld()->SpawnActor<AKraterMirrors>();
	FKraterLamp Place;
	Place.Out = FVector::UpVector;
	Mirrors->Preview(Place, true, Pit.Ground().GetField());
	TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Paints;
	ForEachObjectWithOuter(Mirrors, [&Paints](UObject* Each)
	{
		if (UMaterialInstanceDynamic* Paint = Cast<UMaterialInstanceDynamic>(Each))
		{
			Paints.Add(Paint);
		}
	}, EGetObjectsFlags::IncludeNestedObjects);
	TestEqual(TEXT("its glass, and the two paints of a preview"), Paints.Num(), 3);
	CollectGarbage(RF_NoFlags);
	for (const TWeakObjectPtr<UMaterialInstanceDynamic>& Paint : Paints)
	{
		TestTrue(TEXT("all are still there"), Paint.IsValid());
	}
	return true;
}

#endif
