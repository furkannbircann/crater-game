#include "SKraterMenu.h"
#include "KraterGameState.h"
#include "KraterKeeper.h"
#include "KraterLook.h"
#include "KraterStage.h"
#include "KraterParty.h"
#include "Engine/GameInstance.h"
#include "KraterText.h"
#include "KraterTrio.h"
#include "KraterTuning.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerState.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealEngine.h"

namespace
{
	/** The slider's track, and the left side of the words to choose from. */
	constexpr float TrackLeft = 446, TrackRight = 836, WordsLeft = 438;
	/** The top of the first setting, and from there to the next one. */
	constexpr float RowTop = 226, RowStep = 81;
	void CycleResolution(int32 Direction)
	{
		auto& Settings = *GEngine->GetGameUserSettings();
		const FIntPoint Desktop = Settings.GetDesktopResolution();
		const FIntPoint Current(GSystemResolution.ResX,GSystemResolution.ResY);
		TArray<FIntPoint> Modes;
		UKismetSystemLibrary::GetSupportedFullscreenResolutions(Modes);
		const bool Windowed = GSystemResolution.WindowMode == EWindowMode::Windowed;
		if (Windowed || !Modes.Num())
		{
			for (FIntPoint Size : { FIntPoint(1024,576), FIntPoint(1280,720), FIntPoint(1600,900), FIntPoint(1920,1080), FIntPoint(2560,1440) })
			{ Modes.AddUnique(Size); }
		}
		Modes.AddUnique(Desktop);
		Modes.RemoveAll([&](FIntPoint Size) { return Size.X < 960 || Size.Y < 540 || Size.X > Desktop.X || Size.Y > Desktop.Y || (Windowed && Size.Y >= Desktop.Y); });
		if (Modes.IsEmpty()) { return; }
		Modes.AddUnique(Current);
		Modes.Sort([](FIntPoint A, FIntPoint B) { return A.X == B.X ? A.Y < B.Y : A.X < B.X; });
		const FIntPoint Size = Modes[(Modes.IndexOfByKey(Current) + Direction + Modes.Num()) % Modes.Num()];
		Settings.SetFullscreenMode(Windowed ? EWindowMode::Windowed : Size == Desktop ? EWindowMode::WindowedFullscreen : EWindowMode::Fullscreen);
		Settings.SetScreenResolution(Size);
		Settings.ApplyResolutionSettings(false);
		Settings.ConfirmVideoMode();
		Settings.SaveSettings();
	}
	/** How far the pictures of the buttons go beyond them, for their shadows and marks. */
	constexpr float Around = 32;
	/** How wide the start menu's picture is. */
	constexpr float SceneWide = 2520;
	constexpr int32 SceneTall = 1080;
	/** The middle of the front robot's face. */
	const FVector2f FaceAt(1535, 330);
	/** The buttons of the list from the top down: as a plate, which the chosen one is, and drawn in chalk, as those that wait for it are. */
	constexpr const TCHAR* Plates[] = { TEXT("PlateBig"), TEXT("PlateMiddle"), TEXT("PlateSmall") }, * Chalks[] = { TEXT("ChalkBig"), TEXT("ChalkMiddle"), TEXT("ChalkSmall") };

	FSlateFontInfo WordLetters() { return FKraterLook::Letters(EKraterLetters::Bold, 27); }
	bool IsAny(const FKey& Key, std::initializer_list<FKey> Keys) { return Algo::Find(Keys, Key) != nullptr; }
}

FVector2D SKraterMenu::HeadFor(const FVector2f& At)
{
	const FVector2D Way(At - FaceAt);
	return FVector2D(FMath::Clamp(Way.X * 42 / FaceAt.X, -42.0, 14.0), FMath::Clamp(Way.Y * 26 / 750, -10.0, 26.0));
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
	PreviewPaint.Reset();
	LaunchStep = ELaunch::Idle;
	Page = EPage::Main;
	bPressing = bDragging = bAsking = bSettings = false;
	Chosen = ELine::Go;
	bJoiningDig = Place == EKraterShop::Front && IsGuest() && Digger->bChoosingForDig;
	if (bJoiningDig)
	{
		Page = EPage::Lobby;
		PreviewPaint = Digger->LobbyPaint;
		Chosen = ELine::Launch;
	}
	else if (Place == EKraterShop::Front && Crew() && Crew()->bInLobby)
	{
		Page = EPage::Lobby;
		Chosen = ELine::Ready;
	}
}

bool SKraterMenu::IsGuest() const
{
	return Digger.IsValid() && Digger->GetWorld()->IsNetMode(NM_Client);
}

