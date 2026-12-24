#include "KraterBuilder.h"
#include "KraterBelt.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterHoist.h"
#include "KraterShaker.h"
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
	if (InHand == EKraterMachine::Shaker)
	{
		if (!bOnGround)
		{
			Problem = TEXT("Kurmak için zemine bak");
			Hide();
			return;
		}
		TArray<FVector> Standing;
		for (const AKraterShaker* Shaker : Crew.Shakers)
		{
			Standing.Add(Shaker->GetStand().Foot);
		}
		TArray<FVector2D> Buckets;
		for (const AKraterHoist* Hoist : Crew.Hoists)
		{
			Buckets.Add(Hoist->GetSpot().Bucket);
		}
		const FKraterShakerStand Stand = FKraterShakerStand::On(Ground.GetField(), Hit);
		Problem = Stand.Problem(Ground.GetField(), Feet, Standing, Buckets);
		Show<AKraterShaker>()->Preview(Stand, Problem.IsEmpty());
		return;
	}
	const FKraterHoistSpot Spot = FKraterHoistSpot::Plan(FVector2D(Hit), Side, *GetDefault<UKraterTuning>());
	TArray<double> Others;
	for (const AKraterHoist* Hoist : Crew.Hoists)
	{
		Others.Add(Hoist->GetSpot().Along);
	}
	Problem = Spot.Problem(Feet, Others);
	if (Problem.IsEmpty() && Crew.Shakers.ContainsByPredicate([&Spot](const AKraterShaker* Shaker) { return Shaker->GetStand().IsUnder(Spot.Bucket); }))
	{
		Problem = TEXT("Kova sarsıcının üstüne iner");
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
