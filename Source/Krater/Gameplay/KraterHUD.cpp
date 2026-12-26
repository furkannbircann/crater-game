#include "KraterHUD.h"
#include "KraterBore.h"
#include "KraterCheats.h"
#include "KraterDigger.h"
#include "KraterField.h"
#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "KraterGate.h"
#include "KraterGround.h"
#include "KraterHoist.h"
#include "KraterMole.h"
#include "KraterNest.h"
#include "KraterParty.h"
#include "KraterScanner.h"
#include "KraterShaker.h"
#include "KraterStation.h"
#include "KraterTablet.h"
#include "KraterText.h"
#include "KraterWire.h"
#include "SKraterCheats.h"
#include "SKraterFigure.h"
#include "SKraterFriends.h"
#include "SKraterShop.h"
#include "KraterBuilder.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SViewport.h"
#include "GameFramework/PlayerController.h"
#include "Fonts/SlateFontInfo.h"
#include "UObject/ConstructorHelpers.h"
#include "DynamicRHI.h"
#include "HAL/PlatformMemory.h"
#include "GameFramework/PlayerState.h"
#include "RenderTimer.h"
#include "UnrealEngine.h"

#if UE_WITH_CHEAT_MANAGER
namespace
{
	/** Hears the word before the game gets its keys, and keeps its last letter from the game: E uses what the player stands at. */
	class FKraterWordKeys : public IInputProcessor
	{
	public:
		explicit FKraterWordKeys(AKraterDigger* InDigger) : Digger(InDigger) {}
		virtual void Tick(const float DeltaTime, FSlateApplication& Slate, TSharedRef<ICursor> Cursor) override {}
		virtual bool HandleKeyDownEvent(FSlateApplication& Slate, const FKeyEvent& Event) override
		{
			const UGameViewportClient* View = Digger.IsValid() ? Digger->GetWorld()->GetGameViewport() : nullptr;
			const bool bPlaying = View && View->GetGameViewportWidget() && View->GetGameViewportWidget()->HasAnyUserFocus() && Digger->GetShop() == EKraterShop::None;
			if (!bPlaying || Event.IsRepeat() || !Word.Hear(Event.GetCharacter()))
			{
				return false;
			}
			Digger->StepUp(EKraterShop::Cheats);
			return true;
		}

	private:
		TWeakObjectPtr<AKraterDigger> Digger;
		FKraterWord Word;
	};
}
#endif

AKraterHUD::AKraterHUD()
{
	static ConstructorHelpers::FObjectFinder<UFont> Roboto(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	Font = Roboto.Object;
}

void AKraterHUD::Write(const FString& Text, float X, float Y, int32 Size, const FLinearColor& Color, bool bCentre, bool bPanel)
{
	const FSlateFontInfo Face(Font, Size, TEXT("Bold"));
	if (bPanel) // over the view, where the ground can be as bright as the letters
	{
		const FVector2D Room = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Face);
		DrawRect(FLinearColor(0.02f, 0.01f, 0.015f, 0.72f), X - (bCentre ? Room.X / 2 : 0) - Size, Y - Size * 0.4f, Room.X + Size * 2, Room.Y + Size * 0.8f);
	}
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), Face, Color);
	Item.bCentreX = bCentre;
	Item.EnableShadow(FLinearColor(0, 0, 0, 0.7f));
	Canvas->DrawItem(Item);
}

void AKraterHUD::Cover(EKraterShop Place, const TSharedRef<SKraterScreen>& Screen)
{
	if (UGameViewportClient* View = GetWorld()->GetGameViewport())
	{
		View->AddViewportWidgetContent(Screen);
		Screens.Add(Place, Screen);
	}
}

/** For a player who may cheat. */
void AKraterHUD::AddCheats(AKraterDigger* Digger)
{
#if UE_WITH_CHEAT_MANAGER
	UKraterCheats* Cheats = Cast<UKraterCheats>(PlayerOwner->CheatManager);
	if (Cheats && GetWorld()->GetGameViewport())
	{
		Cover(EKraterShop::Cheats, SNew(SKraterCheats, Digger, Cheats));
		Word = MakeShared<FKraterWordKeys>(Digger);
		FSlateApplication::Get().RegisterInputPreProcessor(Word);
	}
#endif
}

