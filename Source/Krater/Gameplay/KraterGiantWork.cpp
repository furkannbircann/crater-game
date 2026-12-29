#include "KraterGiantWork.h"
#include "KraterDigger.h"
#include "KraterEnding.h"
#include "KraterLight.h"
#include "KraterTuning.h"

namespace
{
	/** A robot's height, and the middle of its face from the ground between its feet: when it looks down at the crater, and bent over it. In its own metres. */
	constexpr double OwnTall = 1.8;
	const FVector FaceUpright(0.32, 0, 1.655), FaceBent(0.2, 0, 1.72);
	/** The giant's ground is so far under ours: the crater lies in a shell that lies on it. */
	constexpr double GroundDown = 270;
	/** Degrees that its back is turned aside, so that one sees the shovel that it digs with. */
	constexpr double DigsAside = 38;
	/** Bent over the crater: how far away and how high the middle of its head is, how far that is to the left of its hand's way, how far it leans, and how much it tilts its head. */
	constexpr double HeadNear = 430, HeadHigh = 280, HeadAside = -15, Leans = 8, HeadTilts = 9;
	/** The tips of its fingers: how far away and how high they are, and how far to the right of its own way. Far enough for the whole hand to be seen beside its face. */
	constexpr double HandNear = 200, HandHigh = 155;
	/** That hand is so many degrees further to the right than the crystal's place, and never so near its face or so far out that the arm would not reach. */
	constexpr double HandBeside = 6, HandLeast = 31, HandMost = 45;
	/** The crystal comes down so far from the middle of the pit: behind the belts, where the crater floor is still flat. */
	constexpr double LandsFar = 37.5;
	/** The ways that it can come down there, in degrees to the right of the giant's: from its usual one on, and before its left. Between them are the corner of the belts, and next to them the camp. */
	constexpr double LandsUsual = 25, LandsMost = 84, LandsLeftFrom = -5, LandsLeftTo = -40, LandsStep = 1;
	/** It swings its hand to us as it lets go, for the crystal has to come as far as the crater: back and then ahead, in metres, and the seconds before and after it lets go. */
	constexpr double SwingsBack = 12, SwingsAhead = 26, SwingStarts = -1.8, SwingTurns = -0.6, SwingEnds = 0.5;
	/** Seconds that the light has to stay on it. */
	constexpr float HasToStay = 0.7f;
	/** How far beside that light may go, as the cosine of 3 degrees. */
	const double GiantBeside = FMath::Cos(FMath::DegreesToRadians(3.0));
	/** Seconds that it nods before it goes back. */
	constexpr double GiantNods = 2.2;
	/** With the shovel, in seconds: it looks up, sticks that in the ground, lets go of it and turns away. Then the other way: it takes hold of it, and pulls it out. */
	constexpr double LooksUp = 0.8, Sticks = 2, LetsGo = 0.8, TakesHold = 1.9, Pulls = 2;
	/** Once the crystal has come down in the small world, in seconds: its furnace catches fire, its robots look up, and how long they do. */
	constexpr double SmallCatches = 0.7, SmallBurns = 1.8, SmallLooks = 0.5, SmallStays = 3.8, SmallNods = 1.1;
	/** The hand that gives it: how long it is over the small world, and on its way there and back. */
	constexpr double GiverLasts = 2.9, GiverReaches = 0.85;
	/** The giant stops its work so long after that, when the small robots have nodded and nobody has to look at them any more, or after it has gone back to its digging. */
	constexpr double RestsAfter = 4.4, RestsOn = 1.5;
	/** Then it sticks its shovel in the ground as before. Its arms come down and it stands up, turned aside so that its pack does not hide its face from us, before the head moves: that moves alone. In seconds, and how long it looks up before the story is told to be over. */
	constexpr double Straightens = 3.4, HeadRises = 2.5, LooksOn = 4, StartsToLook = LooksUp + Sticks + Straightens;
	/** How far to the right it stands then, in degrees from its back. */
	constexpr double RestsAside = 115;
	/** To watch us at last, in seconds: its head comes down, then it turns, and stands for a moment before it comes near. And how long it waits for a player who does not read the end. */
	constexpr double HeadLowers = 1.5, TurnsBack = 1, StandsStill = 0.5, WaitsMore = 5;

