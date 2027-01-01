#include "SKraterGauges.h"
#include "KraterDance.h"
#include "KraterField.h"
#include "KraterGround.h"
#include "KraterText.h"
#include "SKraterFigure.h"
#include "Engine/Texture2D.h"
#include "Rendering/DrawElements.h"

namespace
{
	/** The picture of the core, and the length of a metre of it. */
	constexpr float CoreWide = 34, Metre = 11.6f, Bed = float(FKraterField::BedDepth);
	/** The picture of the grain. */
	constexpr float GrainWide = 80, GrainTall = 100;
	/** How far the plates stay from the edges of the view. */
	constexpr float Margin = 26;
	/** The ruler, and on it the marks of the crater floor and of the deepest place. */
	constexpr float RulerTop = 24, RulerWide = 48, RulerTall = 500, Floor = 62, Lowest = 492;
	/** The plates at the bottom, without the tabs that stand up from them. */
	constexpr float PackWide = 470, PackTall = 177, BeltLeft = Margin + PackWide + 16, BeltWide = 468, BeltTall = 133, BeltStep = 98;

	/** The outline of the drawn pack: how far its top and its bottom are down, at places from its left side to its middle. The other half is the same. */
	struct FSide { float X, Top, Bottom; };
	constexpr FSide Outline[] = { { 18, 128, 138 }, { 20, 114, 146 }, { 24, 95, 154 }, { 28, 81, 158 }, { 32, 57, 160 }, { 36, 39, 161 }, { 40, 29, 161 }, { 46, 22, 161 }, { 80.5f, 21, 161 } };
	constexpr float LinesWide = 161, LinesTall = 164, GroundTop = 21, GroundFoot = 161;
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

	/** A thing on the belt that is not in the hand, as it is drawn on the plate. */
	void PaintFigure(FKraterPen& Pen, int32 Figure, float X, float Y, float Size, float Fade)
	{
		const int32 Under = Pen.Layer;
		for (const FKraterFigureLine& Stroke : SKraterFigure::GetStrokes(Figure))
		{
			TArray<FVector2f> Points = Stroke.Points;
			for (FVector2f& Point : Points)
			{
				Point = FVector2f(X, Y) + Point * Size / 100;
			}
			Pen.Layer = Under;
			Pen.Line(MoveTemp(Points), Ink(FKraterLook::Cream, Fade), 2.4f);
		}
	}

	/** Letters that get smaller until they fit into this width. */
	FSlateFontInfo Fit(const FString& Text, EKraterLetters Weight, float Size, float Room)
	{
		return FKraterLook::Letters(Weight, FMath::Min(Size, Size * Room / FMath::Max(1.f, FKraterPen::Measure(Text, FKraterLook::Letters(Weight, Size)))));
	}

	/** One second light, half a second dim: for what asks to be looked at. */
	float Beat() { return FMath::Fmod(FPlatformTime::Seconds(), 1.0) < 0.65 ? 1.f : 0.45f; }