/** Gives the mouse and the keys to the screen the player stepped up to, and back to the game after it. */
void AKraterHUD::ShowScreens(AKraterDigger* Digger)
{
	APlayerController* Player = GetOwningPlayerController();
	if (!Player || !Digger)
	{
		return;
	}
	if (Screens.IsEmpty())
	{
		for (const EKraterShop Place : { EKraterShop::Bench, EKraterShop::Machines, EKraterShop::Gear })
		{
			Digger->GetTablet(Place)->Show(Screens.Add(Place, SNew(SKraterShop, Digger, Place)).ToSharedRef());
		}
		Cover(EKraterShop::Friends, SNew(SKraterFriends, Digger, GetGameInstance()->GetSubsystem<UKraterParty>()));
		AddCheats(Digger);
	}
	if (Open != Digger->GetShop())
	{
		Open = Digger->GetShop();
		Player->FlushPressedKeys(); // or a key held now would stay down for the game
		for (const EKraterShop Place : { EKraterShop::Friends, EKraterShop::Cheats }) // the shops stay on their tablets
		{
			if (const TSharedPtr<SKraterScreen> Screen = Screens.FindRef(Place))
			{
				Screen->SetVisibility(Open == Place ? EVisibility::Visible : EVisibility::Collapsed);
			}
		}
		if (Open != EKraterShop::None)
		{
			Screens[Open]->Open();
			Player->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Screens[Open]));
		}
		else
		{
			Player->SetInputMode(FInputModeGameOnly());
		}
	}
	const TSharedPtr<SViewport> View = GetWorld()->GetGameViewport() ? GetWorld()->GetGameViewport()->GetGameViewportWidget() : nullptr;
	if (Open != EKraterShop::None && View && View->HasAnyUserFocus())
	{
		FSlateApplication::Get().SetAllUserFocus(Screens[Open], EFocusCause::SetDirectly); // a click beside the tablet took the keys away from it
	}
	Player->SetShowMouseCursor(Open != EKraterShop::None && Player->PlayerCameraManager->BlendTimeToGo <= 0);
}

void AKraterHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	// When friends come along to another dig, the player has another controller by now
	if (APlayerController* Player = GetGameInstance()->GetFirstLocalPlayerController(); Player && Open != EKraterShop::None)
	{
		Player->SetInputMode(FInputModeGameOnly());
		Player->SetShowMouseCursor(false);
	}
	if (Word)
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(Word);
	}
	UGameViewportClient* View = GetWorld()->GetGameViewport();
	for (const EKraterShop Place : { EKraterShop::Friends, EKraterShop::Cheats })
	{
		if (const TSharedPtr<SKraterScreen> Screen = Screens.FindRef(Place); Screen && View)
		{
			View->RemoveViewportWidgetContent(Screen.ToSharedRef()); // the view outlives the level
		}
	}
	Super::EndPlay(Reason);
}

FString AKraterHUD::AskHere(const AKraterDigger& Digger) const
{
	TArray<FString> Do, Doing, Done; // what one key does here, what goes on, and what there is no need for
	if (const AKraterFurnace* Furnace = Digger.GetFurnaceInReach())
	{
		const FKraterLoad& Bag = Digger.GetBag();
		(Bag.Kg > 0 ? Do : Done).Add(Bag.Kg > 0 ? FString::Printf(TEXT("Fırına boşalt: %s para"), *KraterText::Amount(Furnace->GetPrice(Bag))) : FString(TEXT("Çanta boş")));
	}
	struct FLine { const TCHAR* Do; const TCHAR* Doing; const TCHAR* Done; };
	constexpr FLine Lines[EKraterStation::Count] = { { TEXT("Yakıt doldur"), TEXT("Yakıt doluyor"), TEXT("Tank dolu") }, { TEXT("Kafa fenerini şarj et"), TEXT("Kafa feneri şarj oluyor"), TEXT("Kafa feneri dolu") } };
	for (int32 Kind = 0; Kind < EKraterStation::Count; Kind++)
	{
		const float Full = Kind == EKraterStation::Fuel ? Digger.GetFuel().Full : Digger.GetBattery().Full;
		if (Digger.IsFilling(Kind))
		{
			Doing.Add(FString::Printf(TEXT("%s: %%%d"), Lines[Kind].Doing, FMath::FloorToInt32(Full * 100)));
		}
		else if (Digger.GetStationInReach(Kind))
		{
			(Full < 1 ? Do : Done).Add(Full < 1 ? Lines[Kind].Do : Lines[Kind].Done);
		}
	}
	TArray<FString> Parts;
	if (!Do.IsEmpty())
	{
		Parts.Add(TEXT("E   ") + FString::Join(Do, TEXT("  ·  ")));
	}
	Parts.Append(Doing);
	return FString::Join(Parts.IsEmpty() ? Done : Parts, TEXT("    "));
}