	/** Up from 0 to 1 within so many seconds, and down again before the end. */
	double Rises(double Gone, double Lasts, double Turns)
	{
		return FMath::SmoothStep(0.0, Turns, Gone) * (1 - FMath::SmoothStep(Lasts - Turns, Lasts, Gone));
	}
	/** Seconds that the giant takes to turn round. */
	double GetTurning(const UKraterTuning& Tuning)
	{
		return FMath::Max(1.0, Tuning.GiantTurns - LooksUp - Sticks - LetsGo);
	}

	/** To where it stands, turned to the right by so many degrees, seen from the crater. */
	FVector GiantSide(const UKraterTuning& Tuning, double Right)
	{
		return FRotator(0, Tuning.MoonHeading + 180 + Right, 0).Vector();
	}
	/** How it leans over, and tilts its head with that. */
	FQuat GetLean(const UKraterTuning& Tuning, double Share)
	{
		const FVector Way = GiantSide(Tuning, 0);
		return FQuat(FVector::CrossProduct(FVector::UpVector, -Way).GetSafeNormal(), FMath::DegreesToRadians(Leans * Share)) * FQuat(Way, FMath::DegreesToRadians(HeadTilts * Share));
	}
	double GiantEase(double Share)
	{
		const double At = FMath::Clamp(Share, 0.0, 1.0);
		return At * At * At * (At * (6 * At - 15) + 10);
	}
}

TOptional<FVector> FKraterGiantWork::GetTarget(double Now, const UKraterTuning& Tuning) const
{
	const double Size = Tuning.GiantTall / OwnTall;
	if (State == Digs)
	{
		const FKraterGiantPose Pose = GetPose(Now, Tuning);
		return Pose.Feet.GetLocation() + FRotator(0, Pose.Yaw, 0).RotateVector(FVector(0.85, 0.11, 1.17)) * Size; // the middle of its strokes
	}
	return State == Turns && Now - Since > Tuning.GiantTurns ? GetPose(Now, Tuning).Head : TOptional<FVector>();
}

bool FKraterGiantWork::Touches(const FKraterRay& Ray, const FVector& Target)
{
	return !Ray.bGround && Ray.Mirror == INDEX_NONE && Ray.Source != INDEX_NONE && ((Ray.To - Ray.From).GetSafeNormal() | (Target - Ray.From).GetSafeNormal()) > GiantBeside;
}

bool FKraterGiantWork::Touches(const FKraterLight& Light, const FVector& Target)
{
	return Light.Rays.ContainsByPredicate([&](const FKraterRay& Ray) { return Touches(Ray, Target); });
}

bool FKraterGiantWork::Step(const FKraterLight& Light, double Now, float Seconds, const UKraterTuning& Tuning)
{
	const TOptional<FVector> Target = GetTarget(Now, Tuning);
	Lit = Target && Touches(Light, *Target) ? Lit + Seconds : 0;
	if (Lit < HasToStay)
	{
		return false;
	}
	Lit = 0;
	State++;
	Since = Now;
	return true;
}

