#include "KraterSwarm.h"
#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "KraterGround.h"
#include "KraterSpeaker.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	enum ESwarmPart { Shell, Legs, LeftArm, LeftHand, RightArm, RightHand, Sand };
}

AKraterSwarm::AKraterSwarm()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	for (const TCHAR* Name : { TEXT("Body"), TEXT("Legs"), TEXT("ArmL"), TEXT("HandL"), TEXT("ArmR"), TEXT("HandR"), TEXT("Ball") })
	{
		const FString Path = Parts.Num() == Sand ? FString(TEXT("/Engine/BasicShapes/Sphere.Sphere"))
			: FString::Printf(TEXT("/Game/Krater/Swarm/SM_Swarm%s.SM_Swarm%s"), Name, Name);
		ConstructorHelpers::FObjectFinder<UStaticMesh> Model(*Path);
		UInstancedStaticMeshComponent* Part = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetStaticMesh(Model.Object);
		const FString Surface = FString::Printf(TEXT("/Game/Krater/Swarm/M_Bug%s.M_Bug%s"),Name,Name);
		ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(*Surface);
		Part->SetMaterial(0, Paint.Object);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCanEverAffectNavigation(false);
		Parts.Add(Part);
	}
	for (int32 I = 0; I < FKraterSwarmWork::Count; ++I)
	{
		UKraterSpeaker* Voice = CreateDefaultSubobject<UKraterSpeaker>(*FString::Printf(TEXT("Bug%d"),I));
		Voice->SetupAttachment(RootComponent);
		Voice->SetReach(6, 65);
		Voices.Add(Voice);
	}
}

void AKraterSwarm::BeginPlay()
{
	Super::BeginPlay();
	Ground = AKraterGround::InCamp(*this);
	Furnace = Cast<AKraterFurnace>(UGameplayStatics::GetActorOfClass(this, AKraterFurnace::StaticClass()));
}

void AKraterSwarm::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AKraterGameState* Crew = GetWorld()->GetGameState<AKraterGameState>();
	if (!Crew || !Ground || !Ground->GetField().IsMade() || !Furnace)
	{
		return;
	}
	FKraterSwarmWork& Team = Crew->Swarm;
	const double Age = Crew->GetServerWorldTimeSeconds() - Team.Started;
	const int32 Count = Team.Feet.Num();
	if (Count < 10 || Count > Team.Count || Age < 0)
	{
		return;
	}
	if (Age > 12 && (Team.Filled == Team.Scored || !Crew->HasAuthority()) && Team.Dug == (1 << Count) - 1)
	{
		if (Parts[Shell]->GetInstanceCount())
		{
			for (auto& Part : Parts) { Part->ClearInstances(); }
		}
		return;
	}
	if (RoundStart != Team.Started || Parts[Shell]->GetInstanceCount() != Count)
	{
		RoundStart = Team.Started;
		Heard = Team.Scored;
		for (auto& Part : Parts)
		{
			Part->ClearInstances();
			for (int32 I = 0; I < Count; ++I)
			{
				Part->AddInstance(FTransform::Identity);
			}
		}
	}
	if (Crew->HasAuthority()) { Crew->SandBalls.SetNum(Count); }
	for (int32 I = 0; I < Count; ++I)
	{
		const int32 Bit = 1 << I;
		const double Arrival = Team.Release(I) + Team.Flight;
		if (Crew->HasAuthority() && !(Team.Dug & Bit) && Age >= 2.45 + .207 * I)
		{
			const FVector P = Team.Feet[I];
			const FVector Forward = (Team.Goal - P * 100).GetSafeNormal2D();
			const FKraterBite Cut = { P + Forward * .24 - FVector(0,0,.11), .49f, EKraterLayer::VoidGlass };
			Crew->SandBalls[I] = Ground->Dig(Cut).Load;
			Team.Dug |= Bit;
			if (Crew->SandBalls[I].Kg > 0) { Team.Filled |= Bit; }
			Crew->ForceNetUpdate();
		}
		if (Age >= Arrival && (Team.Filled & Bit))
		{
			if (Crew->HasAuthority() && !(Team.Scored & Bit))
			{
				Team.Scored |= Bit;
				Furnace->Burn(Crew->SandBalls[I]);
				Crew->SandBalls[I] = {};
				Crew->ForceNetUpdate();
			}
			if ((Team.Scored & Bit) && !(Heard & Bit))
			{
				Heard |= Bit;
				Voices[I]->SetWorldLocation(Team.Feet[I] * 100 + FVector(0,0,28));
				Voices[I]->Play(EKraterSound::SwarmCheer, .63f, .83f + .035f * ((I*5) % 7));
			}
		}
		Pose(Team, I, Age);
	}
	for (auto& Part : Parts) { Part->MarkRenderStateDirty(); }
}

