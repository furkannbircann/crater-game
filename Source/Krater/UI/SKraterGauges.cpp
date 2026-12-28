#include "SKraterGauges.h"
#include "KraterField.h"
#include "KraterGround.h"
#include "KraterText.h"
#include "SKraterFigure.h"
#include "Engine/Texture2D.h"
#include "Rendering/DrawElements.h"

namespace
{
	/** The core: its place, and the length of a metre of it. */
	constexpr float CoreLeft = 40, CoreTop = 66, CoreWide = 34, Metre = 11.6f, Bed = float(FKraterField::BedDepth);
	/** The glass of the pack, from the pack's corner. */
	constexpr float GlassLeft = 52, GlassTop = 52, GlassWide = 80, GlassTall = 100, GlassRound = 7;
	/** The tubes beside it. */
	constexpr float TubeTop = 62, TubeTall = 78;
	/** The picture of the grain goes from dark to light, and the ink before it is this much brighter. */
	constexpr float GrainLight = 1.6f;

	/** The ground as it looks by day. */
	const FLinearColor Sunlight(1.34f, 1.14f, 0.96f);

	FLinearColor Ink(const TCHAR* Hex, float Alpha = 1) { return FKraterLook::Ink(Hex).CopyWithNewOpacity(Alpha); }

	/** Where smaller letters begin that stand on one line with bigger ones. */
	float Beside(float Top, float Big, float Small) { return Top + 0.85f * (Big - Small); }

	/** A number from 0 to 1 that is always the same for the same place in a row. */
	float Dice(int32 Nth, int32 Kind) { return FMath::Frac(FMath::Abs(FMath::Sin(Nth * 12.9898f + Kind * 78.233f)) * 43758.547f); }

	/** Light from the upper left on rough ground, around 1. */
	float Shade(float X, float Y, float Size)
	{
		const auto Height = [Size](float AtX, float AtY)
		{
			float Sum = 0;
			for (float Lump = Size, Part = 1; Part > 0.1f; Lump /= 2, Part *= 0.6f)
			{
				Sum += Part * FMath::PerlinNoise2D(FVector2D(AtX / Lump + 7.3f, AtY / Lump + 3.1f));
			}
			return Sum * Size * 0.16f;
		};
		return FMath::Clamp(1 + (Height(X + 1, Y) - Height(X - 1, Y)) + (Height(X, Y + 1) - Height(X, Y - 1)), 0.5f, GrainLight);
	}

	UTexture2D* MakePicture(const TArray<FColor>& Texels, int32 Wide, int32 Tall)
	{
		UTexture2D* Picture = UTexture2D::CreateTransient(Wide, Tall, PF_B8G8R8A8);
		Picture->SRGB = true;
		Picture->NeverStream = true;
		FTexture2DMipMap& Whole = Picture->GetPlatformData()->Mips[0];
		FMemory::Memcpy(Whole.BulkData.Lock(LOCK_READ_WRITE), Texels.GetData(), Texels.Num() * sizeof(FColor));
		Whole.BulkData.Unlock();
		Picture->UpdateResource();
		return Picture;
	}

	/** One of the things on the belt, with a dark edge that lets it be seen before any ground. */
	void PaintFigure(FKraterPen& Pen, int32 Figure, float X, float Y, float Size, float Fade)
	{
		constexpr float Thick = 2.4f;
		const int32 Under = Pen.Layer;
		for (const bool bEdge : { true, false })
		{
			for (const FKraterFigureLine& Stroke : SKraterFigure::GetStrokes(Figure))
			{
				TArray<FVector2f> Points = Stroke.Points;
				for (FVector2f& Point : Points)
				{
					Point = FVector2f(X, Y) + Point * Size / 100;
				}
				Pen.Layer = Under + !bEdge;
				Pen.Line(MoveTemp(Points), bEdge ? Ink(FKraterLook::Dark) : Ink(Stroke.bBright ? FKraterLook::Orange : FKraterLook::Cream, Fade), bEdge ? Thick + 6 : Thick);
			}
		}
	}

