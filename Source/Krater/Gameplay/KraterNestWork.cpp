#include "KraterNestWork.h"
#include "KraterField.h"
#include "KraterTuning.h"

FKraterDronePower FKraterDronePower::At(int32 Level, const UKraterTuning& Tuning)
{
	const int32 Count = Tuning.DroneCount.IsEmpty() ? 1 : Tuning.DroneCount[FMath::Clamp(Level, 1, Tuning.DroneCount.Num()) - 1];
	return { FMath::Clamp(Count, 1, FKraterNestWork::Most), Tuning.DroneCap * FMath::Pow(double(Tuning.DroneCapStep), Level - 1), Tuning.DroneSpeed * FMath::Pow(double(Tuning.DroneSpeedStep), Level - 1) };
}

FKraterFlight::FPieces FKraterFlight::Split() const
{
	const double Over = FVector::Dist2D(From, To), Rise = FMath::Max(0.0, Cruise - From.Z), Fall = FMath::Max(0.0, Cruise - To.Z);
	if (Over < 1) // after a machine that has sunk: there is nothing to fly over
	{
		return { FVector::Distance(From, To), 0, 0, 0 };
	}
	const double Round = FMath::Min(FMath::Min(Corner, Over / 2), FMath::Min(Rise, Fall));
	return { Rise - Round, Over - 2 * Round, Fall - Round, Round };
}

double FKraterFlight::GetLength() const
{
	const FPieces Pieces = Split();
	return Pieces.Up + Pieces.Over + Pieces.Down + UE_DOUBLE_PI * Pieces.Round;
}

FVector FKraterFlight::GetPlace(double Metres) const
{
	const FPieces Pieces = Split();
	const double Quarter = UE_DOUBLE_HALF_PI * Pieces.Round;
	if (Pieces.Over <= 0 && Quarter <= 0)
	{
		return FMath::Lerp(From, To, Pieces.Up > 0 ? Metres / Pieces.Up : 1.0);
	}
	const FVector Way = (To - From).GetSafeNormal2D();
	const auto Put = [&](double Along, double Height) { return FVector(FVector2D(From + Way * Along), Height); };
	double Left = Metres;
	if (Left < Pieces.Up)
	{
		return Put(0, From.Z + Left);
	}
	Left -= Pieces.Up;
	if (Left < Quarter)
	{
		const double Turned = Left / Pieces.Round;
		return Put(Pieces.Round * (1 - FMath::Cos(Turned)), Cruise - Pieces.Round * (1 - FMath::Sin(Turned)));
	}
	Left -= Quarter;
	if (Left < Pieces.Over)
	{
		return Put(Pieces.Round + Left, Cruise);
	}
	Left -= Pieces.Over;
	if (Left < Quarter)
	{
		const double Turned = Left / Pieces.Round;
		return Put(Pieces.Round + Pieces.Over + Pieces.Round * FMath::Sin(Turned), Cruise - Pieces.Round * (1 - FMath::Cos(Turned)));
	}
	return FVector(To.X, To.Y, FMath::Max(To.Z, Cruise - Pieces.Round - (Left - Quarter)));
}

double FKraterFlight::GetSeconds(double Pace) const
{
	const double Length = GetLength();
	return Length > Pace * Ramp ? Length / Pace + Ramp : 2 * FMath::Sqrt(Length * Ramp / Pace); // a short way ends before it is up to its speed
}

FVector FKraterFlight::At(double Seconds, double Pace) const
{
	const double All = GetSeconds(Pace), Length = GetLength();
	if (Seconds <= 0)
	{
		return From;
	}
	if (Seconds >= All)
	{
		return To;
	}
	const double Speeding = FMath::Min(Ramp, All / 2), Gain = Pace / Ramp, Left = All - Seconds;
	return GetPlace(Seconds < Speeding ? Gain * Seconds * Seconds / 2 : Left < Speeding ? Length - Gain * Left * Left / 2 : Gain * Speeding * (Seconds - Speeding / 2));
}

void FKraterNestWork::Start(const FPlaces& Places)
{
	for (int32 N = 0; N < Most; N++)
	{
		const FKraterLoad Kept = Drones[N].Load;
		Drones[N] = FKraterDrone();
		Drones[N].From = Drones[N].To = Places.Pads[N];
		Drones[N].Load = Kept;
	}
	NextLook = 0;
}

FKraterFlight FKraterNestWork::GetFlight(int32 Drone, const UKraterTuning& Tuning) const
{
	constexpr double Lane = 0.9;
	const double Under = Drones[Drone].State == FKraterDrone::Hauls ? Height : 0; // what hangs under it has to come over the camp and the cranes too
	return { Drones[Drone].From, Drones[Drone].To, Tuning.DroneCruise + (Slot * Most + Drone) * Lane + Under };
}

double FKraterNestWork::GetEnd(int32 Drone, const UKraterTuning& Tuning) const
{
	return Drones[Drone].Began + (Drones[Drone].Flies() ? GetFlight(Drone, Tuning).GetSeconds(Drones[Drone].Pace) : Tuning.DroneHold);
}

FVector FKraterNestWork::At(int32 Drone, double Now, const UKraterTuning& Tuning) const
{
	return Drones[Drone].Flies() ? GetFlight(Drone, Tuning).At(Now - Drones[Drone].Began, Drones[Drone].Pace) : Drones[Drone].To;
}

void FKraterNestWork::Fly(FKraterDrone& Drone, uint8 State, const FVector& To, double Now, const FKraterDronePower& Power)
{
	Drone.State = State;
	Drone.From = Drone.To;
	Drone.To = To;
	Drone.Began = Now;
	Drone.Pace = Power.Speed;
}

