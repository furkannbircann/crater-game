#include "KraterBuilder.h"
#include "KraterBelt.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterHoist.h"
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
	if (Shown)
	{
		Shown->Destroy();
		Shown = nullptr;
	}
	if (ShownBelt)
	{
		ShownBelt->Destroy();
		ShownBelt = nullptr;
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
	if (!Ground.Aim(Eye, Way, 14, Hit))
	{
		Hit = Ground.ToField(Eye) + Way * 7;
	}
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
			if (ShownBelt)
			{
				ShownBelt->Destroy();
				ShownBelt = nullptr;
			}
			return;
		}
		if (!ShownBelt)
		{
			ShownBelt = GetWorld()->SpawnActor<AKraterBelt>();
		}
		BeltTo = To->GetSpot().Along;
		const int32 Half = FKraterBelt::SideOf(BeltTo);
		ShownBelt->Preview(Half, Crew.Belt.Lines[Half].GetReach(), FKraterBelt::WayOf(BeltTo));
		return;
	}
	const FKraterHoistSpot Spot = FKraterHoistSpot::Plan(FVector2D(Hit), Side, *GetDefault<UKraterTuning>());
	TArray<double> Others;
	for (const AKraterHoist* Hoist : Crew.Hoists)
	{
		Others.Add(Hoist->GetSpot().Along);
	}
	Problem = Spot.Problem(Feet, Others);
	Note = Crew.Belt.Serves(Spot.Along) ? TEXT("Bandın üstü: bu vince yeni bant gerekmez") : Crew.Stock.Owned[EKraterMachine::Belt] > 0 ? TEXT("Burada bant yok: bu vince bant gerekir") : TEXT("");
	if (!Shown)
	{
		Shown = GetWorld()->SpawnActor<AKraterHoist>();
	}
	Shown->Preview(Spot, Problem.IsEmpty());
}

bool UKraterBuilder::Build()
{
	if (!(Shown || ShownBelt) || !Problem.IsEmpty())
	{
		return false;
	}
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	if (ShownBelt)
	{
		Crew.Belt.Lines[FKraterBelt::SideOf(BeltTo)].Lay(FKraterBelt::WayOf(BeltTo));
		Crew.Stock.Held[EKraterMachine::Belt]--;
		PutAway();
		return true;
	}
	AKraterHoist* Hoist = GetWorld()->SpawnActor<AKraterHoist>();
	Hoist->Start(Shown->GetSpot());
	Crew.Hoists.Add(Hoist);
	Crew.Stock.Held[EKraterMachine::Hoist]--;
	PutAway();
	return true;
}
