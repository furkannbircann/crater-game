#include "KraterRobot.h"
#include "KraterDance.h"
#include "KraterGiantHand.h"
#include "Krater.h"
#include "KraterTuning.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ReferenceSkeleton.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FVector Nozzle(-25.9, 9.8, -46.5); // from the chest
}

const FVector UKraterRobot::Lens(26.5, 0, 26); // in front of the glass: behind it the light goes out now and then, in the shadow of its own lamp

UKraterRobot::UKraterRobot()
{
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Fire(TEXT("/Game/Krater/Effects/M_Fire.M_Fire"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Dim(TEXT("/Game/Krater/Effects/M_LampGlass.M_LampGlass"));
	Sheet = Plane.Object;
	FirePaint = Fire.Object;
	GlassPaint = Dim.Object;
}

USkeletalMesh* UKraterRobot::FindDesign(int32 Design)
{
	const TArray<TSoftObjectPtr<USkeletalMesh>>& All = GetDefault<UKraterTuning>()->RobotDesigns;
	return All.IsEmpty() ? nullptr : All[All.IsValidIndex(Design) ? Design : 0].LoadSynchronous();
}

void UKraterRobot::Wear(int32 Design)
{
	if (!Holder)
	{
		Holder = NewObject<USceneComponent>(GetOwner());
		Holder->SetupAttachment(this);
		Holder->RegisterComponent();
	}
	USkeletalMesh* Model = FindDesign(Design);
	bReady = Model && FKraterBones::Read(Model->GetRefSkeleton(), Rest);
	if (!bReady)
	{
		UE_LOG(LogKrater, Error, TEXT("Robot design %d cannot be worn: %s"), Design, Model ? TEXT("a bone is missing") : TEXT("there is no model"));
		return;
	}
	EmptyOverrideMaterials();
	SetSkinnedAssetAndUpdate(Model);
	GlassSlot = GetMaterialSlotNames().IndexOfByPredicate([](const FName& Slot) { return Slot.ToString().EndsWith(TEXT("Lamp")); });
	Glass = UMaterialInstanceDynamic::Create(GlassPaint, this);
	const FReferenceSkeleton& Bones = Model->GetRefSkeleton();
	for (int32 N = 0; N < EKraterBone::Count; N++)
	{
		Index[N] = Bones.FindBoneIndex(KraterBoneNames[N]);
		Above[N] = INDEX_NONE;
		for (int32 Other = 0; Other < N; Other++)
		{
			Above[N] = Index[Other] == Bones.GetParentIndex(Index[N]) ? Other : Above[N];
		}
	}
	if (Flames.IsEmpty())
	{
		AddFlames();
	}
	SetComponentTickEnabled(true);
}

void UKraterRobot::AddFlames()
{
	for (int32 N = 0; N < 2; N++)
	{
		UStaticMeshComponent* Flame = NewObject<UStaticMeshComponent>(GetOwner());
		Flame->SetupAttachment(this, KraterBoneNames[EKraterBone::Chest]);
		Flame->SetStaticMesh(Sheet);
		Flame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Flame->SetCastShadow(false);
		Flame->SetVisibility(false);
		Flame->RegisterComponent();
		Flame->SetMaterial(0, FirePaint);
		Fires.Add(Flame->CreateDynamicMaterialInstance(0));
		Fires.Last()->SetScalarParameterValue(TEXT("Seed"), 2.7f + N * 3.3f);
		Fires.Last()->SetScalarParameterValue(TEXT("Speed"), 2.2f);
		Flames.Add(Flame);
	}
}

void UKraterRobot::RollOut()
{
	const FVector Here = GetComponentLocation(), Up = (Here - *Middle).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	Rolled = FQuat::FindBetweenNormals(bRolled ? Rolled.GetUpVector() : FVector::UpVector, Up) * (bRolled ? Rolled : FQuat::Identity);
	const FVector Gone = Rolled.UnrotateVector(bRolled ? Here - WasAt : FVector::ZeroVector);
	OnFlat = FVector(OnFlat.X + Gone.X, OnFlat.Y + Gone.Y, FVector::Dist(Here, *Middle));
	WasAt = Here;
	bRolled = true;
	Motion.Place = OnFlat;
	Motion.Yaw = (Rolled.Inverse() * GetComponentQuat()).Rotator().Yaw;
	Motion.Velocity = Rolled.UnrotateVector(Motion.Velocity);
}

void UKraterRobot::PoseDance()
{
	using namespace EKraterBone;
	// Ice King Take 001, 30 Hz. Positions in cm, directions scaled by 120. Palm X/Y at 15..18, hip height at 19, then 15 joint directions per hand.
	static constexpr int8 Frames[][150] = {
#include "KraterDanceFrames.inl"
	};
	static_assert(UE_ARRAY_COUNT(Frames) == 165);
	// Blend the last captured pose back to the first over four frames.
	constexpr int32 Last = UE_ARRAY_COUNT(Frames) - 1;
	const double At = FMath::Fmod(DanceTime * 30, double(Last + 4));
	const int32 A = FMath::Min(int32(At), Last), B = A == Last ? 0 : A + 1;
	const double Alpha = A == Last ? (At - A) / 4 : At - A;
	auto Read = [&](int32 I)
	{
		if (DanceStyle)
		{
			const double Phase = DanceTime * UE_DOUBLE_PI * (1 + DanceStyle * .045);
			const double Swing = FMath::Sin(Phase);
			const auto Step = KraterDance::Step(DanceStyle, I % 2, DanceTime);
			if (I == 0) { return FVector(7*Swing, DanceStyle == 4 ? 18*FMath::Max(0., Swing) : 0., 0); }
			if (I <= 3) { return FVector(.24*Swing, 1, 0); }
			if (I <= 5) { return Step.Arm; }
			if (I <= 7) { return Step.Wrist; }
			if (I <= 11) { return Step.Ankle; }
			if (I <= 13) { return FVector::ForwardVector; }
			return FVector(.12, -.18*Swing, 1);
		}
		const auto V = [I](int32 K) { const int8* P = Frames[K] + 3 * I; return FVector(P[0], P[1], P[2]); };
		return FMath::Lerp(V(A), V(B), Alpha);
	};
	FKraterBones Pose = Rest;
	auto Hang = [&](int32 Child, int32 Parent, const FQuat& Q)
	{
		Pose.Bone[Child] = FTransform(Q, Pose.Bone[Parent].TransformPosition(Rest.Bone[Child].GetLocation() - Rest.Bone[Parent].GetLocation()));
	};
	auto Aim = [&](int32 Bone, int32 End, int32 I)
	{
		return FQuat::FindBetweenNormals((Rest.Bone[End].GetLocation() - Rest.Bone[Bone].GetLocation()).GetSafeNormal(), Read(I).GetSafeNormal(1.e-6, FVector::DownVector));
	};
	const FQuat Hips = FRotationMatrix::MakeFromZY(FVector::UpVector, Read(1)).ToQuat();
	const FQuat Torso = FRotationMatrix::MakeFromZY(Read(14), Read(2)).ToQuat();
	Pose.Bone[Pelvis].SetRotation(Hips);
	Hang(Waist, Pelvis, FQuat::Slerp(Hips, Torso, 0.5));
	Hang(Chest, Waist, Torso);
	Hang(Neck, Chest, Torso);
	Hang(Head, Neck, FQuat::Slerp(Torso, FRotationMatrix::MakeFromYZ(Read(3), FVector::UpVector).ToQuat(), 0.65));
	double Drop = DanceStyle ? 3 : 3 + (84 - Read(19).X) * .75;
	for (int32 N = 0; N < 2; ++N)
	{
		Hang(Thigh+N, Pelvis, Hips);
		const FVector Hip = Pose.Bone[Thigh+N].GetLocation();
		const double Length = FVector::Dist(Rest.Bone[Thigh+N].GetLocation(), Rest.Bone[Shin+N].GetLocation())
			+ FVector::Dist(Rest.Bone[Shin+N].GetLocation(), Rest.Bone[Foot+N].GetLocation()) - 0.5;
		const FVector Target = Read(10+N) + FVector(0,0,Rest.Bone[Foot+N].GetLocation().Z);
		Drop = FMath::Max(Drop, Hip.Z - Target.Z - FMath::Sqrt(FMath::Max(0., Length*Length - (Target-Hip).SizeSquared2D())));
	}
	for (int32 N = 0; N < 2; ++N)
	{
		Hang(Collar+N, Chest, Torso);
		Hang(UpperArm+N, Collar+N, Aim(UpperArm+N, Forearm+N, 4+N));
		Hang(Forearm+N, UpperArm+N, Aim(Forearm+N, Hand+N, 6+N));
		const FQuat Wrist = DanceStyle ? Pose.Bone[Forearm+N].GetRotation()
			: FRotationMatrix::MakeFromXY(Read(15+2*N), Read(16+2*N)).ToQuat() * Rest.Bone[Grip+N].GetRotation().Inverse();
		Hang(Hand+N, Forearm+N, Wrist);
		Hang(Grip+N, Hand+N, Pose.Bone[Hand+N].GetRotation() * Rest.Bone[Grip+N].GetRotation());
		// Solve both links against the floor instead of rotating the ankle from a noisy toe estimate.
		const FVector Hip = Pose.Bone[Thigh+N].GetLocation();
		const FVector Upper = Rest.Bone[Shin+N].GetLocation() - Rest.Bone[Thigh+N].GetLocation();
		const FVector Lower = Rest.Bone[Foot+N].GetLocation() - Rest.Bone[Shin+N].GetLocation();
		const FVector Target = Read(10+N) + FVector(0,0,Rest.Bone[Foot+N].GetLocation().Z + Drop);
		const FVector Axis = (Target-Hip).GetSafeNormal();
		const double D = FMath::Max(1., (Target-Hip).Size());
		const double Along = (D*D + Upper.SizeSquared() - Lower.SizeSquared()) / (2*D);
		const FVector Bend = FVector::VectorPlaneProject(FVector(1,N ? .15 : -.15,0),Axis).GetSafeNormal();
		const FVector Knee = Hip + Axis*Along + Bend*FMath::Sqrt(FMath::Max(0., Upper.SizeSquared()-Along*Along));
		Pose.Bone[Thigh+N].SetRotation(FQuat::FindBetweenVectors(Upper,Knee-Hip));
		Pose.Bone[Shin+N] = FTransform(FQuat::FindBetweenVectors(Lower,Target-Knee),Knee);
		const double Yaw = FMath::Clamp(Read(12+N).Rotation().Yaw * .45, -15., 15.) + (N ? 6 : -6);
		Pose.Bone[Foot+N] = FTransform(FRotator(0,Yaw,0),Target);
	}
	const double Floor = FMath::Min(Pose.Bone[Foot].GetLocation().Z, Pose.Bone[Foot+1].GetLocation().Z);
	const FVector Offset(Read(0).Z, Read(0).X, Rest.Bone[Foot].GetLocation().Z - Floor + Read(0).Y);
	const float Weight = FMath::SmoothStep(0., .12, DanceTime);
	for (int32 I = Pelvis; I < Count; ++I)
	{
		Pose.Bone[I].AddToTranslation(Offset);
		Shape.Bone[I].BlendWith(Pose.Bone[I], Weight);
	}
	if (DanceStyle) { return; }
	for (int32 N = 0; N < 2; ++N)
	{
		if (Without == Hand + N) { continue; }
		auto& Palm = DanceHands[N];
		if (!Palm)
		{
			Palm = NewObject<UKraterGiantHand>(GetOwner());
			Palm->SetupAttachment(this);
			Palm->RegisterComponent();
		}
		const FTransform& GripPose = Shape.Bone[Grip+N];
		// The articulated mesh is a left hand, with Y pointing toward the thumb.
		const double Mirror = N ? -1. : 1.;
		const FQuat Turn = FRotationMatrix::MakeFromXY(GripPose.GetUnitAxis(EAxis::X), -Mirror * GripPose.GetUnitAxis(EAxis::Y)).ToQuat();
		Palm->SetRelativeTransform(FTransform(Turn, Shape.Bone[Hand+N].GetLocation(), FVector(1, Mirror, 1)));
		FVector Ways[UKraterGiantHand::Fingers * UKraterGiantHand::Joints];
		for (int32 J = 0; J < UE_ARRAY_COUNT(Ways); ++J) { Ways[J] = Read(20 + N * 15 + J); }
		Palm->SetOpen(0, Ways);
	}
}

void UKraterRobot::TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Function)
{
	Super::TickComponent(DeltaSeconds, Kind, Function);
	if (!bReady)
	{
		return;
	}
	if (GlassSlot != INDEX_NONE && Lamp >= 0) // less than nothing: its owner paints it
	{
		Glass->SetScalarParameterValue(TEXT("Glow"), Lamp);
		SetMaterial(GlassSlot, Lamp < 1 ? Glass.Get() : nullptr); // at its brightest it is the design's own
	}
	Motion.Place = bInside ? GetRelativeLocation() / GetRelativeScale3D().Z : GetComponentLocation();
	Motion.Yaw = bInside ? GetRelativeRotation().Yaw : GetComponentRotation().Yaw;
	bRolled = bRolled && Middle;
	if (Middle)
	{
		RollOut();
		Gait.Step(Motion, Rest, [this](const FVector& At) { return Height(*Middle + (WasAt + Rolled.RotateVector(FVector(At.X - OnFlat.X, At.Y - OnFlat.Y, 0)) - *Middle).GetSafeNormal() * At.Z); }, DeltaSeconds);
	}
	else
	{
		Gait.Step(Motion, Rest, Height, DeltaSeconds);
	}
	const FTransform Hangs = Gait.GetHolder(Motion);
	Holder->SetRelativeTransform(Hangs);
	for (int32 N = 0; N < 2; N++)
	{
		Motion.Handles[N] = Handles[N] * Hangs;
	}
	Shape = Gait.GetShape(Motion, Rest);
	const bool bDancing = DanceTime >= 0;
	if (bDancing) { PoseDance(); }
	for (int32 N = 0; N < 2; ++N)
	{
		if (DanceHands[N]) { DanceHands[N]->SetVisibility(bDancing && !DanceStyle && Without != EKraterBone::Hand + N, true); }
	}
	for (int32 N = 0; N < EKraterBone::Count; N++)
	{
		BoneSpaceTransforms[Index[N]] = Above[N] == INDEX_NONE ? Shape.Bone[N] : Shape.Bone[N].GetRelativeTransform(Shape.Bone[Above[N]]);
		if (N == Without || (bDancing && !DanceStyle && (N == EKraterBone::Hand || N == EKraterBone::Hand + 1)))
		{
			BoneSpaceTransforms[Index[N]].SetScale3D(FVector(UE_KINDA_SMALL_NUMBER));
		}
	}
	RefreshBoneTransforms();

	// The sheets have fire on their front alone, so they turn it to the eye. Seen from below they lean, or they would be on their edge there
	const FVector Seen = GetSocketTransform(KraterBoneNames[EKraterBone::Chest]).InverseTransformPosition(Eye);
	for (int32 N = 0; N < Flames.Num(); N++)
	{
		const float Long = 55 * Jet * (1 + 0.12f * FMath::Sin(GetWorld()->GetTimeSeconds() * (31 + 5 * N)));
		const FVector From = Nozzle * FVector(1, N ? 1 : -1, 1), Sight = (Seen - From).GetSafeNormal();
		const FMatrix Turn = FRotationMatrix::MakeFromZY(Sight.GetSafeNormal2D() + Sight * 0.6, FVector::DownVector);
		Flames[N]->SetVisibility(Jet > 0.05f);
		Flames[N]->SetRelativeLocationAndRotation(From + Turn.GetUnitAxis(EAxis::Y) * Long / 2, Turn.Rotator());
		Flames[N]->SetRelativeScale3D(FVector(0.16, Long / 100, 1));
		Fires[N]->SetScalarParameterValue(TEXT("Tall"), 1.4f);
		Fires[N]->SetScalarParameterValue(TEXT("Bright"), 2.5f * Jet);
	}
}
