#include "KraterGait.h"
#include "ReferenceSkeleton.h"

namespace
{
	/** Seconds in the air before the legs leave their walk: over uneven ground everybody falls a little all the time. */
	constexpr double Hop = 0.12;
	/** Seconds of a step on the spot, and between two of them. */
	constexpr double OnTheSpot = 0.26, BetweenSteps = 0.05;
	/** Degrees between the look and the hips that a standing robot bears. */
	constexpr double Bears = 45;
	/** The furthest that a foot finds ground above or below the body, in centimetres. */
	constexpr double Uneven = 40;
	/** The furthest that a foot stays behind when its robot is thrown forward, in centimetres. */
	constexpr double Furthest = 62;
	/** How far a foot reaches over its next place and is pulled back, in centimetres. */
	constexpr double PullsBack = 14;
	/** From the ankle to the bend of the toes. */
	constexpr double ToToes = 15;
	/** A leg that is not quite straight does not lock. */
	constexpr double Straight = 0.995;
	/** Degrees that the chest is turned to the right of the look while the hands are full: the left one has to come round it to the tool. */
	constexpr double ToTheTool = 36;
	/** Degrees that a free arm goes to the front and back, hangs away from the body, and bends at the elbow when it stands and more when it runs. */
	constexpr double ArmSwing = 27, ArmAside = 17, ArmBend = 20, ArmBendMore = 40;
	/** Where the elbows point with full hands, from the chest. */
	const FVector FullElbows[2] = { FVector(1.5, -1, -0.72), FVector(-0.45, 1, -0.7) };

	/** How a robot steps at a speed. */
	struct FStride
	{
		/** Centimetres from one stamp to the next, and the share of a round that each foot stands. */
		double Length, Share;

		static FStride At(double MetresPerSecond)
		{
			const double Length = 36 + 19 * MetresPerSecond;
			return { Length, FMath::Min(82.0, 1.1 * Length) / (2 * Length) };
		}
	};

	double Ramp(double From, double To, double X) { return FMath::SmoothStep(From, To, X); }

	/** The turn that takes the axes of one plane to those of another: along a bone, and across the hinge it bends round. */
	FQuat TurnTo(const FVector& Along, const FVector& Hinge, const FVector& NewAlong, const FVector& NewHinge)
	{
		return (FRotationMatrix::MakeFromXY(NewAlong, NewHinge).ToQuat() * FRotationMatrix::MakeFromXY(Along, Hinge).ToQuat().Inverse()).GetNormalized();
	}

	/** From the ground under a foot to its ankle: a raised heel turns round the toes. */
	FVector AnkleOver(const FKraterGait::FFoot& Foot, const FQuat& Points, const FKraterBones& Rest)
	{
		return Points.RotateVector(FVector(ToToes, 0, 0) + FRotator(-Foot.Heel, 0, 0).RotateVector(FVector(-ToToes, 0, Rest.Bone[EKraterBone::Foot].GetLocation().Z)));
	}

	/** Puts the three bones of a limb between its joint and a place, bent towards a side. The last one ends as near the place as the limb is long, and keeps its turn. */
	void Reach(FKraterBones& Shape, const FKraterBones& Rest, int32 Upper, int32 Lower, int32 End, const FVector& RestSide, const FVector& To, const FVector& Side)
	{
		const FVector A = Rest.Bone[Upper].GetLocation(), B = Rest.Bone[Lower].GetLocation(), C = Rest.Bone[End].GetLocation(), From = Shape.Bone[Upper].GetLocation();
		const double First = FVector::Dist(A, B), Second = FVector::Dist(B, C);
		const FVector Way = (To - From).GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector);
		const double Far = FMath::Clamp(FVector::Dist(From, To), FMath::Abs(First - Second) + 1, (First + Second) * Straight);
		const FVector Out = FVector::VectorPlaneProject(Side, Way).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		const double Along = (First * First + Far * Far - Second * Second) / (2 * Far);
		const FVector Joint = From + Way * Along + Out * FMath::Sqrt(FMath::Max(0.0, First * First - Along * Along)), Last = From + Way * Far;
		const FVector RestWay = (C - A).GetSafeNormal(), RestHinge = RestWay ^ FVector::VectorPlaneProject(RestSide, RestWay).GetSafeNormal(), Hinge = Way ^ Out;
		Shape.Bone[Upper].SetRotation(TurnTo(B - A, RestHinge, Joint - From, Hinge));
		Shape.Bone[Lower] = FTransform(TurnTo(C - B, RestHinge, Last - Joint, Hinge), Joint);
		Shape.Bone[End].SetLocation(Last);
	}
}