FString AKraterHUD::Goal(const AKraterGameState& Crew, bool& bOutReady) const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	constexpr int32 Hoist = EKraterMachine::Hoist, Belt = EKraterMachine::Belt;
	struct FGoal { int32 Machine; const TCHAR* Build; const TCHAR* Buy; const TCHAR* Save; };
	constexpr FGoal Rigs[] = {
		{ EKraterMachine::Shaker, TEXT("4: sarsıcıyı eline al, çukurun dibine kur"), TEXT("Makine satıcısından sarsıcı al"), TEXT("Zemini gevşeten sarsıcı için {0} para topla") },
		{ EKraterMachine::Bore, TEXT("4: otomatik matkabı eline al, gevşek zemine kur"), TEXT("Makine satıcısından otomatik matkap al"), TEXT("Kendi kazan otomatik matkap için {0} para topla") },
		{ EKraterMachine::Mole, TEXT("4: köstebeği eline al, istasyonunu çukurun kenarına kur"), TEXT("Makine satıcısından köstebek al"), TEXT("Tünel kazan köstebek için {0} para topla") },
		{ EKraterMachine::Gate, TEXT("4: geçidi eline al, çukurun dibine kur"), TEXT("Makine satıcısından geçit al"), TEXT("Kampa açılan geçit için {0} para topla") },
		{ EKraterMachine::Nest, TEXT("4: dron yuvasını eline al, bandın arkasına kur"), TEXT("Makine satıcısından dron yuvası al"), TEXT("Yükü fırına uçuran dronlar için {0} para topla") } };
	bOutReady = true;
	if (Crew.Stock.Held[Hoist] > 0)
	{
		return TEXT("4: vinci eline al, çukurun kenarına kur");
	}
	const bool bNoBelt = Crew.GetHoppersWithoutBelt() > 0;
	if (bNoBelt && Crew.Stock.Held[Belt] > 0)
	{
		return TEXT("4: bandı eline al, hazneyi fırına bağla");
	}
	for (const FGoal& Rig : Rigs)
	{
		if (Crew.Stock.Held[Rig.Machine] > 0)
		{
			return Rig.Build;
		}
	}
	if (const TObjectPtr<AKraterMole>* Idle = Crew.Moles.FindByPredicate([](const AKraterMole* Mole) { return Mole->GetWork().bIdle; }))
	{
		return (*Idle)->GetWork().Mark ? TEXT("F: köstebeğin işi bitti, yeni yer göster") : TEXT("F: köstebeğe kazacağı yeri göster");
	}
	if (Crew.Stock.Owned[Hoist] == 0)
	{
		const double Needed = (Crew.Stock.bOpen[Hoist] ? 0 : Crew.Stock.Price(Hoist, Tune).Get(0)) + FKraterStock::BuildPrice(Hoist, 0, Tune).Get(0);
		bOutReady = Crew.Purse() >= Needed;
		return bOutReady ? FString(TEXT("Makine satıcısından kovalı vinç al")) : FString::Printf(TEXT("Kovalı vinç için %s para topla"), *KraterText::Amount(Needed));
	}
	const int32 Tool = Crew.Upgrades.Level[EKraterUpgrade::Tool];
	const TOptional<double> Price = FKraterUpgrades::Price(EKraterUpgrade::Tool, Tool, Tune);
	const auto Cost = [&](int32 Machine) { return FKraterStock::BuildPrice(Machine, Crew.Stock.Owned[Machine], Tune).Get(0) + (Crew.Stock.bOpen[Machine] ? 0 : Crew.Stock.Price(Machine, Tune).Get(0)); };
	if (bNoBelt && Crew.Stock.Owned[Belt] < Tune.MachinePrice[Belt].Top && (!Price || Cost(Belt) <= *Price)) // whichever comes first
	{
		bOutReady = Crew.Purse() >= Cost(Belt);
		return bOutReady ? FString(TEXT("Makine satıcısından bant al")) : FString::Printf(TEXT("Fırına giden bant için %s para topla"), *KraterText::Amount(Cost(Belt)));
	}
	for (const FGoal& Rig : Rigs)
	{
		if (Crew.Stock.Owned[Rig.Machine] == 0 && (!Price || Cost(Rig.Machine) <= *Price))
		{
			bOutReady = Crew.Purse() >= Cost(Rig.Machine);
			return bOutReady ? FString(Rig.Buy) : FString::Format(Rig.Save, { KraterText::Amount(Cost(Rig.Machine)) });
		}
	}
	bOutReady = Price && Crew.Purse() >= *Price;
	return !Price ? FString() : bOutReady ? FString::Printf(TEXT("Tezgâhtan %s al"), KraterToolNames[Tool]) : FString::Printf(TEXT("Sonraki alet: %s, %s para"), KraterToolNames[Tool], *KraterText::Amount(*Price));
}

