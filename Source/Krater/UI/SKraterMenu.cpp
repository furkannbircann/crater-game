#include "SKraterMenu.h"
#include "KraterGameState.h"
#include "KraterKeeper.h"
#include "KraterLook.h"
#include "KraterText.h"
#include "KraterTuning.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealEngine.h"

namespace
{
	/** The slider's track, and the left side of the words to choose from. */
	constexpr float TrackLeft = 446, TrackRight = 836, WordsLeft = 438;
	/** The top of the first setting, and from there to the next one. */
	constexpr float RowTop = 232, RowStep = 104;
	/** Where the page of settings ends. */
	constexpr float BoardWide = 993;

	FSlateFontInfo WordLetters() { return FKraterLook::Letters(EKraterLetters::Bold, 27); }
	bool IsAny(const FKey& Key, std::initializer_list<FKey> Keys) { return Algo::Find(Keys, Key) != nullptr; }
}

void SKraterMenu::Construct(const FArguments& Args, AKraterDigger* InDigger, EKraterShop InPlace)
{
	Digger = InDigger;
	Place = InPlace;
	SetCanTick(false);
	SetVisibility(EVisibility::Collapsed);
}

void SKraterMenu::Open()
{
	SKraterScreen::Open();
	bPressing = bDragging = bAsking = bSettings = false;
	Chosen = ELine::Go;
}

bool SKraterMenu::IsGuest() const
{
	return Digger.IsValid() && Digger->GetWorld()->IsNetMode(NM_Client);
}

TArray<SKraterMenu::ELine> SKraterMenu::GetLines() const
{
	if (!bSettings)
	{
		return { ELine::Go, ELine::Settings, ELine::Quit };
	}
	TArray<ELine> Lines = { ELine::Volume, ELine::Look, ELine::View, ELine::Screen, ELine::Quality, ELine::Sync, ELine::Anew, ELine::Back };
	if (IsGuest()) // the dig is not theirs
	{
		Lines.Remove(ELine::Anew);
	}
	return Lines;
}

FBox2f SKraterMenu::GetRoom(ELine Line)
{
	const auto Room = [](float Top, float Bottom, float Right) { return FBox2f(FVector2f(84, Top), FVector2f(Right, Bottom)); };
	switch (Line)
	{
	case ELine::Go: return Room(596, 748, 760);
	case ELine::Settings: return Room(764, 852, 760);
	case ELine::Quit: return Room(860, 948, 760);
	case ELine::Anew: return Room(880, 956, 960);
	case ELine::Back: return Room(974, 1040, 480);
	default:
	{
		const float Top = RowTop + RowStep * (int32(Line) - int32(ELine::Volume));
		return Room(Top - 30, Top + 66, 960);
	}
	}
}

TOptional<SKraterMenu::ELine> SKraterMenu::FindLine(const FVector2f& At) const
{
	for (const ELine Line : GetLines())
	{
		if (GetRoom(Line).IsInside(At))
		{
			return Line;
		}
	}
	return {};
}

TConstArrayView<const TCHAR*> SKraterMenu::GetWords(ELine Line)
{
	static constexpr const TCHAR* Screens[] = { TEXT("Tam ekran"), TEXT("Pencere") };
	static constexpr const TCHAR* Qualities[] = { TEXT("Düşük"), TEXT("Orta"), TEXT("Yüksek"), TEXT("En yüksek") };
	static constexpr const TCHAR* Syncs[] = { TEXT("Açık"), TEXT("Kapalı") };
	return Line == ELine::Screen ? MakeConstArrayView(Screens) : Line == ELine::Quality ? MakeConstArrayView(Qualities) : Line == ELine::Sync ? MakeConstArrayView(Syncs) : TConstArrayView<const TCHAR*>();
}

FBox2f SKraterMenu::GetWordRoom(ELine Line, int32 Word)
{
	const TConstArrayView<const TCHAR*> Words = GetWords(Line);
	const float Top = RowTop + RowStep * (int32(Line) - int32(ELine::Volume)) - 9;
	float Left = WordsLeft;
	for (int32 N = 0; N < Word; N++)
	{
		Left += FKraterPen::Measure(Words[N], WordLetters()) + 34;
	}
	return FBox2f(FVector2f(Left, Top), FVector2f(Left + FKraterPen::Measure(Words[Word], WordLetters()) + 30, Top + 47));
}