TArray<SKraterMenu::ELine> SKraterMenu::GetLines() const
{
	if (Page == EPage::Modes)
	{
		return { ELine::Solo, ELine::Host, ELine::Return };
	}
	if (Page == EPage::Lobby)
	{
		if (LaunchStep == ELaunch::Travelling) { return {}; }
		if (LaunchStep == ELaunch::ChooseDig) { return { ELine::Leave, ELine::Ready, ELine::Launch }; }
		if (LaunchStep == ELaunch::ConfirmNew) { return { ELine::Leave, ELine::Ready }; }
		if (LaunchStep == ELaunch::Failed) { return { ELine::Leave }; }
		TArray<ELine> Actions = { ELine::Leave, ELine::Paint, ELine::Ready };
		if (PreviewPaint || (Digger.IsValid() && Digger->CanLaunch())) { Actions.Add(ELine::Launch); }
		if (!PreviewPaint && !IsGuest() && Crew())
		{
			if (!Crew()->LobbyMember(1)) { Actions.Add(ELine::Invite2); }
			if (!Crew()->LobbyMember(2)) { Actions.Add(ELine::Invite3); }
			if (!Crew()->LobbyMember(3)) { Actions.Add(ELine::Invite4); }
		}
		return Actions;
	}
	if (!bSettings)
	{
		return { ELine::Go, ELine::Settings, ELine::Quit };
	}
	TArray<ELine> Lines = { ELine::Volume, ELine::Look, ELine::View, ELine::Gauges, ELine::Screen, ELine::Resolution, ELine::Quality, ELine::Sync, ELine::Anew, ELine::Back };
	if (IsGuest()) // the dig is not theirs
	{
		Lines.Remove(ELine::Anew);
	}
	return Lines;
}