void AKraterSwarm::Pose(const FKraterSwarmWork& Team, int32 I, double Age)
{
	const double Release = Team.Release(I), T = Age - Release, Hit = T - Team.Flight;
	const bool bFull = (Team.Filled & (1 << I)) != 0;
	const double Born = FMath::SmoothStep(.0, .35, Age - .035 * I);
	const double Size = Born * (1 - FMath::SmoothStep(1.12, 1.55, Hit));
	const FVector Spot = Team.Feet[I] * 100;
	const FVector Ahead = (Team.Goal - Spot).GetSafeNormal2D();
	const double Work = 1 - FMath::SmoothStep(-1.45,-.85,T);
	const double Toss = FMath::SmoothStep(-.42,0.,T) * (1 - FMath::SmoothStep(.04,.5,T));
	const double Dance = bFull && Hit > 0 && Hit < 1 ? FMath::Abs(FMath::Sin(Hit * UE_DOUBLE_PI * 3)) : 0;
	const double Beat = Age * 10.5 + I * 2.7;
	const double Facing = Ahead.Rotation().Yaw - 90 + Work * 19 * FMath::Sin(I * 7.);
	FVector Foot = Spot - Ahead * 16;
	const double Height = Ground->GetField().TopAt(Foot.X / 100, Foot.Y / 100, Spot.Z / 100 + .5) * 100;
	Foot.Z = Height + Dance * 8;
	const double Lift = FMath::Clamp(Height - Spot.Z, -80., 30.);
	const FTransform Base(FRotator(0,Facing,0), Foot, FVector(Size));
	const auto Set = [&](int32 Id, const FTransform& Transform)
	{
		Parts[Id]->UpdateInstanceTransform(I,Transform,true,false,true);
	};
	const FVector Hip(0,0,8);
	const FQuat Lean(FVector::XAxisVector, FMath::DegreesToRadians(-Work * (50 + 8*FMath::Sin(Beat)) + 16*Toss));
	const FTransform Body(Lean,Hip - Lean.RotateVector(Hip) - FVector(0,0,Work*3));
	Set(Legs,Base);
	Set(Shell,Body * Base);
	// Two links for each arm. Elbows point out while palms come together around the load.
	const FVector Held(0, 13 - Toss, 13 + 13*Toss);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double S = Side ? 1 : -1;
		const FVector Shoulder(S*5,1,19), Hinge(S*8.5,1.7,15.15+S*.33), Hand(S*7.2,6.1,11.14+S*.38);
		const FVector A = Body.TransformPosition(Shoulder);
		const FVector Scoop(S*5, 14 + 4*FMath::Cos(Beat)*S, 4 + 2.6*FMath::Sin(Beat)*S);
		const FVector Grip = Held + FVector(S*5.8,0,-1.5);
		const FVector Rest(S*(9 + Dance*3),6,11 + Dance*15);
		const FVector C = FMath::Lerp(FMath::Lerp(Grip,Rest,FMath::SmoothStep(.0,.42,T)),Scoop,Work);
		const FVector Out(S,-.5,0);
		const FVector Offset = (Out - Out.ProjectOnToNormal((C-A).GetSafeNormal())).GetSafeNormal();
		const FVector B = (A+C)*.5 + Offset * FMath::Sqrt(FMath::Max(2., 54. - (C-A).SizeSquared()*.25));
		const auto Bone = [&](int32 Id, FVector From, FVector To, FVector Start, FVector End)
		{
			const FQuat Turn = FQuat::FindBetweenNormals((To-From).GetSafeNormal(),(End-Start).GetSafeNormal());
			const double Scale = (End-Start).Size() / (To-From).Size();
			Set(Id,FTransform(Turn,Start-Turn.RotateVector(From)*Scale,FVector(Scale))*Base);
		};
		Bone(LeftArm + 2*Side, Shoulder,Hinge,A,B);
		Bone(LeftHand + 2*Side, Hinge,Hand,B,C);
	}
	const double Radius = bFull && Hit < 0 ? FMath::SmoothStep(-2.3,-.75,T) * (.135 + .085 * FMath::SmoothStep(.0,.25,T)) : 0;
	const FVector Start = Spot - Ahead * 4 + FVector(0,0,26 + Lift);
	const FVector Center = T < 0 ? Base.TransformPosition(FMath::Lerp(Held,FVector(0,14,5),Work))
		: Team.Fly(Start,FMath::Clamp(T / Team.Flight,0.,1.));
	Set(Sand,FTransform(FQuat::Identity,Center,FVector(Radius)));
}
