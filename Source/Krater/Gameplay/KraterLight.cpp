#include "KraterLight.h"
#include "KraterField.h"
#include "KraterGear.h"

namespace
{
	/** How far beside the middle of a glass light still falls on it. */
	constexpr double GlassWide = 0.46;
	/** Beyond this nothing stands between a mirror and the star but the sky. */
	constexpr double SkyFar = 120;
}

FKraterLight FKraterLight::Trace(const FKraterField& Field, TConstArrayView<FKraterMirror> Mirrors, const TOptional<FVector>& Star, double Reach)
{
	FKraterLight Light;
	Light.In.Init(FVector::ZeroVector, Mirrors.Num());
	TArray<int32> Next;
	FVector Hit;
	for (int32 N = 0; Star && N < Mirrors.Num(); N++)
	{
		if (!Field.Ray(Mirrors[N].GetGlass(), *Star, SkyFar, Hit))
		{
			Light.In[N] = -*Star;
			Light.Rays.Add({ Mirrors[N].GetGlass() + *Star * SkyFar, Mirrors[N].GetGlass(), INDEX_NONE, N });
			Next.Add(N);
		}
	}
	for (int32 At = 0; At < Next.Num(); At++)
	{
		const FVector From = Mirrors[Next[At]].GetGlass(), Way = Mirrors[Next[At]].Way;
		FKraterRay Ray = { From, From + Way * Reach, Next[At] };
		Ray.bGround = Field.Ray(From, Way, FMath::Min(Reach, SkyFar), Hit);
		double Far = Ray.bGround ? FVector::Dist(From, Hit) : Reach;
		Ray.To = From + Way * Far;
		for (int32 N = 0; N < Mirrors.Num(); N++)
		{
			const FVector To = Mirrors[N].GetGlass() - From;
			const double Along = To | Way;
			if (N != Next[At] && Along > 0 && Along < Far + GlassWide && FVector::Dist(To, Way * Along) < GlassWide)
			{
				Far = Along;
				Ray.To = Mirrors[N].GetGlass();
				Ray.Mirror = N;
				Ray.bGround = false;
			}
		}
		if (Ray.Mirror != INDEX_NONE && !Light.IsLit(Ray.Mirror)) // so light that goes round in a ring ends too
		{
			Light.In[Ray.Mirror] = Way;
			Next.Add(Ray.Mirror);
		}
		Light.Rays.Add(Ray);
	}
	return Light;
}

double FKraterLight::GetDepth() const
{
	double Deepest = 0;
	for (const FKraterRay& Ray : Rays)
	{
		Deepest = FMath::Max(Deepest, -Ray.To.Z);
	}
	return Deepest;
}

FVector FKraterLight::Aim(const FKraterField& Field, TConstArrayView<FKraterMirror> Mirrors, int32 Which, const FVector& Eye, const FVector& Look, double Reach, int32& OutTo, const TOptional<FVector>& Seal, const TOptional<FVector>& Giant)
{
	constexpr double Sees = 90, Settles = 0.07; // how far one can point, and how far beside a mirror one may look for each metre to it
	const FVector From = Mirrors[Which].GetGlass();
	FVector Hit;
	FVector Way = ((Field.Ray(Eye, Look, Sees, Hit) ? Hit : Eye + Look * Sees) - From).GetSafeNormal(UE_SMALL_NUMBER, Mirrors[Which].Out);
	OutTo = INDEX_NONE;
	double Nearest = 1;
	const auto Try = [&](int32 To, const FVector& Place, double Wide)
	{
		const FVector Seen = Place - Eye, There = Place - From;
		const double Along = Seen | Look, Beside = FVector::Dist(Seen, Look * Along) / FMath::Max(Wide * 1.5, Along * Settles);
		if (Along > 0 && Beside < Nearest && There.Size() < Reach && !Field.Ray(From, There.GetSafeNormal(), There.Size() - GlassWide / 2, Hit))
		{
			Nearest = Beside;
			OutTo = To;
			Way = There.GetSafeNormal();
		}
	};
	for (int32 N = 0; N < Mirrors.Num(); N++)
	{
		if (N != Which)
		{
			Try(N, Mirrors[N].GetGlass(), GlassWide);
		}
	}
	if (Seal)
	{
		Try(OnSeal, *Seal, 1);
	}
	if (const FVector Up = Giant ? (*Giant - From).GetSafeNormal() : FVector::ZeroVector; Giant && OutTo == INDEX_NONE && ((*Giant - Eye).GetSafeNormal() | Look) > FMath::Cos(FMath::DegreesToRadians(7.0)) && !Field.Ray(From, Up, SkyFar, Hit))
	{
		OutTo = OnGiant;
		Way = Up;
	}
	return Way;
}

FVector FKraterLight::Face(const FVector& Came, const FVector& Gone)
{
	return (Gone - Came).GetSafeNormal(0.01, Gone);
}