bool FKraterBones::Read(const FReferenceSkeleton& Model, FKraterBones& OutRest)
{
	for (int32 N = 0; N < EKraterBone::Count; N++)
	{
		const int32 Found = Model.FindBoneIndex(KraterBoneNames[N]);
		if (Found == INDEX_NONE)
		{
			return false;
		}
		FTransform Whole = Model.GetRefBonePose()[Found];
		for (int32 Above = Model.GetParentIndex(Found); Above != INDEX_NONE; Above = Model.GetParentIndex(Above))
		{
			Whole *= Model.GetRefBonePose()[Above];
		}
		OutRest.Bone[N] = Whole;
	}
	return true;
}

void FKraterServo::Go(double To, double Pace, float Hertz, float Damping, float Seconds)
{
	Aim = FMath::FInterpConstantTo(Aim, To, Seconds, Pace);
	FMath::SpringDamper(At, Speed, Aim, 0.0, Seconds, Hertz, Damping);
}

void FKraterGait::FFoot::Swing(double NewWay, const FVector& To, double NewYaw, double Peak, FHeight Height)
{
	// Each frame takes its share of what is left, so the goal may move and a step may begin anywhere
	const auto Share = [this, NewWay](double From, double Until) { return FMath::GetRangePct(Ramp(From, Until, Way), 1.0, Ramp(From, Until, NewWay)); };
	const double Across = Way < 0.88 ? Share(0.06, 0.88) : 1;
	Place = FMath::Lerp(Place, To, Across);
	Place.Z = FMath::Max(Place.Z, Height(Place));
	Yaw += FMath::FindDeltaAngleDegrees(Yaw, NewYaw) * Across;
	Heel *= Way < 0.6 ? 1 - Share(0.1, 0.6) : 0;
	High = FMath::Lerp(High, Peak, Way < 0.3 ? Share(0, 0.3) : 0); // up quickly, along, and down hard
	const auto Down = [](double At) { return 1 - FMath::Square(FMath::Max(0.0, At - 0.7) / 0.3); };
	High *= Way < 1 ? Down(NewWay) / Down(Way) : 0;
	Way = NewWay;
}

void FKraterGait::Stamp(int32 N, const FVector& Place, double Yaw)
{
	FFoot& Foot = Feet[N];
	Foot.bUp = false;
	Foot.Way = 1;
	Foot.Place = Place;
	Foot.Yaw = Yaw;
	Foot.High = Foot.Heel = 0;
	LastStamp = N;
	Stamps++;
	Pause = BetweenSteps;
}

