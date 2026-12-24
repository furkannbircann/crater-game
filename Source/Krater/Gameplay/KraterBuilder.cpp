#include "KraterBuilder.h"
#include "KraterBelt.h"
#include "KraterBore.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterHoist.h"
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

void UKraterBuilder::PutAway()
{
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
		const AKraterHoist* To = nullptr;
		for (const AKraterHoist* Hoist : Crew.Hoists)
		{
			if (!Crew.Belt.Serves(Hoist->GetSpot().Along) && (!To || FVector2D::Distance(FVector2D(Hit), Hoist->GetSpot().Hopper) < FVector2D::Distance(FVector2D(Hit), To->GetSpot().Hopper)))
			{
				To = Hoist;
			}
		}
		Problem = Crew.Hoists.IsEmpty() ? TEXT("Önce bir vinç kur: bant onun haznesinden başlar") : !To ? TEXT("Bütün vinçler bandın üstünde: yeni bant gerekmez") : Feet.Z < -1.2 ? TEXT("Bant yüzeyden kurulur") : TEXT("");
		if (!To)
		{
			Hide();
			return;
		}
		BeltTo = To->GetSpot().Along;
		const int32 Half = FKraterBelt::SideOf(BeltTo);
		Show<AKraterBelt>()->Preview(Half, Crew.Belt.Lines[Half].GetReach(), FKraterBelt::WayOf(BeltTo));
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
	const FKraterHoistSpot Spot = FKraterHoistSpot::Plan(FVector2D(Hit), Side, *GetDefault<UKraterTuning>());
	TArray<double> Others;
	for (const AKraterHoist* Hoist : Crew.Hoists)
	{
		Others.Add(Hoist->GetSpot().Along);
	}
	Problem = Spot.Problem(Feet, Others);
	if (Problem.IsEmpty())
	{
		Problem = Site.BucketProblem(Spot.Bucket);
	}
	Note = Crew.Belt.Serves(Spot.Along) ? TEXT("Bandın üstü: bu vince yeni bant gerekmez") : Crew.Stock.Owned[EKraterMachine::Belt] > 0 ? TEXT("Burada bant yok: bu vince bant gerekir") : TEXT("");
	Show<AKraterHoist>()->Preview(Spot, Problem.IsEmpty());
}

bool UKraterBuilder::Build()
{
	if (!Shown || !Problem.IsEmpty())
	{
		return false;
	}
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	if (InHand == EKraterMachine::Belt)
	{
		Crew.Belt.Lines[FKraterBelt::SideOf(BeltTo)].Lay(FKraterBelt::WayOf(BeltTo));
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