float AKraterHUD::ShowBelt(const AKraterDigger& Digger, const AKraterGameState& Crew, float From, float Scale)
{
	constexpr int32 MachineFigures[EKraterMachine::Count] = { EKraterFigure::Hoist, EKraterFigure::Belt, EKraterFigure::Shaker, EKraterFigure::Bore, EKraterFigure::Mole, EKraterFigure::Gate, EKraterFigure::Nest };
	struct FPocket { int32 Figure; int32 Count; bool bInHand; };
	const UKraterBuilder& Builder = Digger.GetBuilder();
	const FKraterStock& Stock = Crew.Stock;
	int32 Machine = Builder.GetInHand(), Machines = 0;
	for (int32 N = 0; N < EKraterMachine::Count; N++)
	{
		Machine = Machine == INDEX_NONE && Stock.Held[N] > 0 ? N : Machine;
		Machines += Stock.Held[N];
	}
	const int32 Lamps = Crew.Gear.Held[EKraterGear::Lamp];
	const FPocket Pockets[] = { { SKraterFigure::OfTool(Crew.Upgrades.Level[EKraterUpgrade::Tool]), INDEX_NONE, !Builder.IsBuilding() }, { EKraterFigure::Scanner, INDEX_NONE, false },
		{ EKraterFigure::Lamp, Lamps, Builder.GetGear() == EKraterGear::Lamp }, { Machine == INDEX_NONE ? INDEX_NONE : MachineFigures[Machine], Machines, Builder.GetInHand() != INDEX_NONE } };

	const float Side = 68 * Scale, Step = Side + 8 * Scale, Whole = Step * UE_ARRAY_COUNT(Pockets) - 8 * Scale;
	const float Left = FMath::Max(From, (Canvas->ClipX - Whole) / 2), Top = Canvas->ClipY - 34 * Scale - Side;
	const FLinearColor Mark(1, 0.95f, 0.85f, 0.9f), Orange(1, 0.42f, 0.08f);
	for (int32 N = 0; N < UE_ARRAY_COUNT(Pockets); N++)
	{
		const FPocket& Pocket = Pockets[N];
		const float X = Left + N * Step;
		DrawRect(FLinearColor(0.02f, 0.01f, 0.015f, 0.72f), X, Top, Side, Side);
		if (Pocket.bInHand)
		{
			DrawRect(Orange, X, Top + Side - 4 * Scale, Side, 4 * Scale);
		}
		const float Fade = Pocket.Count == 0 ? 0.3f : 1;
		if (Pocket.Figure != INDEX_NONE)
		{
			const float Inch = Side * 0.62f / 100;
			const FVector2D Corner(X + Side * 0.27f, Top + Side * 0.14f);
			for (const FKraterFigureLine& Stroke : SKraterFigure::GetStrokes(Pocket.Figure))
			{
				for (int32 P = 1; P < Stroke.Points.Num(); P++)
				{
					FCanvasLineItem Line(Corner + FVector2D(Stroke.Points[P - 1]) * Inch, Corner + FVector2D(Stroke.Points[P]) * Inch);
					Line.LineThickness = FMath::Max(1.f, 1.5f * Scale);
					Line.SetColor(Stroke.GetInk() * FLinearColor(1, 1, 1, Fade));
					Canvas->DrawItem(Line);
				}
			}
		}
		Write(FString::FromInt(N + 1), X + 6 * Scale, Top + 2 * Scale, FMath::RoundToInt32(12 * Scale), Mark * FLinearColor(1, 1, 1, 0.75f), false);
		if (Pocket.Count > 0)
		{
			Write(FString::FromInt(Pocket.Count), X + Side - (Pocket.Count > 9 ? 22 : 13) * Scale, Top + Side - 24 * Scale, FMath::RoundToInt32(13 * Scale), Mark, false);
		}
	}
	if (const float Wait = Digger.GetScanner().GetWait(); Wait > 0) // the scanner's pocket is shut, and opens as it gets ready
	{
		DrawRect(FLinearColor(0.02f, 0.01f, 0.015f, 0.78f), Left + Step, Top, Side, Side * Digger.GetScanner().GetWaitShare());
		Write(FString::FromInt(FMath::CeilToInt32(Wait)), Left + Step + Side / 2, Top + Side / 2 - 15 * Scale, FMath::RoundToInt32(18 * Scale), Mark, true);
	}
	return Left + Whole;
}

bool AKraterHUD::ShowWaiting()
{
	const AKraterPitController* Player = Cast<AKraterPitController>(PlayerOwner);
	const bool bGoing = Player && GEngine->PendingNetGameFromWorld(GetWorld()); // from the own dig to the friend's, who has not answered yet
	if (!Canvas || !Player || (!bGoing && (!IsNetMode(NM_Client) || (Player->GetWire().IsReady() && Player->GetPawn()))))
	{
		return false;
	}
	const float Scale = Canvas->ClipY / 1080, Wide = 420 * Scale, X = Canvas->ClipX / 2, Y = Canvas->ClipY / 2, Share = bGoing ? 0.f : Player->GetWire().GetShare();
	DrawRect(FLinearColor(0.012f, 0.007f, 0.009f), 0, 0, Canvas->ClipX, Canvas->ClipY);
	Write(FString::Printf(TEXT("Arkadaşının çukuru geliyor  %%%d"), FMath::FloorToInt32(Share * 100)), X, Y - 56 * Scale, FMath::RoundToInt32(24 * Scale), FLinearColor(1, 0.95f, 0.85f, 0.9f), true);
	DrawRect(FLinearColor(1, 1, 1, 0.12f), X - Wide / 2, Y, Wide, 8 * Scale);
	DrawRect(FLinearColor(1, 0.42f, 0.08f), X - Wide / 2, Y, Wide * Share, 8 * Scale);
	return true;
}