void FKraterGait::Step(const FKraterMotion& Now, const FKraterBones& Rest, FHeight Height, float Seconds)
{
	Seconds = FMath::Clamp(Seconds, 0.001f, 0.05f);
	const double Wide = Rest.Bone[EKraterBone::Foot + 1].GetLocation().Y;
	const FVector Flat(Now.Velocity.X, Now.Velocity.Y, 0);
	const double Speed = Flat.Size() / 100;
	const auto Under = [&](const FVector& At) // under a robot on a machine there is no ground to find
	{
		const double Here = Height(Now.Place), There = Height(At);
		return FMath::Abs(Here - Now.Place.Z) > Uneven ? Now.Place.Z : FMath::Clamp(There, Now.Place.Z - Uneven, Now.Place.Z + Uneven);
	};
	if (!bStarted || FVector::Dist(Now.Place, LastPlace) > 300) // it is new here
	{
		*this = FKraterGait();
		bStarted = true;
		for (FKraterServo* Servo : { &Hips, &Shoulders, &Gaze })
		{
			Servo->At = Servo->Aim = Now.Yaw;
		}
		for (int32 N = 0; N < 2; N++)
		{
			Feet[N].Place = Now.Place + FRotator(0, Now.Yaw, 0).RotateVector(FVector(0, N ? Wide : -Wide, 0));
			Feet[N].Place.Z = Under(Feet[N].Place);
			Feet[N].Yaw = Now.Yaw;
		}
	}
	const bool bFlew = Airborne > Hop;
	Airborne = Now.bFlies ? Airborne + Seconds : 0;
	const bool bFlies = Airborne > Hop;
	if (bFlies)
	{
		FallSpeed = -Now.Velocity.Z;
	}
	else if (bFlew)
	{
		Squash.Speed += FMath::Clamp(FallSpeed * 1.15, 0.0, 1300.0);
		for (int32 N = 0; N < 2; N++) // they were reaching for the ground
		{
			FVector Place = Feet[N].Place + Now.Place - LastPlace;
			Place.Z = Under(Place);
			Stamp(N, Place, Feet[N].Yaw);
		}
	}
	Pace = FMath::FInterpTo(Pace, Speed, Seconds, 10.0);

	// The hips turn to where it goes, or away from there when it walks backwards. While it stands they follow the look only when that is far
	const double Off = FMath::FindDeltaAngleDegrees(Now.Yaw, Flat.Rotation().Yaw);
	const bool bGoes = Speed > (bWalks ? 0.3 : 0.6);
	double To = Hips.Aim;
	if (bGoes && !bFlies)
	{
		bBack = FMath::Abs(Off) > (bBack ? 80 : 100);
		To = Now.Yaw + FMath::Clamp(bBack ? FMath::FindDeltaAngleDegrees(180.0, Off) : Off, -75.0, 75.0);
		bTurns = false;
	}
	else
	{
		const double Left = FMath::Abs(FMath::FindDeltaAngleDegrees(Hips.Aim, Now.Yaw));
		bTurns = bFlies || Left > Bears || (bTurns && Left > 1);
		To = bTurns ? Now.Yaw : Hips.Aim;
	}
	Hips.Turn(To, 300, 5, 0.6f, Seconds);

	if (bFlies)
	{
		Fly(Now, Wide, Seconds);
	}
	else if (bGoes)
	{
		Walk(Now, Wide, Under, Seconds);
	}
	else
	{
		Stand(Now, Wide, Under, Seconds);
	}
	for (FFoot& Foot : Feet)
	{
		if (!Foot.bUp)
		{
			Foot.Place.Z = FMath::FInterpTo(Foot.Place.Z, Under(Foot.Place), Seconds, 12.0); // somebody may dig under it
		}
	}
	bWalks = bGoes && !bFlies;
	LastPlace = Now.Place;

	// The body is held by servos
	const FVector Going = FRotator(0, -Now.Yaw, 0).RotateVector(Now.Velocity) / 100;
	const double Much = FMath::Min(1.0, Pace / 3) * (bFlies ? 0 : 1);
	Shoulders.Turn(Now.Yaw + (Now.bHolds ? ToTheTool : 0), 540, 5, 0.6f, Seconds);
	Gaze.Turn(Now.Yaw, 480, 4, 0.45f, Seconds);
	Twist.Go(bWalks ? (LastStamp == 0 ? -9 : 9) * Much : 0, 220, 5, 0.42f, Seconds); // the shoulder over the other foot goes ahead, with a click
	Nod.Go(Now.Pitch * 0.75 + Now.Raise, 420, 4, 0.45f, Seconds);
	Bend.Go(Now.Pitch < 0 ? -Now.Pitch * 0.45 : -Now.Pitch * 0.16, 200, 3, 0.6f, Seconds);
	Lean.Go(FMath::Clamp(Going.X * (bFlies ? 2.4 : 1.2), -9.0, 16.0), 60, 1.8f, 0.5f, Seconds);
	Tilt.Go(FMath::Clamp(Going.Y * (bFlies ? 2.0 : 0.8), -12.0, 12.0), 60, 1.8f, 0.5f, Seconds);
	Held = FMath::FInterpConstantTo(Held, Now.bHolds ? 1.0 : 0.0, Seconds, Now.Grabs);

	// The body sinks into its knees, and as far as a leg needs to reach its foot
	Squash.Go(0, 0, 1.9f, 0.8f, Seconds);
	Squash.At = FMath::Min(Squash.At, 30.0);
	Thud.Go(0, 0, 4.5f, 0.5f, Seconds);
	const double Leg = (FVector::Dist(Rest.Bone[EKraterBone::Thigh].GetLocation(), Rest.Bone[EKraterBone::Shin].GetLocation()) + FVector::Dist(Rest.Bone[EKraterBone::Shin].GetLocation(), Rest.Bone[EKraterBone::Foot].GetLocation())) * Straight;
	Crouch = FMath::FInterpTo(Crouch, bFlies ? 0.0 : 3 + 6 * FMath::Min(1.0, Pace / 5), Seconds, 8.0);
	const FTransform Pelvis = GetPelvis(Now, Rest) * FTransform(FRotator(0, Now.Yaw, 0), Now.Place);
	const double Steady = Crouch + FMath::Min(0.0, Squash.At + Thud.At);
	double Needed = 0;
	for (int32 N = 0; N < 2 && !bFlies; N++)
	{
		const FFoot& Foot = Feet[N];
		if (Foot.bUp && Foot.Way < 0.5)
		{
			continue; // this one is pulled along
		}
		const FQuat Points = FRotator(0, Foot.Yaw, 0).Quaternion();
		const FVector Hip = Pelvis.TransformPosition(Rest.Bone[EKraterBone::Thigh + N].GetLocation() - Rest.Bone[EKraterBone::Pelvis].GetLocation()), Ankle = Foot.Place + FVector(0, 0, Foot.High) + AnkleOver(Foot, Points, Rest);
		const double Aside = FMath::Min(FVector::Dist2D(Hip, Ankle), Leg * 0.9);
		Needed = FMath::Max(Needed, Hip.Z - Steady - Ankle.Z - FMath::Sqrt(Leg * Leg - Aside * Aside));
	}
	Needed = FMath::Min(Needed, 35.0);
	Drop = FMath::Max(Needed, FMath::FInterpTo(Drop, Needed, Seconds, 9.0)); // down at once, or the foot would be pulled along
}

