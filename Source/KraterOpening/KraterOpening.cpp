#include "KraterOpening.h"
#include "Brushes/SlateImageBrush.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "PreLoadScreenBase.h"
#include "PreLoadScreenManager.h"
#include "Rendering/DrawElements.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "Widgets/SLeafWidget.h"
#include <atomic>

namespace
{
	const FName StyleName = TEXT("KraterOpening");
	const TCHAR* const Lines[] = {
		TEXT("Krater oluşturuluyor"), TEXT("Makineler yağlanıyor"), TEXT("Kürekler bileniyor"), TEXT("Kayalar tek tek yerine diziliyor"), TEXT("Matkap uçları takılıyor"), TEXT("Fener pilleri dolduruluyor"),
		TEXT("Dronlar uykusundan uyandırılıyor"), TEXT("Fırın ısıtılıyor"), TEXT("Jetpack'lere yakıt konuyor"), TEXT("Kasklar takılıyor"), TEXT("Kristaller parlatılıyor"), TEXT("Vincin halatı çözülüyor"),
		TEXT("Kum taneleri sayılıyor"), TEXT("Çantalar boşaltılıyor"), TEXT("Güneş doğuruluyor") };
	/** Seconds that a line stays, and that the screen takes to melt away. */
	constexpr double LineTime = 1.7, LeaveTime = 0.7;
	// The places, on a view of 1920 x 1080: the mould and how far its shadow goes round it, the letters in it, its lip, and the pot
	constexpr float Wide = 1920, High = 1080, Shadow = 27.25f;
	const FBox2f Mould({ 478, 400 }, { 1568, 808.75f }), Letters({ 684, 480 }, { 1426, 710 }), Pot({ 267.4f, -192.8f }, { 609.9f, 557.2f });
	const FVector2f Lip(583.4f, 562), PotTip(583.4f, 403);
	constexpr int32 LetterCount = 6;
	/** Where the last bit of each letter is, as a share of all of them. */
	constexpr float LetterEnds[LetterCount] = { 0.23f, 0.38f, 0.56f, 0.70f, 0.87f, 1 };
	/** How wide the picture of the camp is on that view. It is one that the game took of itself. */
	constexpr float BackWide = 2515.2f;
	const FVector2f Fire(537, 715);

	std::atomic<float> Goal = 0;
	std::atomic<double> Left = 0;
	std::atomic<float> Filled = 0;

	FLinearColor Ink(const TCHAR* Hex, float Cover) { return FLinearColor::FromSRGBColor(FColor::FromHex(Hex)).CopyWithNewOpacity(Cover); }

