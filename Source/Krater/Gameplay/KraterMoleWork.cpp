#include "KraterMoleWork.h"
#include "KraterHoistWork.h"
#include "KraterTuning.h"

FKraterMolePower FKraterMolePower::At(int32 Level, const UKraterTuning& Tuning)
{
	const TArray<int32>& Layers = Tuning.MoleMaxLayer;
	const double Faster = FMath::Pow(double(Tuning.MoleSpeedStep), Level - 1);
	FKraterMolePower Power;
	Power.Dig = Tuning.MoleDig * Faster;
	Power.Drive = Tuning.MoleDrive * Faster;
	Power.Cap = Tuning.MoleCap * FMath::Pow(double(Tuning.MoleCapStep), Level - 1);
	Power.Reach = Tuning.MoleReach + (Level - 1) * Tuning.MoleReachStep;
	Power.Scent = Tuning.MoleScent + (Level - 1) * Tuning.MoleScentStep;
	Power.Keep = Tuning.MoleKeep;
	Power.MaxLayer = Layers.IsEmpty() ? 0 : Layers[FMath::Clamp(Level, 1, Layers.Num()) - 1];
	return Power;
}

FKraterMoleSpot FKraterMoleSpot::Plan(const FVector2D& Aim)
{
	FKraterMoleSpot Spot;
	Spot.Along = FMath::Fmod(FMath::RoundToDouble(KraterRing::Nearest(Aim)), KraterRing::Length);
	Spot.Hopper = KraterRing::At(Spot.Along, Spot.Inward);
	Spot.Stand = Spot.Hopper + Spot.Inward * 1.8; // over the belt just as a hoist's
	Spot.Home = FVector(Spot.Stand + Spot.Inward * 2.2, 1.2);
	Spot.Face = FMath::RadiansToDegrees(FMath::Atan2(-Spot.Inward.X, Spot.Inward.Y));
	return Spot;
}

const TCHAR* FKraterMoleSpot::Problem(const FVector& Player, TConstArrayView<double> Others) const
{
	if (const TCHAR* Ring = KraterRing::Problem(Along, Player, Others))
	{
		return Ring;
	}
	const FVector2D Here(Player);
	return FVector2D::Distance(Here, Stand) < 2.2 || FVector2D::Distance(Here, Hopper) < 1.6 || FVector2D::Distance(Here, FVector2D(Home)) < 2.2 ? TEXT("Biraz geri çekil") : nullptr;
}

FString FKraterMoleWay::Explain(double Reach) const
{
	switch (Problem)
	{
	case TooHard: return FString::Printf(TEXT("%s çok sert: daha yukarıyı seç ya da köstebeği yükselt"), KraterLayerNames[Layer]);
	case TooFar: return FString::Printf(TEXT("Çok uzak: yol %.0f m, köstebeğin menzili %.0f m"), Metres, Reach);
	case InTheWay: return TEXT("Yolun üstünde bir makine duruyor");
	default: return FString();
	}
}

void FKraterMoleWork::Learn(const FKraterMoleSpot& Spot, int32 From, const TArray<FKraterMoleNode>& Steps)
{
	if (From <= Nodes.Num()) // else a piece before this one is missing
	{
		Inward = Spot.Inward;
		Nodes.SetNum(From);
		Nodes.Append(Steps);
	}
}

void FKraterMoleWork::Start(const FKraterMoleSpot& Spot)
{
	*this = FKraterMoleWork();
	Inward = Spot.Inward;
	Nodes = { { Spot.Home, INDEX_NONE, 0 } };
}

FVector FKraterMoleWork::Rest(const FKraterField& Field, const FVector& Place)
{
	return FVector(Place.X, Place.Y, FMath::Min(Place.Z, Field.TopAt(Place.X, Place.Y, Place.Z) + Half - 0.1));
}

