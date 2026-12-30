#include "KraterBuilder.h"
#include "KraterBelt.h"
#include "KraterBore.h"
#include "KraterBridge.h"
#include "KraterCatcher.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterGate.h"
#include "KraterGround.h"
#include "KraterHoist.h"
#include "KraterLamps.h"
#include "KraterLaser.h"
#include "KraterMirrors.h"
#include "KraterMole.h"
#include "KraterNest.h"
#include "KraterShaker.h"
#include "KraterSite.h"
#include "KraterTuning.h"
#include "Engine/World.h"

void UKraterBuilder::Take(int32 Wanted)
{
	const FKraterStock& Stock = GetWorld()->GetGameStateChecked<AKraterGameState>()->Stock;
	int32 Next = Wanted;
	for (int32 N = 1; N <= EKraterMachine::Count && (Next == INDEX_NONE || Stock.Held[Next] <= 0); N++)
	{
		Next = (InHand + N) % EKraterMachine::Count;
	}
	PutAway();
	if (Next != INDEX_NONE && Stock.Held[Next] > 0)
	{
		InHand = Next;
	}
}

void UKraterBuilder::TakeGear(int32 Wanted)
{
	PutAway();
	Gear = GetWorld()->GetGameStateChecked<AKraterGameState>()->Gear.Held[Wanted] > 0 ? Wanted : INDEX_NONE;
}

bool UKraterBuilder::Guide()
{
	const TArray<TObjectPtr<AKraterMole>>& Moles = GetWorld()->GetGameStateChecked<AKraterGameState>()->Moles;
	const int32 Next = Moles.IsEmpty() ? INDEX_NONE : (Moles.IndexOfByKey(Guided) + 1) % Moles.Num();
	PutAway();
	Guided = Next == INDEX_NONE ? nullptr : Moles[Next].Get();
	return Guided != nullptr;
}

void UKraterBuilder::Move(AKraterBore& Bore)
{
	PutAway();
	Moved = &Bore;
}

FString UKraterBuilder::MoveTo(AKraterBore& Bore, const FVector& Eye, const FVector& Way, const FVector& Feet, const AKraterGround& Ground)
{
	Move(Bore);
	Look(Eye, Way, Feet, Ground);
	if (Problem.IsEmpty())
	{
		Bore.Call(CastChecked<AKraterBore>(Shown)->GetStand());
	}
	PutAway();
	return Problem;
}

void UKraterBuilder::Deepen(double Metres)
{
	if (Guided)
	{
		Depth = FMath::Clamp(Depth + Metres, 1.5, FKraterField::BedDepth);
	}
}

void UKraterBuilder::Show(const FVector& Eye, const FVector& Way, const AKraterGround& Ground)
{
	Depth = Depth < 0 ? double(GetDefault<UKraterTuning>()->MoleDepth) : Depth;
	Note.Reset();
	FVector Hit;
	if (!Ground.Aim(Eye, Way, 70, Hit))
	{
		Problem = TEXT("Köstebeğin gideceği yere bak");
		Guided->HideMap();
		return;
	}
	if (Guided->GetWork().Nodes.IsEmpty())
	{
		Problem = TEXT("Köstebeğin tünelleri geliyor");
		Guided->HideMap();
		return;
	}
	Target = Hit - FVector(0, 0, Depth);
	const FKraterMoleWay Tunnel = Guided->Plan(Target);
	Problem = Tunnel.Explain(Guided->GetPower().Reach);
	Note = FString::Printf(TEXT("Köstebeğin hedefi: baktığın yerin %.0f m altı, istasyondan %.0f m"), Hit.Z - Tunnel.Places.Last().Z, Tunnel.Metres);
	Guided->ShowMap(Tunnel, Hit);
}

void UKraterBuilder::PutAway()
{
	if (Guided)
	{
		Guided->HideMap();
		Guided = nullptr;
	}
	InHand = INDEX_NONE;
	Gear = INDEX_NONE;
	Moved = nullptr;
	Note.Reset();
	Hide();
}

bool UKraterBuilder::WantsCamp() const
{
	return InHand == EKraterMachine::Gate && !GetWorld()->GetGameStateChecked<AKraterGameState>()->GetHalfGate();
}

const TCHAR* UKraterBuilder::GetCampProblem(const FVector& Place) const
{
	const AKraterDigger* Digger = Cast<AKraterDigger>(GetOwner());
	return Digger ? Digger->GetCampProblem(Place) : nullptr;
}

void UKraterBuilder::Hide()
{
	if (Shown)
	{
		Shown->Destroy();
		Shown = nullptr;
	}
}