FBox2f SKraterMenu::GetRoom(ELine Line)
{
	const auto Room = [](float Top, float Bottom, float Right, float Left = 84) { return FBox2f(FVector2f(Left, Top), FVector2f(Right, Bottom)); };
	switch (Line)
	{
	case ELine::Invite2:
	case ELine::Invite3:
	case ELine::Invite4:
	{
		const float X = AKraterTrio::Centers[1 + int32(Line) - int32(ELine::Invite2)];
		return Room(336,685,X+128,X-128);
	}
	case ELine::Solo:
	case ELine::Go: return Room(418, 748, 1140, 93);
	case ELine::Host:
	case ELine::Settings: return Room(778, 1022, 880, 130);
	case ELine::Return:
	case ELine::Quit: return Room(778, 1022, 1435, 945);
	case ELine::Leave: return Room(902, 1025, 310, 54);
	case ELine::Paint: return Room(902,1025,700,340);
	case ELine::Ready: return Room(886, 1034, 1280, 766);
	case ELine::Launch: return Room(900, 1020, 1865, 1354);
	case ELine::Anew: return Room(880, 956, 960);
	case ELine::Back: return Room(974, 1040, 480);
	default:
	{
		const float Top = RowTop + RowStep * (int32(Line) - int32(ELine::Volume));
		return Room(Top - 24, Top + 56, 960);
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
	return Line == ELine::Volume ? FRange{ 0, 1, 0.05f } : Line == ELine::Look ? FRange{ float(Tune.LookShares.X), float(Tune.LookShares.Y), 0.1f } : Line == ELine::Gauges ? FRange{ float(Tune.GaugeScales.X), float(Tune.GaugeScales.Y), 0.05f } : FRange{ float(Tune.ViewAngles.X), float(Tune.ViewAngles.Y), 1 };
}

float& SKraterMenu::ValueOf(FKraterOptions& Options, ELine Line)
{
	return Line == ELine::Volume ? Options.Volume : Line == ELine::Look ? Options.Look : Line == ELine::Gauges ? Options.Gauges : Options.View;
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
	if (Chosen == ELine::Resolution) { CycleResolution(Way); Digger->Tap(); return; }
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

void SKraterMenu::GoBack()
{
	if (bJoiningDig)
	{
		Digger->GetGameInstance()->GetSubsystem<UKraterParty>()->GoHome();
		return;
	}
	if (LaunchStep == ELaunch::Travelling) { return; }
	if (LaunchStep != ELaunch::Idle)
	{
		LaunchStep = ELaunch::Idle;
		Choose(ELine::Ready);
		return;
	}
	if (PreviewPaint)
	{
		PreviewPaint.Reset();
		Choose(ELine::Paint);
		return;
	}
	if (Page == EPage::Lobby)
	{
		if (IsGuest())
		{
			Digger->GetGameInstance()->GetSubsystem<UKraterParty>()->GoHome();
			return;
		}
		Digger->GetGameInstance()->GetSubsystem<UKraterParty>()->Close();
		Digger->SetLobby(false);
	}
	Page = Page == EPage::Lobby ? EPage::Modes : EPage::Main;
	Choose(Page == EPage::Modes ? ELine::Host : ELine::Go);
}

void SKraterMenu::Press()
{
	bPressing = false;
	Digger->Tap();
	if (Page == EPage::Exit)
	{
		if (Chosen == ELine::Quit) { GoBack(); return; }
		if (Chosen == ELine::Settings)
		{
			UKismetSystemLibrary::QuitGame(Digger.Get(), Digger->GetController<APlayerController>(), EQuitPreference::Quit, false);
			return;
		}
		if (Chosen != ELine::Go) { return; }
		UGameInstance* Game = Digger->GetGameInstance();
		UKraterParty* Party = Game->GetSubsystem<UKraterParty>();
		Game->GetSubsystem<UKraterWelcome>()->ShowOnReturn();
		Digger->LeaveShop();
		if (IsGuest()) { Party->GoHome(); }
		else
		{
			Party->Close();
			// Ordinary world teardown saves the current dig, including the host's crew.
			UGameplayStatics::OpenLevel(Game, FName(TEXT("/Engine/Maps/Entry")));
		}
		return;
	}
	if (PreviewPaint)
	{
		if (Chosen == ELine::Leave) { GoBack(); }
		else if (Chosen == ELine::Launch)
		{
			if (bJoiningDig)
			{
				Digger->ServerJoinDig(*PreviewPaint);
				return;
			}
			if (*PreviewPaint != Digger->LobbyPaint) { Digger->ServerLobbyChoice(*PreviewPaint,false); }
			PreviewPaint.Reset();
			Choose(ELine::Ready);
		}
		else { PreviewPaint = (*PreviewPaint + (Chosen == ELine::Paint ? 3 : 1)) % 4; }
		return;
	}
	if (LaunchStep == ELaunch::Travelling) { return; }
	if (LaunchStep != ELaunch::Idle && Chosen == ELine::Leave) { GoBack(); return; }
	if (Page == EPage::Lobby && (LaunchStep != ELaunch::Idle || Chosen == ELine::Launch))
	{
		if (!Digger->CanLaunch())
		{
			LaunchStep = ELaunch::Idle;
			Choose(ELine::Ready);
			return;
		}
		AKraterKeeper* Keeper = AKraterKeeper::In(*Digger);
		if (!Keeper) { return; }
		if (LaunchStep == ELaunch::Idle && Keeper->HasSavedDig())
		{
			LaunchStep = ELaunch::ChooseDig;
			Choose(ELine::Ready);
			return;
		}
		if (LaunchStep == ELaunch::ChooseDig && Chosen == ELine::Launch)
		{
			LaunchStep = ELaunch::ConfirmNew;
			Choose(ELine::Leave);
			return;
		}
		const bool bNew = LaunchStep == ELaunch::ConfirmNew;
		if (LaunchStep != ELaunch::Idle && Chosen != ELine::Ready) { return; }
		if (!Keeper->LaunchLobby(bNew))
		{
			LaunchStep = ELaunch::Failed;
			Choose(ELine::Leave);
		}
		else { LaunchStep = bNew ? ELaunch::Travelling : ELaunch::Idle; }
		return;
	}
	if (Chosen == ELine::Go && Place == EKraterShop::Front)
	{
		Page = EPage::Modes;
		Choose(ELine::Solo);
		return;
	}
	if (Chosen == ELine::Go || Chosen == ELine::Solo)
	{
		Digger->LeaveShop();
		return;
	}
	switch (Chosen)
	{
	case ELine::Invite2:
	case ELine::Invite3:
	case ELine::Invite4:
		if (GetLines().Contains(Chosen)) { Digger->StepUp(EKraterShop::Friends); }
		break;
	case ELine::Host: Digger->SetLobby(true); Page = EPage::Lobby; Choose(ELine::Ready); break;
	case ELine::Paint: PreviewPaint = Digger->LobbyPaint; Choose(ELine::Launch); break;
	case ELine::Leave:
	case ELine::Return: GoBack(); break;
	case ELine::Ready:
		Digger->ServerLobbyChoice(Digger->LobbyPaint,!Digger->bLobbyReady);
		if (Digger->CanLaunch()) { Choose(ELine::Launch); }
		break;
	case ELine::Settings: Turn(true); break;
	case ELine::Resolution: CycleResolution(1); break;
	case ELine::Back: Turn(false); break;
	case ELine::Quit:
		if (Place == EKraterShop::Menu) { Page = EPage::Exit; Choose(ELine::Go); }
		else { UKismetSystemLibrary::QuitGame(Digger.Get(), Digger->GetController<APlayerController>(), EQuitPreference::Quit, false); }
		break;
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
		if (bNew && Page != EPage::Main)
		{
			Digger->Tap();
			GoBack();
		}
		else if (bNew && bSettings)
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
	if (PreviewPaint && Right)
	{
		PreviewPaint = (*PreviewPaint + Right + 4) % 4;
		Choose(ELine::Launch);
		Digger->Pass();
		return FReply::Handled();
	}
	if (const int32 Step = Down != 0 || bSettings ? Down : Right; Step != 0) // two of the list's buttons are side by side
	{
		const TArray<ELine> Lines = GetLines();
		if (Lines.IsEmpty()) { return FReply::Handled(); }
		Choose(Lines[(Lines.IndexOfByKey(Chosen) + Step + Lines.Num()) % Lines.Num()]);
		Watched = GetRoom(Chosen).GetCenter();
		Digger->Pass();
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
	const FVector2f At(Stage(Geometry).AbsoluteToLocal(Event.GetScreenSpacePosition()));
	if (!Event.GetCursorDelta().IsZero())
	{
		Watched = At;
		if (Page == EPage::Lobby) { LobbyCursor = At; }
	}
	if (bDragging && Digger.IsValid())
	{
		Drag(At.X);
	}
	else if (const TOptional<ELine> Line = FindLine(At); Line && !Event.GetCursorDelta().IsZero()) // the keys choose too, while the mouse rests
	{
		if (*Line != Chosen && Digger.IsValid())
		{
			Digger->Pass();
		}
		Choose(*Line);
	}
	return FReply::Handled();
}

FReply SKraterMenu::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const FVector2f At(Stage(Geometry).AbsoluteToLocal(Event.GetScreenSpacePosition()));
	if (bJoiningDig && Event.GetEffectingButton() == EKeys::LeftMouseButton && At.Y > 235 && At.Y < 835)
	{
		for (int32 I = 0; I < 4; ++I)
		{
			if (FMath::Abs(At.X - AKraterTrio::Centers[I]) < 156)
			{
				PreviewPaint = I;
				Choose(ELine::Launch);
				Digger->Tap();
				return FReply::Handled();
			}
		}
	}
	const TOptional<ELine> Line = FindLine(At);
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !Line || !Digger.IsValid())
	{
		return FReply::Handled();
	}
	Choose(*Line);
	if (Chosen == ELine::Resolution)
	{
		Shift(At.X < 643 ? -1 : 1);
		return FReply::Handled();
	}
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
	const TOptional<ELine> Line = FindLine(FVector2f(Stage(Geometry).AbsoluteToLocal(Event.GetScreenSpacePosition())));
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

FGeometry SKraterMenu::Stage(const FGeometry& Geometry) const
{
	const FVector2f Size(Geometry.GetLocalSize());
	const float Small = Size.X / 1920;
	if (Page == EPage::Lobby && Small > 0)
	{
		const float Scale = FMath::Min(Small, Size.Y / 1080);
		const FVector2f Canvas(1920, 1080);
		return Geometry.MakeChild(Canvas, FSlateLayoutTransform(Scale, (Size - Canvas * Scale) * .5f));
	}
	if (Place != EKraterShop::Front || Small <= 0 || Small >= 1)
	{
		return Geometry;
	}
	return Geometry.MakeChild(FVector2f(1920, Size.Y), FSlateLayoutTransform(Small, FVector2f(0, Size.Y * (1 - Small))));
}

void SKraterMenu::PaintBack(FKraterPen& Pen, const FVector2f& Size) const
{
	if (Place == EKraterShop::Front)
	{
		Pen.Plate(FKraterLook::Drawing(TEXT("Scene")), 0, 0, FMath::Max(Size.X, SceneWide), Size.Y, SceneWide, 1920, 1); // beyond the picture its empty ground on the right gives way
		Pen.Top(FKraterLook::Drawing(TEXT("Scene")), FBox2f(FVector2f(0, -SceneTall), FVector2f(SceneWide, 1))); // goes on as the sky, where the screen is less wide than the picture
		PaintRobots(Pen);
	}
	else
	{
		Pen.Box(0, 0, Size.X, Size.Y, FKraterLook::Ink(FKraterLook::Dark).CopyWithNewOpacity(0.6f));
	}
}

void SKraterMenu::PaintRobots(FKraterPen& Pen) const
{
	const AKraterStage* Stands = Digger->GetStage();
	AKraterTrio* Trio = Stands ? Stands->GetTrio() : nullptr;
	if (!Trio)
	{
		return;
	}
	Trio->ShowLobby(false);
	Trio->Look(HeadFor(Watched));
	const FBox2f& Room = AKraterTrio::CrewRoom;
	Pen.Live(Trio->GetCrew(), Room);
	Pen.Draw(FKraterLook::Drawing(TEXT("Front")), 1095, 130, 905, 720); // Original foreground crop stays fixed as the shovel swings outside it.
	Pen.Live(Trio->GetHead(), AKraterTrio::HeadRoom);
}

void SKraterMenu::PaintList(FKraterPen& Pen) const
{
	const FLinearColor Cream = FKraterLook::Ink(FKraterLook::Cream), Engraved = FKraterLook::Ink(FKraterLook::Dark);
	if (Place == EKraterShop::Menu) // the start menu's picture has both
	{
		Pen.Plate(FKraterLook::Drawing(TEXT("Board")), 24, 372, 1484, 1040, 980, 120, 120); // its lower edge is under the screen's
		Pen.Draw(FKraterLook::Drawing(TEXT("Name")), 60, 104, 900, 290);
	}
	const float Drop = -12 * FMath::Max(0.f, 1 - float(FSlateApplication::Get().GetCurrentTime() - ChosenAt) / 0.12f);
	const auto Button = [&](ELine Line, const TCHAR* Word, float Size, float Top, const FString& More = FString())
	{
		const bool bOn = Line == Chosen;
		FBox2f Room = GetRoom(Line).ShiftBy(FVector2f(0, !bOn ? 0 : bPressing ? 5 : Drop));
		const FLinearColor& Ink = bOn ? Engraved : Cream;
		const FSlateFontInfo Letters = FKraterLook::Letters(EKraterLetters::Heavy, Size);
		const bool bHome = Page == EPage::Exit && Line == ELine::Go;
		const float Mark = bOn ? Size * 0.75f : 0;
		const float Left = Room.GetCenter().X - FKraterPen::Measure(Word, Letters) / 2 - (bHome ? Mark : Mark / 2);
		const float Y = bHome && More.IsEmpty() ? Room.GetCenter().Y - Size / 2 : Room.Min.Y + Top;
		const FBox2f Picture = Room.ExpandBy(Around);
		const int32 Index = int32(Line) - (Page == EPage::Modes ? int32(ELine::Solo) : 0);
		Pen.Draw(FKraterLook::Drawing((bOn ? Plates : Chalks)[Index]), Picture.Min.X, Picture.Min.Y, Picture.GetSize().X, Picture.GetSize().Y);
		if (bOn)
		{
			const float Middle = Y + Size * 0.54f, Half = Size * 0.29f;
			Pen.Fill({ { Left, Middle - Half }, { Left + Size * 0.55f, Middle } }, { { Left, Middle + Half }, { Left + Size * 0.55f, Middle } }, Ink);
		}
		Pen.Write(Word, Left + Mark, Y, Letters, Ink);
		if (!More.IsEmpty())
		{
			constexpr float Usual = 42, Widest = 880;
			const float Fits = FMath::Min(Usual, Usual * Widest / FKraterPen::Measure(More, FKraterLook::Letters(EKraterLetters::Bold, Usual)));
			Pen.Write(More, Room.GetCenter().X, Room.Min.Y + 243 - Fits / 2, FKraterLook::Letters(EKraterLetters::Bold, Fits), Ink, 0.5f);
		}
	};
	if (Page == EPage::Modes)
	{
		Button(ELine::Solo, TEXT("Tek oyunculu"), 111, 72, Describe());
		Button(ELine::Host, TEXT("Oyun kur"), 100, 67);
		Button(ELine::Return, TEXT("Geri"), 102, 67);
		return;
	}
	if (Page == EPage::Exit)
	{
		Button(ELine::Go, TEXT("Ana menüye dön"), 88, 82, Digger->GetWorld()->IsNetMode(NM_ListenServer) ? TEXT("Çıkarsan ekip oturumu kapanır") : TEXT(""));
		Button(ELine::Settings, TEXT("Masaüstüne çık"), 74, 81);
		Button(ELine::Quit, TEXT("Geri"), 102, 67);
		return;
	}
	Button(ELine::Go, Place == EKraterShop::Front ? TEXT("Başla") : TEXT("Devam"), 152, 46, Describe());
	Button(ELine::Settings, TEXT("Ayarlar"), 116, 62);
	Button(ELine::Quit, TEXT("Çık"), 116, 62);
	Pen.Write(Digger->GetNotice(), 540, 1036, FKraterLook::Letters(EKraterLetters::Bold, 27, FKraterLook::Rim), FKraterLook::Ink(Digger->IsNoticeBad() ? FKraterLook::Warn : FKraterLook::Cream));
}

void SKraterMenu::PaintLobby(FKraterPen& Pen) const
{
	const FLinearColor Cream = FKraterLook::Ink(FKraterLook::Cream), LetterInk = FKraterLook::Ink(FKraterLook::Dark);
	const FLinearColor Teal = FKraterLook::Ink(TEXT("123338")), TrimInk = FKraterLook::Ink(TEXT("ffbe51"));
	const auto Label = [&](const FString& Word, float X, float Y, float Size, FLinearColor Color)
	{
		Pen.Write(Word, X, Y - Size * .61f, FKraterLook::Letters(EKraterLetters::Heavy, Size), Color, .5f);
	};
	Pen.Box(-4000,-2000,10000,5000,Teal);
	Pen.Draw(FKraterLook::Drawing(TEXT("LobbyLandscape")),0,0,1920,1080);
	// One translucent layer behind the miners and controls. Absolute time keeps
	// the embers moving while the dig is paused, without a particle simulation.
	const FSlateBrush* Ember = FKraterLook::Drawing(TEXT("LobbyEmber"));
	const double Time = FSlateApplication::Get().GetCurrentTime();
	FRandomStream Sparks(391);
	const int32 EmberLayer = Pen.Layer++;
	for (int32 I = 0; I < 96; ++I)
	{
		const double Phase = Sparks.FRand();
		const double Cycle = Phase + Time / Sparks.FRandRange(3.5f,8.f);
		const float Age = float(FMath::Frac(Cycle));
		const float Radius = Sparks.FRandRange(6.f,17.f);
		const float Rise = Sparks.FRandRange(130.f,390.f);
		const double Wave = Time * (1.1 + Phase) + I;
		const float X = float(FMath::Fmod(Sparks.FRand()*1920 + FMath::FloorToDouble(Cycle)*379,1920.))
			+ Age*54 + 14*float(FMath::Sin(Wave));
		const float Y = Sparks.FRandRange(50.f,1120.f) - Rise*Age;
		if (X < Radius || X > 1920-Radius || Y < Radius || Y > 865) { continue; }
		const float Alpha = FMath::Sin(UE_PI*Age)*(.76f+.24f*float(FMath::Sin(4*Wave)));
		const FVector2f Extent(Radius,Radius*(1.f+.45f*Age));
		FSlateDrawElement::MakeBox(Pen.Out,EmberLayer,Pen.Area.ToPaintGeometry(Extent*2.f,
			FSlateLayoutTransform(FVector2f(X,Y)-Extent)),Ember,ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
	}
	// Keep the original header and control deck over the Blender camp.
	const FSlateBrush* ConsoleArt = FKraterLook::Drawing(TEXT("LobbyCamp"));
	const FBox2f CanvasUV(FVector2f(0,0),FVector2f(1920,1080));
	Pen.Fill({{533,65},{536,55},{559,32},{577,16},{587,15},{738,16},{750,16},{1169,16},{1181,16},{1327,15},{1340,16},{1363,39},{1381,56},{1384,65}},
		{{533,78},{536,89},{559,169},{577,190},{587,195},{738,195},{750,211},{1169,211},{1181,195},{1327,195},{1340,191},{1363,158},{1381,88},{1384,74}},
		FLinearColor::White,ConsoleArt,CanvasUV);
	Pen.Fill({{0,915},{59,852},{234,852},{259,864},{1864,864},{1920,918}},
		{{0,1080},{59,1080},{234,1080},{259,1080},{1864,1080},{1920,1080}},
		FLinearColor::White,ConsoleArt,CanvasUV);
	Label(bJoiningDig ? TEXT("ROBOT SEÇ") : TEXT("KAZI EKİBİ"),960,81,88,Cream);
	const auto* StageActor = Digger->GetStage();
	auto* Trio = StageActor ? StageActor->GetTrio() : nullptr;
	if (!Trio || !Crew()) { return; }
	Trio->ShowLobby(true);
	AKraterDigger* Pawns[4] = {};
	int32 Count = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		if (APlayerState* Member = Crew()->LobbyMember(I))
		{
			Pawns[I] = Member->GetPawn<AKraterDigger>();
			++Count;
		}
	}
	bool bPreview = false;
#if !UE_BUILD_SHIPPING
	bPreview = FParse::Param(FCommandLine::Get(),TEXT("KraterLobbyPreview"));
#endif
	if (bPreview || bJoiningDig) { Count = 4; }
	Label(bJoiningDig ? FString(TEXT("Kazı devam ediyor")) : FString::Printf(TEXT("Yalnızca davetle   •   %d/4"),Count),960,173,30,LetterInk);
	const float Pulse = float(FMath::Sin(FSlateApplication::Get().GetCurrentTime()*2));
	for (int32 I = 0; I < 4; ++I)
	{
		auto* Pawn = Pawns[I];
		if (bJoiningDig)
		{
			const FVector2D Aim(FMath::Clamp((LobbyCursor.X-AKraterTrio::Centers[I])*.065f,-42.f,42.f),
				FMath::Clamp((LobbyCursor.Y-273)*.048f,-20.f,26.f));
			Trio->Seat(I,I,I == *PreviewPaint ? Aim : FVector2D(0,0));
		}
		else if (Pawn == Digger.Get())
		{
			FVector2f CursorAt = LobbyCursor;
#if !UE_BUILD_SHIPPING
			if (Trio->TourCursor) { CursorAt = *Trio->TourCursor; }
#endif
			const FVector2D Aim(FMath::Clamp((CursorAt.X-AKraterTrio::Centers[I])*.065f,-42.f,42.f),
				FMath::Clamp((CursorAt.Y-273)*.048f,-20.f,26.f));
			Pawn->LookInLobby(Aim);
			Trio->Seat(I,PreviewPaint.Get(Pawn->LobbyPaint),Aim);
		}
		else if (Pawn) { Trio->Seat(I,Pawn->LobbyPaint,FVector2D(Pawn->LobbyAim)); }
		else { Trio->Seat(I,bPreview ? I : -1,FVector2D(I == 2 ? 26 : -23,I == 1 ? -10 : 11)); }
	}
	for (int32 I = 0; I < 4; ++I)
	{
		if (!bPreview && !bJoiningDig && !Pawns[I]) { continue; }
		const float X = AKraterTrio::Centers[I];
		for (int32 R = 0; R < 12; ++R)
		{
			const float Width = 135.f+5*R, Height = 15.f+2*R;
			Pen.Box(X-Width*.5f,704-Height*.5f,Width,Height,LetterInk.CopyWithNewOpacity(.12f),FVector4(20,20,20,20));
		}
	}
	if (Trio->GetLineup()->GetResourceObject()) { Pen.Live(Trio->GetLineup(),AKraterTrio::LobbyRoom); }
	for (int32 I = 0; I < 4; ++I)
	{
		const float X = AKraterTrio::Centers[I];
		APlayerState* Member = Crew()->LobbyMember(I);
		if (bJoiningDig)
		{
			const TCHAR* Coats[] = { TEXT("Turuncu"),TEXT("Kırmızı"),TEXT("Mor"),TEXT("Mavi") };
			const bool bPicked = I == *PreviewPaint;
			Pen.Box(X-148,744,296,86,bPicked ? TrimInk : Teal,FVector4(22,22,22,22));
			Label(Coats[I],X,787,35,bPicked ? LetterInk : Cream);
			continue;
		}
		if (Member || bPreview)
		{
			const TCHAR* Names[] = { TEXT("Usta"),TEXT("Ece"),TEXT("Deniz"),TEXT("Mert") };
			const FString Name = bPreview ? FString(Names[I]) : Member->GetPlayerName().Left(16);
			const bool Ready = (bPreview && I > 0) || (Pawns[I] && Pawns[I]->bLobbyReady);
			Pen.Plate(FKraterLook::Drawing(TEXT("RowLong")),X-166,725,332,133,890,45,45);
			Pen.Box(X-150,742,300,92,Teal,FVector4(16,16,16,16));
			for (float Edge : {-138.f,138.f})
			{
				Pen.Box(X+Edge-5,784,10,10,LetterInk,FVector4(5,5,5,5));
				Pen.Box(X+Edge-4,783,8,8,FKraterLook::Ink(TEXT("bb8764")),FVector4(4,4,4,4));
			}
			const float Fit = FMath::Min(28.f,28.f*288/FMath::Max(1.f,FKraterPen::Measure(Name,FKraterLook::Letters(EKraterLetters::Heavy,28))));
			Label(Name,X,766,Fit,Cream);
			if (PreviewPaint && Pawns[I] == Digger.Get())
			{
				const TCHAR* Coats[] = { TEXT("Turuncu"),TEXT("Kırmızı"),TEXT("Mor"),TEXT("Mavi") };
				Label(FString::Printf(TEXT("%s   •   %d/4"),Coats[*PreviewPaint],*PreviewPaint+1),X,807,24,TrimInk);
				continue;
			}
			const TCHAR* Role = I == 0 ? TEXT("Ev sahibi  •  ") : Pawns[I] == Digger.Get() ? TEXT("Sen  •  ") : TEXT("");
			const TCHAR* Status = !Pawns[I] && !bPreview ? TEXT("Bağlanıyor") : Ready ? TEXT("Hazır") : TEXT("Bekliyor");
			Label(FString(Role)+Status,X,807,24,Ready ? FKraterLook::Ink(TEXT("a7f074")) : TrimInk);
			continue;
		}
		Pen.Box(X-128,395,256,290,Teal.CopyWithNewOpacity(.38f),FVector4(54,54,36,36));
		Pen.Box(X-80,336,160,96,Teal.CopyWithNewOpacity(.38f),FVector4(35,35,25,25));
		for (float Side : {-1.f,1.f})
		{
			const FVector2f Shape[] = {{0,336},{58,336},{80,358},{80,395},{104,404},{128,436},{128,654},{99,685},{0,685}};
			for (int32 N = 1; N < UE_ARRAY_COUNT(Shape); ++N)
			{
				const FVector2f Start = FVector2f(X,0)+Shape[N-1]*FVector2f(Side,1);
				const FVector2f Delta = (Shape[N]-Shape[N-1])*FVector2f(Side,1);
				const int32 Steps = FMath::Max(1,FMath::RoundToInt(Delta.Size()/22));
				for (int32 J = 0; J < Steps; ++J)
				{
					Pen.Line({ Start+Delta*(float(J)/Steps),Start+Delta*((J+.66f)/Steps) },Cream,3);
				}
			}
		}
		if (IsGuest() || PreviewPaint)
		{
			Label(TEXT("Boş"),X,551,35,Cream);
			continue;
		}
		const bool bPicked = Chosen >= ELine::Invite2 && GetRoom(Chosen).GetCenter().X == X;
		Label(TEXT("+"),X,470,102,bPicked ? TrimInk : Cream);
		Label(TEXT("Arkadaş"),X,551,35,Cream);
		Label(TEXT("davet et"),X,594,35,Cream);
	}
	if (LaunchStep != ELaunch::Idle)
	{
		const bool bConfirm = LaunchStep == ELaunch::ConfirmNew;
		const bool bWait = LaunchStep == ELaunch::Travelling;
		const bool bFailed = LaunchStep == ELaunch::Failed;
		const bool bReady = Digger->CanLaunch();
		const TCHAR* Message = bWait ? TEXT("Yeni kazı hazırlanıyor…") :
			bFailed ? TEXT("Yeni kazı açılamadı. Kayıt dosyasını kontrol et.") :
			!bReady ? TEXT("Başlamak için tüm ekibin hazır olması gerekiyor.") :
			bConfirm ? TEXT("Mevcut kazı arşivlenecek. Yeni kazı sıfırdan başlayacak.") :
			TEXT("Kayıtlı kazıya devam et veya yeni bir kazı başlat.");
		Pen.Box(300,355,1320,132,Teal.CopyWithNewOpacity(.97f),FVector4(32,32,32,32));
		Label(Message,960,422,36,bConfirm || bFailed ? TrimInk : Cream);
		Pen.Box(36,885,1848,154,Teal,FVector4(32,32,32,32));
		if (bWait) { return; }
		Label(TEXT("İptal"),181,960,43,Cream);
		if (!bFailed)
		{
			Label(bConfirm ? TEXT("Yeni kazıyı onayla") : TEXT("Devam et"),1021,958,40,bReady ? TrimInk : Cream);
			if (!bConfirm) { Label(TEXT("Yeni kazı"),1610,958,42,Cream); }
		}
		Pen.Box(GetRoom(Chosen).GetCenter().X-65,1014,130,7,TrimInk,FVector4(4,4,4,4));
		return;
	}
	const FBox2f Focus = GetRoom(Chosen);
	Pen.Box(Focus.GetCenter().X-65,Chosen >= ELine::Invite2 ? 700 : 1041,130,7+Pulse*2,TrimInk,FVector4(4,4,4,4));
	if (PreviewPaint)
	{
		Label(bJoiningDig ? TEXT("Ayrıl") : TEXT("İptal"),181,960,43,Cream);
		Label(TEXT("<  Önceki"),518,960,42,Cream);
		Label(TEXT("Sonraki  >"),1021,958,48,LetterInk);
		Label(bJoiningDig ? TEXT("Kazıya katıl") : TEXT("Onayla"),1610,958,48,LetterInk);
		return;
	}
	Label(TEXT("Geri"),181,960,43,Cream);
	Label(TEXT("Robot seç"),518,960,42,Cream);
	const bool bReady = Digger->bLobbyReady;
	const bool CanStart = Digger->CanLaunch();
	Label(bReady ? TEXT("Hazır değilim") : TEXT("Hazırım"),1021,958,51,LetterInk);
	if (!CanStart) { Pen.Box(1356,908,505,109,Teal.CopyWithNewOpacity(.55f),FVector4(32,32,32,32)); }
	Label(IsGuest() ? TEXT("Ev sahibi bekleniyor") : TEXT("Oyunu başlat"),1610,958,42,CanStart ? LetterInk : Cream);
}

void SKraterMenu::PaintSettings(FKraterPen& Pen) const
{
	const FLinearColor Cream = FKraterLook::Ink(FKraterLook::Cream), Mark = FKraterLook::Ink(FKraterLook::Orange), Dimmed = FKraterLook::Ink(FKraterLook::Faint);
	Pen.Draw(FKraterLook::Drawing(TEXT("Board")), -64, -14, 1100, 1108); // so far out that its bolts and edges leave the lines alone
	Pen.Write(TEXT("Ayarlar"), 150, 84, FKraterLook::Letters(EKraterLetters::Heavy, 74), Cream);

	const FSlateFontInfo Name = FKraterLook::Letters(EKraterLetters::Bold, 31);
	constexpr const TCHAR* Names[] = { TEXT("Ses"), TEXT("Fare hızı"), TEXT("Görüş açısı"), TEXT("Gösterge boyutu"), TEXT("Ekran"), TEXT("Çözünürlük"), TEXT("Görüntü kalitesi"), TEXT("Dikey eşitleme"), TEXT("Baştan başla") };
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
		if (Line == ELine::Resolution)
		{
			Pen.Write(FString::Printf(TEXT("<     %d x %d     >"), GSystemResolution.ResX, GSystemResolution.ResY),643,Y,WordLetters(),Cream,.5f);
			continue;
		}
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
			Pen.Write(Line == ELine::Volume || Line == ELine::Gauges ? FString::Printf(TEXT("%%%d"), FMath::RoundToInt32(Value * 100)) : Line == ELine::Look ? KraterText::Decimal(Value) : FString::Printf(TEXT("%.0f°"), Value),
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
			const bool bTold = Digger->IsNoticeBad() && !Digger->GetNotice().IsEmpty();
			Pen.Write(bAsking ? TEXT("Emin misin? Bir daha bas.") : bTold ? *Digger->GetNotice() : TEXT("Bu kazı kapanır, yenisi açılır. Önce sorar."), TrackLeft, Y + 5,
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
	const FGeometry On = Stage(Geometry);
	const FVector2f Size(On.GetLocalSize());
	FKraterPen Pen{ Out, On, Layer };
	if (Page == EPage::Lobby)
	{
		PaintLobby(Pen);
		return Pen.Layer;
	}
	PaintBack(Pen, Size);
	if (bSettings)
	{
		PaintSettings(Pen);
	}
	else
	{
		PaintList(Pen);
	}
	return Pen.Layer;
}