void FKraterNestWork::Seek(int32 N, double Now, const FKraterDronePower& Power, const FPlaces& Places, TArrayView<FKraterDroneSource> Sources, const UKraterTuning& Tuning)
{
	FKraterDrone& Drone = Drones[N];
	Drone.Source = INDEX_NONE;
	if (Drone.Load.Kg > 0) // from before the game was saved
	{
		Fly(Drone, FKraterDrone::Brings, Places.Fire[N], Now, Power);
		return;
	}
	FKraterDroneSource* Best = nullptr;
	for (FKraterDroneSource& Each : Sources)
	{
		if (Each.Goal && !Each.bTaken)
		{
			Best = &Each;
			break;
		}
		const double Least = Each.bStopped ? 1 : Tuning.DroneLeast * FMath::Min(Power.Cap, Each.Cap);
		if (!Each.bTaken && !Each.Goal && Each.Load->Kg >= Least && (!Best || Each.Load->Kg / Each.Cap > Best->Load->Kg / Best->Cap)) // the one that is full first stops first
		{
			Best = &Each;
		}
	}
	if (Best)
	{
		Best->bTaken = true;
		Drone.Source = Best->Id;
		Fly(Drone, FKraterDrone::Fetches, Best->Hover, Now, Power);
	}
	else if (Drone.State != FKraterDrone::Rests)
	{
		Fly(Drone, FKraterDrone::Returns, Places.Pads[N], Now, Power);
	}
}

bool FKraterNestWork::IsDue(double Now, const UKraterTuning& Tuning) const
{
	for (int32 N = 0; N < Most; N++)
	{
		if (Drones[N].State == FKraterDrone::Rests ? Now >= NextLook : Now >= GetEnd(N, Tuning))
		{
			return true;
		}
	}
	return false;
}

void FKraterNestWork::Run(double Now, const FKraterDronePower& Power, const FPlaces& Places, TArrayView<FKraterDroneSource> Sources, TFunctionRef<void(const FKraterLoad&)> Burn, const UKraterTuning& Tuning)
{
	/** A machine that has moved further than this is flown after, in metres. */
	constexpr double Near = 1;
	const bool bLook = Now >= NextLook;
	for (int32 N = 0; N < Power.Count; N++)
	{
		FKraterDrone& Drone = Drones[N];
		if (Drone.State == FKraterDrone::Rests && bLook)
		{
			Seek(N, Now, Power, Places, Sources, Tuning);
		}
		for (double End = GetEnd(N, Tuning); Drone.State != FKraterDrone::Rests && Now >= End; End = GetEnd(N, Tuning))
		{
			const FKraterDroneSource* From = Sources.FindByPredicate([&](const FKraterDroneSource& Each) { return Each.Id == Drone.Source; });
			switch (Drone.State)
			{
			case FKraterDrone::Fetches:
				if (!From || (!From->Goal && From->Load->Kg < 1))
				{
					Seek(N, End, Power, Places, Sources, Tuning);
				}
				else if (FVector::Distance(From->Hover, Drone.To) > Near)
				{
					Fly(Drone, FKraterDrone::Fetches, From->Hover, End, Power);
				}
				else if (From->Goal)
				{
					Drone.Mark = From->Mark;
					Drone.State = FKraterDrone::Lifts;
					Drone.Began = End;
				}
				else
				{
					Drone.Load = From->Load->Take(Power.Cap);
					Drone.Mark = From->Mark;
					Drone.State = FKraterDrone::Takes;
					Drone.Began = End;
				}
				break;
			case FKraterDrone::Takes:
				Fly(Drone, FKraterDrone::Brings, Places.Fire[N], End, Power);
				break;
			case FKraterDrone::Brings:
				Burn(Drone.Load);
				Drone.Load = FKraterLoad();
				Drone.State = FKraterDrone::Pours;
				Drone.Began = End;
				break;
			case FKraterDrone::Lifts:
				if (From && From->Goal)
				{
					Fly(Drone, FKraterDrone::Hauls, *From->Goal, End, Power);
					Drone.Pace *= Tuning.DroneHaul;
				}
				else // somebody has taken it down
				{
					Seek(N, End, Power, Places, Sources, Tuning);
				}
				break;
			case FKraterDrone::Hauls:
				Drone.State = FKraterDrone::Sets;
				Drone.Began = End;
				break;
			case FKraterDrone::Sets:
			case FKraterDrone::Pours:
				Seek(N, End, Power, Places, Sources, Tuning);
				break;
			default:
				Drone.State = FKraterDrone::Rests;
			}
		}
	}
	if (bLook)
	{
		NextLook = Now + 0.5;
	}
}

FKraterLoad FKraterNestWork::TakeAll()
{
	FKraterLoad All;
	for (FKraterDrone& Drone : Drones)
	{
		All.Add(Drone.Load);
		Drone.Load = FKraterLoad();
	}
	return All;
}

bool FKraterNestWork::IsOpen(const FKraterField& Field, const FVector& Foot)
{
	/** Half of a drone, with some to spare, and how far over a machine's foot the ground beside it may reach. In metres. */
	constexpr double Wide = 0.8, Beside = 3.5;
	for (const FVector2D& Side : { FVector2D(0, 0), FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1), FVector2D(0.7, 0.7), FVector2D(-0.7, 0.7), FVector2D(0.7, -0.7), FVector2D(-0.7, -0.7) })
	{
		if (Field.TopAt(Foot.X + Side.X * Wide, Foot.Y + Side.Y * Wide) > Foot.Z + Beside)
		{
			return false;
		}
	}
	return true;
}

FVector FKraterNestWork::GetFire(int32 Slot, int32 Drone)
{
	return FVector((Drone - 1) * 2.1 + (Slot % 2) * 1.05, 3.1 + Slot * 1.5, 4.7 + Slot * 1.6);
}
