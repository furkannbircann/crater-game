#pragma once

#include "CoreMinimal.h"

struct FReferenceSkeleton;

/** The bones of a robot, as make_robot.py in tools/asset-pipeline gives them. A bone comes after the one it hangs on, and the right one of a pair after the left one. */
namespace EKraterBone
{
	enum Type : int32 { Root, Pelvis, Waist, Chest, Neck, Head, Collar, UpperArm = Collar + 2, Forearm = UpperArm + 2, Hand = Forearm + 2, Grip = Hand + 2, Thigh = Grip + 2, Shin = Thigh + 2, Foot = Shin + 2, Count = Foot + 2 };
}
inline const TCHAR* const KraterBoneNames[EKraterBone::Count] = { TEXT("root"), TEXT("pelvis"), TEXT("spine_02"), TEXT("spine_05"), TEXT("neck_01"), TEXT("head"), TEXT("clavicle_l"), TEXT("clavicle_r"),
	TEXT("upperarm_l"), TEXT("upperarm_r"), TEXT("lowerarm_l"), TEXT("lowerarm_r"), TEXT("hand_l"), TEXT("hand_r"), TEXT("grip_l"), TEXT("grip_r"),
	TEXT("thigh_l"), TEXT("thigh_r"), TEXT("calf_l"), TEXT("calf_r"), TEXT("foot_l"), TEXT("foot_r") };

/**
 * Where each bone of a robot is, in centimetres from the ground between its feet. It looks along X, and its right is Y.
 * At rest every bone but the grips has these same axes, so the turn of a bone is its turn from rest. A grip has X out of the palm and Y along the handle, from the index finger to the little one.
 */
struct FKraterBones
{
	FTransform Bone[EKraterBone::Count];

	/** A robot at rest, as its model has it. False when a bone is missing. */
	static bool Read(const FReferenceSkeleton& Model, FKraterBones& OutRest);
};

/** A joint with a motor: it turns towards its aim at its own pace, goes a little too far and settles. */
struct FKraterServo
{
	double At = 0, Speed = 0, Aim = 0;

	/** Pace is the most it turns in a second. A lower damping lets it swing longer. */
	void Go(double To, double Pace, float Hertz, float Damping, float Seconds);
	/** The same for a direction in degrees: it takes the shorter way round. */
	void Turn(double To, double Pace, float Hertz, float Damping, float Seconds) { Go(Aim + FMath::FindDeltaAngleDegrees(Aim, To), Pace, Hertz, Damping, Seconds); }
};

/** What a robot does, in the world's centimetres. */
struct FKraterMotion
{
	/** The ground between its feet. */
	FVector Place = FVector::ZeroVector;
	/** Where it looks, in degrees. */
	double Yaw = 0, Pitch = 0;
	FVector Velocity = FVector::ZeroVector;
	bool bFlies = false;
	/** Degrees that the head alone goes up over that. */
	double Raise = 0;
	/** Whether the hands hold something, and where its handles are for the left and the right one: as the grips, from the ground between the feet. */
	bool bHolds = false;
	/** Whole ways that its hands go in a second to what it holds, or back from there. */
	double Grabs = 3;
	FTransform Handles[2];
};

/**
 * How a robot moves: it lifts its knees, stamps its feet flat, and they stay where they stand. Its hips turn to where it goes, while the chest keeps to where it looks.
 * Plain rules without a model, so they can be tested and serve every design.
 * Implements docs/superpowers/specs/2026-12-25-coop-design.md, "Robot".
 */
struct FKraterGait
{
	struct FFoot
	{
		/** The ground under its ankle, how high it is over that, and the direction it points in. */
		FVector Place = FVector::ZeroVector;
		double High = 0, Yaw = 0;
		/** Degrees that its heel is raised over the toes. */
		double Heel = 0;
		/** Whether it is on its way to its next place, and how far it has come, from 0 to 1. */
		bool bUp = false;
		double Way = 1;

		/** Goes on to this far on its way to a place, over a peak. */
		void Swing(double NewWay, const FVector& To, double NewYaw, double Peak, TFunctionRef<double(const FVector&)> Height);
	};
	/** The left one first. */
	FFoot Feet[2];
	/** How often a foot has come down. */
	int32 Stamps = 0;

	/** The height of the ground at a place, near the height of that place. */
	using FHeight = TFunctionRef<double(const FVector&)>;

	/** Goes on by one frame. */
	void Step(const FKraterMotion& Now, const FKraterBones& Rest, FHeight Height, float Seconds);
	/** Where its bones are now. */
	FKraterBones GetShape(const FKraterMotion& Now, const FKraterBones& Rest) const;
	/** What it holds hangs from here: a place that keeps to the look like a player's eye does. */
	FTransform GetHolder(const FKraterMotion& Now) const;
	/** How far its body is down from where it is at rest, in centimetres. */
	double GetSink() const { return Crouch + Drop + Squash.At + Thud.At; }
	/** The direction its hips point in, in degrees. */
	double GetHips() const { return Hips.At; }

private:
	void Stand(const FKraterMotion& Now, double Wide, FHeight Height, float Seconds);
	void Walk(const FKraterMotion& Now, double Wide, FHeight Height, float Seconds);
	void Fly(const FKraterMotion& Now, double Wide, float Seconds);
	/** Where the hips are while the body is not down at all. */
	FTransform GetPelvis(const FKraterMotion& Now, const FKraterBones& Rest) const;
	/** A foot has come down. */
	void Stamp(int32 N, const FVector& Place, double Yaw);

	FKraterServo Hips, Shoulders, Twist, Gaze, Nod, Bend, Lean, Tilt;
	/** How far the body is down after a landing, and after a stamp. */
	FKraterServo Squash, Thud;
	double Crouch = 0, Drop = 0;
	/** Metres a second, evened out. */
	double Pace = 0;
	/** How far the left foot is in its round, from 0 when it comes down to 1. The right one is half a round behind. */
	double Phase = 0;
	double Airborne = 0, FallSpeed = 0;
	/** Seconds until another foot may go up while it stands. */
	double Pause = 0;
	/** From 0 with free hands to 1 with full ones. */
	double Held = 0;
	int32 LastStamp = 0;
	FVector LastPlace = FVector::ZeroVector;
	bool bStarted = false, bWalks = false, bBack = false, bTurns = false;
};