void FKraterGait::Walk(const FKraterMotion& Now, double Wide, FHeight Height, float Seconds)
{
	const FStride Stride = FStride::At(Pace);
	const FVector Flat(Now.Velocity.X, Now.Velocity.Y, 0), Way = Flat.GetSafeNormal();
	const double Rate = Flat.Size() / (2 * Stride.Length); // rounds a second
	if (!bWalks) // it begins with the foot that is up already, or else with the one further behind. After a fall the left one comes down first
	{
		const bool bRight = Feet[0].bUp != Feet[1].bUp ? Feet[1].bUp : !Feet[0].bUp && ((Feet[1].Place - Feet[0].Place) | Way) < 0;
		Phase = FMath::Frac(FMath::Lerp(Stride.Share, 1.0, Feet[bRight].bUp ? Feet[bRight].Way : 0.0) + (bRight ? 0.5 : 0));
	}
	const double Was = Phase;
	Phase = FMath::Frac(Phase + Rate * Seconds);
	for (int32 N = 0; N < 2; N++)
	{
		FFoot& Foot = Feet[N];
		const double Before = FMath::Frac(Was + 0.5 * N), After = FMath::Frac(Phase + 0.5 * N);
		const auto Ahead = [&](double Left) // where it comes down, after this many seconds
		{
			FVector Place = Now.Place + FRotator(0, Hips.Aim, 0).RotateVector(FVector(0, (N ? Wide : -Wide) * 0.8, 0)) + Flat * Left + Way * Stride.Share * Stride.Length * 0.85;
			Place.Z = Height(Place);
			return Place;
		};
		if (Foot.bUp && After < Before)
		{
			Stamp(N, Ahead(0), Hips.Aim);
			Thud.Speed += 190 * FMath::Min(1.0, Pace / 5);
			continue;
		}
		if (!Foot.bUp && ((After + Rate * Seconds / 2 >= Stride.Share && After >= Before) || FVector::Dist2D(Foot.Place, Now.Place) > Furthest))
		{
			Foot.bUp = true;
			Foot.Way = 0;
		}
		if (Foot.bUp)
		{
			const double Next = Foot.Way + (1 - Foot.Way) * FMath::Min(1.0, Rate * Seconds / FMath::Max(1 - Before, 0.001));
			Foot.Place += FVector(FVector2D(Now.Place - LastPlace) * Ramp(0, 0.2, Next), 0); // along with the body
			Foot.Swing(Next, Ahead(FMath::Min((1 - After) / Rate, PullsBack / Flat.Size())), Hips.Aim, 13 + 2.4 * FMath::Min(Pace, 7.0), Height);
		}
		else
		{
			Foot.Heel = bBack ? 0 : 44 * FMath::Square(FMath::Max(0.0, After / Stride.Share - 0.45) / 0.55) * FMath::Min(1.0, Pace / 1.5);
		}
	}
}

