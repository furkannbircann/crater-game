#include "KraterLook.h"
#include "Brushes/SlateImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"

namespace
{
	const FName StyleName = TEXT("Krater");
	const FName LetterNames[] = { TEXT("Regular"), TEXT("Bold"), TEXT("Heavy") };
	/** Slate counts letters in points, 72 to 96 pixels. */
	constexpr float PointsPerUnit = 0.75f;
	/** How high a line of Geologica is, for letters one unit high. */
	constexpr float Leading = 1.25f;
}

TSharedRef<FSlateStyleSet> FKraterLook::Make()
{
	const FString Folder = FPaths::ProjectContentDir() / TEXT("Krater/Interface");
	const TSharedRef<FSlateStyleSet> Style = MakeShared<FSlateStyleSet>(StyleName);
	for (const FName& Name : LetterNames)
	{
		const TSharedRef<FStandaloneCompositeFont> Font = MakeShared<FStandaloneCompositeFont>(Name, Folder / FString::Printf(TEXT("Geologica-%s.ttf"), *Name.ToString()), EFontHinting::None, EFontLoadingPolicy::LazyLoad);
		if (const TSharedPtr<const FCompositeFont> Engine = FCoreStyle::GetDefaultFont()) // for the names of friends in other scripts
		{
			Font->FallbackTypeface.Typeface = Engine->DefaultTypeface;
			Font->SubTypefaces = Engine->SubTypefaces;
		}
		Style->Set(Name, FSlateFontInfo(Font, 24));
	}
	Style->Set(TEXT("Neon"), FSlateFontInfo(MakeShared<FStandaloneCompositeFont>(TEXT("Neon"), Folder / TEXT("TiltNeon.ttf"), EFontHinting::None, EFontLoadingPolicy::LazyLoad), 24));
	Style->Set(TEXT("Pack"), new FSlateVectorImageBrush(Folder / TEXT("Pack.svg"), FVector2f(206, 178)));
	Style->Set(TEXT("Strap"), new FSlateVectorImageBrush(Folder / TEXT("Strap.svg"), FVector2f(426, 36)));
	return Style;
}

FSlateFontInfo FKraterLook::Letters(EKraterLetters Weight, float Size, int32 Edge)
{
	FSlateFontInfo Face = FSlateStyleRegistry::FindSlateStyle(StyleName)->GetFontStyle(LetterNames[int32(Weight)]);
	Face.Size = Size * PointsPerUnit;
	const bool bSmall = Edge > 0 && Size < 30; // the edges of small letters would close the gaps between the words
	Face.OutlineSettings = FFontOutlineSettings(bSmall ? FMath::Min(Edge, 2) : Edge, Ink(FKraterLook::Dark));
	Face.LetterSpacing = bSmall ? 25 : 0;
	return Face;
}

FSlateFontInfo FKraterLook::Neon(float Points)
{
	FSlateFontInfo Face = FSlateStyleRegistry::FindSlateStyle(StyleName)->GetFontStyle(TEXT("Neon"));
	Face.Size = Points;
	return Face;
}

const FSlateBrush* FKraterLook::Drawing(FName Name)
{
	return FSlateStyleRegistry::FindSlateStyle(StyleName)->GetBrush(Name);
}

float FKraterPen::Measure(const FString& Text, const FSlateFontInfo& Letters)
{
	return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Letters).X;
}

float FKraterPen::Write(const FString& Text, float X, float Y, const FSlateFontInfo& Letters, const FLinearColor& Ink, float Along)
{
	const float Size = Letters.Size / PointsPerUnit, Wide = Measure(Text, Letters), Edge = Letters.OutlineSettings.OutlineSize; // which pushes the letters to the right and down
	FSlateFontInfo Face = Letters;
	Face.OutlineSettings.OutlineColor.A = Ink.A;
	FSlateDrawElement::MakeText(Out, Layer++, Area.ToPaintGeometry(FVector2f(Wide, Size * Leading), FSlateLayoutTransform(FVector2f(X - Wide * Along - Edge, Y - Size * (Leading - 1) / 2 - Edge))), Text, Face, ESlateDrawEffect::None, Ink);
	return Wide;
}

void FKraterPen::Line(TArray<FVector2f> Points, const FLinearColor& Ink, float Thick)
{
	FSlateDrawElement::MakeLines(Out, Layer++, Area.ToPaintGeometry(), MoveTemp(Points), ESlateDrawEffect::None, Ink, true, Thick);
}

void FKraterPen::Box(float X, float Y, float Wide, float Tall, const FLinearColor& Ink, const FVector4& Round)
{
	const FSlateRoundedBoxBrush Brush(FLinearColor::White, Round);
	FSlateDrawElement::MakeBox(Out, Layer++, Area.ToPaintGeometry(FVector2f(Wide, Tall), FSlateLayoutTransform(FVector2f(X, Y))), &Brush, ESlateDrawEffect::None, Ink);
}

