#include "KraterNest.h"
#include "KraterBore.h"
#include "KraterCatcher.h"
#include "KraterDigger.h"
#include "KraterDust.h"
#include "KraterField.h"
#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterHoist.h"
#include "KraterLumps.h"
#include "KraterMole.h"
#include "KraterSite.h"
#include "KraterSpeaker.h"
#include "KraterStock.h"
#include "KraterTuning.h"
#include "KraterUpgrades.h"
#include "Algo/AnyOf.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Where a drone stands on each pad, and the clod between its claws under it, in centimetres: the numbers of make_nest.py. */
	const FVector NestPads[FKraterNestWork::Most] = { FVector(0, 125, 179), FVector(108.25, -62.5, 179), FVector(-108.25, -62.5, 179) };
	const FVector ClodPlace(0, 0, -33);
	/** Where a drone hangs at a hopper, in metres: this far outside it, clear of the cab over a hoist's, and this high. Its load comes out at the last height. */
	constexpr double HopperOut = 1.7, HopperHigh = 4.6, HopperBrim = 1.9;
	/** How far from a drill's middle a drone hangs, on the side of the hatch, and how far outside the hatch its light comes down, in metres: so it goes past the edge of the deck. */
	constexpr double HatchSide = 0.35, HatchOut = 0.25;
	/** How near one has to be to take it down, in centimetres. */
	constexpr double NestReach = 380;
	/** Degrees that a drone leans at its full speed. */
	constexpr double DroneLean = 15;
	/** The widest that the light under a drone is, in metres. */
	constexpr double BeamWide = 0.5;
	/** The same on the ground when it lifts a drill, and how bright it is then beside the light on a load: the drill has to be seen in it. */
	constexpr double HaulWide = 4.2, HaulBright = 0.3;
	const FColor DroneGlow = FColor::FromHex("43e0cf");
}