void FKraterGait::Stand(const FKraterMotion& Now, double Wide, FHeight Height, float Seconds)
{
	const auto Home = [&](int32 N)
	{
		FVector Place = Now.Place + FRotator(0, Hips.Aim, 0).RotateVector(FVector(0, N ? Wide : -Wide, 0));
		Place.Z = Height(Place);
		return Place;
	};
	const auto Far = [&](int32 N) { return FVector::Dist2D(Feet[N].Place, Home(N)) / 10 + FMath::Abs(FMath::FindDeltaAngleDegrees(Feet[N].Yaw, Hips.Aim)) / 20; };
	Pause -= Seconds;
	if (!Feet[0].bUp && !Feet[1].bUp && Pause <= 0)
	{
		const int32 N = Far(1) > Far(0);
		if (Far(N) > 1)
		{
			Feet[N].bUp = true;
			Feet[N].Way = 0;
		}
	}
	for (int32 N = 0; N < 2; N++)
	{
		FFoot& Foot = Feet[N];
		if (!Foot.bUp)
		{
			Foot.Heel = FMath::FInterpTo(Foot.Heel, 0.0, Seconds, 14.0);
			continue;
		}
		const double Next = Foot.Way + Seconds / OnTheSpot;
		if (Next >= 1)
		{
			Stamp(N, Home(N), Hips.Aim);
			Thud.Speed += 60;
			continue;
		}
		Foot.Swing(Next, Home(N), Hips.Aim, 11, Height);
	}
}