	/** While the engine starts this is drawn on a thread of its own, so it touches nothing but itself. */
	class SKraterOpening : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SKraterOpening) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&)
		{
			SetCanTick(false);
			ForceVolatile(true);
			SetCursor(EMouseCursor::None);
		}

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Wide, High); }
		virtual bool SupportsKeyboardFocus() const override { return true; }
		virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent&) override { return FReply::Handled(); } // nothing under it is there yet
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override
		{
			const double Now = FPlatformTime::Seconds();
			Start = Start > 0 ? Start : Now;
			const float Step = FMath::Clamp(float(Now - Last), 0.f, 0.1f);
			Last = Now;
			const float To = FMath::Max(Goal.load(), FKraterOpening::EngineAt(Now - Start));
			Shown = FMath::Max(Shown, FMath::Min(To, FMath::Lerp(Shown, To + 0.01f, 1 - FMath::Exp(-Step * 5))));
			Filled = Shown;
			const float Cover = Left > 0 ? 1 - FMath::SmoothStep(0., LeaveTime, Now - Left) : 1;
			if (Cover <= 0)
			{
				return Layer;
			}

			const FVector2f Size(Geometry.GetLocalSize());
			const ISlateStyle* Look = FSlateStyleRegistry::FindSlateStyle(StyleName);
			const double Time = Now - Start;
			const float See = Cover * Cover; // the things go first, and then the room behind them
			const auto Part = [&](const FGeometry& On, const TCHAR* Name, const FBox2f& Room, const FBox2f& From, const FLinearColor& Tint)
			{
				FSlateBrush Brush = *Look->GetBrush(Name);
				Brush.SetUVRegion(From);
				FSlateDrawElement::MakeBox(Out, Layer++, On.ToPaintGeometry(Room.GetSize(), FSlateLayoutTransform(Room.Min)), &Brush, ESlateDrawEffect::None, Tint);
			};
			const FBox2f All({ 0, 0 }, { 1, 1 });
			const auto Shine = [&](const FGeometry& On, const FVector2f& At, const FVector2f& Half, const TCHAR* Colour, float Strong) { Part(On, TEXT("Glow"), FBox2f(At - Half, At + Half), All, Ink(Colour, Strong)); };
			// One of many sparks: how old it is, from 0 to 1, and two numbers of its own from -1 to 1 that change with each life
			const auto Spark = [Time](int32 Nth, float Life, float& Age, FVector2f& Own)
			{
				const double Lives = Time / Life + Nth * 0.381966;
				Age = FMath::Frac(Lives);
				FRandomStream Dice(Nth * 977 + FMath::FloorToInt32(Lives));
				Own = FVector2f(Dice.FRandRange(-1.f, 1.f), Dice.FRandRange(-1.f, 1.f));
			};

			// The camp fills any screen, with its middle in the middle
			const float RoomScale = FMath::Max(Size.Y / High, Size.X / BackWide), View = Size.X / RoomScale;
			const FGeometry Room = Geometry.MakeChild(FVector2f(View, High), FSlateLayoutTransform(RoomScale));
			const float Skipped = (BackWide - View) / 2;
			FSlateDrawElement::MakeBox(Out, Layer++, Geometry.ToPaintGeometry(), Look->GetBrush(TEXT("White")), ESlateDrawEffect::None, Ink(TEXT("120906"), Cover));
			Part(Room, TEXT("Back"), FBox2f({ 0, 0 }, { View, High }), FBox2f({ Skipped / BackWide, 0 }, { (Skipped + View) / BackWide, 1 }), FLinearColor(1, 1, 1, Cover));
			// The northern lights breathe, and now and then a star falls through them
			for (int32 N = 0; N < 4; N++)
			{
				const FVector2f At(View * (0.2f + 0.22f * N) + 90 * FMath::Sin(Time * 0.35 + N * 2.1), 70);
				Shine(Room, At, { 240, 190 }, N % 2 ? TEXT("b06cff") : TEXT("3fe0b0"), See * (0.1f + 0.09f * FMath::Sin(Time * 0.9 + N * 1.7)));
			}
			constexpr double StarEvery = 3.4, StarTime = 0.85;
			const float Fallen = FMath::Fmod(Time + 1.8, StarEvery) / StarTime;
			if (Fallen < 1)
			{
				FRandomStream Dice(FMath::FloorToInt32((Time + 1.8) / StarEvery) * 313 + 5);
				const FVector2f From(View * Dice.FRandRange(0.42f, 0.92f), Dice.FRandRange(20, 70)), Way(-430, 120);
				constexpr int32 Tail = 60;
				for (int32 N = 0; N < Tail; N++)
				{
					const float Thin = 1 - float(N) / Tail;
					Shine(Room, From + Way * (Fallen - N * 0.005f), FVector2f(6, 6) * (0.35f + 0.65f * Thin), TEXT("e8fff6"), See * Thin * FMath::Sin(Fallen * PI));
				}
			}

			const FVector2f Hearth = Fire - FVector2f(Skipped, 0);
			const float Flicker = 0.5f + 0.28f * FMath::Sin(Time * 6.1) + 0.22f * FMath::Sin(Time * 14.7 + 1.3);
			Shine(Room, Hearth, { 260, 230 }, TEXT("ff7a1e"), See * (0.08f + 0.17f * Flicker));
			Shine(Room, Hearth + FVector2f(-160, 215), { 480, 75 }, TEXT("ff6a14"), See * (0.05f + 0.13f * Flicker));
			for (int32 N = 0; N < 9; N++)
			{
				float Age;
				FVector2f Own;
				Spark(N, 2.3f, Age, Own);
				const FVector2f At = Hearth + FVector2f(Own.X * 60 + 20 * FMath::Sin(Age * 7 + Own.Y * 3), 10 - Age * (130 + 50 * Own.Y));
				Shine(Room, At, FVector2f(5, 5), TEXT("ffb040"), See * FMath::Min(1.f, (1 - Age) * 1.6f) * FMath::Min(1.f, Age * 6));
			}
			for (int32 N = 0; N < 44; N++) // embers drift up through the whole camp, the near ones bigger
			{
				float Age;
				FVector2f Own;
				Spark(N + 100, 6 + N % 5, Age, Own);
				const FVector2f At(View * (0.5f + 0.55f * Own.X) + 45 * FMath::Sin(Age * 6 + N), High * (1.02f - Age * (0.75f + 0.25f * Own.Y)));
				const float Near = 5 + N % 4 * 2.6f;
				Shine(Room, At, FVector2f(Near, Near), TEXT("ff9a38"), See * 0.85f * FMath::Min(1.f, Age * 8) * (1 - Age * Age) * (0.7f + 0.3f * FMath::Sin(Time * 5 + N * 1.3)));
			}

			// The mould is in the middle. The metal runs into its letters under a picture of its sand that has holes there
			const float Scale = FMath::Min(Size.Y / High, Size.X / Wide);
			const FGeometry Area = Geometry.MakeChild(FVector2f(Wide, High), FSlateLayoutTransform(Scale, (Size - FVector2f(Wide, High) * Scale) / 2));
			const FLinearColor Plain(1, 1, 1, See);
			const float Front = FMath::Lerp(Letters.Min.X, Letters.Max.X, Shown), Most = FMath::Min(Front + 10, Letters.Max.X);
			// The full name flares up once
			Full = Full > 0 || Shown < 0.985f ? Full : Now;
			const float After = Full > 0 ? float(Now - Full) / 1.1f : 1;
			const float Flare = After < 1 ? FMath::Square(1 - After) : 0;
			const float Heat = FMath::Min(1.f, Shown * 4) * (0.92f + 0.08f * FMath::Sin(Time * 2.2)), Amid = (Letters.Min.X + Front) / 2, Reach = (Front - Letters.Min.X) / 2;
			Shine(Area, { Amid, 595 }, { Reach + 480, 480 }, TEXT("ff7a1e"), See * (0.62f * Heat + 0.38f * Flare)); // the hot name lights the camp behind it, and the ground
			Shine(Area, { Amid, 880 }, { Reach + 330, 80 }, TEXT("ff6a14"), See * (0.4f * Heat + 0.3f * Flare));
			Part(Area, TEXT("Mould"), Mould.ExpandBy(Shadow), All, Plain);
			if (Shown > 0.002f)
			{
				constexpr float Tile = 800, Slice = 2;
				const float Flow = FMath::Fmod(Time * 26, Tile);
				for (float Y = Letters.Min.Y; Y < Letters.Max.Y; Y += Slice)
				{
					const float V = (Y - Letters.Min.Y) / Letters.GetSize().Y, Deep = Slice / Letters.GetSize().Y;
					const float End = FMath::Min(Most, Front + 6 * FMath::Sin(Y / 19 + Time * 2.3) + 4 * FMath::Sin(Y / 8.3f - Time * 3.1));
					for (float X = Letters.Min.X; X < End;)
					{
						const float U = FMath::Fmod(X - Letters.Min.X + Tile - Flow, Tile), Long = FMath::Max(0.5f, FMath::Min(End - X, Tile - U));
						Part(Area, TEXT("Metal"), FBox2f({ X, Y }, { X + Long, Y + Slice }), FBox2f({ U / Tile, V }, { (U + Long) / Tile, V + Deep }), Plain);
						X += Long;
					}
					Part(Area, TEXT("Glow"), FBox2f({ FMath::Max(End - 22, Letters.Min.X), Y }, { End, Y + Slice }), FBox2f({ 0, 0.45f }, { 0.5f, 0.55f }), Ink(TEXT("fff0b0"), See * 0.7f * (1 - FMath::SmoothStep(0.97f, 1.f, Shown)))); // its front is the hottest
				}
				Part(Area, TEXT("Sand"), FBox2f(Mould.Min, { Most, Mould.Max.Y }), FBox2f({ 0, 0 }, { (Most - Mould.Min.X) / Mould.GetSize().X, 1 }), Plain);
				for (int32 N = 0; N < LetterCount; N++)
				{
					const float Begins = N ? LetterEnds[N - 1] : 0, Lit = FMath::SmoothStep(Begins, LetterEnds[N], Shown);
					Part(Area, TEXT("Shine"), Mould, FBox2f({ 0, float(N) / LetterCount }, { 1, float(N + 1) / LetterCount }), FLinearColor(1, 1, 1, See * Lit * (0.85f + 0.15f * FMath::Sin(Time * 2.7 + N * 1.9))));
				}
			}

			// The pot pours until the last letter is full
			const float Rest = FMath::SmoothStep(0.985f, 1.f, Shown), Top = FMath::Lerp(PotTip.Y, Lip.Y, Rest);
			if (Rest < 1)
			{
				Shine(Area, (PotTip + Lip) / 2, { 46, 120 }, TEXT("ff7a1e"), See * 0.4f);
				const float Fall = 1 - FMath::Frac(Time * 2.1), Long = Lip.Y - Top, Tall = 128; // the picture's own height
				for (float Y = 0; Y < Long;)
				{
					const float V = FMath::Frac(Y / Tall + Fall), Piece = FMath::Max(0.5f, FMath::Min(Long - Y, (1 - V) * Tall));
					Part(Area, TEXT("Stream"), FBox2f({ Lip.X - 7.5f, Top + Y }, { Lip.X + 7.5f, Top + Y + Piece }), FBox2f({ 0, V }, { 1, V + Piece / Tall }), Plain);
					Y += Piece;
				}
				Shine(Area, Lip, FVector2f(34, 17), TEXT("ffd060"), See * (0.75f + 0.2f * Flicker));
				for (int32 N = 0; N < 7; N++)
				{
					float Age;
					FVector2f Own;
					Spark(N + 40, 0.62f, Age, Own);
					Shine(Area, Lip + FVector2f(Own.X * 62 * Age, (-95 - 40 * Own.Y) * Age + 150 * Age * Age), FVector2f(4, 4), TEXT("ffd070"), See * (1 - Age));
				}
			}
			Part(Area, TEXT("Pot"), Pot, All, Plain);

			// The full name throws sparks
			if (After < 1)
			{
				Shine(Area, Letters.GetCenter(), { 760, 300 }, TEXT("ffe0a0"), See * 0.22f * Flare);
				FRandomStream Dice(71);
				for (int32 N = 0; N < 70; N++)
				{
					const FVector2f From(Dice.FRandRange(Letters.Min.X, Letters.Max.X), Dice.FRandRange(Letters.Min.Y, Letters.Max.Y)), Way(Dice.FRandRange(-420.f, 420.f), Dice.FRandRange(-760.f, -200.f));
					Shine(Area, From + Way * After + FVector2f(0, 520 * After * After), FVector2f(11, 11) * (1.2f - After), TEXT("ffd070"), See * (1 - After));
				}
			}

			FSlateFontInfo Face = Look->GetFontStyle(TEXT("Letters"));
			const auto Write = [&](const FString& Text, float X, float Along, float Seen)
			{
				Face.OutlineSettings = FFontOutlineSettings(2, Ink(TEXT("241009"), Seen));
				const FVector2f Broad(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Face));
				FSlateDrawElement::MakeText(Out, Layer++, Area.ToPaintGeometry(Broad, FSlateLayoutTransform(FVector2f(X - Broad.X * Along, 778))), Text, Face, ESlateDrawEffect::None, Ink(TEXT("fff3dc"), Seen));
			};
			const double Line = Time / LineTime;
			const float Share = FMath::Frac(Line);
			Write(Lines[int32(Line) % UE_ARRAY_COUNT(Lines)], 616, 0, See * FMath::Min(1.f, FMath::Min(Share, 1 - Share) * float(LineTime) / 0.16f));
			Write(FString::Printf(TEXT("%%%d"), FMath::RoundToInt32(Shown * 100)), 1480, 1, See);
			return Layer;
		}

	private:
		mutable double Start = 0, Last = 0, Full = 0;
		mutable float Shown = 0;
	};

	/** Shows the screen from the moment the engine can draw until the first level is there. */
	class FKraterEngineScreen : public FPreLoadScreenBase
	{
	public:
		virtual TSharedPtr<SWidget> GetWidget() override { return FKraterOpening::GetScreen(); }
		virtual const TSharedPtr<const SWidget> GetWidget() const override { return FKraterOpening::GetScreen(); }
	};

	TSharedPtr<SWidget> Screen;
}