void UKraterBuilder::EndPlay(const EEndPlayReason::Type Reason)
{
	PutAway();
	Super::EndPlay(Reason);
}

const TCHAR* UKraterBuilder::PlanGear(int32 Kind, const FVector& Eye, const FVector& Way, const AKraterGround& Ground, FKraterLamp& OutLamp) const
{
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const TCHAR* Reason = Crew.Gear.Plan(Kind, Ground.GetField(), Ground.ToField(Eye), Way, *GetDefault<UKraterTuning>(), OutLamp);
	if (!*Reason && Crew.Giant.Needs(FVector2D(OutLamp.Place), FKraterMirror::Tall, *GetDefault<UKraterTuning>()))
	{
		return TEXT("Burası devin kristalinin yeri: biraz öteye kur");
	}
	FCollisionQueryParams Others(NAME_None, false, GetOwner());
	Others.AddIgnoredActor(&Ground); // the field knows it better
	FHitResult Hit;
	const FVector Glass = Ground.GetActorTransform().TransformPosition((OutLamp.Place + OutLamp.Out * 0.2) * 100);
	return !*Reason && GetWorld()->LineTraceSingleByChannel(Hit, Eye, Glass, ECC_Visibility, Others) ? TEXT("Önünde bir şey var") : Reason;
}