	/** Three blades that grow out of one place. */
	void PaintCrystal(FKraterPen& Pen, const FVector2f& Foot, float Size, const FLinearColor& Colour, int32 Nth)
	{
		for (int32 Blade = 0; Blade < 3; Blade++)
		{
			const float Angle = (Blade - 1) * 0.62f + (Dice(Nth, Blade) - 0.5f) * 0.3f, Long = Size * (Blade == 1 ? 1.25f : 0.85f);
			const FVector2f Up(FMath::Sin(Angle), -FMath::Cos(Angle)), Side(-Up.Y * Size * 0.32f, Up.X * Size * 0.32f);
			const FVector2f Neck = Up * Long * 0.66f, Point = Foot + Up * Long;
			Pen.Fill({ Foot - Side, Foot - Side + Neck, Point }, { Foot, Foot + Neck, Point }, Colour);
			Pen.Fill({ Foot, Foot + Neck, Point }, { Foot + Side, Foot + Side + Neck, Point }, FLinearColor(Colour.R * 0.35f, Colour.G * 0.35f, Colour.B * 0.35f));
		}
	}
}

void SKraterGauges::Construct(const FArguments& Args)
{
	Core.SetResourceObject(Args._Core);
	Grain.SetResourceObject(Args._Grain);
	SetCanTick(false);
	SetVisibility(EVisibility::HitTestInvisible);
}

UTexture2D* SKraterGauges::PaintCore()
{
	constexpr int32 Fine = 2, Wide = int32(CoreWide) * Fine;
	const int32 Tall = FMath::CeilToInt32(Bed * Metre * Fine);
	TArray<float> Breaks; // where it broke as it was drawn
	for (float Y = 0; Y < Tall; Y += FMath::Lerp(50, 120, Dice(Breaks.Num(), 1)) * Fine)
	{
		Breaks.Add(Y);
	}
	TArray<FColor> Texels;
	Texels.Reserve(Wide * Tall);
	for (int32 Y = 0; Y < Tall; Y++)
	{
		for (int32 X = 0; X < Wide; X++)
		{
			const float Across = (X + 0.5f) / Wide * 2 - 1, Down = (Y + 0.5f) / (Metre * Fine);
			const float Round = 0.22f + 1.05f * FMath::Pow(FMath::Sqrt(FMath::Clamp(1 - FMath::Square(Across + 0.28f) / 1.7f, 0.f, 1.f)), 1.6f);
			FLinearColor Colour = AKraterGround::GetStrata(-Down - 0.12 * FMath::Sin(Across * 2.2)) * Sunlight * (Round * Shade(X, Y, 18 * Fine));
			for (int32 N = 1; N < Breaks.Num(); N++)
			{
				const float Off = Y - Breaks[N] - (Across * (Dice(N, 2) - 0.5f) * 10 + FMath::Sin(Across * 5 + N) * 1.2f) * Fine;
				Colour *= FMath::Clamp(FMath::Abs(Off) / (1.5f * Fine), 0.06f, 1.f) * (1 + 0.35f * FMath::Exp(-FMath::Square((Off - 3.2f * Fine) / (1.4f * Fine))));
			}
			Colour += FLinearColor(1, 1, 1, 0) * 0.055f * FMath::Exp(-FMath::Square((Across + 0.42f) / 0.13f));
			Colour.A = 1;
			Texels.Add(Colour.ToFColorSRGB());
		}
	}
	return MakePicture(Texels, Wide, Tall);
}

UTexture2D* SKraterGauges::PaintGrain()
{
	constexpr int32 Fine = 2, Wide = int32(GlassWide) * Fine, Tall = int32(GlassTall) * Fine;
	TArray<FColor> Texels;
	Texels.Reserve(Wide * Tall);
	for (int32 Y = 0; Y < Tall; Y++)
	{
		for (int32 X = 0; X < Wide; X++)
		{
			const float Light = Shade(X, Y, 11 * Fine) / GrainLight;
			Texels.Add(FLinearColor(Light, Light, Light).ToFColorSRGB());
		}
	}
	return MakePicture(Texels, Wide, Tall);
}

TArray<TPair<int32, float>> SKraterGauges::Stack(const FKraterLoad& Bag, double Cap)
{
	float Ground = 0;
	for (const float Kilos : Bag.Ground)
	{
		Ground += Kilos;
	}
	const float Full = FMath::Clamp(Bag.Kg / FMath::Max(Cap, 1.0), 0.0, 1.0);
	TArray<TPair<int32, float>> Parts;
	for (int32 Layer = 0; Layer < UE_ARRAY_COUNT(Bag.Ground) && Full > 0; Layer++)
	{
		if (Bag.Ground[Layer] > 0)
		{
			Parts.Emplace(Layer, Full * Bag.Ground[Layer] / Ground);
		}
	}
	if (Parts.IsEmpty() && Full > 0) // crystals alone
	{
		Parts.Emplace(EKraterLayer::Dust, Full);
	}
	return Parts;
}