FKraterGiantPose FKraterGiantWork::GetPose(double Now, const UKraterTuning& Tuning) const
{
	const double Gone = Now - Since, Back = Tuning.MoonHeading + 180, Away = Back + DigsAside, Facing = Back + 180;
	FKraterGiantPose Pose;
	Pose.Yaw = Away;
	const double Turning = GetTurning(Tuning), Beside = Back + RestsAside;
	double Turned = 0;
	switch (State)
	{
	case Turns:
		Pose.Stuck = FMath::Clamp((Gone - LooksUp) / Sticks, 0.0, 1.0);
		Pose.bGrips = Gone < LooksUp + Sticks + 0.1;
		Turned = GiantEase((Gone - LooksUp - Sticks - LetsGo) / Turning);
		break;
	case Comes:
		Turned = Pose.Stuck = 1;
		Pose.Near = GiantEase((Gone - Starts) / Tuning.GiantComes);
		Pose.Gives = GetGives(Gone, Tuning);
		Pose.Open = FMath::Clamp(GetFall(Now, Tuning) / 0.45 + 0.1, 0.0, 1.0);
		Pose.Swings = SwingsAhead * FMath::SmoothStep(SwingTurns, SwingEnds, GetFall(Now, Tuning)) - SwingsBack * FMath::SmoothStep(SwingStarts, SwingTurns, GetFall(Now, Tuning));
		break;
	case Given:
		Pose.Near = 1 - GiantEase((Gone - GiantNods) / Tuning.GiantComes);
		Pose.Gives = GetGives(Now - Came, Tuning);
		Pose.Open = 1;
		Pose.Swings = SwingsAhead - SwingsBack;
		Turned = 1 - GiantEase((Gone - GiantNods - Tuning.GiantComes) / Turning);
		if (const double Stands = Gone - GiantNods - Tuning.GiantComes - Turning; true)
		{
			Pose.bGrips = Stands > 0;
			Pose.Stuck = 1 - FMath::Clamp((Stands - TakesHold) / Pulls, 0.0, 1.0);
		}
		if (const double Rested = GetRested(Now, Tuning); Rested >= 0)
		{
			Pose.bRests = true;
			Pose.Stuck = FMath::Clamp((Rested - LooksUp) / Sticks, 0.0, 1.0);
			Pose.bGrips = Rested < LooksUp + Sticks + 0.1;
		}
		break;
	case Watches:
		Pose.Stuck = 1;
		Turned = GiantEase((Gone - TurnsBack) / Turning);
		Pose.Near = GiantEase((Gone - TurnsBack - Turning - StandsStill) / Tuning.GiantComes);
		break;
	default: break;
	}
	Pose.Wonders = GetWonder(Now, Tuning);
	Pose.bDigs = State == Digs || (State == Given && Pose.Stuck <= 0 && !Pose.bRests);
	const double From = State == Watches ? Beside : FMath::Lerp(Away, Beside, GiantEase((GetRested(Now, Tuning) - LooksUp - Sticks - LetsGo / 2) / (Straightens - LetsGo / 2)));
	Pose.Yaw = FMath::Lerp(From, Facing, Turned);
	Pose.Lean = Leans * Pose.Near;
	const FVector Way = GiantSide(Tuning, 0);
	const double Size = Tuning.GiantTall / OwnTall;
	const FQuat Leaning = GetLean(Tuning, Pose.Near);
	const auto Face = [&](const FQuat& Bent, const FVector& Own) { return Bent.RotateVector(FRotator(0, Pose.Yaw, 0).RotateVector(Own)) * Size; };
	const FQuat Most = GetLean(Tuning, 1);
	// Its feet go far down behind the mountains, to where the whole lean has its face at its place
	const FVector Stands = Way * Tuning.GiantFar - FVector(0, 0, GroundDown), Bends = GiantSide(Tuning, HeadAside) * HeadNear + FVector(0, 0, HeadHigh) - Face(Most, FaceBent);
	Pose.Feet = FTransform(Leaning, FMath::Lerp(Stands, Bends, Pose.Near));
	Pose.Head = Pose.Feet.GetLocation() + Face(Leaning, FMath::Lerp(FaceUpright, FaceBent, Pose.Near));
	return Pose;
}

double FKraterGiantWork::GetGives(double Gone, const UKraterTuning& Tuning)
{
	const double Falls = Starts + Tuning.GiantComes + Holds;
	return GiantEase((Gone - Starts - Tuning.GiantComes * 0.5) / (Tuning.GiantComes * 0.5 + Reaches)) * (1 - GiantEase((Gone - Falls - Tuning.CrystalFalls - 0.5) / 4)); // it draws it back when the crystal stands
}

FTransform FKraterGiantWork::GetDigging(const UKraterTuning& Tuning)
{
	return FTransform(FRotator(0, Tuning.MoonHeading + 180 + DigsAside, 0), GiantSide(Tuning, 0) * Tuning.GiantFar - FVector(0, 0, GroundDown));
}

FVector FKraterGiantWork::GetHand(const UKraterTuning& Tuning) const
{
	return GiantSide(Tuning, FMath::Clamp(Aside + HandBeside, HandLeast, HandMost)) * HandNear + FVector(0, 0, HandHigh);
}

FVector FKraterGiantWork::GetLanding(const UKraterTuning& Tuning) const
{
	return GiantSide(Tuning, Aside) * LandsFar;
}

void FKraterGiantWork::FindLanding(TConstArrayView<FVector> Feet, const UKraterTuning& Tuning)
{
	double Most = -1e6;
	const auto Try = [&](double Way) // true when there is room enough
	{
		const FVector2D Place(GiantSide(Tuning, Way) * LandsFar);
		double Room = 1;
		for (const FVector& Foot : Feet)
		{
			Room = FMath::Min(Room, FVector2D::Distance(FVector2D(Foot), Place) - Foot.Z - Wide);
		}
		if (Room > Most)
		{
			Most = Room;
			Aside = Way;
		}
		return Room > 0;
	};
	for (double Way = LandsUsual; Way <= LandsMost; Way += LandsStep)
	{
		if (Try(Way))
		{
			return;
		}
	}
	for (double Way = LandsLeftFrom; Way >= LandsLeftTo; Way -= LandsStep)
	{
		if (Try(Way))
		{
			return;
		}
	}
}