int32 SKraterMenu::GetWord(ELine Line)
{
	const UGameUserSettings& Settings = *GEngine->GetGameUserSettings();
	return Line == ELine::Screen ? GSystemResolution.WindowMode == EWindowMode::Windowed // the window that is there: the command line may have asked for another one than was kept
		: Line == ELine::Quality ? Settings.GetOverallScalabilityLevel() : !Settings.IsVSyncEnabled();
}

void SKraterMenu::SetWord(ELine Line, int32 Word)
{
	UGameUserSettings& Settings = *GEngine->GetGameUserSettings();
	if (Line == ELine::Screen)
	{
		const FIntPoint Desktop = Settings.GetDesktopResolution();
		Settings.SetFullscreenMode(Word == 0 ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
		Settings.SetScreenResolution(Word == 0 ? Desktop : Desktop * 5 / 6);
		Settings.ApplyResolutionSettings(false);
	}
	else
	{
		Line == ELine::Quality ? Settings.SetOverallScalabilityLevel(Word) : Settings.SetVSyncEnabled(Word == 0);
		Settings.ApplyNonResolutionSettings(); // and not the size of the window, which the command line may have set
	}
	Settings.SaveSettings();
}

SKraterMenu::FRange SKraterMenu::GetRange(ELine Line)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	return Line == ELine::Volume ? FRange{ 0, 1, 0.05f } : Line == ELine::Look ? FRange{ float(Tune.LookShares.X), float(Tune.LookShares.Y), 0.1f } : FRange{ float(Tune.ViewAngles.X), float(Tune.ViewAngles.Y), 1 };
}

float& SKraterMenu::ValueOf(FKraterOptions& Options, ELine Line)
{
	return Line == ELine::Volume ? Options.Volume : Line == ELine::Look ? Options.Look : Options.View;
}

void SKraterMenu::SetValue(ELine Line, float Value) const
{
	FKraterOptions Options = Digger->GetOptions();
	float& Now = ValueOf(Options, Line);
	const float Fine = Line == ELine::Volume ? 0.01f : GetRange(Line).Step;
	const float New = FMath::GridSnap(Value, Fine);
	if (!FMath::IsNearlyEqual(Now, New, Fine / 10))
	{
		Now = New;
		Digger->SetOptions(Options);
	}
}

void SKraterMenu::Drag(float X) const
{
	const FRange Range = GetRange(Chosen);
	SetValue(Chosen, FMath::GetMappedRangeValueClamped(FVector2f(TrackLeft, TrackRight), FVector2f(Range.Low, Range.High), X));
}

void SKraterMenu::Choose(ELine Line)
{
	if (Chosen != Line)
	{
		Chosen = Line;
		ChosenAt = FSlateApplication::Get().GetCurrentTime();
		bPressing = bAsking = false;
	}
}

void SKraterMenu::Shift(int32 Way)
{
	if (IsSlider(Chosen))
	{
		FKraterOptions Options = Digger->GetOptions();
		const FRange Range = GetRange(Chosen);
		SetValue(Chosen, FMath::Clamp(ValueOf(Options, Chosen) + Way * Range.Step, Range.Low, Range.High));
	}
	else if (const int32 Count = GetWords(Chosen).Num(); Count > 0)
	{
		const int32 Now = GetWord(Chosen), New = FMath::Clamp(Now + Way, 0, Count - 1);
		if (New != Now)
		{
			SetWord(Chosen, New);
		}
	}
	else
	{
		return;
	}
	Digger->Tap();
}

void SKraterMenu::Turn(bool bToSettings)
{
	bSettings = bToSettings;
	Choose(bSettings ? ELine::Volume : ELine::Settings);
}