	/** A gauge that is full at 1, in a drawn frame. */
	void PaintBar(FKraterPen& Pen, float X, float Y, float Wide, float Tall, float Share, const FLinearColor& Colour)
	{
		Pen.Box(X, Y, Wide, Tall, Ink(FKraterLook::Cream));
		Pen.Box(X + 2, Y + 2, Wide - 4, Tall - 4, Ink(TEXT("0c2f2d")));
		Pen.Box(X + 2, Y + 2, (Wide - 4) * FMath::Clamp(Share, 0.f, 1.f), Tall - 4, Colour);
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
	constexpr int32 Fine = 2, Wide = int32(GrainWide) * Fine, Tall = int32(GrainTall) * Fine;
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

FName SKraterGauges::GetHeld(int32 Figure, int32 Tool)
{
	switch (Figure)
	{
	case EKraterFigure::Shovel: case EKraterFigure::Drill: case EKraterFigure::Cutter: return *FString::Printf(TEXT("HeldTool%d"), Tool);
	case EKraterFigure::Lamp: return TEXT("HeldLamp");
	case EKraterFigure::Mirror: return TEXT("HeldMirror");
	case EKraterFigure::Hoist: return TEXT("HeldHoist");
	case EKraterFigure::Belt: return TEXT("HeldBelt");
	case EKraterFigure::Shaker: return TEXT("HeldShaker");
	case EKraterFigure::Bore: return TEXT("HeldBore");
	case EKraterFigure::Mole: return TEXT("HeldMole");
	case EKraterFigure::Gate: return TEXT("HeldGate");
	case EKraterFigure::Nest: return TEXT("HeldNest");
	case EKraterFigure::Catcher: return TEXT("HeldCatcher");
	case EKraterFigure::Laser: return TEXT("HeldLaser");
	case EKraterFigure::Bridge: return TEXT("HeldBridge");
	default: return NAME_None;
	}
}

void SKraterGauges::PaintLayers(FKraterPen& Pen, float Zero, float Unit, float Down) const
{
	constexpr float Left = Margin + 11.5f, Right = Left + 9;
	const float Foot = Zero + Down * Unit;
	if (Now.Shells.IsEmpty())
	{
		Pen.Fill({ { Left, Zero }, { Right, Zero } }, { { Left, Foot }, { Right, Foot } }, FLinearColor::White, &Core, FBox2f(FVector2f(Left, Zero), FVector2f(Right, Zero + Bed * Unit)));
		return;
	}
	float High = Zero;
	for (const TPair<int32, float>& Shell : Now.Shells)
	{
		const float Low = FMath::Min(Zero + Shell.Value * Unit, Foot);
		if (Low > High)
		{
			Pen.Fill({ { Left, High }, { Right, High } }, { { Left, Low }, { Right, Low } }, AKraterGround::GetPaint(Shell.Key) * Sunlight * (GrainLight * 1.1f), &Grain, FBox2f(FVector2f(Left, Zero), FVector2f(Left + GrainWide, Zero + GrainTall * 5)));
		}
		High = FMath::Max(High, Low);
	}
}

void SKraterGauges::PaintDepth(FKraterPen& Pen) const
{
	const FLinearColor Cream = Ink(FKraterLook::Cream), Dark = Ink(FKraterLook::Dark);
	// In the pit the ruler shows more as the crew gets deeper, down to the bedrock
	const float Range = !Now.Shells.IsEmpty() ? Now.Shells.Last().Value : Now.Deepest <= 18 ? 20.f : Now.Deepest <= 38 ? 40.f : Bed;
	const float Unit = (Lowest - Floor) / Range, Down = FMath::Clamp(Now.Shells.IsEmpty() ? Now.Deepest : Range, 0.f, Range);
	const auto At = [&](float Depth) { return Floor + FMath::Clamp(Depth, 0.f, Range) * Unit; };
	Pen.Draw(FKraterLook::Drawing(TEXT("Ruler")), Margin, RulerTop, RulerWide, RulerTall);
	PaintLayers(Pen, Floor, Unit, Down);
	constexpr float Spine = Margin + 23;
	Pen.Box(Spine, Floor, 2, Down * Unit, Cream);
	for (float Y = Floor + Down * Unit + 5; Y < Lowest; Y += 11) // nobody has been there yet
	{
		Pen.Box(Spine, Y, 2, FMath::Min(6.f, Lowest - Y), Cream);
	}
	for (int32 Metres = 0; Metres <= FMath::FloorToInt32(Range); Metres++)
	{
		const bool bBeen = Metres <= Down + 0.5f;
		if (bBeen || Metres % 5 == 0)
		{
			Pen.Box(Spine, At(Metres) - 1, Metres % 10 == 0 ? 14 : Metres % 5 == 0 ? 11 : 7, 2, Cream.CopyWithNewOpacity(bBeen ? 1 : 0.55f));
		}
	}

	const float Mine = At(Now.Depth);
	// The friends' tags stand at their depth, or as near to it as the tags between them and the own one leave room, with a line to the right place
	struct FTag { const FKraterGauges::FFriend* Who; float Middle, Tall; };
	TArray<FTag> Tags;
	TArray<const FKraterGauges::FFriend*> Above, Below;
	for (const FKraterGauges::FFriend& Friend : Now.Friends)
	{
		(Friend.Depth < Now.Depth ? Above : Below).Add(&Friend);
	}
	constexpr float Own = 92, Gap = 3;
	const auto TallOf = [](const FKraterGauges::FFriend& Friend) { return Friend.Depth < 0.5f ? 50.f : 72.f; };
	Above.Sort([](const FKraterGauges::FFriend& A, const FKraterGauges::FFriend& B) { return A.Depth > B.Depth; }); // the nearest first
	float Edge = Mine - Own / 2 - Gap;
	for (const FKraterGauges::FFriend* Friend : Above)
	{
		const float Tall = TallOf(*Friend), Middle = FMath::Min(At(Friend->Depth), Edge - Tall / 2);
		if (Middle - Tall / 2 < 6) // no room up there
		{
			Below.Add(Friend);
			continue;
		}
		Tags.Add({ Friend, Middle, Tall });
		Edge = Middle - Tall / 2 - Gap;
	}
	Below.Sort([](const FKraterGauges::FFriend& A, const FKraterGauges::FFriend& B) { return A.Depth < B.Depth; });
	Edge = Mine + Own / 2 + Gap;
	for (const FKraterGauges::FFriend* Friend : Below)
	{
		const float Tall = TallOf(*Friend), Middle = FMath::Max(At(Friend->Depth), Edge + Tall / 2);
		Tags.Add({ Friend, Middle, Tall });
		Edge = Middle + Tall / 2 + Gap;
	}
	constexpr float TagLeft = Margin + RulerWide - 4;
	for (const FTag& Label : Tags)
	{
		const float Y = At(Label.Who->Depth);
		if (FMath::Abs(Y - Label.Middle) > 4)
		{
			for (const bool bEdge : { true, false })
			{
				Pen.Line({ { Spine + 14, Y }, { TagLeft - 8, Y }, { TagLeft + 6, Label.Middle } }, bEdge ? Dark : Cream, bEdge ? 6 : 2.5f);
			}
		}
		const FSlateFontInfo Face = FKraterLook::Letters(EKraterLetters::Bold, 24);
		const FString Depth = FString::Printf(TEXT("%.0f m"), Label.Who->Depth);
		const float Wide = FMath::Max(98.f, FMath::Max(FKraterPen::Measure(Label.Who->Name, Face), FKraterPen::Measure(Depth, Face)) + 34);
		Pen.Plate(FKraterLook::Drawing(TEXT("FriendTag")), TagLeft, Label.Middle - Label.Tall / 2, Wide, Label.Tall, 100, 24, 24);
		const bool bTwo = Label.Tall > 60;
		Pen.Write(Label.Who->Name, TagLeft + Wide / 2, Label.Middle - (bTwo ? 25 : 12), Face, Cream, 0.5f);
		if (bTwo)
		{
			Pen.Write(Depth, TagLeft + Wide / 2, Label.Middle + 1, Face, Cream, 0.5f);
		}
	}

	const FString Depth = FString::Printf(TEXT("%.0f m"), Now.Depth);
	const FSlateFontInfo Big = FKraterLook::Letters(EKraterLetters::Heavy, 40), Small = FKraterLook::Letters(EKraterLetters::Bold, 26);
	constexpr float Neck = 44; // with the bolts, over the ruler
	const float Wide = FMath::Max(160.f, FMath::Max(FKraterPen::Measure(Depth, Big), FKraterPen::Measure(Now.Layer, Small)) + Neck + 30);
	Pen.Plate(FKraterLook::Drawing(TEXT("DepthTag")), Margin - 2, Mine - Own / 2, Wide, Own, 160, 56, 30);
	const float Middle = Margin - 2 + Neck + (Wide - Neck) / 2 - 3;
	Pen.Write(Depth, Middle, Mine - 37, Big, Dark, 0.5f);
	Pen.Write(Now.Layer, Middle, Mine + 7, Small, Dark, 0.5f);
}

void SKraterGauges::PaintPack(FKraterPen& Pen, float Tall) const
{
	const FLinearColor Cream = Ink(FKraterLook::Cream), Orange = Ink(FKraterLook::Orange), Dark = Ink(FKraterLook::Dark);
	const float Left = Margin, Top = Tall - Margin - PackTall;
	Pen.Draw(FKraterLook::Drawing(TEXT("PackPlate")), Left, Top, PackWide, PackTall);

	// The ground lies in the drawn pack
	constexpr float Scale = 0.93f;
	constexpr int32 Columns = 40;
	const FVector2f Corner(Left + 26, Top + 14);
	const auto Place = [&Corner](float X, float Y) { return Corner + FVector2f(X, Y) * Scale; };
	const auto Side = [](float X) // how far down the outline is here
	{
		X = FMath::Min(X, LinesWide - X);
		int32 N = 1;
		while (N + 1 < UE_ARRAY_COUNT(Outline) && Outline[N].X < X) { N++; }
		const float Share = FMath::Clamp((X - Outline[N - 1].X) / (Outline[N].X - Outline[N - 1].X), 0.f, 1.f);
		return FVector2f(FMath::Lerp(Outline[N - 1].Top, Outline[N].Top, Share), FMath::Lerp(Outline[N - 1].Bottom, Outline[N].Bottom, Share));
	};
	const auto Across = [](int32 N) { return FMath::Lerp(Outline[0].X, LinesWide - Outline[0].X, float(N) / Columns); };
	const TArray<TPair<int32, float>> Parts = Stack(Now.Bag, Now.BagCap);
	const bool bFull = Now.Bag.Kg > Now.BagCap * 0.99;
	float Under = 0;
	TArray<FVector2f> Lower;
	for (int32 N = 0; N <= Columns; N++)
	{
		Lower.Add(Place(Across(N), Side(Across(N)).Y));
	}
	for (const TPair<int32, float>& Part : Parts)
	{
		Under += Part.Value;
		TArray<FVector2f> Upper;
		for (int32 N = 0; N <= Columns; N++)
		{
			const float X = Across(N), Wave = 3.2f * FMath::Sin(X * 0.075f + Part.Key * 2) + 1.4f * FMath::Sin(X * 0.21f + Part.Key);
			const float Y = GroundFoot - (GroundFoot - GroundTop) * Under + Wave * FMath::Min(1.f, Under * 12);
			Upper.Emplace(Place(X, 0).X, FMath::Min(Place(X, FMath::Max(Y, Side(X).X)).Y, Lower[N].Y));
		}
		Pen.Fill(Upper, Lower, AKraterGround::GetPaint(Part.Key) * Sunlight * (GrainLight * 1.1f), &Grain, FBox2f(Corner, Corner + FVector2f(GrainWide, GrainTall) * 2));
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
		const float Deep = FMath::Max(9.f, ((GroundFoot - GroundTop) * Under - 14) * (0.12f + 0.76f * Dice(N, 5)));
		PaintCrystal(Pen, Place(38 + 85 * FMath::Frac(0.31f + N * 0.382f), GroundFoot - Deep), 10, AKraterGround::GetCrystalColour(Kind), N);
	}
	if (bFull)
	{
		Pen.Draw(FKraterLook::Drawing(TEXT("Rocks")), Corner.X + LinesWide * Scale / 2 - 60, Corner.Y - 16, 120, 56);
	}
	Pen.Draw(FKraterLook::Drawing(TEXT("PackLines")), Corner.X, Corner.Y, LinesWide * Scale, LinesTall * Scale);
	if (bFull)
	{
		const float Y = Corner.Y + 84;
		Pen.Draw(FKraterLook::Drawing(TEXT("FullSign")), Corner.X + LinesWide * Scale / 2 - 70, Y, 140, 45);
		Pen.Write(TEXT("DOLU"), Corner.X + LinesWide * Scale / 2, Y + 8, FKraterLook::Letters(EKraterLetters::Heavy, 28), Dark, 0.5f);
	}

	const float Text = Left + 188, Room = PackWide - 188 - 26;
	const FString Kilos = FString::Printf(TEXT("%s / %s kg"), *KraterText::Amount(Now.Bag.Kg + 0.5), *KraterText::Amount(Now.BagCap));
	Pen.Write(Kilos, Text, Top + 27, Fit(Kilos, EKraterLetters::Bold, 34, Room), Cream);
	Pen.Write(Now.Spot, Left + 8, Top - 34, FKraterLook::Letters(EKraterLetters::Bold, 24, FKraterLook::Rim), Cream);

	const float Bar = Text + 38, Long = 146, Percent = Bar + Long + 8, Fuel = Top + 95, Lamp = Top + 134;
	const FSlateFontInfo Face = FKraterLook::Letters(EKraterLetters::Bold, 25);
	const auto Share = [](float Full) { return FString::Printf(TEXT("%%%d"), FMath::RoundToInt32(FMath::Clamp(Full, 0.f, 1.f) * 100)); };
	Pen.Draw(FKraterLook::Drawing(TEXT("Pump")), Text, Fuel - 11, 27, 38, Now.bFuelCalls ? Cream.CopyWithNewOpacity(Beat()) : Cream);
	PaintBar(Pen, Bar, Fuel, Long, 22, Now.Fuel, Orange);
	Pen.Write(Share(Now.Fuel), Percent, Fuel - 2, Face, Cream);
	if (Now.Home > 0) // what the way home takes
	{
		const float X = Bar + 2 + (Long - 4) * FMath::Min(Now.Home, 1.f);
		if (Now.Fuel < Now.Home) // and what is missing for it
		{
			for (float Line = Bar + 6 + (Long - 4) * FMath::Max(Now.Fuel, 0.f); Line + 10 < X; Line += 8)
			{
				Pen.Line({ { Line, Fuel + 18 }, { Line + 9, Fuel + 4 } }, Cream, 2.5f);
			}
			Pen.Box(X - 19, Fuel - 38, 38, 38, Orange.CopyWithNewOpacity(Beat()), FVector4(19, 19, 19, 19));
		}
		Pen.Box(X - 1.5f, Fuel - 6, 3, 30, Cream);
		Pen.Draw(FKraterLook::Drawing(TEXT("House")), X - 10, Fuel - 30, 20, 23, Now.Fuel < Now.Home ? Dark : Cream);
	}
	Pen.Draw(FKraterLook::Drawing(TEXT("HeadLamp")), Text, Lamp - 8, 26, 30, Cream.CopyWithNewOpacity(!Now.bLampOn ? 0.45f : Now.bChargeCalls ? Beat() : 1));
	PaintBar(Pen, Bar, Lamp, Long, 16, Now.Charge, Now.bLampOn ? Orange : Ink(TEXT("7f9a94")));
	Pen.Write(Share(Now.Charge), Percent, Lamp - 5, Face, Cream);
}

void SKraterGauges::PaintBelt(FKraterPen& Pen, const FVector2f& Size) const
{
	constexpr int32 Keys = UE_ARRAY_COUNT(Now.Pockets) - 1;
	const int32 Shown = Now.Pockets[Keys].Figure == INDEX_NONE ? Keys : Keys + 1;
	const FLinearColor Cream = Ink(FKraterLook::Cream), Orange = Ink(FKraterLook::Orange);
	const float Top = Size.Y - Margin - BeltTall, Line = Top + 88;
	Pen.Plate(FKraterLook::Drawing(TEXT("BeltPlate")), BeltLeft, Top, BeltWide + BeltStep * (Shown - Keys), BeltTall, BeltWide, 40, 118);
	for (int32 N = 0; N < Shown; N++)
	{
		const FKraterGauges::FPocket& Pocket = Now.Pockets[N];
		const float Middle = BeltLeft + 86 + BeltStep * N;
		const bool bEmpty = Pocket.Figure == INDEX_NONE || Pocket.Count == 0;
		Pen.Box(Middle - 38, Line, 76, 2, Cream.CopyWithNewOpacity(bEmpty ? 0.35f : 0.8f));
		const FName Held = Pocket.bInHand ? GetHeld(Pocket.Figure, Now.Tool) : NAME_None;
		if (!Held.IsNone()) // it has come off the plate
		{
			Pen.Draw(FKraterLook::Drawing(Held), Middle - 59, Line - 128, 118, 132);
		}
		else if (Pocket.Figure != INDEX_NONE)
		{
			PaintFigure(Pen, Pocket.Figure, Middle - 34, Line - 70, 68, bEmpty || Pocket.Shut > 0 ? 0.35f : 1);
		}
		if (Pocket.Shut > 0) // it fills up as it gets ready
		{
			Pen.Box(Middle - 38, Line - 1, 76 * (1 - Pocket.Shut), 4, Orange);
			Pen.Write(FString::FromInt(Pocket.Seconds), Middle, Line - 54, FKraterLook::Letters(EKraterLetters::Heavy, 36, FKraterLook::Rim), Cream, 0.5f);
		}
		if (N < Keys)
		{
			Pen.Write(FString::FromInt(N + 1), Middle, Line + 8, FKraterLook::Letters(EKraterLetters::Bold, 25), Pocket.bInHand ? Orange : Cream.CopyWithNewOpacity(bEmpty ? 0.5f : 1), 0.5f);
		}
		if (Pocket.Count > 0)
		{
			Pen.Write(FString::FromInt(Pocket.Count), Middle + 42, Top + 13, FKraterLook::Letters(EKraterLetters::Bold, 26, Pocket.bInHand ? FKraterLook::Rim : 0), Cream, 0.5f);
		}
	}
}

void SKraterGauges::PaintRight(FKraterPen& Pen, float Wide) const
{
	const float Right = Wide - 30;
	const FLinearColor Cream = Ink(FKraterLook::Cream);
	const FSlateFontInfo Face = FKraterLook::Letters(EKraterLetters::Bold, 36, FKraterLook::Rim + 1);
	float X = Right - Pen.Write(Now.Clock, Right, 29, Face, Cream, 1) - 52;
	Pen.Draw(FKraterLook::Drawing(TEXT("Clock")), X, 26, 42, 42);
	X -= 26;
	X -= Pen.Write(Now.Money, X, 29, Face, Cream, 1) + 58;
	Pen.Draw(FKraterLook::Drawing(TEXT("Coins")), X, 25, 46, 41);

	float Whole = 0;
	for (const FKraterKeyLine& Each : Now.Goal)
	{
		Whole += Each.Line.Len();
	}
	if (Whole > 0)
	{
		const bool bWarns = Now.bGoalCalls && (Now.bFuelCalls || Now.bChargeCalls); // it also calls when something can be bought
		const float Long = Pen.Keys(Now.Goal, Right, 78, Whole > 44 ? 23 : 29, EKraterLetters::Bold, 1, Now.bGoalCalls ? FKraterLook::Warn : FKraterLook::Cream);
		Pen.Draw(FKraterLook::Drawing(bWarns ? TEXT("Warning") : TEXT("Flag")), Right - Long - (bWarns ? 56 : 44), 76, bWarns ? 46 : 34, bWarns ? 44 : 40);
	}
	Pen.Keys(Now.Crew, Right, 130, 21, EKraterLetters::Regular, 1);
}

void SKraterGauges::PaintGuide(FKraterPen& Pen, float Wide) const
{
	const FKraterGauges::FGuide& Guide = Now.Guide;
	if (Guide.Step <= 0)
	{
		return;
	}
	constexpr float Tall = 76, Tile = 52, Pad = 12, Beyond = 14, Edge = 4, Dot = 10, Gap = 19;
	const FLinearColor Cream = Ink(FKraterLook::Cream), Orange = Ink(FKraterLook::Orange), Dark = Ink(FKraterLook::Dark);
	const FSlateFontInfo Big = FKraterLook::Letters(EKraterLetters::Heavy, 29), Small = FKraterLook::Letters(EKraterLetters::Bold, 20);
	const float Words = FMath::Max(FKraterPen::Measure(Guide.Title, Big), FKraterPen::Measure(Guide.Line, Small));
	const float Long = Pad + Tile + Beyond + Words + 22, Left = (Wide - Long) / 2;
	const bool bBeside = Now.Goal.ContainsByPredicate([](const FKraterKeyLine& Each) { return !Each.Line.IsEmpty(); });
	const float Top = (Wide < 1700 || bBeside ? 150 : Margin) - 20 * FMath::Square(Guide.Fresh); // under what else is told up there, and on a narrow view under the money. A new step drops into its place
	const auto Round = [](float Size) { return FVector4(Size, Size, Size, Size); };
	Pen.Box(Left - Edge, Top - Edge, Long + 2 * Edge, Tall + 2 * Edge + 4, Dark, Round(15));
	Pen.Box(Left, Top, Long, Tall, Cream, Round(11));
	const float TileTop = Top + (Tall - Tile) / 2 - 2;
	Pen.Box(Left + Pad, TileTop, Tile, Tile + 4, Dark, Round(10));
	Pen.Box(Left + Pad + 3, TileTop + 3, Tile - 6, Tile - 6, FMath::Lerp(Orange, FLinearColor::White, Guide.Fresh), Round(7));
	const float Middle = Left + Pad + Tile / 2;
	if (Guide.Step > Guide.Steps)
	{
		Pen.Line({ { Middle - 12, TileTop + 27 }, { Middle - 3, TileTop + 36 }, { Middle + 12, TileTop + 17 } }, Dark, 6);
	}
	else
	{
		Pen.Write(FString::FromInt(Guide.Step), Middle, TileTop + 6, FKraterLook::Letters(EKraterLetters::Heavy, 32), Dark, 0.5f);
	}
	const float Text = Left + Pad + Tile + Beyond;
	Pen.Write(Guide.Title, Text, Top + 9, Big, Dark);
	Pen.Write(Guide.Line, Text, Top + 44, Small, Ink(TEXT("7a4a2a")));
	for (int32 N = 1; N <= Guide.Steps; N++)
	{
		const float Size = N == Guide.Step ? Dot + 4 : Dot, X = Wide / 2 + (N - (Guide.Steps + 1) / 2.f) * Gap - Size / 2, Y = Top + Tall + 22 - Size / 2;
		Pen.Box(X - 2, Y - 2, Size + 4, Size + 4, Dark, Round(Size / 2 + 2));
		Pen.Box(X, Y, Size, Size, N == Guide.Step ? Cream : N < Guide.Step ? Orange : Ink(TEXT("6b4a35")), Round(Size / 2));
	}
}

void SKraterGauges::PaintNames(FKraterPen& Pen, const FVector2f& Size) const
{
	for (const FKraterGauges::FName& Friend : Now.Names)
	{
		const FVector2f Foot = Friend.At * Size;
		const bool bFar = Friend.Metres >= 8; // near by one sees that
		const float Top = Foot.Y - (bFar ? 62 : 36);
		Pen.Write(Friend.Name, Foot.X, Top, FKraterLook::Letters(EKraterLetters::Bold, 26, FKraterLook::Rim), Ink(FKraterLook::Cream), 0.5f);
		if (bFar)
		{
			Pen.Write(FString::Printf(TEXT("%.0f m"), Friend.Metres), Foot.X, Top + 30, FKraterLook::Letters(EKraterLetters::Bold, 22, FKraterLook::Rim), Ink(FKraterLook::Orange), 0.5f);
		}
	}
}

int32 SKraterGauges::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const
{
	const FVector2f Size = FVector2f(Geometry.GetLocalSize()) / Now.Scale; // bigger gauges have a smaller view to lie in
	const FGeometry Drawn = Geometry.MakeChild(Size, FSlateLayoutTransform(Now.Scale));
	const FLinearColor Cream = Ink(FKraterLook::Cream);
	FKraterPen Pen{ Out, Drawn, Layer };
	if (Now.Coming)
	{
		const float Left = Size.X / 2 - 210, Y = Size.Y / 2;
		Pen.Box(0, 0, Size.X, Size.Y, Ink(TEXT("1a0c06")));
		Pen.Write(TEXT("Arkadaşının çukuru geliyor"), Size.X / 2, Y - 60, FKraterLook::Letters(EKraterLetters::Bold, 34), Cream, 0.5f);
		Pen.Box(Left, Y, 420, 14, Ink(TEXT("3a241b")), FVector4(7, 7, 7, 7));
		Pen.Box(Left, Y, FMath::Max(14.f, 420 * *Now.Coming), 14, Ink(FKraterLook::Orange), FVector4(7, 7, 7, 7));
		Pen.Write(FString::Printf(TEXT("%%%d"), FMath::FloorToInt32(*Now.Coming * 100)), Size.X / 2, Y + 32, FKraterLook::Letters(EKraterLetters::Regular, 25), Cream, 0.5f);
	}
	else if (Now.DanceCursor)
	{
		Pen.Box(0,0,Size.X,Size.Y,Ink(TEXT("080e14"),.48f));
		const float Scale = FMath::Min(Size.X,Size.Y)/1000;
		const FGeometry Wheel = Drawn.MakeChild(FVector2f(1000), FSlateLayoutTransform(Scale, Size/2 - FVector2f(500*Scale)));
		FKraterPen Brush{Out,Wheel,Pen.Layer};
		const int32 Pick = KraterDance::Selection(*Now.DanceCursor);
		const auto Gold = Ink(TEXT("ffb33e")), Dark = Ink(TEXT("102528")), Teal = Ink(TEXT("54eddb"));
		const FVector2f Centre(500);
		const auto Ray = [](double A) { return FVector2f(FMath::Sin(A),-FMath::Cos(A)); };
		Brush.Box(291,291,418,418,Ink(TEXT("0b191c"),.94f),FVector4(209,209,209,209));
		for (int32 I = 0; I < KraterDance::Count; ++I)
		{
			const bool Active = I == Pick;
			const double Angle = I * KraterDance::Sector;
			TArray<FVector2f> Inner, Outer;
			for (int32 J = 0; J <= 24; ++J)
			{
				const FVector2f Dir = Ray(Angle + (J/24. - .5)*(KraterDance::Sector-.022));
				Inner.Add(Centre + Dir*216);
				Outer.Add(Centre + Dir*(Active ? 448 : 434));
			}
			Brush.Fill(Inner,Outer,Active ? Ink(TEXT("116f73")) : Ink(TEXT("112a30"),.90f));
			const auto Edge = Active ? Gold : Ink(TEXT("a88760"));
			Brush.Line(Outer,Edge,Active ? 6 : 2);
			Brush.Line(Inner,Edge,3);
			Brush.Line({Inner[0],Outer[0]},Edge,2);
			Brush.Line({Inner.Last(),Outer.Last()},Edge,2);
			const FVector2f P = Centre + Ray(Angle)*323;
			// Screen-space key poses keep foreshortened arms visible at wheel size.
			struct FBadgePose { FVector2f Elbow[2], Hand[2], Knee[2], Foot[2]; float Lean; };
			static const FBadgePose Poses[] = {
				{{{-48,-17},{42,1}},{{-52,-50},{24,19}},{{-19,45},{34,26}},{{-31,68},{28,48}},-6},
				{{{-43,4},{43,-27}},{{-61,-15},{60,-5}},{{-30,37},{23,43}},{{-17,64},{42,68}},5},
				{{{-46,-32},{48,-4}},{{-70,-21},{68,14}},{{-24,43},{15,42}},{{-36,66},{7,68}},-7},
				{{{-45,-36},{44,4}},{{-63,-62},{28,16}},{{-11,41},{31,39}},{{-27,69},{54,64}},-9},
				{{{-52,-30},{52,-30}},{{-58,-61},{58,-61}},{{-36,30},{36,30}},{{-53,48},{53,48}},0},
				{{{-50,2},{42,-8}},{{-24,16},{57,-34}},{{13,40},{-12,42}},{{35,65},{-35,67}},6},
				{{{-42,-5},{43,4}},{{-62,-26},{57,24}},{{-39,23},{27,46}},{{-49,48},{49,65}},-7},
				{{{-48,5},{43,-32}},{{-68,24},{65,-51}},{{-8,44},{36,25}},{{-11,68},{57,36}},8}
			};
			static_assert(UE_ARRAY_COUNT(Poses) == KraterDance::Count);
			const auto& Pose = Poses[I];
			const float Beat = Active ? FMath::Sin(FSlateApplication::Get().GetCurrentTime()*7.) : 0;
			const FVector2f Body = P + FVector2f(Pose.Lean + Beat*4, -4 + Beat*4);
			const auto Metal = Active ? Gold : Cream;
			const auto Block = [&](FVector2f At, float W, float H, float R, FLinearColor Colour)
			{
				Brush.Box(At.X-W/2,At.Y-H/2,W,H,Colour,FVector4(R,R,R,R));
			};
			for (int32 N = 0; N < 2; ++N)
			{
				const float Side = N ? 1 : -1;
				for (bool Arm : {false,true})
				{
					const FVector2f Start = Body + (Arm ? FVector2f(Side*21,-9) : FVector2f(Side*11,20));
					const FVector2f Hinge = P + (Arm ? Pose.Elbow[N]+FVector2f(0,Beat*Side*6) : Pose.Knee[N]+FVector2f(Beat*6,0));
					const FVector2f End = P + (Arm ? Pose.Hand[N]+FVector2f(Beat*4,Beat*Side*11) : Pose.Foot[N]+FVector2f(0,FMath::Min(0.f,Side*Beat)*10));
					Brush.Line({Start,Hinge,End},Dark,19);
					Brush.Line({Start,Hinge,End},Metal,12);
					Block(Hinge,17,17,9,Dark);
					Block(Hinge,10,10,5,Ink(TEXT("45646a")));
					Block(End,Arm ? 20 : 26,18,7,Dark);
					Block(End,Arm ? 15 : 21,12,5,Gold);
				}
			}
			Block(Body,49,48,12,Dark);
			Block(Body,41,39,9,Metal);
			Block(Body,27,23,6,Dark);
			for (float Y : {-5.f,1.f,7.f}) { Block(Body+FVector2f(0,Y),15,3,1,Teal); }
			const FVector2f Head = Body + FVector2f(Pose.Lean*.55f,-42);
			Block(Head,62,49,17,Dark);
			Block(Head,55,42,15,Gold);
			Block(Head+FVector2f(0,5),48,27,10,Dark);
			for (float X : {-10.f,10.f}) { Block(Head+FVector2f(X,5),7,15,4,Teal); }
			Block(Head+FVector2f(0,-11),63,6,3,Gold);
			Block(Head+FVector2f(0,-17),19,19,10,Dark);
			Block(Head+FVector2f(0,-17),12,12,6,Cream);
		}
		Brush.Write(TEXT("DANS"),500,408,FKraterLook::Letters(EKraterLetters::Bold,26),Gold,.5f);
		Brush.Write(Pick < 0 ? TEXT("Yön seç") : KraterDance::Names[Pick],500,475,FKraterLook::Letters(EKraterLetters::Heavy,42),Cream,.5f);
		Brush.Write(Pick < 0 ? TEXT("B’yi bırak · Kapat") : TEXT("B’yi bırak · Oynat"),500,557,FKraterLook::Letters(EKraterLetters::Bold,23),Teal,.5f);
		if (Pick >= 0)
		{
			const FVector2f Pointer = Centre + FVector2f(Now.DanceCursor->GetSafeNormal()) * 420.f;
			Brush.Box(Pointer.X-10,Pointer.Y-10,20,20,Dark,FVector4(10,10,10,10));
			Brush.Box(Pointer.X-7,Pointer.Y-7,14,14,Cream,FVector4(7,7,7,7));
		}
		return Brush.Layer;
	}
	else if (Now.bPlaying)
	{
		const FVector2f Middle = Size / 2;
		PaintNames(Pen, Size);
		Pen.Box(Middle.X - 5, Middle.Y - 5, 10, 10, Ink(FKraterLook::Dark, 0.6f), FVector4(5, 5, 5, 5));
		Pen.Box(Middle.X - 3, Middle.Y - 3, 6, 6, FLinearColor::White, FVector4(3, 3, 3, 3));
		PaintDepth(Pen);
		PaintRight(Pen, Size.X);
		PaintGuide(Pen, Size.X);
		PaintPack(Pen, Size.Y);
		PaintBelt(Pen, Size);
		Pen.Keys(Now.Prompt, Middle.X, FMath::Min(Size.Y * 0.765f, Size.Y - Margin - BeltTall - 90), 28, EKraterLetters::Bold, 0.5f);
		if (Now.Dark > 0)
		{
			Pen.Box(0, 0, Size.X, Size.Y, FLinearColor(0, 0, 0, Now.Dark));
		}
		if (Now.NoticeCrystal != INDEX_NONE && !Now.Notice.IsEmpty())
		{
			const auto Face = FKraterLook::Letters(EKraterLetters::Bold, 32);
			const float TextWidth = FKraterPen::Measure(Now.Notice, Face);
			constexpr float IconWidth = 52, Gap = 14, Padding = 36, Height = 80;
			const float Width = TextWidth + IconWidth + Gap + 2 * Padding;
			const float Left = Middle.X - Width * 0.5f, CentreY = Size.Y * 0.31f;
			const auto Tint = AKraterGround::GetCrystalColour(Now.NoticeCrystal);
			Pen.Plate(FKraterLook::Drawing(TEXT("FriendTag")), Left, CentreY - Height / 2, Width, Height, 100, 24, 24);
			PaintCrystal(Pen, FVector2f(Left + Padding + IconWidth / 2, CentreY + 19), 32, Tint, Now.NoticeCrystal);
			Pen.Write(Now.Notice, Left + Padding + IconWidth + Gap, CentreY - 16, Face, Cream);
		}
		else
		{
			Pen.Write(Now.Notice, Middle.X, Middle.Y - 132, FKraterLook::Letters(EKraterLetters::Bold, 34, FKraterLook::Rim + 1), Ink(Now.bNoticeBad ? FKraterLook::Warn : FKraterLook::Cream), 0.5f);
		}
	}
	for (int32 N = 0; N < Now.Pace.Num(); N++)
	{
		const FSlateFontInfo Face = FKraterLook::Letters(EKraterLetters::Regular, 20, FKraterLook::Rim);
		Pen.Write(Now.Pace[N].Key, Size.X - 150, 196 + N * 27, Face, Cream, 1);
		Pen.Write(Now.Pace[N].Value, Size.X - 40, 196 + N * 27, Face, Cream, 1);
	}
	return Pen.Layer;
}