void SKraterGauges::PaintDepth(FKraterPen& Pen) const
{
	constexpr float Shortest = 4; // or it would not look like a core. All of this is dust, which lies open
	const FLinearColor Edge = Ink(FKraterLook::Dark), Cream = Ink(FKraterLook::Cream);
	const float Long = (Now.Shells.IsEmpty() ? FMath::Clamp(Now.Deepest, Shortest, Bed) : Now.Shells.Last().Value) * Metre, Right = CoreLeft + CoreWide;
	Pen.Write(Now.Clock, CoreLeft - 4, 24, FKraterLook::Letters(EKraterLetters::Regular, 22, FKraterLook::Rim), Cream);

	constexpr float Teeth[] = { -5, 1, -4, 3, -2, 5, 1, -3, 4, -1, -5 };
	TArray<FVector2f> Upper, Lower;
	for (int32 N = 0; N < UE_ARRAY_COUNT(Teeth); N++)
	{
		const float X = CoreLeft + CoreWide * N / (UE_ARRAY_COUNT(Teeth) - 1);
		Upper.Emplace(X, CoreTop);
		Lower.Emplace(X, CoreTop + Long + Teeth[N]);
	}
	TArray<FVector2f> Round = Lower;
	Round.Insert(Upper[0], 0);
	Round.Append({ Upper.Last(), Upper[0], Lower[0] });
	Pen.Line(MoveTemp(Round), Edge, 7);
	if (Now.Shells.IsEmpty())
	{
		Pen.Fill(Upper, Lower, FLinearColor::White, &Core, FBox2f(FVector2f(CoreLeft, CoreTop), FVector2f(Right, CoreTop + Bed * Metre)));
	}
	TArray<FVector2f> High = Upper;
	for (int32 Shell = 0; Shell < Now.Shells.Num(); Shell++)
	{
		TArray<FVector2f> Low = Lower;
		for (int32 N = 0; N < Low.Num() && Shell < Now.Shells.Num() - 1; N++)
		{
			Low[N].Y = FMath::Min(Low[N].Y, CoreTop + Now.Shells[Shell].Value * Metre + 1.2f * FMath::Sin(N * 0.9f + Shell));
		}
		Pen.Fill(High, Low, AKraterGround::GetPaint(Now.Shells[Shell].Key) * Sunlight * (GrainLight * 1.1f), &Grain, FBox2f(FVector2f(CoreLeft, CoreTop), FVector2f(CoreLeft + GlassWide, CoreTop + GlassTall * 2)));
		High = MoveTemp(Low);
	}
	Pen.Line({ Upper[0], Upper.Last() }, Ink(TEXT("ffb27a")), 3);

	const float Mine = CoreTop + FMath::Clamp(Now.Depth, 0.f, Bed) * Metre;
	TArray<FVector2f> Taken; // how far to the right each height is written on already
	const auto FreeAt = [&Taken](float Y, float X)
	{
		for (const FVector2f& Each : Taken)
		{
			X = FMath::Abs(Each.Y - Y) < 28 ? FMath::Max(X, Each.X + 14) : X;
		}
		return X;
	};
	const float Number = Pen.Write(FString::Printf(TEXT("%.0f m"), Now.Depth), Right + 36, Mine - 17, FKraterLook::Letters(EKraterLetters::Heavy, 32, FKraterLook::Rim), Cream);
	const float Name = Pen.Write(Now.Layer, Right + 36 + Number + 11, Beside(Mine - 17, 32, 22), FKraterLook::Letters(EKraterLetters::Regular, 22, FKraterLook::Rim), Cream);
	Taken.Emplace(Right + 47 + Number + Name, Mine);
	constexpr const TCHAR* Inks[] = { TEXT("8dff6b"), TEXT("ff9fe0"), TEXT("0fcdb9") };
	for (int32 N = 0; N < Now.Friends.Num(); N++)
	{
		const float Y = CoreTop + FMath::Clamp(Now.Friends[N].Depth, 0.f, Bed) * Metre, X = FreeAt(Y, Right + 22);
		Pen.Tip(Right - 7, Y, 22, 16, Ink(Inks[N % UE_ARRAY_COUNT(Inks)]), false);
		Taken.Emplace(X + Pen.Write(Now.Friends[N].Name, X, Y - 11, FKraterLook::Letters(EKraterLetters::Regular, 19, FKraterLook::Rim), Cream), Y);
	}
	Pen.Tip(Right - 7, Mine, 33, 24, Ink(FKraterLook::Orange), false);
}

