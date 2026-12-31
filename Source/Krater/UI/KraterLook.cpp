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
	/** The painted parts of the gauges in Interface/Hud, by how many units they are wide and high. Each has two pixels for a unit. */
	struct FPart { const TCHAR* Name; float Wide, Tall; };
	constexpr FPart GaugeParts[] = {
		{ TEXT("PackPlate"), 470, 177 }, { TEXT("BeltPlate"), 468, 133 }, { TEXT("DepthTag"), 160, 92 }, { TEXT("FriendTag"), 100, 78 }, { TEXT("FullSign"), 132, 42 }, { TEXT("Ruler"), 48, 500 },
		{ TEXT("PackLines"), 161, 164 }, { TEXT("Rocks"), 136, 63 }, { TEXT("Coins"), 46, 41 }, { TEXT("Pump"), 27, 38 }, { TEXT("HeadLamp"), 26, 30 }, { TEXT("House"), 19, 22 }, { TEXT("Flag"), 34, 40 }, { TEXT("Warning"), 46, 44 }, { TEXT("Clock"), 42, 42 } };
	/** The painted parts of the menu and of the friends' screen in Interface/Menu, likewise. */
	constexpr FPart MenuParts[] = {
		{ TEXT("Scene"), 2520, 1080 }, { TEXT("Front"), 905, 720 }, { TEXT("Board"), 980, 1040 }, { TEXT("Name"), 900, 290 }, { TEXT("PlateBig"), 1111, 394 }, { TEXT("PlateMiddle"), 814, 308 }, { TEXT("PlateSmall"), 554, 308 },
		{ TEXT("ChalkBig"), 1111, 394 }, { TEXT("ChalkMiddle"), 814, 308 }, { TEXT("ChalkSmall"), 554, 308 },
		{ TEXT("Panel"), 900, 780 }, { TEXT("RowLong"), 890, 88 }, { TEXT("ChalkLong"), 780, 100 },
		{ TEXT("LobbyCamp"), 1920, 1080 }, { TEXT("LobbyLandscape"), 1920, 1080 }, { TEXT("LobbyEmber"), 64, 64 } };
	/** The painted parts of the shops' screens in Interface/Shop, which have 1.25 pixels for a unit. */
	constexpr FPart ShopParts[] = {
		{ TEXT("Back"), 1280, 800 }, { TEXT("Row"), 425.6f, 104 }, { TEXT("Plate"), 346.4f, 120 }, { TEXT("Chalk"), 348.8f, 115.2f }, { TEXT("Line"), 838.4f, 18.4f }, { TEXT("Post"), 16, 107.2f }, { TEXT("Lock"), 33.6f, 38.4f } };
	/** What only the bench sells. The shops have a bigger picture of each of these, and of all that can be in the hand. */
	constexpr const TCHAR* OnBench[] = { TEXT("Bag"), TEXT("Jet"), TEXT("Tank"), TEXT("Scanner"), TEXT("Furnace"), TEXT("Pump"), TEXT("Charger") };
	/** The things in the hand, each in the middle of as much room. */
	constexpr const TCHAR* InHand[] = {
		TEXT("Tool1"), TEXT("Tool2"), TEXT("Tool3"), TEXT("Tool4"), TEXT("Tool5"), TEXT("Tool6"), TEXT("Tool7"), TEXT("Tool8"), TEXT("Tool9"), TEXT("Tool10"), TEXT("Lamp"), TEXT("Mirror"),
		TEXT("Hoist"), TEXT("Belt"), TEXT("Shaker"), TEXT("Bore"), TEXT("Mole"), TEXT("Gate"), TEXT("Nest"), TEXT("Catcher"), TEXT("Laser"), TEXT("Bridge") };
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
	for (const FPart& Part : GaugeParts)
	{
		Style->Set(Part.Name, new FSlateImageBrush(Folder / TEXT("Hud") / FString(Part.Name) + TEXT(".png"), FVector2f(Part.Wide, Part.Tall)));
	}
	for (const FPart& Part : MenuParts)
	{
		const TCHAR* Kind = &Part == MenuParts ? TEXT(".jpg") : TEXT(".png"); // the scene has nothing to look through
		Style->Set(Part.Name, new FSlateImageBrush(Folder / TEXT("Menu") / FString(Part.Name) + Kind, FVector2f(Part.Wide, Part.Tall)));
	}
	const auto AddToShop = [&](const TCHAR* Name, const FVector2f& Size, const TCHAR* Kind = TEXT(".png"))
	{
		Style->Set(*(FString(TEXT("Shop")) + Name), new FSlateImageBrush(Folder / TEXT("Shop") / FString(Name) + Kind, Size));
	};
	for (const FPart& Part : ShopParts)
	{
		AddToShop(Part.Name, FVector2f(Part.Wide, Part.Tall), &Part == ShopParts ? TEXT(".jpg") : TEXT(".png"));
	}
	const FVector2f Picture(480, 352);
	for (const TCHAR* Thing : OnBench)
	{
		AddToShop(Thing, Picture);
	}
	for (const TCHAR* Thing : InHand)
	{
		AddToShop(Thing, Picture);
		const FString Name = FString(TEXT("Held")) + Thing;
		Style->Set(*Name, new FSlateImageBrush(Folder / TEXT("Hud") / Name + TEXT(".png"), FVector2f(118, 132)));
	}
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

void FKraterPen::Plate(const FSlateBrush* Brush, float X, float Y, float Wide, float Tall, float Nature, float Left, float Right)
{
	const float Places[] = { 0, Left, Wide - Right, Wide }, Cuts[] = { 0, Left, Nature - Right, Nature };
	for (int32 N = 0; N < 3; N++)
	{
		const float From = X + Places[N], To = X + Places[N + 1], Scale = (To - From) / (Cuts[N + 1] - Cuts[N]), Zero = From - Cuts[N] * Scale;
		Fill({ { From, Y }, { To, Y } }, { { From, Y + Tall }, { To, Y + Tall } }, FLinearColor::White, Brush, FBox2f(FVector2f(Zero, Y), FVector2f(Zero + Nature * Scale, Y + Tall)));
	}
}

void FKraterPen::Top(const FSlateBrush* Brush, const FBox2f& Room)
{
	FSlateBrush Line = *Brush;
	Line.SetUVRegion(FBox2f(FVector2f(0, 0), FVector2f(1, 1 / Brush->ImageSize.Y)));
	Draw(&Line, Room.Min.X, Room.Min.Y, Room.GetSize().X, Room.GetSize().Y);
}

void FKraterPen::Live(const FSlateBrush* Brush, const FBox2f& Room)
{
	FSlateDrawElement::MakeBox(Out, Layer++, Area.ToPaintGeometry(Room.GetSize(), FSlateLayoutTransform(Room.Min)), Brush, ESlateDrawEffect::PreMultipliedAlpha | ESlateDrawEffect::InvertAlpha);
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

float FKraterPen::Keys(TConstArrayView<FKraterKeyLine> Lines, float X, float Y, float Size, EKraterLetters Weight, float Along, const TCHAR* Ink)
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
	return FMath::Max(Whole, 0.f);
}