void UKraterBuilder::Look(const FVector& Eye, const FVector& Way, const FVector& Feet, const AKraterGround& Ground)
{
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	if (Guided && Crew.Moles.Contains(Guided))
	{
		Show(Eye, Way, Ground);
		return;
	}
	if (Gear != INDEX_NONE && Crew.Gear.Held[Gear] > 0)
	{
		FKraterLamp Lamp;
		Problem = PlanGear(Gear, Eye, Way, Ground, Lamp);
		if (Gear == EKraterGear::Mirror)
		{
			Show<AKraterMirrors>()->Preview(Lamp, Problem.IsEmpty(), Ground.GetField());
			return;
		}
		Show<AKraterLamps>()->Preview(Lamp, Problem.IsEmpty(), Ground.GetField());
		return;
	}
	if (Moved && Crew.Bores.Contains(Moved) && !Moved->IsHeld())
	{
		FVector Aim;
		const bool bRider = Moved->GetRider() != nullptr;
		Note = bRider ? TEXT("Matkabın yeni yerine bak: sarsıcı da birlikte gider") : TEXT("Matkabın yeni yerine bak");
		if (!Ground.Aim(Eye, Way, 14, Aim))
		{
			Problem = TEXT("Matkabın ineceği zemine bak");
			Hide();
			return;
		}
		const FKraterPlan Plan = Crew.GetSite().PlaceHauled(Ground.GetField(), Aim, Feet, bRider);
		Problem = Plan.Problem;
		Show<AKraterBore>()->Preview(Plan.Stand, Problem.IsEmpty());
		return;
	}
	if (InHand == INDEX_NONE || Crew.Stock.Held[InHand] <= 0) // somebody else may have built the last one
	{
		PutAway();
		return;
	}
	FVector Hit;
	const bool bOnGround = Ground.Aim(Eye, Way, 14, Hit);
	if (!bOnGround)
	{
		Hit = Ground.ToField(Eye) + Way * 7;
	}
	Note.Reset();
	if (InHand == EKraterMachine::Belt)
	{
		const TArray<FKraterRimHopper> Hoppers = Crew.GetHoppers();
		const FKraterRimHopper* To = nullptr;
		for (const FKraterRimHopper& Hopper : Hoppers)
		{
			if (!Crew.Belt.Serves(Hopper.Along) && (!To || FVector2D::Distance(FVector2D(Hit), Hopper.Place) < FVector2D::Distance(FVector2D(Hit), To->Place)))
			{
				To = &Hopper;
			}
		}
		Problem = Hoppers.IsEmpty() ? TEXT("Önce bir vinç kur: bant onun haznesinden başlar") : !To ? TEXT("Bütün hazneler bandın üstünde: yeni bant gerekmez") : Feet.Z < -1.2 ? TEXT("Bant yüzeyden kurulur") : TEXT("");
		if (!To)
		{
			Hide();
			return;
		}
		BeltTo = To->Along;
		const int32 Half = FKraterBelts::SideOf(BeltTo);
		Show<AKraterBelt>()->Preview(Half, Crew.Belt.Lines[Half].GetReach(), FKraterBelts::WayOf(BeltTo));
		return;
	}
	const FKraterSite Site = Crew.GetSite();
	const bool bGate = InHand == EKraterMachine::Gate, bFirst = WantsCamp();
	if (bGate)
	{
		Note = bFirst ? TEXT("1/2: Yüzeydeki Ucu Kur") : TEXT("2/2: Çukurdaki Ucu Kur");
	}
	if (bGate || InHand == EKraterMachine::Nest || InHand == EKraterMachine::Catcher || InHand == EKraterMachine::Laser)
	{
		if (!bOnGround)
		{
			Problem = TEXT("Kurmak için zemine bak");
			Hide();
			return;
		}
		const auto Try = [this](auto* Machine, const FKraterPlan& Plan)
		{
			Problem = Plan.Problem;
			Machine->Preview(Plan.Stand, Problem.IsEmpty());
		};
		switch (InHand)
		{
		case EKraterMachine::Gate:
		{
			FKraterPlan Plan = bFirst ? Site.PlaceCamp(Hit, Feet) : Site.PlaceGate(Ground.GetField(), Hit, Feet, *GetDefault<UKraterTuning>());
			if (!bFirst && Plan.Stand.Foot.Z > -GetDefault<UKraterTuning>()->GateDepth) // or it would lie red over the ring that stands there
			{
				Problem = Plan.Problem;
				Hide();
				return;
			}
			if (!bFirst)
			{
				Note += FString::Printf(TEXT(": %.0f m"), FMath::Max(0.0, -Plan.Stand.Foot.Z));
			}
			else if (!Plan.Problem)
			{
				Plan.Problem = GetCampProblem(FVector(FVector2D(Plan.Stand.Foot), Plan.Stand.Face));
			}
			Try(Show<AKraterGate>(), Plan);
			return;
		}
		case EKraterMachine::Nest: Try(Show<AKraterNest>(), Site.PlaceNest(Hit, Feet)); return;
		case EKraterMachine::Catcher: Try(Show<AKraterCatcher>(), Site.PlaceCatcher(Hit, Feet)); return;
		default: Try(Show<AKraterLaser>(), Site.PlaceLaser(Ground.GetField(), Hit, Feet)); return;
		}
	}
	if (InHand == EKraterMachine::Shaker || InHand == EKraterMachine::Bore)
	{
		const bool bShaker = InHand == EKraterMachine::Shaker;
		const auto InSight = [&](const AKraterRig* Rig) { return Rig->IsInSight(Eye, Way); };
		const int32 Seen = bShaker ? Crew.Bores.IndexOfByPredicate(InSight) : Crew.Shakers.IndexOfByPredicate(InSight);
		if (!bOnGround && Seen == INDEX_NONE)
		{
			Problem = TEXT("Kurmak için zemine bak");
			Hide();
			return;
		}
		const FKraterPlan Plan = bShaker ? Site.PlaceShaker(Ground.GetField(), Hit, Feet, Seen) : Site.PlaceBore(Ground.GetField(), Hit, Feet, Seen);
		Problem = Plan.Problem;
		Note = Plan.Note;
		if (bShaker)
		{
			Show<AKraterShaker>()->Preview(Plan.Stand, Problem.IsEmpty());
		}
		else
		{
			Show<AKraterBore>()->Preview(Plan.Stand, Problem.IsEmpty());
		}
		return;
	}
	const TArray<double> Others = Crew.GetRimPlaces();
	const auto Tell = [&](double Along) { Note = Crew.Belt.Serves(Along) ? TEXT("Bandın üstü: buraya yeni bant gerekmez") : Crew.Stock.Owned[EKraterMachine::Belt] > 0 ? TEXT("Burada bant yok: bu makineye bant gerekir") : TEXT(""); };
	if (InHand == EKraterMachine::Mole)
	{
		const FKraterMoleSpot Spot = FKraterMoleSpot::Plan(FVector2D(Hit));
		Problem = Spot.Problem(Feet, Others);
		Tell(Spot.Along);
		Show<AKraterMole>()->Preview(Spot, Problem.IsEmpty());
		return;
	}
	if (InHand == EKraterMachine::Bridge)
	{
		const FKraterHoistSpot Spot = FKraterBridgeWork::Plan(FVector2D(Hit), *GetDefault<UKraterTuning>(), [&Site](const FVector2D& Place) { return Site.BucketProblem(Place) != nullptr; });
		Problem = FKraterBridgeWork::Problem(Spot, Feet, Others);
		if (Problem.IsEmpty())
		{
			Problem = Site.BridgeProblem({ Spot.Stand, FKraterBridgeWork::GetFarFoot(Spot) });
		}
		if (Problem.IsEmpty())
		{
			Problem = Site.BucketProblem(Spot.Bucket);
		}
		Tell(Spot.Along);
		Show<AKraterBridge>()->Preview(Spot, Problem.IsEmpty());
		return;
	}
	const FKraterHoistSpot Spot = FKraterHoistSpot::Plan(FVector2D(Hit), Side, *GetDefault<UKraterTuning>());
	Problem = Spot.Problem(Feet, Others);
	if (Problem.IsEmpty())
	{
		Problem = Site.BucketProblem(Spot.Bucket);
	}
	if (Problem.IsEmpty())
	{
		Problem = Site.BoomProblem({ Spot.Stand, Spot.Bucket });
	}
	Tell(Spot.Along);
	Show<AKraterHoist>()->Preview(Spot, Problem.IsEmpty());
}

