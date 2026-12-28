#include "KraterRobot.h"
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
	for (int32 N = 0; N < EKraterBone::Count; N++)
	{
		BoneSpaceTransforms[Index[N]] = Above[N] == INDEX_NONE ? Shape.Bone[N] : Shape.Bone[N].GetRelativeTransform(Shape.Bone[Above[N]]);
		if (N == Without)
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