void AKraterHUD::ShowPace()
{
	extern ENGINE_API float GAverageFPS, GAverageMS;
	const uint32 Cycles[] = { GGameThreadTime, GRenderThreadTime, RHIGetGPUFrameCycles() };
	for (int32 N = 0; N < 3; N++)
	{
		Paces[N] = FMath::Lerp(Paces[N], FPlatformTime::ToMilliseconds(Cycles[N]), 0.1f); // as the engine evens out the whole frame
	}
	const float Frame = FApp::GetDeltaTime() * 1000;
	const double Now = FPlatformTime::Seconds();
	if (Frame >= Longest || Now - LongestAt > 1)
	{
		Longest = Frame;
		LongestAt = Now;
	}
	const auto Long = [](float Milliseconds) { return FString::Printf(TEXT("%.1f ms"), Milliseconds).Replace(TEXT("."), TEXT(",")); };
	TArray<TPair<const TCHAR*, FString>> Lines = { { TEXT("FPS"), FString::FromInt(FMath::RoundToInt32(GAverageFPS)) }, { TEXT("Kare"), Long(GAverageMS) }, { TEXT("En uzun kare"), Long(Longest) },
		{ TEXT("Oyun"), Long(Paces[0]) }, { TEXT("Çizim"), Long(Paces[1]) }, { TEXT("Ekran kartı"), Long(Paces[2]) },
		{ TEXT("Bellek"), FString::Printf(TEXT("%.1f GB"), FPlatformMemory::GetStats().UsedPhysical / double(1 << 30)).Replace(TEXT("."), TEXT(",")) } };
	if (IsNetMode(NM_Client) && PlayerOwner->PlayerState)
	{
		Lines.Add({ TEXT("Gecikme"), FString::Printf(TEXT("%.0f ms"), PlayerOwner->PlayerState->GetPingInMilliseconds()) });
	}
	const float Scale = Canvas->ClipY / 1080, Wide = 250 * Scale, Tall = 26 * Scale, Left = Canvas->ClipX - 40 * Scale - Wide, Top = 78 * Scale, Edge = 12 * Scale;
	DrawRect(FLinearColor(0.02f, 0.01f, 0.015f, 0.72f), Left - Edge, Top - Edge, Wide + Edge * 2, Tall * Lines.Num() + Edge * 2);
	for (int32 N = 0; N < Lines.Num(); N++)
	{
		Write(Lines[N].Key, Left, Top + Tall * N, FMath::RoundToInt(16 * Scale), FLinearColor(1, 0.95f, 0.85f, 0.7f), false);
		Write(Lines[N].Value, Left + 150 * Scale, Top + Tall * N, FMath::RoundToInt(16 * Scale), FLinearColor(1, 0.95f, 0.85f, 0.95f), false);
	}
}