void SKraterGauges::PaintPack(FKraterPen& Pen, float Tall) const
{
	const float Left = 40, Top = Tall - 40 - 178;
	const FLinearColor Cream = Ink(FKraterLook::Cream), Edge = Ink(FKraterLook::Dark);
	const float Beat = FMath::Fmod(FPlatformTime::Seconds(), 1.0) < 0.65 ? 1.f : 0.45f;
	Pen.Draw(FKraterLook::Drawing(TEXT("Pack")), Left, Top, 206, 178);

	for (const float Middle : { 18.f, 166.f })
	{
		const float Level = TubeTall * FMath::Clamp(Now.Fuel, 0.f, 1.f);
		Pen.Box(Left + Middle - 8, Top + TubeTop + TubeTall - Level, 16, Level, Now.bFuelCalls ? Ink(TEXT("ff4a2b"), Beat) : Ink(TEXT("ffd257")), FVector4(3, 3, 3, 3));
		Pen.Box(Left + Middle - 5, Top + TubeTop + 3, 3, TubeTall - 6, FLinearColor(1, 1, 1, 0.28f));
	}
	if (Now.Home > 0) // what the way home takes
	{
		const float Y = Top + TubeTop + TubeTall * (1 - FMath::Min(Now.Home, 1.f));
		Pen.Line({ { Left + 158, Y }, { Left + 174, Y } }, Cream, 3);
		const FVector2f Point(Left + 184, Y), High(Left + 197, Y - 8), Low(Left + 197, Y + 8);
		Pen.Line({ Point, High, Low, Point, High }, Edge, 6);
		Pen.Fill({ Point, High }, { Point, Low }, Cream);
	}
	const int32 Lit = FMath::CeilToInt32(FMath::Clamp(Now.Charge, 0.f, 1.f) * 4);
	for (int32 N = 0; N < 4; N++)
	{
		const FLinearColor Cell = N >= Lit ? Ink(TEXT("3a2a22")) : !Now.bLampOn ? Ink(TEXT("5f7a84")) : Now.bChargeCalls ? Ink(TEXT("ff4a2b"), Beat) : Ink(TEXT("c8f3ff"));
		Pen.Box(Left + 64 + N * 13.5f, Top + 27, 10, 12, Cell, FVector4(2, 2, 2, 2));
	}

	const TArray<TPair<int32, float>> Parts = Stack(Now.Bag, Now.BagCap);
	const FVector2f Corner(Left + GlassLeft, Top + GlassTop), Size(GlassWide, GlassTall);
	constexpr int32 Columns = 20;
	float Under = 0;
	TArray<FVector2f> Lower;
	const auto Inset = [](float X) // how far the round corners reach into the glass here
	{
		const float Out = FMath::Max(0.f, GlassRound - FMath::Min(X, GlassWide - X));
		return GlassRound - FMath::Sqrt(FMath::Square(GlassRound) - Out * Out);
	};
	for (int32 N = 0; N <= Columns; N++)
	{
		const float X = GlassWide * N / Columns;
		Lower.Add(Corner + FVector2f(X, GlassTall - Inset(X)));
	}
	for (int32 Part = 0; Part < Parts.Num(); Part++)
	{
		Under += Parts[Part].Value;
		TArray<FVector2f> Upper;
		for (int32 N = 0; N <= Columns; N++)
		{
			const float X = GlassWide * N / Columns, Wave = 2.2f * FMath::Sin(X * 0.11f + Parts[Part].Key * 2) + 1.1f * FMath::Sin(X * 0.27f + Parts[Part].Key);
			Upper.Emplace(Corner.X + X, FMath::Clamp(Corner.Y + GlassTall * (1 - Under) + Wave * FMath::Min(1.f, Under * 12), Corner.Y + Inset(X), Lower[N].Y));
		}
		Pen.Fill(Upper, Lower, AKraterGround::GetPaint(Parts[Part].Key) * Sunlight * (GrainLight * 1.1f), &Grain, FBox2f(Corner, Corner + Size));
		Lower = MoveTemp(Upper);
	}
	float Crystals = 0;
	for (const float Count : Now.Bag.Crystals)
	{
		Crystals += Count;
	}
	const int32 Shown = FMath::Min(6, FMath::CeilToInt32(Crystals));
	for (int32 N = 0, Kind = 0; N < Shown; N++)
	{
		float Past = Now.Bag.Crystals[0];
		for (Kind = 0; Kind + 1 < UE_ARRAY_COUNT(Now.Bag.Crystals) && Past < Crystals * (N + 0.5f) / Shown; )
		{
			Past += Now.Bag.Crystals[++Kind];
		}
		const float Deep = FMath::Max(9.f, (GlassTall * Under - 8) * (0.12f + 0.76f * Dice(N, 5)));
		PaintCrystal(Pen, Corner + FVector2f(11 + (GlassWide - 22) * FMath::Frac(0.31f + N * 0.382f), FMath::Max(14.f, GlassTall - Deep + 4)), 9, AKraterGround::GetCrystalColour(Kind), N);
	}
	Pen.Line({ Corner + FVector2f(5, 6), Corner + FVector2f(5, GlassTall - 8) }, FLinearColor(1, 1, 1, 0.22f), 4);

	const float Text = Left + 218, Line = Tall - 88;
	const bool bFull = Now.Bag.Kg > Now.BagCap * 0.99;
	const float Kilos = Pen.Write(KraterText::Amount(Now.Bag.Kg + 0.5), Text, Line, FKraterLook::Letters(EKraterLetters::Heavy, 36, FKraterLook::Rim), Ink(bFull ? FKraterLook::Warn : FKraterLook::Cream));
	Pen.Write(FString::Printf(TEXT("/ %s kg"), *KraterText::Amount(Now.BagCap)), Text + Kilos + 8, Beside(Line, 36, 22), FKraterLook::Letters(EKraterLetters::Regular, 22, FKraterLook::Rim), Cream);
	Pen.Write(Now.Spot, Text, Line - 34, FKraterLook::Letters(EKraterLetters::Regular, 22, FKraterLook::Rim), Cream);
}