AKraterNest::AKraterNest()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Nest(TEXT("/Game/Krater/Machines/SM_Nest.SM_Nest"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Drone(TEXT("/Game/Krater/Machines/SM_Drone.SM_Drone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Clod(TEXT("/Game/Krater/Machines/SM_SoilClod.SM_SoilClod"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(TEXT("/Game/Krater/Effects/M_BeamGlow.M_BeamGlow"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeForm(TEXT("/Engine/BasicShapes/Cone.Cone"));
	BeamPaint = Glow.Object;
	Cone = ConeForm.Object;
	Bulk = { .Half = 2.3, .Tall = 3.2 };
	Deck = AddPart(TEXT("Deck"), Nest.Object);
	for (int32 N = 0; N < FKraterNestWork::Most; N++)
	{
		const auto Name = [N](const TCHAR* Part) { return FString::Printf(TEXT("%s%d"), Part, N); };
		FKraterDroneModel& Model = Models[N];
		Model.Hull = AddPart(*Name(TEXT("Drone")), Drone.Object);
		Model.Hull->SetRelativeLocation(NestPads[N]);
		Model.Hull->SetVisibility(N == 0);
		Model.Clod = AddPart(*Name(TEXT("Clod")), Clod.Object, Model.Hull);
		Model.Clod->SetRelativeLocation(ClodPlace);
		Model.Clod->SetVisibility(false);
		Model.Beam = AddPart(*Name(TEXT("Beam")), UKraterShapes::GetForm(FKraterShape::Cylinder));
		Model.Beam->SetCastShadow(false);
		Model.Beam->SetVisibility(false);
		Model.Lamp = CreateDefaultSubobject<UPointLightComponent>(*Name(TEXT("Lamp")));
		Model.Lamp->SetupAttachment(Model.Hull);
		Model.Lamp->SetRelativeLocation(FVector(0, 0, -30));
		Model.Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Model.Lamp->SetIntensity(0);
		Model.Lamp->SetLightColor(DroneGlow);
		Model.Lamp->SetAttenuationRadius(550);
		Model.Lamp->SetCastShadows(false);
		Model.Lamp->SetVisibility(false);
		Model.Lamp->MaxDrawDistance = 4500;
		Model.Lamp->MaxDistanceFadeRange = 800;
		Model.Speaker = CreateDefaultSubobject<UKraterSpeaker>(*Name(TEXT("DroneSpeaker")));
		Model.Speaker->SetupAttachment(Model.Hull);
		Model.Speaker->SetReach(3, 32);
	}
	UKraterShapes::AddWalls(this, {
		FBox(FVector(-1.02, -1.80, 0), FVector(1.02, 1.80, 0.97)), // the deck, which has six sides
		FBox(FVector(-1.50, -1.05, 0), FVector(1.50, 1.05, 0.97)),
		FBox(FVector(-1.90, -0.35, 0), FVector(1.90, 0.35, 0.97)),
		FBox(FVector(-0.20, -0.20, 0.97), FVector(0.20, 0.20, 3.4)), // the mast
		FBox(FVector(-0.32, -1.57, 0.97), FVector(0.32, -1.15, 1.86)), // the cabinet
		FBox(FVector(-1.34, 0.52, 0.97), FVector(-1.02, 0.84, 1.68)), // the accumulators
		FBox(FVector(1.02, 0.52, 0.97), FVector(1.34, 0.84, 1.68)),
	});
}

void AKraterNest::BeginPlay()
{
	Super::BeginPlay();
	Furnace = Cast<AKraterFurnace>(UGameplayStatics::GetActorOfClass(this, AKraterFurnace::StaticClass()));
	const auto Glass = [this](const FColor& Colour, float Strength)
	{
		UMaterialInstanceDynamic* Paint = CastChecked<UMaterialInstanceDynamic>(UKraterShapes::Paint(this, Colour, Strength, 0.4f));
		Paint->SetVectorParameterValue(TEXT("BaseColorFactor"), FLinearColor(Colour) * 0.05f); // dark, or the sun lights it
		return Paint;
	};
	UMaterialInterface* Eye = Glass(FColor::FromHex("ffe2b8"), 9);
	for (int32 N = 0; N < FKraterNestWork::Most; N++)
	{
		FKraterDroneModel& Model = Models[N];
		Model.Pad = Glass(DroneGlow, 0);
		Model.Thrust = Glass(DroneGlow, 0.3f);
		Deck->SetMaterial(N + 1, Model.Pad); // the materials of a model after its first are for the game to colour
		Model.Hull->SetMaterial(1, Model.Thrust);
		Model.Hull->SetMaterial(2, Eye);
		Model.Light = UMaterialInstanceDynamic::Create(BeamPaint, this);
		Model.Light->SetScalarParameterValue(TEXT("Long"), 1);
		Model.Light->SetScalarParameterValue(TEXT("Soft"), 2.2f);
		Model.Light->SetScalarParameterValue(TEXT("Dim"), 0.3f);
		Model.Light->SetScalarParameterValue(TEXT("Waves"), 3);
		Model.Light->SetScalarParameterValue(TEXT("Speed"), -1.8f);
		Model.Beam->SetMaterial(0, Model.Light);
	}
	Beacon = Glass(FColor::FromHex("ffb347"), 0);
	Deck->SetMaterial(FKraterNestWork::Most + 1, Beacon);
}

AKraterGameState& AKraterNest::Crew() const
{
	return *GetWorld()->GetGameStateChecked<AKraterGameState>();
}

FKraterDronePower AKraterNest::GetPower() const
{
	return FKraterDronePower::At(Crew().Upgrades.Level[EKraterUpgrade::Nest], *GetDefault<UKraterTuning>());
}

int32 AKraterNest::GetAway() const
{
	int32 Count = 0;
	for (const FKraterDrone& Drone : Work.Drones)
	{
		Count += Drone.State != FKraterDrone::Rests;
	}
	return Count;
}

bool AKraterNest::IsInReach(const FVector& Place) const
{
	const FVector Away = Place - GetActorLocation();
	return Away.Size2D() < NestReach && FMath::Abs(Away.Z - 90) < 200;
}

bool AKraterNest::SeesTo(const AKraterGameState& Crew, const AKraterBore& Bore)
{
	return !Crew.Hoists.ContainsByPredicate([&Bore](const AKraterHoist* Hoist) { return Hoist->Covers(Bore.GetActorLocation()); });
}

bool AKraterNest::IsRoofed(const AKraterGameState& Crew, const AKraterBore& Bore, const FKraterField& Field)
{
	return SeesTo(Crew, Bore) && !FKraterNestWork::IsOpen(Field, Bore.GetStand().Foot);
}

FKraterNestWork::FPlaces AKraterNest::GetPlaces() const
{
	FKraterNestWork::FPlaces Places;
	for (int32 N = 0; N < FKraterNestWork::Most; N++)
	{
		Places.Pads[N] = GetActorTransform().TransformPosition(NestPads[N]) / 100;
		Places.Fire[N] = (Furnace ? Furnace->GetActorLocation() / 100 : FVector::ZeroVector) + FKraterNestWork::GetFire(Work.Slot, N);
	}
	return Places;
}

TArray<FKraterDroneSource> AKraterNest::FindSources() const
{
	AKraterGameState& All = Crew();
	TArray<FKraterDroneSource> Sources;
	const auto Add = [&](const AActor& Machine, const FVector& Hover, const FVector& Mark, FKraterLoad& Load, double Cap, bool bStopped)
	{
		const int32 Id = Machine.GetUniqueID();
		const bool bTaken = All.Nests.ContainsByPredicate([Id](const AKraterNest* Nest) { return Algo::AnyOf(Nest->Work.Drones, [Id](const FKraterDrone& Drone) { return Drone.IsBusyAt(Id); }); });
		Sources.Add({ Id, Hover, Mark, &Load, Cap, bStopped, bTaken });
	};
	FKraterLoad None;
	for (const AKraterRig* Rig : All.GetMovable())
	{
		if (Rig->IsCalled())
		{
			const FVector High(0, 0, FKraterNestWork::Height), Foot = Rig->GetStand().Foot;
			Add(*Rig, Foot + High, Foot, None, 1, true);
			Sources.Last().Load = nullptr;
			Sources.Last().Goal = Rig->GetGoal().Foot + High;
		}
	}
	for (AKraterBore* Bore : All.Bores)
	{
		if (!Bore->IsCalled() && SeesTo(All, *Bore) && FKraterNestWork::IsOpen(Ground->GetField(), Bore->GetStand().Foot))
		{
			const FVector Foot = Bore->GetStand().Foot, Hatch = Bore->GetHatch() / 100, Side = (Hatch - Foot).GetSafeNormal2D();
			Add(*Bore, Foot + Side * HatchSide + FVector(0, 0, FKraterNestWork::Height), Hatch + Side * HatchOut, Bore->GetLoad(), Bore->GetCap(), Bore->GetWork().State != FKraterBoreWork::Cuts);
		}
	}
	const auto AddHopper = [&](const AActor& Machine, double Along, FKraterLoad& Load, double Cap)
	{
		if (!All.Belt.Serves(Along))
		{
			FVector2D Inward;
			const FVector2D Place = KraterRing::At(Along, Inward);
			Add(Machine, FVector(Place - Inward * HopperOut, HopperHigh), FVector(Place, HopperBrim), Load, Cap, false);
		}
	};
	for (AKraterHoist* Hoist : All.Hoists)
	{
		AddHopper(*Hoist, Hoist->GetSpot().Along, Hoist->GetHopper(), Hoist->GetHopperCap());
	}
	for (AKraterMole* Mole : All.Moles)
	{
		AddHopper(*Mole, Mole->GetSpot().Along, Mole->GetHopper(), Mole->GetHopperCap());
	}
	for (AKraterCatcher* Catcher : All.Catchers)
	{
		Add(*Catcher, Catcher->GetHover(), Catcher->GetBin(), *Catcher->GetStore(), Catcher->GetPower().Cap, Catcher->GetWork().State == FKraterCatcherWork::Full);
	}
	return Sources;
}

void AKraterNest::Place(const FKraterStand& NewStand)
{
	Super::Place(NewStand);
	SetActorRotation(FRotator(0, NewStand.Face - 90, 0)); // its front looks along Y
	for (int32 N = 0; N < FKraterNestWork::Most; N++)
	{
		Models[N].Place = GetActorTransform().TransformPosition(NestPads[N]);
		Models[N].Face = GetActorRotation().Yaw;
		Models[N].Still = FKraterDroneModel::Moves;
	}
}

void AKraterNest::Start(const FKraterStand& NewStand)
{
	TSet<int32> Taken;
	for (const AKraterNest* Other : Crew().Nests)
	{
		if (Other != this)
		{
			Taken.Add(Other->Work.Slot);
		}
	}
	for (Work.Slot = 0; Taken.Contains(Work.Slot); Work.Slot++) {}
	Super::Start(NewStand);
	Work.Start(GetPlaces());
	Known = Work;
}

void AKraterNest::Preview(const FKraterStand& NewStand, bool bCanStand)
{
	Place(NewStand);
	for (int32 N = 0; N < FKraterNestWork::Most; N++)
	{
		Models[N].Hull->SetVisibility(N < GetPower().Count);
	}
	Sketch.Show(this, bCanStand, Ground->GetField(), Stand.Foot, 0);
}

void AKraterNest::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Seconds = FMath::Clamp(DeltaSeconds, 0.001f, 0.1f);
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	Wind(DeltaSeconds);
	if (!IsTold())
	{
		Rescue();
	}
	if (!IsTold() && Work.IsDue(GetClock(), Tune))
	{
		TArray<FKraterDroneSource> Sources = FindSources();
		Work.Run(GetClock(), GetPower(), GetPlaces(), Sources, [this](const FKraterLoad& Load) { if (Furnace) { Furnace->Burn(Load); } }, Tune);
		Haul();
	}
	const double Clock = GetClock();
	for (int32 N = 0; N < FKraterNestWork::Most; N++)
	{
		Show(N, Clock, Seconds);
	}
	Known = Work;
	if (const bool bLit = GetAway() > 0 && FMath::Fmod(Clock, 1.6) < 0.25; bLit != bBeacon)
	{
		bBeacon = bLit;
		Beacon->SetScalarParameterValue(TEXT("EmissiveStrength"), bLit ? 12.f : 0.3f);
	}
}

void AKraterNest::Halt(bool bOn)
{
	Super::Halt(bOn);
	for (FKraterDroneModel& Model : Models)
	{
		Model.Beam->SetHiddenInGame(bOn);
		Model.Still = FKraterDroneModel::Moves;
		Model.Speed = FVector::ZeroVector;
	}
}

void AKraterNest::Idle(float DeltaSeconds)
{
	Super::Idle(DeltaSeconds);
	const float Seconds = FMath::Clamp(DeltaSeconds, 0.001f, 0.1f);
	for (int32 N = 0; N < FKraterNestWork::Most; N++)
	{
		const FKraterDrone& Drone = Work.Drones[N];
		FKraterDroneModel& Model = Models[N];
		if (Drone.State == FKraterDrone::Rests || !Model.bAny)
		{
			continue;
		}
		AKraterRig* Rig = Drone.Holds() && Drone.State != FKraterDrone::Lifts ? Cast<AKraterRig>(Drone.Cargo) : nullptr;
		const FVector Here = Ground->ToField(Model.Place);
		const double Floor = (Ground->GetField().TopAt(Here.X, Here.Y, Here.Z) + (Rig ? FKraterNestWork::Height : 0.35)) * 100, Falls = FMath::Min(Model.Speed.Z, 0.0) + FKraterSpray::Falls * Seconds;
		const double Was = Model.Place.Z;
		Model.Place.Z = FMath::Min(Was, FMath::Max(Floor, Was + Falls * Seconds));
		Model.Speed = FVector(0, 0, Model.Place.Z > Floor ? Falls : 0);
		Model.Behind += FVector(0, 0, Model.Place.Z - Was); // it climbs back softly
		Model.Hull->SetWorldLocationAndRotation(Model.Place, FRotator(0, Model.Face, Model.Place.Z > Floor ? 0 : 9).Quaternion());
		if (Rig)
		{
			Rig->Hang(Model.Place + Model.Below, Model.Tilt);
		}
	}
}

void AKraterNest::Rescue()
{
	/** Seconds between two looks, and until a machine is looked at again that no place was found for, which takes long. And how far a machine comes down from anybody, in metres. */
	constexpr double Every = 2, InVain = 20, Aside = 3;
	if (GetClock() < NextRescue)
	{
		return;
	}
	NextRescue = GetClock() + Every;
	const FKraterField& Field = Ground->GetField();
	for (AKraterRig* Rig : Crew().GetMovable())
	{
		if (Rig->IsBroken() || Rig->IsCalled() || Rig->IsHeld() || GetClock() < Rig->NextSearch || !Rig->IsStuck() || !FKraterNestWork::IsOpen(Field, Rig->GetStand().Foot))
		{
			continue;
		}
		const FKraterSite Site = Crew().GetSite();
		const TOptional<FKraterStand> Found = FKraterSite::FindHighest(Field, Rig->GetStand().Foot, Rig->GetHardest(), [&](const FVector& Aim)
		{
			for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
			{
				const FVector Feet = Ground->ToField(It->GetActorLocation());
				if (FVector::Dist2D(Feet, Aim) < Aside)
				{
					return FKraterPlan{ {}, TEXT("Biraz geri çekil") };
				}
			}
			return Rig->PlanMove(Site, Aim, FVector(0, 0, 1000));
		});
		NextRescue = 0; // the next one at once, but not in the same frame
		if (Found)
		{
			Rig->Call(*Found);
			return;
		}
		const bool bFirst = Rig->NextSearch == 0;
		Rig->NextSearch = GetClock() + InVain;
		if (bFirst)
		{
			for (TActorIterator<AKraterDigger> It(GetWorld()); It; ++It)
			{
				It->ClientTell(FString::Printf(TEXT("%s durdu: dronlar kazabileceği boş bir yer bulamadı"), KraterMachineNames[Rig->GetKind()]), false);
			}
		}
		return;
	}
}

void AKraterNest::Haul()
{
	for (FKraterDrone& Drone : Work.Drones)
	{
		if (!Drone.Holds())
		{
			Drone.Cargo = nullptr;
			continue;
		}
		if (!Drone.Cargo)
		{
			const TArray<AKraterRig*> Rigs = Crew().GetMovable();
			AKraterRig* const* Found = Rigs.FindByPredicate([&Drone](const AKraterRig* Rig) { return int32(Rig->GetUniqueID()) == Drone.Source; });
			Drone.Cargo = Found ? *Found : nullptr;
		}
		if (AKraterRig* Rig = Cast<AKraterRig>(Drone.Cargo); Rig && Rig->IsCalled() && Drone.State != FKraterDrone::Lifts)
		{
			const FVector Foot = Rig->GetActorLocation();
			const FQuat Lean = Rig->GetActorQuat();
			Rig->Leave();
			Rig->Hang(Foot, Lean); // it is still where the drone has it
		}
	}
}

void AKraterNest::ShowCargo(int32 N, const FVector& Next, float DeltaSeconds)
{
	const FKraterDrone& Drone = Work.Drones[N];
	FKraterDroneModel& Model = Models[N];
	AKraterRig* Rig = Drone.Holds() ? Cast<AKraterRig>(Drone.Cargo) : nullptr;
	if (!Rig)
	{
		return;
	}
	if (Drone.State == FKraterDrone::Lifts)
	{
		Model.Below = Rig->GetActorLocation() - Next;
		Model.Tilt = Rig->GetActorQuat();
		return;
	}
	const FVector2D Lean = Rig->GetStand().Lean;
	const FQuat Sway(FVector::UpVector ^ -Model.Speed.GetSafeNormal2D(), FMath::DegreesToRadians(DroneLean * 0.4 * FMath::Min(1.0, Model.Speed.Size2D() / 600))); // it hangs back
	const FQuat Wish = Drone.State == FKraterDrone::Sets ? FRotator(Lean.X, 0, -Lean.Y).Quaternion() : Sway;
	Model.Below = FMath::VInterpTo(Model.Below, FVector(0, 0, -FKraterNestWork::Height * 100), DeltaSeconds, 3);
	Model.Tilt = FQuat::Slerp(Model.Tilt, Wish, FMath::Min(1.f, 3 * DeltaSeconds));
	Rig->Hang(Next + Model.Below, Model.Tilt);
}

void AKraterNest::Show(int32 N, double Clock, float DeltaSeconds)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterDronePower Power = GetPower();
	const FKraterDrone& Drone = Work.Drones[N];
	FKraterDroneModel& Model = Models[N];
	const bool bThere = N < Power.Count, bAway = Drone.State != FKraterDrone::Rests, bNew = Model.bAny && (Drone.State != Known.Drones[N].State || Drone.Began != Known.Drones[N].Began);
	const FKraterDroneModel::EStill Still = bAway ? FKraterDroneModel::Moves : bThere ? FKraterDroneModel::Stands : FKraterDroneModel::IsNone;
	if (Still != FKraterDroneModel::Moves && Still == Model.Still)
	{
		return;
	}
	Model.Hull->SetVisibility(bThere);
	Model.Pad->SetScalarParameterValue(TEXT("EmissiveStrength"), !bThere ? 0.f : bAway ? 3.f + 2.5f * FMath::Sin(Clock * 5) : 5.f);

	// Where it is
	const FVector At = Work.At(N, Clock, Tune) * 100;
	Model.Behind = IsTold() && bNew ? Model.Place - At : Model.Behind * FMath::Exp(-5 * DeltaSeconds); // a friend's game hears late of what it began
	Model.bAny = true;
	const FVector Next = At + Model.Behind;
	Model.Speed = FMath::VInterpTo(Model.Speed, (Next - Model.Place) / DeltaSeconds, DeltaSeconds, 5);
	Model.Place = Next;
	const double Quick = FMath::Min(1.0, Model.Speed.Size2D() / (Power.Speed * 100));
	const double Home = GetActorRotation().Yaw, Wish = !bAway ? Home : Quick > 0.12 ? Model.Speed.Rotation().Yaw - 90 : Model.Face;
	Model.Face += FMath::Clamp(FMath::FindDeltaAngleDegrees(Model.Face, Wish) * FMath::Min(1.f, 4 * DeltaSeconds), -200 * DeltaSeconds, 200 * DeltaSeconds);
	const double Aloft = bAway ? FMath::Min(1.0, FVector::Dist(Next, GetActorTransform().TransformPosition(NestPads[N])) / 120) : 0;
	const FVector Bob(0, 0, 5 * Aloft * FMath::Sin(Clock * 2.1 + N * 2));
	const FQuat Lean(FVector::UpVector ^ Model.Speed.GetSafeNormal2D(), FMath::DegreesToRadians(DroneLean * Quick));
	Model.Hull->SetWorldLocationAndRotation(Next + Bob, Lean * FRotator(0, Model.Face, 0).Quaternion());

	ShowCargo(N, Next, DeltaSeconds);

	// Its load, and how that comes and goes
	const float Load = FMath::Clamp(float(Drone.Load.Kg / Power.Cap), 0.f, 1.f);
	Model.Full = FMath::FInterpConstantTo(Model.Full, Load, DeltaSeconds, 1 / Tune.DroneHold);
	Model.Clod->SetVisibility(bThere && Model.Full > 0.01f);
	Model.Clod->SetRelativeScale3D(FVector(0.62f * FMath::Pow(FMath::Max(Model.Full, 0.01f), 1.f / 3)));
	const bool bTakes = Drone.State == FKraterDrone::Takes, bPours = Drone.State == FKraterDrone::Pours;
	if (bNew && bPours && IsTold() && Furnace)
	{
		Furnace->Burn(Known.Drones[N].Load); // the host's has paid for it
	}
	if (bNew && (bTakes || bPours))
	{
		Model.Speaker->Play(bTakes ? EKraterSound::DroneDraw : EKraterSound::DroneDrop);
	}
	const bool bHauls = Drone.Holds() && Drone.Cargo;
	if (bNew && bHauls && Drone.State != FKraterDrone::Hauls)
	{
		const bool bSets = Drone.State == FKraterDrone::Sets;
		Model.Speaker->Play(bSets ? EKraterSound::Build : EKraterSound::DroneDraw, 1, bSets ? 0.8f : 0.75f);
		for (int32 Turn = 0; bSets && Turn < 360; Turn += 60)
		{
			const FVector Way = FRotator(0, Turn, 0).Vector(), Spot = Next - FVector(0, 0, FKraterNestWork::Height * 100) + Way * 95;
			Ground->GetDust()->Spray.Burst(Spot, FVector::UpVector, Ground->GetColour(Ground->ToField(Spot) - FVector(0, 0, 0.3)), 0.5f);
		}
	}
	const FVector Claws = Next + ClodPlace, Mark = bHauls ? Drone.Cargo->GetActorLocation() : Drone.Mark * 100;
	const double Held = Clock - Drone.Began;
	const double In = Drone.State == FKraterDrone::Lifts ? Held / 0.8 : 1, Away = Drone.State == FKraterDrone::Sets ? (Tune.DroneHold - Held) / 0.8 : 1;
	const float Shines = bTakes ? FMath::Clamp(FMath::Min(Held / 0.25, (Tune.DroneHold - Held) / 0.35), 0.0, 1.0) : bHauls ? FMath::Clamp(FMath::Min(In, Away), 0.0, 1.0) : 0;
	const double Wide = bHauls ? HaulWide * (0.4 + 0.6 * Shines) : BeamWide;
	Model.Beam->SetVisibility(Shines > 0);
	if (Shines > 0)
	{
		const FVector Down = Mark - Next;
		Model.Beam->SetStaticMesh(bHauls ? Cone.Get() : UKraterShapes::GetForm(FKraterShape::Cylinder));
		Model.Beam->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(bHauls ? -Down : Down).ToQuat(), Next + Down / 2, FVector(Wide, Wide, Down.Size() / 100)));
		Model.Light->SetVectorParameterValue(TEXT("Colour"), FLinearColor(DroneGlow) * 0.22f * Shines * (bHauls ? HaulBright : 1));
	}
	Model.UntilLump -= DeltaSeconds;
	if (Model.UntilLump <= 0 && ((bTakes && Held < Tune.DroneHold - UKraterLumps::Flight) || (bPours && Model.Full > 0.05f)))
	{
		const FVector Some = FMath::VRand() * 28;
		bTakes ? Ground->GetLumps()->Throw(Mark + Some * FVector(1, 1, 0.2), Claws, 0, 0) : Ground->GetLumps()->Throw(Claws + Some * 0.6, Furnace ? Furnace->GetMouth() + Some * 0.6 : Claws, 0, 45);
		Model.UntilLump = 0.05f;
	}

	// Its lights and its hum. No two sound the same, or they would beat against each other
	Model.Going = FMath::FInterpTo(Model.Going, bThere && bAway ? 1.f : 0.f, DeltaSeconds, 3.f);
	Model.Thrust->SetScalarParameterValue(TEXT("EmissiveStrength"), 0.4f + Model.Going * (6 + 5 * FMath::Clamp(Model.Speed.Z / 400, -0.5, 1.0)));
	Model.Lamp->SetVisibility(Model.Going > 0.02f);
	Model.Speaker->Run(EKraterSound::DroneFly, Model.Going > 0.02f ? 0.55f * Model.Going : 0, 0.88f + 0.05f * ((Work.Slot * 2 + N) % 5) + 0.12f * float(Quick));
	Model.Lamp->SetIntensity(1.8f * Model.Going + 2.5f * Shines);
	const bool bAtRest = Model.Going < 0.01f && Model.Full < 0.01f && Model.Behind.IsNearlyZero(0.5) && Model.Speed.IsNearlyZero(1) && FMath::Abs(FMath::FindDeltaAngleDegrees(Model.Face, Home)) < 0.2;
	Model.Still = bAtRest ? Still : FKraterDroneModel::Moves;
}