FKraterMoleWay FKraterMoleWork::Plan(const FKraterField& Field, const FVector& Target, const FKraterMolePower& Power, TConstArrayView<FVector> Avoid) const
{
	FKraterMoleWay Way;
	double Nearest = MAX_dbl;
	for (int32 N = 0; N < Nodes.Num(); N++)
	{
		const double Far = FVector::DistSquared(Nodes[N].Place, Target);
		if (Nodes[N].Way >= Ramp && Far < Nearest)
		{
			Nearest = Far;
			Way.From = N;
		}
	}

	// Straight there. The first tunnel leaves the station down a ramp, for whoever wants to walk in.
	TArray<FVector, TInlineAllocator<2>> Corners = { Target };
	if (Nearest == MAX_dbl)
	{
		Corners.Insert(Nodes[0].Place + FVector(Inward * 4, -2.6), 0);
	}
	FVector From = Nodes[Way.From].Place;
	double Steepest = Step;
	for (const FVector& To : Corners)
	{
		const int32 Count = FMath::Max(1, FMath::CeilToInt32(FVector::Distance(From, To) / Step));
		Steepest = FMath::Max(Steepest, FMath::Abs(To.Z - From.Z) / Count);
		for (int32 N = 1; N <= Count; N++)
		{
			Way.Places.Add(Rest(Field, FMath::Lerp(From, To, double(N) / Count)));
		}
		From = To;
	}
	// Where that crosses a pit it goes down to the floor, and slopes toward it before and after
	for (int32 N = 1; N < Way.Places.Num(); N++)
	{
		Way.Places[N].Z = FMath::Min(Way.Places[N].Z, Way.Places[N - 1].Z + Steepest);
	}
	for (int32 N = Way.Places.Num() - 2; N >= 0; N--)
	{
		Way.Places[N].Z = FMath::Min(Way.Places[N].Z, Way.Places[N + 1].Z + Steepest);
	}

	Way.Metres = Nodes[Way.From].Way;
	FVector Last = Nodes[Way.From].Place;
	for (const FVector& Place : Way.Places)
	{
		Way.Metres += FVector::Distance(Last, Place);
		Last = Place;
		const FVector Floor = Place - FVector(0, 0, Half * 0.6);
		const int32 Layer = Field.LayerAt(Floor);
		if (Layer > Power.MaxLayer + int32(Field.IsLoose(Floor)))
		{
			Way.Problem = FKraterMoleWay::TooHard;
			Way.Layer = Layer;
			return Way;
		}
		if (Avoid.ContainsByPredicate([&Place](const FVector& Foot) { return FVector::Dist2D(Foot, Place) < Half + 1.4 && Place.Z > Foot.Z - 4 && Place.Z < Foot.Z + 5; }))
		{
			Way.Problem = FKraterMoleWay::InTheWay;
			return Way;
		}
	}
	Way.Problem = Way.Metres > Power.Reach ? FKraterMoleWay::TooFar : FKraterMoleWay::None;
	return Way;
}

void FKraterMoleWork::Follow(const FKraterMoleWay& Way)
{
	Face = Way.From;
	Leg = Way.Places;
	Algo::Reverse(Leg);
	bOpen = false;
}

void FKraterMoleWork::Send(const FKraterMoleWay& Way)
{
	Mark = Way.Places.Last();
	HardLayer = Sought = INDEX_NONE;
	Skipped.Reset();
	bIdle = false;
	Follow(Way);
	if (State == Digs || State == Goes)
	{
		State = Goes; // with what it has: it comes home when it is full
	}
}

bool FKraterMoleWork::Seek(const FKraterField& Field, const FKraterMolePower& Power, TConstArrayView<FVector> Avoid)
{
	if (!Mark)
	{
		return false;
	}
	if (SkippedWith.MaxLayer != Power.MaxLayer || SkippedWith.Reach != Power.Reach) // a better mole gets further
	{
		SkippedWith = Power;
		Skipped.Reset();
	}
	const TArray<FKraterCrystal>& Crystals = Field.GetCrystals();
	for (int32 Tries = 0; Tries < 8; Tries++)
	{
		int32 Best = INDEX_NONE;
		double Nearest = MAX_dbl;
		for (int32 N = 0; N < Crystals.Num(); N++)
		{
			const FVector& P = Crystals[N].Place;
			if (Crystals[N].bDug || FVector::DistSquared(P, *Mark) > FMath::Square(Power.Scent) || FVector2D(P).GetAbsMax() > FKraterField::Edge - Half
				|| Field.LayerAt(P) > Power.MaxLayer || Skipped.Contains(N) || Field.Sample(P + FVector(0, 0, Half + 0.7)) < 0) // never up through the floor of a pit
			{
				continue;
			}
			for (const FKraterMoleNode& Node : Nodes)
			{
				if (Node.Way < Ramp)
				{
					continue;
				}
				const double Far = FVector::Distance(Node.Place, P) + 0.15 * FMath::Abs(Node.Way - Nodes[Here].Way);
				if (Far < Nearest)
				{
					Nearest = Far;
					Best = N;
				}
			}
		}
		if (Best == INDEX_NONE)
		{
			return false;
		}
		const FKraterMoleWay Way = Plan(Field, Crystals[Best].Place, Power, Avoid);
		if (Way.Problem == FKraterMoleWay::None)
		{
			Sought = Best;
			Follow(Way);
			return true;
		}
		Skipped.Add(Best);
	}
	return false;
}

int32 FKraterMoleWork::Toward(int32 Goal) const
{
	for (int32 N = Goal; N != INDEX_NONE; N = Nodes[N].Parent)
	{
		if (Nodes[N].Parent == Here || N == Here)
		{
			return N;
		}
	}
	return Nodes[Here].Parent;
}

bool FKraterMoleWork::Drive(double Metres, int32 Goal)
{
	while (true)
	{
		const int32 To = Toward(Goal);
		if (Next == INDEX_NONE)
		{
			if (To == Here)
			{
				return true;
			}
			Next = To;
			Past = 0;
		}
		const double Long = FVector::Distance(Nodes[Here].Place, Nodes[Next].Place);
		if (Next != To) // the goal is behind it
		{
			Swap(Here, Next);
			Past = Long - Past;
		}
		const double Moved = FMath::Min(Metres, Long - Past);
		Past += Moved;
		Metres -= Moved;
		Driven += Nodes[Next].Parent == Here ? Moved : -Moved;
		if (Past < Long - UE_KINDA_SMALL_NUMBER)
		{
			return false;
		}
		Here = Next;
		Next = INDEX_NONE;
	}
}

