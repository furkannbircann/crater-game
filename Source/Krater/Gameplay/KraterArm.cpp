#include "KraterArm.h"
#include "KraterGait.h"
#include "KraterGiantHand.h"
#include "KraterRobot.h"
#include "Engine/SkeletalMesh.h"

namespace
{
	/** How small the rest of the robot is drawn, all of it within the wrist. */
	constexpr double Shrunk = 0.0005;
	/** Degrees that the hand hangs down from the arm, so that one looks over it at what it holds. */
	constexpr double HandHangs = 14;
}

UKraterArm::UKraterArm()
{
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
	SetVisibility(false);
	bUseAttachParentBound = false;
}

FTransform UKraterArm::GetWrist(const FVector& Tips, const FVector& Shoulder)
{
	FRotator Way = (Tips - Shoulder).Rotation();
	Way.Pitch = FMath::Clamp(Way.Pitch, -30.0, 10.0) - HandHangs;
	const FVector Fingers = Way.Vector(), Thumb = (FVector::UpVector ^ Fingers).GetSafeNormal(); // of a left hand with its back up
	const FQuat Turn = FRotationMatrix::MakeFromXY(Fingers, Thumb).ToQuat();
	return FTransform(Turn, Tips - Turn.RotateVector(UKraterGiantHand::Pinch));
}

void UKraterArm::Reach(int32 Design, const FVector& Tips, const FVector& Shoulder, double Open)
{
	if (Worn != Design)
	{
		Worn = Design;
		SetSkinnedAssetAndUpdate(UKraterRobot::FindDesign(Design));
	}
	if (!Hand)
	{
		Hand = NewObject<UKraterGiantHand>(GetOwner());
		Hand->SetupAttachment(this);
		Hand->RegisterComponent();
	}
	const USkeletalMesh* Model = Cast<USkeletalMesh>(GetSkinnedAsset());
	FKraterBones Rest;
	if (!Model || !FKraterBones::Read(Model->GetRefSkeleton(), Rest))
	{
		return;
	}
	const FTransform Wrist = GetWrist(Tips, Shoulder);
	SetWorldLocation(Wrist.GetLocation());
	Hand->SetRelativeRotation(Wrist.GetRotation());
	Hand->SetOpen(Open);

	// From here on in the arm's own space, whose middle is the wrist
	const FVector Back = (Shoulder - Wrist.GetLocation()).GetSafeNormal();
	const FVector Elbow = Rest.Bone[EKraterBone::Forearm].GetLocation(), Upper = Rest.Bone[EKraterBone::UpperArm].GetLocation(), Hangs = Rest.Bone[EKraterBone::Hand].GetLocation();
	const FVector Bends = Back * FVector::Dist(Elbow, Hangs);
	const FTransform Fore(FQuat::FindBetweenNormals((Hangs - Elbow).GetSafeNormal(), -Back), Bends), Over(FQuat::FindBetweenNormals((Elbow - Upper).GetSafeNormal(), -Back), Bends + Back * FVector::Dist(Upper, Elbow));
	const FReferenceSkeleton& Bones = Model->GetRefSkeleton();
	const int32 ForeAt = Bones.FindBoneIndex(KraterBoneNames[EKraterBone::Forearm]), OverAt = Bones.FindBoneIndex(KraterBoneNames[EKraterBone::UpperArm]);
	const FTransform Nowhere(FQuat::Identity, FVector::ZeroVector, FVector(Shrunk));
	const auto At = [&](int32 Bone) { return Bone == ForeAt ? Fore : Bone == OverAt ? Over : Nowhere; };
	for (int32 N = 0; N < BoneSpaceTransforms.Num(); N++)
	{
		const int32 Parent = Bones.GetParentIndex(N);
		BoneSpaceTransforms[N] = Parent == INDEX_NONE ? At(N) : At(N).GetRelativeTransform(At(Parent));
	}
	RefreshBoneTransforms();
	SetVisibility(true, true);
}

void UKraterArm::PutAway()
{
	if (IsVisible())
	{
		SetVisibility(false, true);
	}
}