void FKraterGait::Fly(const FKraterMotion& Now, double Wide, float Seconds)
{
	const double Falls = Ramp(-100, 500, -Now.Velocity.Z); // the legs are drawn up while it rises, and reach for the ground when it falls
	const FVector Trail = (FVector(Now.Velocity.X, Now.Velocity.Y, 0) * -0.03).GetClampedToMaxSize(16);
	for (int32 N = 0; N < 2; N++)
	{
		FFoot& Foot = Feet[N];
		const FVector Rest = FRotator(0, Hips.Aim, 0).RotateVector(FVector(FMath::Lerp(N ? -16.0 : -4.0, 3.0, Falls), (N ? Wide : -Wide) * 0.9, 0)) + Trail + FVector(0, 0, FMath::Lerp(N ? 24.0 : 17.0, 5.0, Falls));
		Foot.Place = Now.Place + FMath::VInterpTo(Foot.Place + FVector(0, 0, Foot.High) - LastPlace, Rest, Seconds, 7.f);
		Foot.High = 0;
		Foot.bUp = true;
		Foot.Way = 0;
		Foot.Yaw += FMath::FindDeltaAngleDegrees(Foot.Yaw, Hips.Aim) * FMath::Min(1.0, Seconds * 10.0);
		Foot.Heel = FMath::FInterpTo(Foot.Heel, FMath::Lerp(32.0, 6.0, Falls), Seconds, 7.0);
	}
}

FTransform FKraterGait::GetPelvis(const FKraterMotion& Now, const FKraterBones& Rest) const
{
	const double Off = FMath::FindDeltaAngleDegrees(Now.Yaw, Hips.At) - Twist.At * 0.4;
	return FTransform(FRotator(-Lean.At * 0.5, 0, Tilt.At * 0.5).Quaternion() * FRotator(0, Off, 0).Quaternion(), Rest.Bone[EKraterBone::Pelvis].GetLocation());
}