FString UKraterBuilder::BuildAt(int32 Machine, int32 NewSide, const FVector& Eye, const FVector& Way, const FVector& Feet, const AKraterGround& Ground)
{
	Take(Machine);
	Side = FMath::Clamp(NewSide, -1, 1);
	Look(Eye, Way, Feet, Ground);
	if (Problem.IsEmpty())
	{
		Build();
	}
	PutAway();
	return Problem;
}

void UKraterBuilder::Build()
{
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	if (InHand == EKraterMachine::Belt)
	{
		Crew.Belt.Lines[FKraterBelts::SideOf(BeltTo)].Lay(FKraterBelts::WayOf(BeltTo));
	}
	else if (InHand == EKraterMachine::Shaker)
	{
		AKraterShaker* Shaker = GetWorld()->SpawnActor<AKraterShaker>();
		Shaker->Start(CastChecked<AKraterShaker>(Shown)->GetStand());
		Crew.Shakers.Add(Shaker);
	}
	else if (InHand == EKraterMachine::Bore)
	{
		AKraterBore* Bore = GetWorld()->SpawnActor<AKraterBore>();
		Bore->Start(CastChecked<AKraterBore>(Shown)->GetStand());
		Crew.Bores.Add(Bore);
		for (AKraterShaker* Shaker : Crew.Shakers)
		{
			if (FKraterSite::IsOver(Bore->GetStand().Foot, FVector2D(Shaker->GetStand().Foot))) // the one it was put under
			{
				Shaker->Start(Bore->GetDeck());
			}
		}
	}
	else if (InHand == EKraterMachine::Mole)
	{
		AKraterMole* Mole = GetWorld()->SpawnActor<AKraterMole>();
		Mole->Start(CastChecked<AKraterMole>(Shown)->GetSpot());
		Crew.Moles.Add(Mole);
	}
	else if (InHand == EKraterMachine::Gate)
	{
		const FKraterStand& Stand = CastChecked<AKraterGate>(Shown)->GetStand();
		AKraterGate* Half = Crew.GetHalfGate();
		AKraterGate* Gate = GetWorld()->SpawnActor<AKraterGate>();
		Gate->SetCamp(Half ? Half->GetCamp() : FVector(FVector2D(Stand.Foot), Stand.Face), !Half);
		Gate->Start(Stand);
		Crew.Gates.Add(Gate);
		if (!Half)
		{
			return; // its other ring is still in the hand
		}
		Crew.Enlist(*Half, false);
		Half->Destroy();
	}
	else if (InHand == EKraterMachine::Nest)
	{
		AKraterNest* Nest = GetWorld()->SpawnActor<AKraterNest>();
		Nest->Start(CastChecked<AKraterNest>(Shown)->GetStand());
		Crew.Nests.Add(Nest);
	}
	else if (InHand == EKraterMachine::Catcher)
	{
		AKraterCatcher* Catcher = GetWorld()->SpawnActor<AKraterCatcher>();
		Catcher->Start(CastChecked<AKraterCatcher>(Shown)->GetStand());
		Crew.Catchers.Add(Catcher);
	}
	else if (InHand == EKraterMachine::Laser)
	{
		AKraterLaser* Laser = GetWorld()->SpawnActor<AKraterLaser>();
		Laser->Start(CastChecked<AKraterLaser>(Shown)->GetStand());
		Crew.Lasers.Add(Laser);
	}
	else
	{
		AKraterHoist* Hoist = GetWorld()->SpawnActor<AKraterHoist>(InHand == EKraterMachine::Bridge ? AKraterBridge::StaticClass() : AKraterHoist::StaticClass());
		Hoist->Start(CastChecked<AKraterHoist>(Shown)->GetSpot());
		Crew.Hoists.Add(Hoist);
	}
	Crew.Stock.Held[InHand]--;
}