void SKraterGauges::PaintBelt(FKraterPen& Pen, const FVector2f& Size) const
{
	constexpr int32 Keys = UE_ARRAY_COUNT(Now.Pockets) - 1;
	const int32 Shown = Now.Pockets[Keys].Figure == INDEX_NONE ? Keys : Keys + 1;
	constexpr float Step = 96;
	const float Long = Step * Shown + 36;
	const float Left = (Size.X - Long) / 2, Top = Size.Y - 72;
	Pen.Draw(FKraterLook::Drawing(TEXT("Strap")), Left - 3, Top + 27, Long + 6, 36);
	for (int32 N = 0; N < Shown; N++)
	{
		const FKraterGauges::FPocket& Pocket = Now.Pockets[N];
		const float Middle = Left + 18 + Step * (N + 0.5f);
		if (Pocket.Figure != INDEX_NONE)
		{
			PaintFigure(Pen, Pocket.Figure, Middle - 34, Top - (Pocket.bInHand ? 34 : 12), 68, Pocket.Count == 0 || Pocket.Shut > 0 ? 0.4f : 1);
		}
		const FVector4 Round(0, 0, 8, 8);
		Pen.Box(Middle - 27, Top + 28, 54, 36, Ink(FKraterLook::Dark), FVector4(2, 2, 10, 10));
		Pen.Box(Middle - 25, Top + 30, 50, 32, Ink(Pocket.bInHand ? FKraterLook::Orange : TEXT("5a392a")), Round);
		if (Pocket.Shut > 0) // it fills up as it gets ready
		{
			const float Ready = 32 * (1 - Pocket.Shut);
			Pen.Box(Middle - 25, Top + 62 - Ready, 50, Ready, Ink(TEXT("94602f")), Round);
			Pen.Write(FString::FromInt(Pocket.Seconds), Middle, Top + 2, FKraterLook::Letters(EKraterLetters::Heavy, 30, FKraterLook::Rim), Ink(FKraterLook::Cream), 0.5f);
		}
		if (N < Keys)
		{
			Pen.Write(FString::FromInt(N + 1), Middle, Top + 36, FKraterLook::Letters(EKraterLetters::Bold, 20), Ink(Pocket.bInHand ? FKraterLook::Dark : TEXT("f0cfa6")), 0.5f);
		}
		if (Pocket.Count > 0)
		{
			Pen.Write(FString::FromInt(Pocket.Count), Middle + 38, Top + 1, FKraterLook::Letters(EKraterLetters::Bold, 22, FKraterLook::Rim), Ink(FKraterLook::Cream), 0.5f);
		}
	}
}