TSharedPtr<SWidget> FKraterOpening::GetScreen()
{
	return Screen;
}

void FKraterOpening::Reach(float Share)
{
	Goal = FMath::Max(Goal.load(), FMath::Lerp(EngineShare, 1.f, FMath::Clamp(Share, 0.f, 1.f)));
}

bool FKraterOpening::IsFull()
{
	return Filled > 0.995f;
}

void FKraterOpening::Leave()
{
	Left = FPlatformTime::Seconds();
}

bool FKraterOpening::HasLeft()
{
	if (Left > 0 && FPlatformTime::Seconds() - Left > LeaveTime)
	{
		Screen.Reset();
	}
	return !Screen;
}

TConstArrayView<const TCHAR*> FKraterOpening::GetLines()
{
	return Lines;
}

class FKraterOpeningModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		const TCHAR* Command = FCommandLine::Get();
		const bool bPlaysItself = FParse::Param(Command, TEXT("KraterDemo")) || FApp::IsUnattended();
		if (GIsEditor || IsRunningCommandlet() || IsRunningDedicatedServer() || !FApp::CanEverRender() || !FSlateApplication::IsInitialized() || (bPlaysItself && !FParse::Param(Command, TEXT("KraterOpening"))))
		{
			return;
		}
		const FString Folder = FPaths::ProjectContentDir() / TEXT("Krater/Interface");
		Look = MakeShared<FSlateStyleSet>(StyleName);
		// Each is at least 256 pixels wide or high: the engine packs smaller ones into one picture, where a part of one cannot be asked for
		for (const TCHAR* Name : { TEXT("Back.jpg"), TEXT("Mould.png"), TEXT("Sand.png"), TEXT("Shine.png"), TEXT("Metal.png"), TEXT("Stream.png"), TEXT("Pot.png"), TEXT("Glow.png") })
		{
			Look->Set(*FPaths::GetBaseFilename(Name), new FSlateImageBrush(Folder / TEXT("Opening") / Name, FVector2f(64, 64)));
		}
		Look->Set(TEXT("White"), new FSlateColorBrush(FLinearColor::White));
		Look->Set(TEXT("Letters"), FSlateFontInfo(MakeShared<FStandaloneCompositeFont>(TEXT("Bold"), Folder / TEXT("Geologica-Bold.ttf"), EFontHinting::None, EFontLoadingPolicy::LazyLoad), 23));
		FSlateStyleRegistry::RegisterSlateStyle(*Look);
		Screen = SNew(SKraterOpening);
		if (FPreLoadScreenManager* Manager = FPreLoadScreenManager::Get())
		{
			Manager->RegisterPreLoadScreen(MakeShared<FKraterEngineScreen>());
		}
	}

	virtual void ShutdownModule() override
	{
		Screen.Reset();
		if (Look)
		{
			FSlateStyleRegistry::UnRegisterSlateStyle(*Look);
		}
	}

private:
	TSharedPtr<FSlateStyleSet> Look;
};

IMPLEMENT_MODULE(FKraterOpeningModule, KraterOpening)