void FKraterPen::Draw(const FSlateBrush* Brush, float X, float Y, float Wide, float Tall, const FLinearColor& Ink)
{
	FSlateDrawElement::MakeBox(Out, Layer++, Area.ToPaintGeometry(FVector2f(Wide, Tall), FSlateLayoutTransform(FVector2f(X, Y))), Brush, ESlateDrawEffect::None, Ink);
}

void FKraterPen::Fill(TConstArrayView<FVector2f> Upper, TConstArrayView<FVector2f> Lower, const FLinearColor& Ink, const FSlateBrush* Picture, const FBox2f& Over)
{
	const FSlateResourceHandle Handle = Picture ? FSlateApplication::Get().GetRenderer()->GetResourceHandle(*Picture) : FSlateResourceHandle(); // without one the renderer takes plain white
	const FSlateShaderResourceProxy* Sheet = Handle.GetResourceProxy();
	if (Picture && !Sheet)
	{
		return;
	}
	const FSlateRenderTransform& Way = Area.GetAccumulatedRenderTransform();
	const FColor Colour = Ink.ToFColorSRGB();
	TArray<FSlateVertex> Corners;
	TArray<SlateIndex> Sides;
	for (int32 N = 0; N < Upper.Num(); N++)
	{
		for (const FVector2f& Place : { Upper[N], Lower[N] })
		{
			const FVector2f At = Picture ? Sheet->StartUV + (Place - Over.Min) / Over.GetSize() * Sheet->SizeUV : FVector2f(0.5f); // a picture may be one of many on the same sheet
			Corners.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Way, Place, At, Colour));
		}
		if (N > 0)
		{
			const SlateIndex At = N * 2;
			Sides.Append({ SlateIndex(At - 2), At, SlateIndex(At - 1), SlateIndex(At - 1), At, SlateIndex(At + 1) });
		}
	}
	FSlateDrawElement::MakeCustomVerts(Out, Layer++, Handle, Corners, Sides, nullptr, 0, 0);
}

void FKraterPen::Fade(float X, float Y, float Wide, float Tall, const FLinearColor& Ink)
{
	FSlateDrawElement::MakeGradient(Out, Layer++, Area.ToPaintGeometry(FVector2f(Wide, Tall), FSlateLayoutTransform(FVector2f(X, Y))), { FSlateGradientStop(FVector2f(0, 0), Ink), FSlateGradientStop(FVector2f(Wide, 0), Ink.CopyWithNewOpacity(0)) }, Orient_Vertical);
}

void FKraterPen::Tip(float X, float Y, float Long, float Tall, const FLinearColor& Ink, bool bToTheRight, float Edge)
{
	const float Way = bToTheRight ? -1 : 1, Half = Tall / 2;
	const FVector2f Point(X, Y), Neck(X + Way * Long * 0.52f, 0), End(X + Way * Long, 0), Up(0, Y - Half), Down(0, Y + Half);
	Fill({ Point, Neck + Up, End + Up }, { Point, Neck + Down, End + Down }, Ink);
	if (Edge > 0)
	{
		Line({ Point, Neck + Up, End + Up, End + Down, Neck + Down, Point, Neck + Up }, FKraterLook::Ink(FKraterLook::Dark), Edge); // once round and a little on, or the tip stays open
	}
}

float FKraterPen::Cap(const FString& Key, float X, float Y, bool bDraws)
{
	const FSlateFontInfo Face = FKraterLook::Letters(EKraterLetters::Bold, 22);
	const float Wide = FMath::Max(36.f, Measure(Key, Face) + 18);
	if (bDraws)
	{
		Box(X - 3, Y - 3, Wide + 6, 36 + 11, FKraterLook::Ink(FKraterLook::Dark), FVector4(10, 10, 10, 10));
		Box(X, Y + 5, Wide, 36, FKraterLook::Ink(FKraterLook::Shade), FVector4(7, 7, 7, 7));
		Box(X, Y, Wide, 36, FKraterLook::Ink(FKraterLook::Cream), FVector4(7, 7, 7, 7));
		Write(Key, X + Wide / 2, Y + 6, Face, FKraterLook::Ink(FKraterLook::Dark), 0.5f);
	}
	return Wide;
}

void FKraterPen::Keys(TConstArrayView<FKraterKeyLine> Lines, float X, float Y, float Size, EKraterLetters Weight, float Along, const TCHAR* Ink)
{
	constexpr float Gap = 11, Between = 28;
	const FSlateFontInfo Face = FKraterLook::Letters(Weight, Size, FKraterLook::Rim);
	float Whole = -Between;
	for (const FKraterKeyLine& Each : Lines)
	{
		Whole += Between + (Each.Key.IsEmpty() ? 0 : Cap(Each.Key, 0, 0, false) + Gap) + Measure(Each.Line, Face);
	}
	X -= Whole * Along;
	for (const FKraterKeyLine& Each : Lines)
	{
		if (!Each.Key.IsEmpty())
		{
			X += Cap(Each.Key, X, Y) + Gap;
		}
		X += Write(Each.Line, X, Y + 18 - Size / 2, Face, FKraterLook::Ink(Ink)) + Between;
	}
}