void AKraterHUD::DrawHUD()
{
	Super::DrawHUD();
	AKraterDigger* Digger = Cast<AKraterDigger>(GetOwningPawn());
	ShowScreens(Digger);
	const bool bWaits = ShowWaiting();
	if (bPace && Canvas)
	{
		ShowPace();
	}
	if (bWaits)
	{
		return;
	}
	if (!Canvas || !Digger || Open != EKraterShop::None || PlayerOwner->PlayerCameraManager->BlendTimeToGo > 0)
	{
		return;
	}
	const float Scale = Canvas->ClipY / 1080, X = Canvas->ClipX / 2, Y = Canvas->ClipY / 2;
	const FLinearColor Mark(1, 0.95f, 0.85f, 0.9f);
	const float Gap = 5 * Scale, Arm = 9 * Scale, Thick = FMath::Max(1.f, 2 * Scale);
	DrawRect(Mark, X - Gap - Arm, Y - Thick / 2, Arm, Thick);
	DrawRect(Mark, X + Gap, Y - Thick / 2, Arm, Thick);
	DrawRect(Mark, X - Thick / 2, Y - Gap - Arm, Thick, Arm);
	DrawRect(Mark, X - Thick / 2, Y + Gap, Thick, Arm);

	const auto Size = [Scale](float Points) { return FMath::RoundToInt(Points * Scale); };
	const FLinearColor Orange(1, 0.42f, 0.08f);
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const double Money = Crew.Purse();
	ShownMoney = Money >= UE_BIG_NUMBER || Money - ShownMoney < 0.5 ? Money : FMath::FInterpTo(ShownMoney, Money, RenderDelta, 8.f);
	Write(KraterText::Amount(ShownMoney) + TEXT(" para"), 40 * Scale, 32 * Scale, Size(30), Mark, false);
	Write(FString::Printf(TEXT("%.0f m  ·  %s  ·  %s"), Digger->GetDepth(), KraterLayerNames[Digger->GetLayer()], *KraterText::Clock(Crew.GetDay().Hour)), 40 * Scale, 88 * Scale, Size(18), Mark, false);

	const UKraterParty& Party = *GetGameInstance()->GetSubsystem<UKraterParty>();
	if (Party.HasService() || IsNetMode(NM_Client))
	{
		const int32 Players = Crew.PlayerArray.Num();
		const FString Friends = Players > 1 ? FString::Printf(TEXT("Tab   Arkadaşlar: %d kişisiniz"), Players) : Party.IsOpen() ? TEXT("Tab   Arkadaşlar: kazın açık") : TEXT("Tab   Arkadaşlar");
		const FVector2D Room = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Friends, FSlateFontInfo(Font, Size(16), TEXT("Bold")));
		Write(Friends, Canvas->ClipX - 40 * Scale - Room.X, 36 * Scale, Size(16), Mark, false);
	}

	bool bReady = false;
	constexpr const TCHAR* Places[EKraterMachine::Count] = { TEXT("Vinç için çukurun kenarında yer seç"), TEXT("Bağlanacak hazneye bak"), TEXT("Sarsıcı için kazmak istediğin yere bak"), TEXT("Matkap için gevşek zemine, sarsıcıya ya da vinç kovasının altına bak"), TEXT("Köstebeğin istasyonu için çukurun kenarında yer seç"), TEXT("Geçit için çukurun dibinde yer seç"), TEXT("Dron yuvası için bandın arkasında yer seç") };
	const UKraterBuilder& Builder = Digger->GetBuilder();
	const FKraterFuel& Fuel = Digger->GetFuel();
	const FKraterBattery& Battery = Digger->GetBattery();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const bool bUp = Digger->GetDepth() <= Tune.FuelBelow;
	const auto Asks = [&](int32 Kind, float Share) { return bUp && Share < Tune.FuelAsk && !Digger->IsFilling(Kind); }; // before the next way down
	const bool bAsksFuel = Asks(EKraterStation::Fuel, Fuel.Full), bAsksCharge = Asks(EKraterStation::Charge, Battery.Full);
	const FString Next = !Builder.IsBuilding() ? bAsksFuel ? TEXT("Yakıtın az: fırının solundaki pompadan doldur") : bAsksCharge ? TEXT("Kafa fenerinin pili az: fırının sağındaki istasyonda şarj et") : *Goal(Crew, bReady) : !Builder.GetNote().IsEmpty() ? *Builder.GetNote() : Builder.GetGuided() ? TEXT("Köstebeğe yol gösteriyorsun") : Builder.GetGear() != INDEX_NONE ? TEXT("Fener için duvara, zemine ya da tavana bak") : Places[Builder.GetInHand()];
	if (!Next.IsEmpty())
	{
		Write(Next, 40 * Scale + Size(16), 134 * Scale, Size(16), bReady || bAsksFuel || bAsksCharge ? FLinearColor(1, 0.62f, 0.2f) : Mark, false, true);
	}

	const FKraterLoad& Bag = Digger->GetBag();
	const float Cap = Digger->GetBagCap(), Full = FMath::Clamp(Bag.Kg / Cap, 0.0, 1.0);
	const float Wide = 300 * Scale, Tall = 14 * Scale, Left = 40 * Scale, Top = Canvas->ClipY - 62 * Scale;
	Write(FString::Printf(TEXT("Çanta  %s / %s kg"), *KraterText::Amount(Bag.Kg + 0.5), *KraterText::Amount(Cap)), Left, Top - 36 * Scale, Size(18), Mark, false);
	DrawRect(FLinearColor(0, 0, 0, 0.55f), Left, Top, Wide, Tall);
	DrawRect(Full > 0.99f ? Orange : Mark, Left, Top, Wide * Full, Tall);

	const float Narrow = 220 * Scale, Between = 32 * Scale, Beside = Left + Wide + Between, Behind = Beside + Narrow + Between;
	const auto Gauge = [&](const FString& Line, float From, float Share, bool bLow)
	{
		const bool bLit = !bLow || FMath::Fmod(GetWorld()->GetTimeSeconds(), 1.f) < 0.65f;
		Write(Line, From, Top - 36 * Scale, Size(18), bLow ? FLinearColor(1, 0.62f, 0.2f) : Mark, false);
		DrawRect(FLinearColor(0, 0, 0, 0.55f), From, Top, Narrow, Tall);
		DrawRect(bLow ? Orange * (bLit ? 1.f : 0.45f) : Mark, From, Top, Narrow * Share, Tall);
	};
	const float Home = Digger->GetWayHome();
	Gauge(FString::Printf(TEXT("Yakıt  %%%d"), FMath::CeilToInt32(Fuel.Full * 100)), Beside, Fuel.Full, Fuel.Full < Home || bAsksFuel);
	if (Home > 0) // what the way up takes
	{
		DrawRect(FLinearColor(0.02f, 0.01f, 0.015f), Beside + Narrow * Home - Thick * 2, Top - 7 * Scale, Thick * 4, Tall + 14 * Scale);
		DrawRect(Orange, Beside + Narrow * Home - Thick, Top - 7 * Scale, Thick * 2, Tall + 14 * Scale);
	}
	Gauge(Battery.bOn ? FString::Printf(TEXT("Kafa feneri  %%%d"), FMath::CeilToInt32(Battery.Full * 100)) : FString(TEXT("Kafa feneri  kapalı")), Behind, Battery.Full, Battery.Full < Tune.ChargeFade || bAsksCharge);

	const float After = ShowBelt(*Digger, Crew, Behind + Narrow + Between, Scale);
	if (Digger->IsUnderHoist())
	{
		Write(TEXT("Vinç menzilindesin"), After + 40 * Scale, Top - 10 * Scale, Size(16), FLinearColor(0.35f, 1, 0.9f), false, true);
	}

	FString Prompt;
	if (Builder.IsBuilding())
	{
		const FString& Problem = Builder.GetProblem();
		Prompt = !Problem.IsEmpty() ? *Problem
			: Builder.GetGuided() ? Crew.Moles.Num() > 1 ? TEXT("Sol tık: gönder    Tekerlek: derinlik    F: sonraki köstebek    Sağ tık: vazgeç") : TEXT("Sol tık: gönder    Tekerlek: derinlik    Sağ tık: vazgeç")
			: Builder.GetGear() != INDEX_NONE ? TEXT("Sol tık: tak    Sağ tık: vazgeç")
			: Builder.GetInHand() == EKraterMachine::Hoist ? TEXT("Sol tık: kur    R: kolu çevir    Sağ tık: vazgeç") : TEXT("Sol tık: kur    Sağ tık: vazgeç");
	}
	else if (const AKraterGate* Gate = Digger->GetGateInSight())
	{
		const bool bUpHere = Gate->FindEnd(Digger->GetActorLocation()) == AKraterGate::InCamp;
		const FString Leads = bUpHere ? FString::Printf(TEXT("%.0f m derine"), Gate->GetDepth()) : FString(TEXT("kampa"));
		Prompt = (Gate->IsOpen() ? FString(TEXT("Geçit açık: içinden yürü"))
			: Gate->GetWait() > 0 ? FString::Printf(TEXT("Geçit doluyor: %d sn"), FMath::CeilToInt32(Gate->GetWait())) : FString::Printf(TEXT("E   Geçidi aç: %s"), *Leads))
			+ (Digger->GetLampInSight() != INDEX_NONE ? TEXT("    X   feneri sök") : TEXT("    X   sök"));
	}
	else if (const FString Here = AskHere(*Digger); !Here.IsEmpty())
	{
		Prompt = Here;
	}
	else if (Digger->GetBenchInReach())
	{
		Prompt = TEXT("E   Tezgâh: alet, çanta, jetpack, yakıt tankı, tarayıcı, fırın, istasyonlar");
	}
	else if (Digger->GetVendorInReach())
	{
		Prompt = TEXT("E   Makine satıcısı");
	}
	else if (Digger->GetGearShopInReach())
	{
		Prompt = TEXT("E   Gereç dükkânı: fener");
	}
	else if (Digger->GetLampInSight() != INDEX_NONE)
	{
		Prompt = TEXT("X   Feneri sök");
	}
	else if (AKraterHoist* Hoist = Digger->GetHopperInReach())
	{
		const double Kg = Hoist->GetHopper().Kg;
		Prompt = (Kg > 1 ? FString::Printf(TEXT("E   Hazneden al: %s kg"), *KraterText::Amount(Kg)) : FString(TEXT("Hazne boş"))) + TEXT("    X   sök") + (Crew.Belt.Serves(Hoist->GetSpot().Along) ? TEXT("    Banda bağlı") : TEXT("    Bandı yok"));
	}
	else if (AKraterMole* Mole = Digger->GetMoleInReach())
	{
		const FKraterMoleWork& Work = Mole->GetWork();
		const FString Now = Work.bBlocked ? TEXT("Köstebeğin yolu kapalı: çekil")
			: Work.bIdle && !Work.Mark ? TEXT("Köstebek hedef bekliyor")
			: Work.bIdle && Work.HardLayer != INDEX_NONE ? *FString::Printf(TEXT("%s çok sert: köstebeği yükselt"), KraterLayerNames[Work.HardLayer])
			: Work.bIdle ? TEXT("Yakında kristal kalmadı")
			: Work.State == FKraterMoleWork::Pours ? Work.Hopper.Kg > Mole->GetHopperCap() - 1 ? TEXT("Hazne dolu") : TEXT("Köstebek boşaltıyor")
			: Work.State == FKraterMoleWork::Back ? TEXT("Köstebek dönüyor") : Work.State == FKraterMoleWork::Digs ? TEXT("Köstebek kazıyor") : TEXT("Köstebek yolda");
		Prompt = FString::Printf(TEXT("%s    E   al: %s kg    F   yol göster    X   sök    %s"), *Now, *KraterText::Amount(Work.Hopper.Kg), Crew.Belt.Serves(Mole->GetSpot().Along) ? TEXT("Banda bağlı") : TEXT("Bandı yok"));
	}
	else if (const AKraterNest* Nest = Digger->GetNestInReach())
	{
		int32 Roofed = 0;
		for (const AKraterBore* Each : Crew.Bores)
		{
			Roofed += AKraterNest::IsRoofed(Crew, *Each, Digger->GetGround()->GetField());
		}
		const int32 Drones = Nest->GetPower().Count, Away = Nest->GetAway();
		Prompt = (Away == 0 ? FString(TEXT("Dronlar yük bekliyor")) : Drones == 1 ? FString(TEXT("Dron yolda")) : FString::Printf(TEXT("%d drondan %d tanesi yolda"), Drones, Away))
			+ (Roofed > 0 ? FString::Printf(TEXT("    %d matkabın üstü kapalı: dron inemez"), Roofed) : FString()) + TEXT("    X   sök");
	}
	else if (AKraterBore* Bore = Digger->GetBoreInReach())
	{
		const FKraterBoreWork& Work = Bore->GetWork();
		const bool bNest = !Crew.Nests.IsEmpty(), bRoofed = bNest && AKraterNest::IsRoofed(Crew, *Bore, Digger->GetGround()->GetField());
		const bool bHoist = Crew.Hoists.ContainsByPredicate([Bore](const AKraterHoist* Hoist) { return Hoist->Covers(Bore->GetActorLocation()); });
		const FString Now = Work.State == FKraterBoreWork::Full ? bHoist ? TEXT("Dolu, vinci bekliyor") : bRoofed ? TEXT("Dolu, üstü kapalı: dron inemez") : bNest ? TEXT("Dolu, dronu bekliyor") : TEXT("Dolu, buraya uzanan vinç yok")
			: Work.State == FKraterBoreWork::Bottom ? TEXT("Ana kayaya vardı: söküp başka yere kur")
			: Work.State == FKraterBoreWork::Hard ? *FString::Printf(TEXT("%s çok sert: matkabı yükselt ya da tepesine sarsıcı kur"), KraterLayerNames[Work.HardLayer]) : bRoofed ? TEXT("Matkap kazıyor, üstü kapalı: dron inemez") : TEXT("Matkap kazıyor");
		Prompt = FString::Printf(TEXT("%s    E   al: %s / %s kg    X   %s"), *Now, *KraterText::Amount(Work.Load.Kg), *KraterText::Amount(Bore->GetCap()), Digger->GetRigInReach() == Bore ? TEXT("sök") : TEXT("sarsıcıyı sök"));
	}
	else if (const AKraterShaker* Shaker = Digger->GetShakerInReach())
	{
		const FKraterShakerWork& Work = Shaker->GetWork();
		Prompt = (Work.bWaits ? FString(TEXT("Buradaki zemin gevşek: kaz, sarsıcı aşağı insin")) : FString::Printf(TEXT("Sarsıcı kuruluyor: %%%d"), FMath::RoundToInt32(Work.Weight * 100))) + TEXT("    X   sök");
	}
	if (!Prompt.IsEmpty())
	{
		Write(Prompt, X, Canvas->ClipY * 0.8f, Size(20), Mark, true, true);
	}
	if (Fuel.IsOut())
	{
		DrawRect(FLinearColor(0, 0, 0, Fuel.GetDark(*GetDefault<UKraterTuning>())), 0, 0, Canvas->ClipX, Canvas->ClipY);
	}
	if (!Digger->GetNotice().IsEmpty())
	{
		Write(Digger->GetNotice(), X, Y - 110 * Scale, Size(20), Digger->IsNoticeBad() ? FLinearColor(1, 0.62f, 0.2f) : FLinearColor(0.35f, 1, 0.9f), true, true);
	}
}