void SKraterMenu::Press()
{
	bPressing = false;
	if (Chosen == ELine::Go)
	{
		Digger->LeaveShop();
		return;
	}
	Digger->Tap();
	switch (Chosen)
	{
	case ELine::Settings: Turn(true); break;
	case ELine::Back: Turn(false); break;
	case ELine::Quit: UKismetSystemLibrary::QuitGame(Digger.Get(), Digger->GetController<APlayerController>(), EQuitPreference::Quit, false); break;
	case ELine::Anew:
		if (AKraterKeeper* Keeper = bAsking ? AKraterKeeper::In(*Digger) : nullptr)
		{
			Keeper->Restart(true);
		}
		bAsking = !bAsking;
		break;
	default:
		if (const int32 Count = GetWords(Chosen).Num(); Count > 0)
		{
			SetWord(Chosen, (GetWord(Chosen) + 1) % Count);
		}
	}
}

FReply SKraterMenu::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	const bool bNew = !Event.IsRepeat();
	if (!Digger.IsValid())
	{
		return FReply::Unhandled();
	}
	if (IsAny(Key, { EKeys::Escape, EKeys::Gamepad_FaceButton_Right }))
	{
		if (bNew && bSettings)
		{
			Digger->Tap();
			Turn(false);
		}
		else
		{
			bClosing |= bNew && Place == EKraterShop::Menu;
		}
		return FReply::Handled();
	}
	if (IsAny(Key, { EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom }) && !Event.IsAltDown())
	{
		bPressing |= bNew;
		return FReply::Handled();
	}
	const int32 Down = IsAny(Key, { EKeys::Down, EKeys::S, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down }) - IsAny(Key, { EKeys::Up, EKeys::W, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up });
	const int32 Right = IsAny(Key, { EKeys::Right, EKeys::D, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right }) - IsAny(Key, { EKeys::Left, EKeys::A, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left });
	if (Down != 0)
	{
		const TArray<ELine> Lines = GetLines();
		Choose(Lines[(Lines.IndexOfByKey(Chosen) + Down + Lines.Num()) % Lines.Num()]);
		Digger->Tap();
	}
	else if (Right != 0)
	{
		Shift(Right);
	}
	return Down != 0 || Right != 0 ? FReply::Handled() : FReply::Unhandled();
}

FReply SKraterMenu::OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Digger.IsValid() && bClosing)
	{
		Digger->LeaveShop();
	}
	else if (Digger.IsValid() && bPressing)
	{
		Press();
	}
	return FReply::Handled();
}

FReply SKraterMenu::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const FVector2f At(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
	if (bDragging && Digger.IsValid())
	{
		Drag(At.X);
	}
	else if (const TOptional<ELine> Line = FindLine(At); Line && !Event.GetCursorDelta().IsZero()) // the keys choose too, while the mouse rests
	{
		Choose(*Line);
	}
	return FReply::Handled();
}

FReply SKraterMenu::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const FVector2f At(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
	const TOptional<ELine> Line = FindLine(At);
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !Line || !Digger.IsValid())
	{
		return FReply::Handled();
	}
	Choose(*Line);
	if (IsSlider(Chosen))
	{
		if (At.X > TrackLeft - 24)
		{
			bDragging = true;
			Drag(At.X);
			return FReply::Handled().CaptureMouse(AsShared());
		}
		return FReply::Handled();
	}
	const int32 Words = GetWords(Chosen).Num();
	for (int32 N = 0; N < Words; N++)
	{
		if (GetWordRoom(Chosen, N).IsInside(At) && N != GetWord(Chosen))
		{
			SetWord(Chosen, N);
			Digger->Tap();
		}
	}
	bPressing = Words == 0;
	return FReply::Handled();
}

FReply SKraterMenu::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (bDragging)
	{
		bDragging = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	const TOptional<ELine> Line = FindLine(FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())));
	if (bPressing && Digger.IsValid() && Line && *Line == Chosen)
	{
		Press();
	}
	bPressing = false;
	return FReply::Handled();
}

