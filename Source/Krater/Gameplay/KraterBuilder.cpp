#include "KraterBuilder.h"
#include "KraterBelt.h"
#include "KraterBore.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterHoist.h"
#include "KraterMole.h"
#include "KraterShaker.h"
#include "KraterSite.h"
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

bool UKraterBuilder::Guide()
{
	const TArray<TObjectPtr<AKraterMole>>& Moles = GetWorld()->GetGameStateChecked<AKraterGameState>()->Moles;
	const int32 Next = Moles.IsEmpty() ? INDEX_NONE : (Moles.IndexOfByKey(Guided) + 1) % Moles.Num();
	PutAway();
	Guided = Next == INDEX_NONE ? nullptr : Moles[Next].Get();
	return Guided != nullptr;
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
	const double Most = FKraterField::Edge - FKraterMoleWork::Half;
	Tunnel = Guided->Plan(FVector(FMath::Clamp(Hit.X, -Most, Most), FMath::Clamp(Hit.Y, -Most, Most), FMath::Max(Hit.Z - Depth, 1 - FKraterField::BedDepth)));
	Problem.Reset();
	if (Tunnel.Problem == FKraterMoleWay::TooHard)
	{
		Problem = FString::Printf(TEXT("%s çok sert: daha yukarıyı seç ya da köstebeği yükselt"), KraterLayerNames[Tunnel.Layer]);
	}
	else if (Tunnel.Problem == FKraterMoleWay::TooFar)
	{
		Problem = FString::Printf(TEXT("Çok uzak: yol %.0f m, köstebeğin menzili %.0f m"), Tunnel.Metres, Guided->GetPower().Reach);
	}
	else if (Tunnel.Problem == FKraterMoleWay::InTheWay)
	{
		Problem = TEXT("Yolun üstünde bir makine duruyor");
	}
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
	Note.Reset();
	Hide();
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

void UKraterBuilder::Look(const FVector& Eye, const FVector& Way, const FVector& Feet, const AKraterGround& Ground)
{
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	if (Guided && Crew.Moles.Contains(Guided))
	{
		Show(Eye, Way, Ground);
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
		Problem = Hoppers.IsEmpty() ? TEXT("Önce bir vinç ya da köstebek kur: bant onun haznesinden başlar") : !To ? TEXT("Bütün hazneler bandın üstünde: yeni bant gerekmez") : Feet.Z < -1.2 ? TEXT("Bant yüzeyden kurulur") : TEXT("");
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
	FKraterSite Site;
	for (const AKraterShaker* Shaker : Crew.Shakers)
	{
		Site.Shakers.Add(Shaker->GetStand().Foot);
	}
	for (const AKraterBore* Bore : Crew.Bores)
	{
		Site.Bores.Add(Bore->GetStand().Foot);
	}
	for (const AKraterHoist* Hoist : Crew.Hoists)
	{
		Site.Buckets.Add(Hoist->GetSpot().Bucket);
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
	TArray<double> Others;
	for (const FKraterRimHopper& Hopper : Crew.GetHoppers())
	{
		Others.Add(Hopper.Along);
	}
	const auto Tell = [&](double Along) { Note = Crew.Belt.Serves(Along) ? TEXT("Bandın üstü: buraya yeni bant gerekmez") : Crew.Stock.Owned[EKraterMachine::Belt] > 0 ? TEXT("Burada bant yok: bu makineye bant gerekir") : TEXT(""); };
	if (InHand == EKraterMachine::Mole)
	{
		const FKraterMoleSpot Spot = FKraterMoleSpot::Plan(FVector2D(Hit));
		Problem = Spot.Problem(Feet, Others);
		Tell(Spot.Along);
		Show<AKraterMole>()->Preview(Spot, Problem.IsEmpty());
		return;
	}
	const FKraterHoistSpot Spot = FKraterHoistSpot::Plan(FVector2D(Hit), Side, *GetDefault<UKraterTuning>());
	Problem = Spot.Problem(Feet, Others);
	if (Problem.IsEmpty())
	{
		Problem = Site.BucketProblem(Spot.Bucket);
	}
	Tell(Spot.Along);
	Show<AKraterHoist>()->Preview(Spot, Problem.IsEmpty());
}

bool UKraterBuilder::Build()
{
	if (!Problem.IsEmpty() || (!Shown && !Guided))
	{
		return false;
	}
	if (Guided)
	{
		Guided->Send(Tunnel);
		PutAway();
		return true;
	}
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
	else
	{
		AKraterHoist* Hoist = GetWorld()->SpawnActor<AKraterHoist>();
		Hoist->Start(CastChecked<AKraterHoist>(Shown)->GetSpot());
		Crew.Hoists.Add(Hoist);
	}
	Crew.Stock.Held[InHand]--;
	PutAway();
	return true;
}