FKraterBones FKraterGait::GetShape(const FKraterMotion& Now, const FKraterBones& Rest) const
{
	using namespace EKraterBone;
	FKraterBones Shape = Rest;
	const auto Hang = [&](int32 Bone, int32 On, const FQuat& Turn) // on the bone before it, as far from it as at rest
	{
		const FTransform& Above = Shape.Bone[On];
		Shape.Bone[Bone] = FTransform(Turn, Above.GetLocation() + Above.GetRotation().RotateVector(Rest.Bone[Bone].GetLocation() - Rest.Bone[On].GetLocation()));
	};
	const auto Yaw = [](double Degrees) { return FRotator(0, Degrees, 0).Quaternion(); };
	const auto Ahead = [](double Forward, double Right) { return FRotator(-Forward, 0, Right).Quaternion(); };
	const double HipsOff = FMath::FindDeltaAngleDegrees(Now.Yaw, Hips.At), ChestOff = FMath::FindDeltaAngleDegrees(Now.Yaw, Shoulders.At) + Twist.At;

	Shape.Bone[Pelvis] = GetPelvis(Now, Rest);
	Shape.Bone[Pelvis].AddToTranslation(FVector(0, 0, -GetSink()));
	Hang(Waist, Pelvis, Ahead(Lean.At + Bend.At * 0.5, Tilt.At) * Yaw((HipsOff + ChestOff) / 2));
	const FQuat Upright = Ahead(Lean.At + Bend.At, Tilt.At) * Yaw(ChestOff);
	Hang(Chest, Waist, Upright);
	Hang(Neck, Chest, Upright);
	Hang(Head, Neck, FRotator(Nod.At, FMath::FindDeltaAngleDegrees(Now.Yaw, Gaze.At), 0).Quaternion()); // it keeps level whatever the body does

	for (int32 N = 0; N < 2; N++)
	{
		const double Side = N ? 1 : -1;
		// The arms: free they swing against the legs with bent elbows, otherwise the hands are on what they hold
		Hang(Collar + N, Chest, Upright);
		Hang(UpperArm + N, Collar + N, Upright);
		const double Swing = FMath::Clamp(Yaw(-Now.Yaw).RotateVector(Feet[1 - N].Place - Feet[N].Place).X / 70, -1.0, 1.0);
		const auto Along = [&](double Forward, double Aside) { return Upright.RotateVector(FRotator(Forward - 90, 0, 0).RotateVector(FVector::ForwardVector) + FVector(0, Side * FMath::Tan(FMath::DegreesToRadians(Aside)), 0)).GetSafeNormal(); };
		const double Forward = ArmSwing * Swing - 4, Bent = ArmBend + ArmBendMore * FMath::Min(1.0, Pace / 8) + 8 * Swing;
		const FVector ToElbow = Along(Forward, ArmAside) * FVector::Dist(Rest.Bone[UpperArm + N].GetLocation(), Rest.Bone[Forearm + N].GetLocation());
		const FVector ToHand = ToElbow + Along(Forward + Bent, 2) * FVector::Dist(Rest.Bone[Forearm + N].GetLocation(), Rest.Bone[Hand + N].GetLocation());
		const FQuat Turn = Now.Handles[N].GetRotation() * Rest.Bone[Grip + N].GetRotation().Inverse();
		const FTransform Full(Turn, Now.Handles[N].GetLocation() - Turn.RotateVector(Rest.Bone[Grip + N].GetLocation() - Rest.Bone[Hand + N].GetLocation()));
		const double Share = FMath::SmoothStep(0.0, 1.0, Held);
		Shape.Bone[Hand + N].SetLocation(FMath::Lerp(Shape.Bone[UpperArm + N].GetLocation() + ToHand, Full.GetLocation(), Share));
		const FVector Elbow = Rest.Bone[Forearm + N].GetLocation() - (Rest.Bone[UpperArm + N].GetLocation() + Rest.Bone[Hand + N].GetLocation()) / 2;
		Reach(Shape, Rest, UpperArm + N, Forearm + N, Hand + N, Elbow, Shape.Bone[Hand + N].GetLocation(), FMath::Lerp((ToElbow - ToHand / 2).GetSafeNormal(), Upright.RotateVector(FullElbows[N]), Share));
		const FQuat Hold = Rest.Bone[Grip + N].GetRotation(), Loose = TurnTo(Hold.GetAxisX(), Hold.GetAxisY(), (ToHand - ToElbow).GetSafeNormal(), Along(Forward + Bent - 90, 0)); // in line with the arm, with the thumb in front
		Shape.Bone[Hand + N].SetRotation(FQuat::Slerp(Loose, Full.GetRotation(), Share));
		Hang(Grip + N, Hand + N, Shape.Bone[Hand + N].GetRotation() * Rest.Bone[Grip + N].GetRotation());

		// The legs
		const FFoot& Stands = Feet[N];
		const FQuat Points = Yaw(FMath::FindDeltaAngleDegrees(Now.Yaw, Stands.Yaw)), Sole = Points * FRotator(-Stands.Heel, 0, 0).Quaternion();
		const FVector Ground = Yaw(-Now.Yaw).RotateVector(Stands.Place + FVector(0, 0, Stands.High) - Now.Place);
		const FVector Ankle = Ground + AnkleOver(Stands, Points, Rest);
		Hang(Thigh + N, Pelvis, Points);
		Shape.Bone[Foot + N].SetRotation(Sole);
		Reach(Shape, Rest, Thigh + N, Shin + N, Foot + N, FVector::ForwardVector, Ankle, Points.GetForwardVector());
	}
	return Shape;
}

FTransform FKraterGait::GetHolder(const FKraterMotion& Now) const
{
	// It turns with the look round the ribs, so that it goes ahead when that is down. It never points down steeply: the left hand would not reach it there, and the knees would be in the way
	const FQuat Turn = FRotator(FMath::Max(Now.Pitch * 0.85, -38.0), 0, 0).Quaternion();
	return FTransform(Turn, FVector(0, 0, 118) + Turn.RotateVector(FVector(-20, -10, 50)) - FVector(0, 0, Crouch + Drop + Squash.At));
}