FString SKraterMenu::Describe() const
{
	const AKraterGameState* Now = Crew();
	if (!Now)
	{
		return FString();
	}
	if (Place == EKraterShop::Menu)
	{
		return Now->IsNetMode(NM_Standalone) ? TEXT("Oyun bekliyor") : Now->PlayerArray.Num() > 1 ? TEXT("Oyun sürüyor: arkadaşların kazıyor") : TEXT("Oyun sürüyor: kazın arkadaşlarına açık");
	}
	const bool bNew = Now->Deepest < 1 && Now->Money < 1;
	return bNew ? FString(TEXT("Yeni bir kazı başlar")) : FString::Printf(TEXT("%.0f m derine indin, %s paran var"), Now->Deepest, *KraterText::Amount(Now->Money));
}

void SKraterMenu::PaintList(FKraterPen& Pen) const
{
	const FLinearColor Cream = FKraterLook::Ink(FKraterLook::Cream), Edge = FKraterLook::Ink(FKraterLook::Dark);
	FSlateFontInfo Title = FKraterLook::Letters(EKraterLetters::Heavy, 172, 10);
	Title.LetterSpacing = -23;
	Pen.Write(TEXT("Krater"), 84, 67, Title, Edge);
	Pen.Write(TEXT("Krater"), 84, 60, Title, Cream);

	Pen.Write(Place == EKraterShop::Front ? TEXT("Başla") : TEXT("Devam"), 150, 610, FKraterLook::Letters(EKraterLetters::Heavy, 76, 4), Cream);
	Pen.Write(Describe(), 153, 704, FKraterLook::Letters(EKraterLetters::Regular, 27, FKraterLook::Rim), Cream);
	const FSlateFontInfo Smaller = FKraterLook::Letters(EKraterLetters::Heavy, 58, 4);
	Pen.Write(TEXT("Ayarlar"), 150, 776, Smaller, Cream);
	Pen.Write(TEXT("Çık"), 150, 872, Smaller, Cream);
	Pen.Write(Digger->GetNotice(), 150, 990, FKraterLook::Letters(EKraterLetters::Bold, 27, FKraterLook::Rim), FKraterLook::Ink(Digger->IsNoticeBad() ? FKraterLook::Warn : FKraterLook::Cream));

	const float Slide = 14 * FMath::Max(0.f, 1 - float(FSlateApplication::Get().GetCurrentTime() - ChosenAt) / 0.12f);
	Pen.Tip(130 - Slide, Chosen == ELine::Go ? 650 : Chosen == ELine::Settings ? 807 : 903, 46, 48, FKraterLook::Ink(FKraterLook::Orange), true, 5);
}