void SKraterGauges::PaintRight(FKraterPen& Pen, float Wide) const
{
	const float Right = Wide - 40;
	const FLinearColor Cream = Ink(FKraterLook::Cream);
	const float Unit = Pen.Write(TEXT("para"), Right, Beside(26, 46, 25), FKraterLook::Letters(EKraterLetters::Regular, 25, FKraterLook::Rim), Cream, 1);
	Pen.Write(Now.Money, Right - Unit - 9, 26, FKraterLook::Letters(EKraterLetters::Heavy, 46, FKraterLook::Rim), Cream, 1);
	Pen.Keys(Now.Goal, Right, 80, 22, Now.bGoalCalls ? EKraterLetters::Bold : EKraterLetters::Regular, 1, Now.bGoalCalls ? FKraterLook::Warn : FKraterLook::Cream);
	Pen.Keys(Now.Crew, Right, 132, 21, EKraterLetters::Regular, 1);
}

int32 SKraterGauges::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const
{
	const FVector2f Size(Geometry.GetLocalSize());
	const FLinearColor Cream = Ink(FKraterLook::Cream);
	FKraterPen Pen{ Out, Geometry, Layer };
	if (Now.Coming)
	{
		const float Left = Size.X / 2 - 210, Y = Size.Y / 2;
		Pen.Box(0, 0, Size.X, Size.Y, Ink(TEXT("1a0c06")));
		Pen.Write(TEXT("Arkadaşının çukuru geliyor"), Size.X / 2, Y - 60, FKraterLook::Letters(EKraterLetters::Bold, 34), Cream, 0.5f);
		Pen.Box(Left, Y, 420, 14, Ink(TEXT("3a241b")), FVector4(7, 7, 7, 7));
		Pen.Box(Left, Y, FMath::Max(14.f, 420 * *Now.Coming), 14, Ink(FKraterLook::Orange), FVector4(7, 7, 7, 7));
		Pen.Write(FString::Printf(TEXT("%%%d"), FMath::FloorToInt32(*Now.Coming * 100)), Size.X / 2, Y + 32, FKraterLook::Letters(EKraterLetters::Regular, 25), Cream, 0.5f);
	}
	else if (Now.bPlaying)
	{
		const FVector2f Middle = Size / 2;
		Pen.Box(Middle.X - 5, Middle.Y - 5, 10, 10, Ink(FKraterLook::Dark, 0.6f), FVector4(5, 5, 5, 5));
		Pen.Box(Middle.X - 3, Middle.Y - 3, 6, 6, FLinearColor::White, FVector4(3, 3, 3, 3));
		PaintDepth(Pen);
		PaintRight(Pen, Size.X);
		PaintPack(Pen, Size.Y);
		PaintBelt(Pen, Size);
		Pen.Keys(Now.Prompt, Middle.X, Size.Y * 0.765f, 25, EKraterLetters::Regular, 0.5f);
		if (Now.Dark > 0)
		{
			Pen.Box(0, 0, Size.X, Size.Y, FLinearColor(0, 0, 0, Now.Dark));
		}
		Pen.Write(Now.Notice, Middle.X, Middle.Y - 132, FKraterLook::Letters(EKraterLetters::Bold, 34, FKraterLook::Rim + 1), Ink(Now.bNoticeBad ? FKraterLook::Warn : FKraterLook::Cream), 0.5f);
	}
	for (int32 N = 0; N < Now.Pace.Num(); N++)
	{
		const FSlateFontInfo Face = FKraterLook::Letters(EKraterLetters::Regular, 20, FKraterLook::Rim);
		Pen.Write(Now.Pace[N].Key, Size.X - 150, 196 + N * 27, Face, Cream, 1);
		Pen.Write(Now.Pace[N].Value, Size.X - 40, 196 + N * 27, Face, Cream, 1);
	}
	return Pen.Layer;
}
