#include "KraterBuilder.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterHoist.h"
#include "Engine/World.h"

void UKraterBuilder::Take()
{
	bBuilding = GetWorld()->GetGameStateChecked<AKraterGameState>()->Stock.Held[EKraterMachine::Hoist] > 0;
}

void UKraterBuilder::PutAway()
{
	bBuilding = false;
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
	if (!bBuilding || Crew.Stock.Held[EKraterMachine::Hoist] <= 0) // somebody else may have built the last one
	{
		PutAway();
		return;
	}
	FVector Hit;
	if (!Ground.Aim(Eye, Way, 14, Hit))
	{
		Hit = Ground.ToField(Eye) + Way * 7;
	}
	const FKraterHoistSpot Spot = FKraterHoistSpot::Plan(FVector2D(Hit), Side, *GetDefault<UKraterTuning>());
	TArray<double> Others;
	for (const AKraterHoist* Hoist : Crew.Hoists)
	{
		Others.Add(Hoist->GetSpot().Along);
	}
	Problem = Spot.Problem(Feet, Others);
	if (!Shown)
	{
		Shown = GetWorld()->SpawnActor<AKraterHoist>();
	}
	Shown->Preview(Spot, Problem.IsEmpty());
}

bool UKraterBuilder::Build()
{
	if (!Shown || !Problem.IsEmpty())
	{
		return false;
	}
	AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	AKraterHoist* Hoist = GetWorld()->SpawnActor<AKraterHoist>();
	Hoist->Start(Shown->GetSpot());
	Crew.Hoists.Add(Hoist);
	Crew.Stock.Held[EKraterMachine::Hoist]--;
	PutAway();
	return true;
}