FVector FKraterMoleWork::At(double Behind) const
{
	FVector Place = Nodes[Here].Place;
	int32 Rear = Nodes[Here].Parent;
	if (Next != INDEX_NONE)
	{
		Place += (Nodes[Next].Place - Place).GetSafeNormal() * Past;
		Rear = Nodes[Next].Parent == Here ? Here : Next;
	}
	for (; Rear != INDEX_NONE; Rear = Nodes[Rear].Parent)
	{
		const double Long = FVector::Distance(Place, Nodes[Rear].Place);
		if (Long >= Behind)
		{
			return FMath::Lerp(Place, Nodes[Rear].Place, Long > 0 ? Behind / Long : 0);
		}
		Behind -= Long;
		Place = Nodes[Rear].Place;
	}
	return Place - FVector(Inward * Behind, 0); // back into the station
}

FVector FKraterMoleWork::Heading() const
{
	if (State == Digs && !Leg.IsEmpty() && Next == INDEX_NONE)
	{
		return (Leg.Last() - Nodes[Here].Place).GetSafeNormal();
	}
	return Next == INDEX_NONE ? FVector::ZeroVector : (Nodes[Next].Place - Nodes[Here].Place).GetSafeNormal();
}

bool FKraterMoleWork::IsBacking() const
{
	return Next != INDEX_NONE && Nodes[Here].Parent == Next;
}

bool FKraterMoleWork::Run(double Seconds, const FKraterField& Field, const FKraterMolePower& Power, double Room, TConstArrayView<FVector> Avoid, FKraterBite& Out)
{
	if (State == Pours)
	{
		Hopper.Add(Load.Take(FMath::Min(FMath::Max(0.0, Room), Power.Cap * Seconds / 2.5)));
		if (Load.Kg < 0.01)
		{
			Load = FKraterLoad();
			State = Waits;
			Waited = Rests;
		}
		return false;
	}
	if (State == Waits)
	{
		Waited += Seconds;
		if (Waited < Rests)
		{
			return false;
		}
		Waited = 0;
		bIdle = Leg.IsEmpty() && !Seek(Field, Power, Avoid);
		State = bIdle ? Waits : Goes;
		return false;
	}
	if (bBlocked)
	{
		Waited += Seconds;
		if (Waited > Patience && State != Back && !IsBacking())
		{
			State = Back;
		}
		return false;
	}
	Waited = 0;
	switch (State)
	{
	case Back:
		if (Drive(Power.Drive * Seconds, 0))
		{
			State = Pours;
		}
		return false;
	case Goes:
		if (Drive(Power.Drive * Seconds, Face))
		{
			State = Digs;
		}
		return false;
	default:
		if (!Drive((bOpen ? Power.Drive : Power.Dig) * Seconds, Face))
		{
			return false;
		}
		if (Sought != INDEX_NONE && Field.GetCrystals()[Sought].bDug)
		{
			Leg.Reset();
		}
		if (Load.Kg >= Power.Cap)
		{
			State = Back;
			return false;
		}
		if (Leg.IsEmpty())
		{
			if (Sought != INDEX_NONE && !Field.GetCrystals()[Sought].bDug) // it hangs in the wall over an older tunnel, out of the cutter's reach
			{
				Skipped.Add(Sought);
			}
			State = Seek(Field, Power, Avoid) ? Goes : Back;
			return false;
		}
		// Hard ground gives way less, loose ground more: the tunnel has to be as wide in all of it
		const FVector& Place = Leg.Last();
		const TArray<float>& Hardness = GetDefault<UKraterTuning>()->LayerHardness;
		const int32 Eased = Field.IsLoose(Place);
		const double Share = Hardness[FMath::Clamp(Field.LayerAt(Place) - Eased, 0, Hardness.Num() - 1)] * (Eased ? GetDefault<UKraterTuning>()->LooseBite : 1);
		Out = { Place, float(Half / Share), Power.MaxLayer };
		return true;
	}
}

void FKraterMoleWork::Take(const FKraterBiteResult& Result, const FKraterField& Field, const FKraterMolePower& Power)
{
	FKraterLoad Soil = Result.Load;
	Soil.Kg -= Result.Gems.Kg;
	Soil.Value -= Result.Gems.Value;
	FMemory::Memzero(Soil.Crystals);
	Load.Add(Soil.Part(Power.Keep));
	Load.Add(Result.Gems);

	const FVector Place = Leg.Last();
	if (Field.Sample(Place) > 0) // it did not get through
	{
		if (Sought != INDEX_NONE)
		{
			Skipped.Add(Sought);
		}
		else
		{
			HardLayer = Field.LayerAt(Place);
		}
		Leg.Reset();
		return;
	}
	Leg.Pop();
	bOpen = Result.Volume < 0.3;
	Face = Nodes.Add({ Place, Face, Nodes[Face].Way + FVector::Distance(Nodes[Face].Place, Place) });
}