bool FKraterGiantWork::Needs(const FVector2D& Place, double Metres, const UKraterTuning& Tuning) const
{
	return State == Comes && FVector2D::Distance(FVector2D(GetLanding(Tuning)), Place) < Wide + Metres;
}

double FKraterGiantWork::GetFallLasts(const UKraterTuning& Tuning)
{
	return Tuning.CrystalFalls;
}

double FKraterGiantWork::GetFall(double Now, const UKraterTuning& Tuning) const
{
	return State == Comes ? Now - Since - Starts - Tuning.GiantComes - Holds : -1e6;
}

FVector FKraterGiantWork::GetFalling(double Seconds, const FVector& From, const UKraterTuning& Tuning) const
{
	const double Share = FMath::Clamp(Seconds / Tuning.CrystalFalls, 0.0, 1.0);
	const FVector Place = FMath::Lerp(From, GetLanding(Tuning), Share);
	return FVector(Place.X, Place.Y, From.Z * (1 - Share * Share));
}

bool FKraterGiantWork::IsInReach(const FVector& Place, double Now, const UKraterTuning& Tuning) const
{
	return IsLying(Now, Tuning) && FVector::Dist2D(Place, GetLanding(Tuning)) < Tuning.CrystalReach && FMath::Abs(Place.Z) < 6;
}

bool FKraterGiantWork::Take(AKraterDigger* By, double Now, const UKraterTuning& Tuning)
{
	if (!IsLying(Now, Tuning))
	{
		return false;
	}
	State = Given;
	Came = Since;
	Since = Now;
	Taker = By;
	return true;
}

bool FKraterGiantWork::PassOn(AKraterDigger* By, double Now)
{
	if (!HasCrystal())
	{
		return false;
	}
	bPassedOn = true;
	PassedOn = Now;
	Giver = By;
	return true;
}

double FKraterGiantWork::GetSmallFire(double Now) const
{
	return FMath::SmoothStep(0.0, SmallBurns, GetPassed(Now) - SmallLands - SmallCatches);
}

double FKraterGiantWork::GetGiving(double Now) const
{
	return Rises(GetPassed(Now), GiverLasts, GiverReaches);
}

double FKraterGiantWork::GetGiverOpen(double Now) const
{
	return FMath::SmoothStep(GiverOpens - 0.12, GiverOpens + 0.25, GetPassed(Now));
}

double FKraterGiantWork::GetSmallGaze(double Now) const
{
	return Rises(GetPassed(Now) - SmallLands - SmallLooks, SmallStays, 0.4);
}

double FKraterGiantWork::GetSmallNod(double Now) const
{
	const double Gone = GetPassed(Now) - SmallLands - SmallLooks - SmallStays + SmallNods + 0.4;
	return Gone > 0 && Gone < SmallNods ? FMath::Square(FMath::Sin(2 * UE_DOUBLE_PI * Gone / SmallNods)) : 0;
}

double FKraterGiantWork::GetWonder(double Now, const UKraterTuning& Tuning) const
{
	return State == Watches ? 1 - FMath::SmoothStep(0.0, HeadLowers, Now - Since) : FMath::SmoothStep(0.0, HeadRises, GetRested(Now, Tuning) - StartsToLook);
}

double FKraterGiantWork::GetRested(double Now, const UKraterTuning& Tuning) const
{
	const double Told = PassedOn + SmallLands + RestsAfter, Digging = Since + GiantNods + Tuning.GiantComes + GetTurning(Tuning) + TakesHold + Pulls;
	return bPassedOn ? Now - (State == Given ? FMath::Max(Told, Digging + RestsOn) : Told) : -1; // once it watches, the other clock counts from that
}

double FKraterGiantWork::GetOver(double Now, const UKraterTuning& Tuning) const
{
	return bPassedOn ? GetRested(Now, Tuning) - StartsToLook - HeadRises - LooksOn : -1;
}

bool FKraterGiantWork::Watch(bool bAllHaveRead, double Now, const UKraterTuning& Tuning)
{
	const double Over = GetOver(Now, Tuning);
	if (State != Given || Over < 0 || !(bAllHaveRead || Over > FKraterEnding::Stays + WaitsMore))
	{
		return false;
	}
	State = Watches;
	Since = Now;
	return true;
}