void SKraterMenu::PaintSettings(FKraterPen& Pen, float Tall) const
{
	const FLinearColor Cream = FKraterLook::Ink(FKraterLook::Cream), Mark = FKraterLook::Ink(FKraterLook::Orange), Dimmed = FKraterLook::Ink(FKraterLook::Faint);
	Pen.Box(0, 0, BoardWide, Tall, FKraterLook::Ink(FKraterLook::Board));
	Pen.Box(BoardWide, 0, 7, Tall, FKraterLook::Ink(TEXT("150a06")));
	Pen.Box(0, 0, BoardWide, 22, FKraterLook::Ink(TEXT("e08a24")));
	for (float X = -10; X < BoardWide; X += 54)
	{
		Pen.Fill({ FVector2f(X, 0), FVector2f(X + 26, 0) }, { FVector2f(X - 22, 22), FVector2f(X + 4, 22) }, FKraterLook::Ink(TEXT("1b100b")));
	}
	Pen.Write(TEXT("Ayarlar"), 150, 84, FKraterLook::Letters(EKraterLetters::Heavy, 74), Cream);

	const FSlateFontInfo Name = FKraterLook::Letters(EKraterLetters::Bold, 31);
	constexpr const TCHAR* Names[] = { TEXT("Ses"), TEXT("Fare hızı"), TEXT("Görüş açısı"), TEXT("Ekran"), TEXT("Görüntü kalitesi"), TEXT("Dikey eşitleme"), TEXT("Baştan başla") };
	FKraterOptions Options = Digger->GetOptions();
	for (const ELine Line : GetLines())
	{
		const int32 Row = int32(Line) - int32(ELine::Volume);
		const float Y = Line == ELine::Anew ? 900 : RowTop + RowStep * Row;
		if (Line == Chosen)
		{
			Pen.Tip(128, Line == ELine::Back ? 1004 : Y + 16, 42, 38, Mark, true, 0);
		}
		if (Line == ELine::Back)
		{
			Pen.Keys({ { TEXT("Esc"), TEXT("Geri") } }, 150, 986, 27, EKraterLetters::Bold, 0);
			continue;
		}
		Pen.Write(Names[Row], 150, Y, Name, Cream);
		if (IsSlider(Line))
		{
			const FRange Range = GetRange(Line);
			const float Value = ValueOf(Options, Line), X = FMath::GetMappedRangeValueClamped(FVector2f(Range.Low, Range.High), FVector2f(TrackLeft, TrackRight), Value);
			const FVector4 Round(7, 7, 7, 7);
			Pen.Box(TrackLeft - 7, Y + 9, TrackRight - TrackLeft + 14, 14, FKraterLook::Ink(TEXT("120805")), Round);
			Pen.Box(TrackLeft - 7, Y + 9, X - TrackLeft + 14, 14, Mark, Round);
			const FVector2f Corners[] = { { X - 13, Y - 4 }, { X, Y - 4 }, { X + 13, Y - 4 }, { X + 13, Y + 20 }, { X, Y + 36 }, { X - 13, Y + 20 } };
			Pen.Line({ Corners[0], Corners[2], Corners[3], Corners[4], Corners[5], Corners[0], Corners[2] }, FKraterLook::Ink(FKraterLook::Dark), 6);
			Pen.Fill({ Corners[0], Corners[1], Corners[2] }, { Corners[5], Corners[4], Corners[3] }, Cream);
			Pen.Write(Line == ELine::Volume ? FString::Printf(TEXT("%%%d"), FMath::RoundToInt32(Value * 100)) : Line == ELine::Look ? KraterText::Decimal(Value) : FString::Printf(TEXT("%.0f°"), Value),
				872, Y + 2, WordLetters(), FKraterLook::Ink(TEXT("ffcf8a")));
		}
		const TConstArrayView<const TCHAR*> Words = GetWords(Line);
		const int32 On = Words.IsEmpty() ? INDEX_NONE : GetWord(Line);
		for (int32 N = 0; N < Words.Num(); N++)
		{
			const FBox2f Room = GetWordRoom(Line, N);
			if (N == On)
			{
				const FVector2f Size = Room.GetSize();
				Pen.Box(Room.Min.X, Room.Min.Y + 4, Size.X, Size.Y, FKraterLook::Ink(FKraterLook::Shade), FVector4(6, 6, 6, 6));
				Pen.Box(Room.Min.X, Room.Min.Y, Size.X, Size.Y, Cream, FVector4(6, 6, 6, 6));
			}
			Pen.Write(Words[N], Room.GetCenter().X, Room.Min.Y + 9, FKraterLook::Letters(N == On ? EKraterLetters::Bold : EKraterLetters::Regular, 27), N == On ? FKraterLook::Ink(FKraterLook::Dark) : Dimmed, 0.5f);
		}
		if (Line == ELine::Anew)
		{
			const bool bTold = !Digger->GetNotice().IsEmpty();
			Pen.Write(bTold ? *Digger->GetNotice() : bAsking ? TEXT("Emin misin? Bir daha bas.") : TEXT("Bu kazı kapanır, yenisi açılır. Önce sorar."), TrackLeft, Y + 5,
				FKraterLook::Letters(bAsking ? EKraterLetters::Bold : EKraterLetters::Regular, 24), bAsking || bTold ? FKraterLook::Ink(FKraterLook::Warn) : Dimmed);
		}
	}
}

int32 SKraterMenu::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const
{
	if (!Digger.IsValid())
	{
		return Layer;
	}
	const FVector2f Size(Geometry.GetLocalSize());
	FKraterPen Pen{ Out, Geometry, Layer };
	if (bSettings)
	{
		PaintSettings(Pen, Size.Y);
	}
	else
	{
		Pen.Fade(0, 0, Size.X * 0.45f, Size.Y, FLinearColor(0.013f, 0.0024f, 0.0006f, Place == EKraterShop::Front ? 0.42f : 0.75f));
		PaintList(Pen);
	}
	return Pen.Layer;
}
