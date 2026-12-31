#include "KraterHUD.h"
#include "KraterBench.h"
#include "KraterBore.h"
#include "KraterBridge.h"
#include "KraterCatcher.h"
#include "KraterCheats.h"
#include "KraterDigger.h"
#include "KraterField.h"
#include "KraterFurnace.h"
#include "KraterGameState.h"
#include "KraterGallery.h"
#include "KraterGate.h"
#include "KraterMirrors.h"
#include "KraterGround.h"
#include "KraterGuide.h"
#include "KraterCore.h"
#include "KraterMoonGate.h"
#include "KraterMoonGround.h"
#include "KraterMaze.h"
#include "KraterHoist.h"
#include "KraterLaser.h"
#include "KraterMole.h"
#include "KraterNest.h"
#include "KraterParty.h"
#include "KraterScanner.h"
#include "KraterShaker.h"
#include "KraterStation.h"
#include "KraterTablet.h"
#include "KraterText.h"
#include "KraterVendor.h"
#include "KraterWire.h"
#include "SKraterCheats.h"
#include "SKraterEnding.h"
#include "SKraterFigure.h"
#include "SKraterFriends.h"
#include "SKraterGauges.h"
#include "SKraterMenu.h"
#include "SKraterShop.h"
#include "KraterBuilder.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Widgets/SViewport.h"
#include "GameFramework/PlayerController.h"
#include "DynamicRHI.h"
#include "HAL/PlatformMemory.h"
#include "GameFramework/PlayerState.h"
#include "RenderTimer.h"
#include "UnrealEngine.h"

namespace
{
	/** The screens that lie over the view. The shops stay on their tablets. */
	constexpr EKraterShop Covers[] = { EKraterShop::Friends, EKraterShop::Cheats, EKraterShop::Front, EKraterShop::Menu };
	/** Centimetres from the middle of a friend's body up to their name. */
	constexpr double NameHigh = 116;
}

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

void AKraterHUD::Cover(EKraterShop Place, const TSharedRef<SKraterScreen>& Screen)
{
	if (UGameViewportClient* View = GetWorld()->GetGameViewport())
	{
		View->AddViewportWidgetContent(Screen, 1); // over the gauges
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
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	if (Screens.IsEmpty())
	{
		for (const EKraterShop Place : { EKraterShop::Bench, EKraterShop::Machines, EKraterShop::Gear })
		{
			Digger->GetTablet(Place)->Show(Screens.Add(Place, SNew(SKraterShop, Digger, Place)).ToSharedRef());
		}
		Cover(EKraterShop::Friends, SNew(SKraterFriends, Digger, GetGameInstance()->GetSubsystem<UKraterParty>()));
		Cover(EKraterShop::Front, SNew(SKraterMenu, Digger, EKraterShop::Front));
		Cover(EKraterShop::Menu, SNew(SKraterMenu, Digger, EKraterShop::Menu));
		AddCheats(Digger);
		bMirrorsSold = Crew.IsSold(EKraterGear::Mirror);
	}
	if (Digger->GetShop() != EKraterShop::Gear && bMirrorsSold != Crew.IsSold(EKraterGear::Mirror)) // the shop has something new
	{
		bMirrorsSold = !bMirrorsSold;
		Digger->GetTablet(EKraterShop::Gear)->Show(Screens.Add(EKraterShop::Gear, SNew(SKraterShop, Digger, EKraterShop::Gear)).ToSharedRef());
	}
	if (Open != Digger->GetShop())
	{
		Open = Digger->GetShop();
		Player->FlushPressedKeys(); // or a key held now would stay down for the game
		for (const EKraterShop Place : Covers)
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
	Player->SetShowMouseCursor(Open != EKraterShop::None && !Player->PlayerCameraManager->PendingViewTarget.Target);
}

void AKraterHUD::Rehearse(bool bOn)
{
	for (const EKraterShop Place : Covers)
	{
		if (const TSharedPtr<SKraterScreen> Screen = Screens.FindRef(Place))
		{
			Screen->SetVisibility(bOn ? EVisibility::HitTestInvisible : Open == Place ? EVisibility::Visible : EVisibility::Collapsed);
		}
	}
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
	for (const EKraterShop Place : Covers)
	{
		if (const TSharedPtr<SKraterScreen> Screen = Screens.FindRef(Place); Screen && View)
		{
			View->RemoveViewportWidgetContent(Screen.ToSharedRef()); // the view outlives the level
		}
	}
	if (Gauges && View)
	{
		View->RemoveViewportWidgetContent(Gauges.ToSharedRef());
		View->RemoveViewportWidgetContent(Ending.ToSharedRef());
	}
	Super::EndPlay(Reason);
}

TArray<FKraterKeyLine> AKraterHUD::AskHere(const AKraterDigger& Digger) const
{
	FString Do, Done; // what the key does here, or why there is no need for it
	TArray<FString> Doing;
	const AActor* Place = Digger.GetPlaceInSight();
	if (const AKraterFurnace* Furnace = Cast<AKraterFurnace>(Place))
	{
		const FKraterLoad& Bag = Digger.GetBag();
		(Bag.Kg > 0 ? Do : Done) = Bag.Kg > 0 ? FString::Printf(TEXT("Fırına boşalt: %s para"), *KraterText::Amount(Furnace->GetPrice(Bag))) : FString(TEXT("Çanta boş"));
		if (const int32 Players = GetWorld()->GetGameStateChecked<AKraterGameState>()->PlayerArray.Num(); Bag.Kg > 0 && Players > 1) // or nobody would know why it is less than alone
		{
			Do += FString::Printf(TEXT(" (ekip %d kişi: satış ×%.2f)"), Players, FKraterUpgrades::CrewShare(Players, *GetDefault<UKraterTuning>())).Replace(TEXT("."), TEXT(","));
		}
	}
	else if (Place && !Place->IsA<AKraterStation>())
	{
		Do = Place == Digger.GetBenchInReach() ? TEXT("Tezgâh") : Place == Digger.GetVendorInReach() ? TEXT("Makine Satıcısı") : TEXT("Gereç Dükkânı");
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
		else if (Place && Place == Digger.GetStationInReach(Kind))
		{
			(Full < 1 ? Do : Done) = Full < 1 ? Lines[Kind].Do : Lines[Kind].Done;
		}
	}
	if (Doing.Num() > 1)
	{
		Doing[1][0] = FChar::ToLower(Doing[1][0]);
	}
	TArray<FKraterKeyLine> Keys;
	if (!Do.IsEmpty())
	{
		Keys.Add({ TEXT("E"), Do });
	}
	if (!Doing.IsEmpty() || !Done.IsEmpty())
	{
		Keys.Add({ FString(), Doing.IsEmpty() ? Done : FString::Join(Doing, TEXT(", ")) });
	}
	return Keys;
}

namespace
{
	FString WaitsAtHeart(const AKraterDigger& Digger)
	{
		const FIntPoint There = Digger.GetMaze()->CountAtHeart();
		return FString::Printf(TEXT("Diğer oyuncular bekleniyor: %d / %d kalbe vardı"), There.X, There.Y);
	}
}

TOptional<FKraterKeyLine> AKraterHUD::GoalOfCore(const AKraterDigger& Digger, const AKraterGameState& Crew) const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const FKraterCoreWork& Work = Crew.Core;
	const auto Line = [](const FString& Text) { return FKraterKeyLine{ FString(), Text }; };
	const auto Hums = [&]() -> TOptional<FKraterKeyLine>
	{
		return FKraterUpgrades::Breaks(Crew.Upgrades.Level[EKraterUpgrade::Tool], Tune) >= EKraterLayer::VoidGlass && Digger.GetLayer() == EKraterLayer::VoidGlass
			? Line(FString::Printf(TEXT("Çukurun ortasında, %.0f m derinde bir şey uğulduyor"), Tune.CoreDepth)) : TOptional<FKraterKeyLine>();
	};
	switch (Work.State)
	{
	case FKraterCoreWork::Carried:
		return Digger.IsCarrying() ? Line(TEXT("Çekirdeği kampa taşı: fırının solundaki ayağa koy")) : TOptional<FKraterKeyLine>();
	case FKraterCoreWork::Lies:
		return Line(Work.Place.Z < -1 ? FString::Printf(TEXT("Çekirdek %.0f m derinde yatıyor: kampa taşı"), -Work.Place.Z) : FString(TEXT("Çekirdek yerde yatıyor: fırının solundaki ayağa koy")));
	case FKraterCoreWork::Waits:
		if (!Work.bFound && !Crew.Maze.IsSealBroken())
		{
			return Hums();
		}
		return Line(Crew.Maze.IsSealBroken() ? TEXT("Mühür kırıldı: çekirdeği al") : Digger.GetMazeRing() < FKraterMaze::Rings ? TEXT("Çekirdek mühürlü: yanına git ve labirente gir") : *WaitsAtHeart(Digger));
	case FKraterCoreWork::Stands:
		if (Crew.Ring.State == FKraterMoonGateWork::Away && Digger.GetMoonGate() && Digger.GetMoonGate()->IsBlocked())
		{
			return Line(TEXT("Ay inecek yer arıyor: sunağın yanındaki makineyi sök"));
		}
		if (Crew.Star.State == FKraterStarWork::Quakes)
		{
			const double Now = Crew.GetServerWorldTimeSeconds();
			return !Digger.IsOnMoon() ? Line(TEXT("Ay dağılıyor: yukarıdakilerin dönmesi bekleniyor"))
				: Line(FString::Printf(TEXT("Ay dağılıyor! Işığın altındaki halkaya koş: %.0f m, %.0f sn"), FVector::Dist(Digger.GetActorLocation(), AKraterMoonGate::GetFoot(AKraterMoonGate::OnMoon).GetLocation()) / 100, FMath::CeilToFloat(Crew.Star.GetLeft(Now, Tune))));
		}
		if (const int32 Broken = Crew.Star.State == FKraterStarWork::Empty ? Crew.CountBroken() : 0)
		{
			const int32 All = FMath::Max(Crew.Star.Struck, Broken);
			return Line(FString::Printf(TEXT("Bozuk makineler: %d/%d onarıldı"), All - Broken, All));
		}
		if (Crew.Star.GetJoin(Crew.GetServerWorldTimeSeconds(), Tune) >= 1)
		{
			if (Crew.Seal.State == FKraterSealWork::Lit)
			{
				const double Now = Crew.GetServerWorldTimeSeconds(), Opens = Crew.Seal.GetOpening(Now, Tune);
				if (Opens > Tune.SkyOpens)
				{
					const FKraterGiantWork& Giant = Crew.Giant;
					return Giant.bPassedOn ? TOptional<FKraterKeyLine>() : Line(Giant.HasCrystal() ? TEXT("Devin kristali sende: sunaktaki minik dünyaya götür")
						: Giant.IsLying(Now, Tune) ? TEXT("Dev bir kristal bıraktı: yanına git ve al")
						: Giant.State == FKraterGiantWork::Comes ? TEXT("Dev seni gördü")
						: Giant.State == FKraterGiantWork::Digs ? TEXT("Dev kazıyor: aynayla küreğine ışık tut")
						: Giant.GetTarget(Now, Tune) ? TEXT("Dev seni arıyor: ışığı yüzüne tut") : TEXT("Dev parıltıyı fark etti"));
				}
				return Line(Opens > 0 ? TEXT("Gök açılıyor")
					: Opens > -Tune.SealRises - Tune.SealScatters ? TEXT("Altın çizgiler dört yana dağılıyor")
					: TEXT("Mühür uyandı: altın çizgiler yukarı koşuyor"));
			}
			const AKraterMirrors* Mirrors = AKraterMirrors::Of(*this);
			const double Down = Mirrors ? Mirrors->GetLight().GetDepth() : 0, Bed = Crew.Seal.State == FKraterSealWork::Away ? Tune.CoreDepth : -Crew.Seal.Room.Z;
			return Line(Crew.Gear.GetOwned(EKraterGear::Mirror) == 0 ? TEXT("Işığı aşağı indir: gereç dükkânından ayna al")
				: Down < 1 ? TEXT("Işığı aşağı indir: aynayı yıldızı gören bir yere tak")
				: Down > Bed - 1 ? TEXT("Işık dipte: onu altın mühre tut")
				: *FString::Printf(TEXT("Işığı dipteki altın mühre indir: %.0f / %.0f m"), Down, Bed));
		}
		if (Crew.Ring.State == FKraterMoonGateWork::Lit && !Crew.Veins.bHeart)
		{
			const int32 Awake = Crew.Veins.GetAwake();
			return !Digger.IsOnMoon() ? Line(TEXT("Halkadan geç: ay seni bekliyor"))
				: Awake < FKraterVeinWork::Count ? Line(FString::Printf(TEXT("Işık sızan çatlakları bul, altlarını kaz: %d/%d damar uyandı"), Awake, FKraterVeinWork::Count)) : Line(TEXT("Ayın kalbi çatladı: ortaya kadar kaz ve onu yak"));
		}
		if (Crew.Ring.State == FKraterMoonGateWork::Away) // the moon comes down at night only
		{
			const FKraterDay Day = Crew.GetDay();
			return Line(Day.Light < 0.1f || Day.Hour >= FKraterDay::Dusk ? FString(TEXT("Gece oldu: ay yaklaşıyor, gökyüzüne bak"))
				: TEXT("Ayın yaklaşması için geceyi bekle: ") + KraterText::Wait(FKraterDay::Left(FKraterDay::Dusk, Crew.DayStart + Crew.GetServerWorldTimeSeconds(), Tune)));
		}
		return Crew.Ring.State != FKraterMoonGateWork::Risen ? TOptional<FKraterKeyLine>()
			: Crew.Ring.IsDull(Crew.GetServerWorldTimeSeconds(), Tune) ? Line(TEXT("Sunağın yanında sönük bir halka var: ona ışık ver")) : Line(TEXT("Ay alçalıyor: sunağın yanına bak"));
	case FKraterCoreWork::Hidden:
		return Hums();
	default: return {};
	}
}

FKraterKeyLine AKraterHUD::Goal(const AKraterGameState& Crew, bool& bOutReady) const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	constexpr int32 Hoist = EKraterMachine::Hoist, Belt = EKraterMachine::Belt;
	struct FGoal { int32 Machine; const TCHAR* Build; const TCHAR* Buy; const TCHAR* Save; };
	constexpr FGoal Rigs[] = {
		{ EKraterMachine::Shaker, TEXT("Sarsıcıyı eline al, çukurun dibine kur"), TEXT("Makine satıcısından sarsıcı al"), TEXT("Zemini gevşeten sarsıcı için {0} para topla") },
		{ EKraterMachine::Bore, TEXT("Otomatik matkabı eline al, gevşek zemine kur"), TEXT("Makine satıcısından otomatik matkap al"), TEXT("Kendi kazan otomatik matkap için {0} para topla") },
		{ EKraterMachine::Mole, TEXT("Köstebeği eline al, istasyonunu çukurun kenarına kur"), TEXT("Makine satıcısından köstebek al"), TEXT("Tünel kazan köstebek için {0} para topla") },
		{ EKraterMachine::Bridge, TEXT("Köprü vincini eline al, çukurun kenarına kur"), TEXT("Makine satıcısından raylı köprü vinci al"), TEXT("Çukurun ortasına uzanan köprü vinci için {0} para topla") },
		{ EKraterMachine::Gate, TEXT("Geçidi eline al: önce yüzeydeki, sonra çukurdaki ucunu kur"), TEXT("Makine satıcısından geçit al"), TEXT("Yüzeye açılan geçit için {0} para topla") },
		{ EKraterMachine::Nest, TEXT("Dron yuvasını eline al, bandın arkasına kur"), TEXT("Makine satıcısından dron yuvası al"), TEXT("Yükü fırına uçuran dronlar için {0} para topla") },
		{ EKraterMachine::Catcher, TEXT("Yakalayıcıyı eline al, bandın arkasına kur"), TEXT("Makine satıcısından asteroit yakalayıcı al"), TEXT("Gökten taş çeken yakalayıcı için {0} para topla") },
		{ EKraterMachine::Laser, TEXT("Yörünge lazerini eline al, çukurda kazacağı yere kur"), TEXT("Makine satıcısından yörünge lazeri al"), TEXT("Gökten kuyu açan yörünge lazeri için {0} para topla") } };
	bOutReady = true;
	if (Crew.Stock.Held[Hoist] > 0)
	{
		return { TEXT("4"), TEXT("Vinci eline al, çukurun kenarına kur") };
	}
	const bool bNoBelt = Crew.GetHoppersWithoutBelt() > 0;
	if (bNoBelt && Crew.Stock.Held[Belt] > 0)
	{
		return { TEXT("4"), TEXT("Bandı eline al, hazneyi fırına bağla") };
	}
	for (const FGoal& Rig : Rigs)
	{
		if (Crew.Stock.Held[Rig.Machine] > 0)
		{
			return { TEXT("4"), Rig.Build };
		}
	}
	if (const TObjectPtr<AKraterMole>* Idle = Crew.Moles.FindByPredicate([](const AKraterMole* Mole) { return Mole->GetWork().bIdle; }))
	{
		return { TEXT("F"), (*Idle)->GetWork().Mark ? TEXT("Köstebeğin işi bitti, yeni yer göster") : TEXT("Köstebeğe kazacağı yeri göster") };
	}
	if (Crew.Stock.Owned[Hoist] == 0)
	{
		const double Needed = (Crew.Stock.bOpen[Hoist] ? 0 : Crew.Stock.Price(Hoist, Tune).Get(0)) + FKraterStock::BuildPrice(Hoist, 0, Tune).Get(0);
		bOutReady = Crew.Purse() >= Needed;
		return { FString(), bOutReady ? FString(TEXT("Makine satıcısından kovalı vinç al")) : FString::Printf(TEXT("Kovalı vinç için %s para topla"), *KraterText::Amount(Needed)) };
	}
	const int32 Tool = Crew.Upgrades.Level[EKraterUpgrade::Tool];
	const TOptional<double> Price = FKraterUpgrades::Price(EKraterUpgrade::Tool, Tool, Tune);
	const auto Cost = [&](int32 Machine) { return FKraterStock::BuildPrice(Machine, Crew.Stock.Owned[Machine], Tune).Get(0) + (Crew.Stock.bOpen[Machine] ? 0 : Crew.Stock.Price(Machine, Tune).Get(0)); };
	if (bNoBelt && Tune.MachinePrice[Belt].Allows(Crew.Stock.Owned[Belt]) && (!Price || Cost(Belt) <= *Price)) // whichever comes first
	{
		bOutReady = Crew.Purse() >= Cost(Belt);
		return { FString(), bOutReady ? FString(TEXT("Makine satıcısından bant al")) : FString::Printf(TEXT("Fırına giden bant için %s para topla"), *KraterText::Amount(Cost(Belt))) };
	}
	for (const FGoal& Rig : Rigs)
	{
		if (Crew.Stock.Owned[Rig.Machine] == 0 && FKraterStock::BuildPrice(Rig.Machine, 0, Tune) && (!Price || Cost(Rig.Machine) <= *Price))
		{
			bOutReady = Crew.Purse() >= Cost(Rig.Machine);
			return { FString(), bOutReady ? FString(Rig.Buy) : FString::Format(Rig.Save, { KraterText::Amount(Cost(Rig.Machine)) }) };
		}
	}
	bOutReady = Price && Crew.Purse() >= *Price;
	return { FString(), !Price ? FString() : bOutReady ? FString::Printf(TEXT("Tezgâhtan %s al"), KraterToolNames[Tool]) : FString::Printf(TEXT("Sonraki alet: %s, %s para"), KraterToolNames[Tool], *KraterText::Amount(*Price)) };
}

/** Whether the player holds one of the two machines that the guide leads to. */
static bool IsHeldByGuide(const AKraterDigger& Digger)
{
	const int32 Held = Digger.GetBuilder().GetInHand();
	return Held == EKraterMachine::Hoist || Held == EKraterMachine::Belt;
}

void AKraterHUD::Guide(FKraterGauges& Now, const AKraterDigger& Digger, const AKraterGameState& Crew)
{
	constexpr int32 Hoist = EKraterMachine::Hoist, Belt = EKraterMachine::Belt;
	constexpr double Stays = 7, Fresh = 0.45; // seconds that the last card is there, and that a new one takes to come
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const auto Cost = [&](int32 Machine) { return FKraterStock::BuildPrice(Machine, Crew.Stock.Owned[Machine], Tune).Get(0) + (Crew.Stock.bOpen[Machine] ? 0 : Tune.MachinePrice[Machine].Open); };
	FKraterGuide Has;
	Has.bHoist = !Crew.Hoists.IsEmpty();
	Has.bBelt = !Crew.Belt.Lines[0].Ends.IsEmpty() || !Crew.Belt.Lines[1].Ends.IsEmpty();
	Has.bHoistWaits = Crew.Stock.Held[Hoist] > 0;
	Has.bBeltWaits = Crew.Stock.Held[Belt] > 0;
	for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
	{
		Has.bFurther |= Machine != Hoist && Machine != Belt && Crew.Stock.bOpen[Machine];
	}
	Has.bBetterTool = Crew.Upgrades.Level[EKraterUpgrade::Tool] > 1;
	Has.bSold = !Crew.Moon.Bands.IsEmpty(); // every load that is sold goes up there
	Has.bFull = Digger.GetBag().Kg > Digger.GetBagCap() * (Now.Depth < 0.5f ? 0.5 : 0.95); // who has come up with half a bag wants to sell it
	Has.Money = Crew.Purse();
	Has.HoistCost = Cost(Hoist);
	Has.BeltCost = Cost(Belt);

	const double Time = GetWorld()->GetRealTimeSeconds();
	int32 Step = Has.GetStep();
	if (Step == FKraterGuide::None && Has.bBelt && (Guided == FKraterGuide::BuildBelt || (Guided > FKraterGuide::Last && Time - GuidedAt < Stays)))
	{
		Step = FKraterGuide::Last + 1;
	}
	if (Step != Guided)
	{
		Guided = Step;
		GuidedAt = Time;
	}
	if (Step == FKraterGuide::None)
	{
		return;
	}
	const auto Way = [&Digger](const AActor* Place) // nothing over a shop says what it is, so a new player is told where to look
	{
		const FVector To = Place ? Place->GetActorLocation() - Digger.GetActorLocation() : FVector::ZeroVector;
		const double Turn = FRotator::NormalizeAxis(To.Rotation().Yaw - Digger.GetControlRotation().Yaw);
		return FString::Printf(TEXT("%.0f m %s"), To.Size2D() / 100, FMath::Abs(Turn) < 30 ? TEXT("İLERİDE") : FMath::Abs(Turn) > 150 ? TEXT("ARKANDA") : Turn > 0 ? TEXT("SAĞINDA") : TEXT("SOLUNDA"));
	};
	const auto ToFurnace = [&] { return FString::Printf(TEXT("FIRIN %s  ·  E TUŞUNA BAS"), *Way(*TActorIterator<AKraterFurnace>(GetWorld()))); };
	const auto ToVendor = [&](int32 Machine) { return Crew.Stock.bOpen[Machine] && Digger.GetVendorInReach() ? FString(TEXT("KİLİT AÇILDI  ·  ŞİMDİ BİR TANE SATIN AL")) : FString::Printf(TEXT("MAKİNE SATICISI %s  ·  E TUŞUNA BAS"), *Way(*TActorIterator<AKraterVendor>(GetWorld()))); };
	const auto Saved = [&](double Needed) { return FString::Printf(TEXT("%s / %s PARA"), *KraterText::Amount(Has.Money), *KraterText::Amount(Needed)); };
	const auto WithHoist = [&Crew] // how it earns before there is a belt
	{
		const bool bLoaded = Crew.Hoists.ContainsByPredicate([](AKraterHoist* Each) { return Each->GetHopper().Kg > 50; });
		return bLoaded ? TEXT("  ·  HAZNEYİ E İLE BOŞALT, FIRINA SAT") : TEXT("  ·  KOVANIN YANINDA KAZ, VİNÇ ÇIKARSIN");
	};
	const bool bInHand = IsHeldByGuide(Digger);
	FString Title, Line;
	switch (Step)
	{
	case FKraterGuide::Dig:
		Title = TEXT("TOPRAĞI KAZ");
		Line = TEXT("SOL TIKA BASILI TUT  ·  ÇANTANI DOLDUR");
		break;
	case FKraterGuide::Sell:
		Title = TEXT("ÇANTANI SAT");
		Line = ToFurnace();
		break;
	case FKraterGuide::SaveForHoist:
		Title = TEXT("VİNÇ İÇİN PARA BİRİKTİR");
		Line = Saved(Has.HoistCost) + TEXT("  ·  ") + (Has.bFull ? TEXT("FIRIN ") + Way(*TActorIterator<AKraterFurnace>(GetWorld())) : FString(TEXT("KAZ VE FIRINA SAT")));
		break;
	case FKraterGuide::BuyHoist:
		Title = TEXT("KOVALI VİNÇ AL");
		Line = ToVendor(Hoist);
		break;
	case FKraterGuide::BuildHoist:
		Title = TEXT("VİNCİ KUR");
		Line = bInHand ? TEXT("ÇUKURUN KENARINA BAK  ·  SOL TIKLA KUR") : TEXT("4 TUŞUYLA ELİNE AL  ·  ÇUKURUN KENARINA GİT");
		break;
	case FKraterGuide::BetterTool:
	{
		const double Needed = FKraterUpgrades::Price(EKraterUpgrade::Tool, 1, Tune).Get(0);
		Title = TEXT("KÜREĞİNİ GELİŞTİR");
		Line = Has.Money < Needed ? Saved(Needed) + WithHoist() : FString::Printf(TEXT("TEZGÂH %s  ·  E TUŞUNA BAS"), *Way(*TActorIterator<AKraterBench>(GetWorld())));
		break;
	}
	case FKraterGuide::SaveForBelt:
		Title = TEXT("BANT İÇİN PARA BİRİKTİR");
		Line = Saved(Has.BeltCost) + WithHoist();
		break;
	case FKraterGuide::BuyBelt:
		Title = TEXT("BANT AL");
		Line = ToVendor(Belt);
		break;
	case FKraterGuide::BuildBelt:
		Title = TEXT("BANDI KUR");
		Line = bInHand ? TEXT("VİNCİN HAZNESİNE BAK  ·  SOL TIKLA BAĞLA") : TEXT("4 TUŞUYLA ELİNE AL  ·  VİNCİN HAZNESİNE GİT");
		break;
	default:
		Title = TEXT("ARTIK SENİN İÇİN ÇALIŞIYORLAR");
		Line = TEXT("VİNÇ ÇIKARIR, BANT FIRINA TAŞIR  ·  SEN KAZ");
	}
	Now.Guide = { Step, FKraterGuide::Last, MoveTemp(Title), MoveTemp(Line), float(FMath::Clamp(1 - (Time - GuidedAt) / Fresh, 0.0, 1.0)) };
}

void AKraterHUD::FillBelt(FKraterGauges& Now, const AKraterDigger& Digger, const AKraterGameState& Crew)
{
	constexpr int32 MachineFigures[EKraterMachine::Count] = { EKraterFigure::Hoist, EKraterFigure::Belt, EKraterFigure::Shaker, EKraterFigure::Bore, EKraterFigure::Mole, EKraterFigure::Gate, EKraterFigure::Nest, EKraterFigure::Catcher, EKraterFigure::Laser, EKraterFigure::Bridge };
	const UKraterBuilder& Builder = Digger.GetBuilder();
	const FKraterStock& Stock = Crew.Stock;
	int32 Machine = Builder.GetInHand(), Machines = 0;
	for (int32 N = 0; N < EKraterMachine::Count; N++)
	{
		Machine = Machine == INDEX_NONE && Stock.Held[N] > 0 ? N : Machine;
		Machines += Stock.Held[N];
	}
	const UKraterScanner& Scanner = Digger.GetScanner();
	const float Wait = FMath::Max(0.f, Scanner.GetWait());
	Now.Tool = Crew.Upgrades.Level[EKraterUpgrade::Tool];
	Now.Pockets[0] = { SKraterFigure::OfTool(Crew.Upgrades.Level[EKraterUpgrade::Tool]), INDEX_NONE, !Builder.IsBuilding() };
	Now.Pockets[1] = { EKraterFigure::Scanner, INDEX_NONE, false, Wait > 0 ? Scanner.GetWaitShare() : 0, FMath::CeilToInt32(Wait) };
	const bool bMirror = Builder.GetGear() == EKraterGear::Mirror || (Builder.GetGear() == INDEX_NONE && Crew.Gear.Held[EKraterGear::Lamp] <= 0 && Crew.Gear.Held[EKraterGear::Mirror] > 0);
	Now.Pockets[2] = { bMirror ? EKraterFigure::Mirror : EKraterFigure::Lamp, Crew.Gear.Held[bMirror ? EKraterGear::Mirror : EKraterGear::Lamp], Builder.GetGear() != INDEX_NONE };
	Now.Pockets[3] = { Machine == INDEX_NONE ? INDEX_NONE : MachineFigures[Machine], Machines, Builder.GetInHand() != INDEX_NONE };
	Now.Pockets[4] = { Crew.Giant.HasCrystal() ? int32(EKraterFigure::Crystal) : INDEX_NONE };
}

TOptional<float> AKraterHUD::GetComing() const
{
	const AKraterPitController* Player = Cast<AKraterPitController>(PlayerOwner);
	const bool bGoing = Player && GEngine->PendingNetGameFromWorld(GetWorld()); // from the own dig to the friend's, who has not answered yet
	if (!Player || (!bGoing && (!IsNetMode(NM_Client) || (Player->GetWire().IsReady() && Player->GetPawn()))))
	{
		return {};
	}
	return bGoing ? 0.f : Player->GetWire().GetShare();
}

void AKraterHUD::FillPace(FKraterGauges& Now)
{
	extern ENGINE_API float GAverageFPS, GAverageMS;
	const uint32 Cycles[] = { GGameThreadTime, GRenderThreadTime, RHIGetGPUFrameCycles() };
	for (int32 N = 0; N < 3; N++)
	{
		Paces[N] = FMath::Lerp(Paces[N], FPlatformTime::ToMilliseconds(Cycles[N]), 0.1f); // as the engine evens out the whole frame
	}
	const float Frame = FApp::GetDeltaTime() * 1000;
	const double Time = FPlatformTime::Seconds();
	if (Frame >= Longest || Time - LongestAt > 1)
	{
		Longest = Frame;
		LongestAt = Time;
	}
	const auto Long = [](float Milliseconds) { return FString::Printf(TEXT("%.1f ms"), Milliseconds).Replace(TEXT("."), TEXT(",")); };
	Now.Pace = { { TEXT("FPS"), FString::FromInt(FMath::RoundToInt32(GAverageFPS)) }, { TEXT("Kare"), Long(GAverageMS) }, { TEXT("En uzun kare"), Long(Longest) },
		{ TEXT("Oyun"), Long(Paces[0]) }, { TEXT("Çizim"), Long(Paces[1]) }, { TEXT("Ekran kartı"), Long(Paces[2]) },
		{ TEXT("Bellek"), FString::Printf(TEXT("%.1f GB"), FPlatformMemory::GetStats().UsedPhysical / double(1 << 30)).Replace(TEXT("."), TEXT(",")) } };
	if (IsNetMode(NM_Client) && PlayerOwner->PlayerState)
	{
		Now.Pace.Add({ TEXT("Gecikme"), FString::Printf(TEXT("%.0f ms"), PlayerOwner->PlayerState->GetPingInMilliseconds()) });
	}
}

bool AKraterHUD::IsGameplayView(const AKraterDigger& Digger, const APlayerController& Player)
{
	// Cancelling a tablet blend can leave BlendTimeToGo positive after the pending target is cleared.
	return Digger.GetShop() == EKraterShop::None && !Player.PlayerCameraManager->PendingViewTarget.Target;
}

void AKraterHUD::DrawHUD()
{
	Super::DrawHUD();
	AKraterDigger* Digger = Cast<AKraterDigger>(GetOwningPawn());
	ShowScreens(Digger);
	UGameViewportClient* View = GetWorld()->GetGameViewport();
	if (!Gauges && View)
	{
		Core = SKraterGauges::PaintCore();
		Grain = SKraterGauges::PaintGrain();
		Gauges = SNew(SKraterGauges).Core(Core).Grain(Grain).Visibility_Lambda([this] { return bShowHUD ? EVisibility::HitTestInvisible : EVisibility::Collapsed; });
		View->AddViewportWidgetContent(Gauges.ToSharedRef(), 0);
		Ending = SNew(SKraterEnding).Visibility_Lambda([this] { return bShowHUD && Open == EKraterShop::None ? EVisibility::HitTestInvisible : EVisibility::Collapsed; });
		View->AddViewportWidgetContent(Ending.ToSharedRef(), 0);
	}
	if (!Gauges)
	{
		return;
	}
	FKraterGauges Now;
	Now.Scale = Digger ? Digger->GetOptions().Gauges : 1;
	Now.Coming = GetComing();
	if (bPace)
	{
		FillPace(Now);
	}
	Now.bPlaying = Digger && IsGameplayView(*Digger, *PlayerOwner);
	if (Now.bPlaying && !Now.Coming)
	{
		Fill(Now, *Digger);
		if (Digger->IsChoosingDance()) { Now.DanceCursor = Digger->GetDanceCursor(); }
	}
	if (Digger)
	{
		ShowEnding(*Digger, Now.bPlaying && !Now.Coming);
	}
	Gauges->Now = MoveTemp(Now);
	Gauges->Invalidate(EInvalidateWidgetReason::Paint);
}

void AKraterHUD::ShowEnding(AKraterDigger& Digger, bool bPlaying)
{
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	const double Clock = Crew.GetServerWorldTimeSeconds();
	const double Over = Crew.Giant.GetOver(Clock, Tune);
	const bool bWasShown = Ending->Now.GetShown().IsSet();
	if (Ending->Now.Step(Over, Crew.Giant.PassedOn, GetWorld()->GetDeltaSeconds(), bPlaying, PlayerOwner->WasInputKeyJustPressed(EKeys::Enter)))
	{
		TArray<FString> Friends;
		for (const APlayerState* Player : Crew.PlayerArray)
		{
			Friends.Add(Player->GetPlayerName().Left(16));
		}
		Friends.Sort(); // the same on every screen
		const AKraterGround* Ground = Digger.GetGround();
		Ending->Now.Lines = FKraterEnding::Count(Crew.DayStart + Clock, Ground ? Ground->GetField().GetGone().Kg : 0, FMath::Max(Crew.Deepest, Digger.GetDepth()), Friends, Tune);
	}
	if (Ending->Now.GetShown())
	{
		Ending->Invalidate(EInvalidateWidgetReason::Paint);
	}
	else if (bWasShown && Over >= 0)
	{
		Digger.ServerReadTheEnd(); // the giant waits for that
	}
}

void AKraterHUD::Fill(FKraterGauges& Now, const AKraterDigger& Digger)
{
	const AKraterGameState& Crew = *GetWorld()->GetGameStateChecked<AKraterGameState>();
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	Now.Depth = Digger.GetDepth();
	Now.Deepest = FMath::Max(Crew.Deepest, Now.Depth);
	Now.Layer = KraterLayerNames[Digger.GetLayer()];
	Now.Clock = KraterText::Clock(Crew.GetDay().Hour);
	const AKraterMoonGround* Moon = Digger.IsOnMoon() ? AKraterMoonGround::Of(*this) : nullptr;
	if (Moon && Moon->GetField().IsMade())
	{
		const TArray<FKraterShell>& Shells = Moon->GetField().GetShells();
		for (int32 N = Shells.Num() - 1; N >= 0; N--) // the innermost is the first of them
		{
			const double Ends = FMath::Max(N > 0 ? Shells[N - 1].Top : 0.0, FKraterField::Heart);
			if (Shells[N].Top > Ends)
			{
				Now.Shells.Emplace(Shells[N].Layer, FKraterField::Ball - Ends);
			}
		}
	}
	for (const APlayerState* Player : Crew.PlayerArray)
	{
		if (const AKraterDigger* Friend = Player ? Player->GetPawn<AKraterDigger>() : nullptr; Friend && Friend != &Digger && Friend->IsOnMoon() == Digger.IsOnMoon()) // depth is another thing there
		{
			Now.Friends.Add({ Player->GetPlayerName().Left(16), Friend->GetDepth() });
			FVector2D Seen;
			if (const FVector Over = Friend->GetActorLocation() + Friend->GetActorUpVector() * NameHigh; Friend->IsInMaze() == Digger.IsInMaze() && PlayerOwner->ProjectWorldLocationToScreen(Over, Seen))
			{
				FVector2D View;
				GetWorld()->GetGameViewport()->GetViewportSize(View);
				Now.Names.Add({ Now.Friends.Last().Name, FVector2f(Seen / View), float(FVector::Dist(Friend->GetActorLocation(), Digger.GetActorLocation()) / 100) });
			}
		}
	}

	const double Money = Crew.Purse();
	ShownMoney = Money >= UE_BIG_NUMBER || Money - ShownMoney < 0.5 ? Money : FMath::FInterpTo(ShownMoney, Money, RenderDelta, 8.f);
	Now.Money = KraterText::Amount(ShownMoney);
	const UKraterParty& Party = *GetGameInstance()->GetSubsystem<UKraterParty>();
	if (Party.HasService() || IsNetMode(NM_Client))
	{
		const int32 Players = Crew.PlayerArray.Num();
		Now.Crew = { { TEXT("Tab"), Players > 1 ? FString::Printf(TEXT("Arkadaşlar: %d kişisiniz"), Players) : Party.IsOpen() ? TEXT("Arkadaşlar: kazın açık") : TEXT("Arkadaşlar") } };
	}

	const FKraterFuel& Fuel = Digger.GetFuel();
	const FKraterBattery& Battery = Digger.GetBattery();
	const bool bMaze = Digger.IsInMaze(), bUp = Now.Depth <= Tune.FuelBelow && !bMaze;
	const auto Asks = [&](int32 Kind, float Share) { return bUp && Share < Tune.FuelAsk && !Digger.IsFilling(Kind); }; // before the next way down
	const bool bAsksFuel = Asks(EKraterStation::Fuel, Fuel.Full), bAsksCharge = Asks(EKraterStation::Charge, Battery.Full);
	Now.Fuel = Fuel.Full;
	Now.Home = Digger.GetWayHome();
	Now.Charge = Battery.Full;
	Now.bLampOn = Battery.bOn;
	Now.bFuelCalls = Fuel.Full < Now.Home || bAsksFuel;
	Now.bChargeCalls = Battery.Full < Tune.ChargeFade || bAsksCharge;
	Now.Bag = Digger.GetBag();
	Now.BagCap = Digger.GetBagCap();
	Now.Spot = Digger.IsUnderHoist() ? TEXT("Vinç menzilindesin") : TEXT("");
	Now.Dark = Fuel.IsOut() ? Fuel.GetDark(Tune) : 0;
	Now.Notice = Digger.GetNotice();
	Now.NoticeCrystal = Digger.GetNoticeCrystal();
	Now.bNoticeBad = Digger.IsNoticeBad();
	FillBelt(Now, Digger, Crew);

	constexpr const TCHAR* Places[EKraterMachine::Count] = { TEXT("Vinç için çukurun kenarında yer seç"), TEXT("Bağlanacak hazneye bak"), TEXT("Sarsıcı için kazmak istediğin yere bak"), TEXT("Matkap için gevşek zemine, sarsıcıya ya da vinç kovasının altına bak"), TEXT("Köstebeğin istasyonu için çukurun kenarında yer seç"), TEXT("Geçidin öbür ucu için çukurda yer seç"), TEXT("Dron yuvası için bandın arkasında yer seç"), TEXT("Yakalayıcı için bandın arkasındaki düzlüğe bak"), TEXT("Lazerin kuyu açacağı yere bak") };
	const UKraterBuilder& Builder = Digger.GetBuilder();
	bool bReady = false;
	FKraterKeyLine Next;
	const TOptional<FKraterKeyLine> OfCore = GoalOfCore(Digger, Crew);
	if (!bMaze && !Moon && !OfCore)
	{
		Guide(Now, Digger, Crew);
	}
	if (!Builder.IsBuilding())
	{
		Next = bAsksFuel ? FKraterKeyLine{ FString(), TEXT("Yakıtın az: fırının solundaki pompadan doldur") } : bAsksCharge ? FKraterKeyLine{ FString(), TEXT("Kafa fenerinin pili az: fırının sağındaki istasyonda şarj et") } : OfCore ? *OfCore : Now.Guide.Step > 0 ? FKraterKeyLine() : Goal(Crew, bReady); // the card says it already
	}
	else
	{
		Next.Line = !Builder.GetNote().IsEmpty() ? *Builder.GetNote() : Builder.GetGuided() ? TEXT("Köstebeğe yol gösteriyorsun") : Builder.GetGear() == EKraterGear::Mirror ? TEXT("Ayna için duvara ya da zemine bak") : Builder.GetGear() != INDEX_NONE ? TEXT("Fener için duvara, zemine ya da tavana bak") : Places[Builder.GetInHand()];
	}
	if (Now.Guide.Step > 0 && IsHeldByGuide(Digger) && Builder.GetNote().IsEmpty())
	{
		Next = {}; // the card says where to look
	}
	if (bMaze)
	{
		const TOptional<FKraterMazeShape::FSpot> Spot = Digger.GetMaze()->Find(Digger.GetActorLocation());
		Next = { FString(), Crew.Maze.IsSealBroken() ? FString(TEXT("Mühür kırıldı")) : Digger.GetMazeRing() >= FKraterMaze::Rings ? WaitsAtHeart(Digger)
			: FString::Printf(TEXT("%s: %d / %d kapı geçtin. Kalbe in"), Digger.GetMaze()->CountAtHeart().X > 0 ? TEXT("Arkadaşların kalpte bekliyor") : TEXT("Yıldız labirenti"), Digger.GetMazeRing(), FKraterMaze::Rings) };
		bReady = false;
		Now.Layer = Spot ? KraterLayerNames[EKraterLayer::Dust + Spot->Ring] : TEXT("Kalp");
	}
	Now.Goal = { Next };
	Now.bGoalCalls = bReady || (!Builder.IsBuilding() && (bAsksFuel || bAsksCharge));
	Now.Prompt = Ask(Digger, Crew);
}

TArray<FKraterKeyLine> AKraterHUD::Ask(const AKraterDigger& Digger, const AKraterGameState& Crew) const
{
	const TCHAR* Left = TEXT("Sol tık"), * Right = TEXT("Sağ tık"), * Wheel = TEXT("Tekerlek"), * None = TEXT("");
	const FKraterKeyLine Off = { TEXT("X"), TEXT("Sök") }, Drop = { Right, TEXT("Vazgeç") };
	if (Digger.IsInMaze())
	{
		if (const TOptional<FKraterMazeShape::FSpot> Spot = Digger.GetSwitchInReach())
		{
			return { { TEXT("E"), Crew.Maze.IsFlipped(Spot->Ring) ? TEXT("Pembe duvarları aç, turkuazları kapat") : TEXT("Turkuaz duvarları aç, pembeleri kapat") } };
		}
		if (!Digger.GetMaze()->Find(Digger.GetActorLocation()))
		{
			return Crew.Maze.IsSealBroken() ? TArray<FKraterKeyLine>{ { TEXT("E"), TEXT("Çukura dön") } } : TArray<FKraterKeyLine>{ { TEXT("E"), TEXT("Çukura dön") }, { None, WaitsAtHeart(Digger) } };
		}
		return { Digger.IsAtMazeExit() ? FKraterKeyLine{ TEXT("E"), TEXT("Çukura dön") } : FKraterKeyLine{ TEXT("X"), TEXT("Halkanın başı") }, { TEXT("Q"), TEXT("Yolu göster") } };
	}
	if (Digger.IsCarrying())
	{
		if (Digger.GetGateInSight())
		{
			return { { TEXT("E"), TEXT("Yere bırak") }, { None, TEXT("Çekirdek geçitten geçmez") } };
		}
		return { { TEXT("E"), Digger.GetCoreInSight() ? TEXT("Çekirdeği ayağa koy") : TEXT("Yere bırak") } };
	}
	if (Digger.GetCoreInSight())
	{
		return { { TEXT("E"), Crew.Core.CanTake(Crew.Maze.IsSealBroken()) ? TEXT("Çekirdeği al") : TEXT("Yıldız labirentine gir") } };
	}
	if (Digger.IsAtSmallWorld())
	{
		return { { TEXT("E"), TEXT("Kristali minik dünyaya bırak") } };
	}
	if (Digger.IsAtGift())
	{
		return { { TEXT("E"), TEXT("Devin kristalini al") } };
	}
	if (Digger.GetRingInReach())
	{
		return { { TEXT("E"), TEXT("Minik dünyanın ışığını halkaya akıt") } };
	}
	if (Digger.IsAtMoonHeart())
	{
		return { { TEXT("E"), TEXT("Ayın kalbini yak") } };
	}
	if (Digger.GetTurned() != INDEX_NONE)
	{
		return { { TEXT("E"), TEXT("Aynayı bırak") }, { None, Digger.GetTurnTo() == FKraterLight::OnSeal ? TEXT("Işık altın mühre oturdu") : Digger.GetTurnTo() == FKraterLight::OnGiant ? Crew.Giant.State == FKraterGiantWork::Digs ? TEXT("Işık devin küreğinde") : TEXT("Işık devin yüzünde") : Digger.GetTurnTo() != INDEX_NONE ? TEXT("Işık öbür aynaya oturdu") : TEXT("Işığın gideceği yere bak") } };
	}
	const UKraterBuilder& Builder = Digger.GetBuilder();
	if (Builder.IsBuilding())
	{
		const FString& Problem = Builder.GetProblem();
		if (!Problem.IsEmpty())
		{
			return { { None, Problem } };
		}
		if (Builder.GetGuided())
		{
			TArray<FKraterKeyLine> Lines = { { Left, TEXT("Gönder") }, { Wheel, TEXT("Derinlik") } };
			if (Crew.Moles.Num() > 1)
			{
				Lines.Add({ TEXT("F"), TEXT("Sonraki köstebek") });
			}
			Lines.Add(Drop);
			return Lines;
		}
		if (Builder.GetGear() != INDEX_NONE)
		{
			return { { Left, TEXT("Tak") }, Drop };
		}
		if (Builder.GetMoved())
		{
			return { { Left, TEXT("Buraya Taşıt") }, Drop };
		}
		return Builder.GetInHand() == EKraterMachine::Hoist ? TArray<FKraterKeyLine>{ { Left, TEXT("Kur") }, { TEXT("R"), TEXT("Kolu çevir") }, Drop } : TArray<FKraterKeyLine>{ { Left, TEXT("Kur") }, Drop };
	}
	if (const int32 Seen = Digger.GetMirrorInSight(); Seen != INDEX_NONE)
	{
		const AKraterMirrors* Mirrors = AKraterMirrors::Of(*this);
		TArray<FKraterKeyLine> Lines;
		Lines.Add(IsValid(Crew.Gear.Mirrors[Seen].Hand) ? FKraterKeyLine{ None, TEXT("Bu aynayı arkadaşın çeviriyor") } : FKraterKeyLine{ TEXT("E"), TEXT("Aynayı çevir") });
		Lines.Add({ TEXT("X"), TEXT("Aynayı sök") });
		if (Mirrors && !Mirrors->GetLight().IsLit(Seen))
		{
			Lines.Add({ None, TEXT("Buraya ışık gelmiyor") });
		}
		return Lines;
	}
	if (const FKraterBroken Broken = Digger.GetBrokenInReach())
	{
		const float Mended = Digger.GetDamageOf(Broken)->Mended;
		const TCHAR* Name = KraterMachineNames[Broken.bBelt ? int32(EKraterMachine::Belt) : Broken.Machine->GetKind()];
		return { { TEXT("E"), TEXT("Basılı tut: tamir et") }, { None, Mended > 0 ? FString::Printf(TEXT("%s: %%%d onarıldı"), Name, FMath::FloorToInt32(Mended * 100)) : FString::Printf(TEXT("%s bozuk"), Name) } };
	}
	const bool bLamp = Digger.GetLampInSight() != INDEX_NONE;
	const FKraterKeyLine LampOff = { TEXT("X"), TEXT("Feneri sök") };
	if (const AKraterGate* Gate = Digger.GetGateInSight())
	{
		const bool bUpHere = Gate->FindEnd(Digger.GetActorLocation()) == AKraterGate::InCamp;
		const FString Leads = bUpHere ? FString::Printf(TEXT("%.0f m derine"), Gate->GetDepth()) : FString(TEXT("yüzeye"));
		if (Gate->IsHalf())
		{
			return { { None, TEXT("Öbür ucunu çukura kur") }, bLamp ? LampOff : Off };
		}
		return { Gate->IsOpen() ? FKraterKeyLine{ None, TEXT("Geçit açık: içinden yürü") }
			: Gate->GetWait() > 0 ? FKraterKeyLine{ None, FString::Printf(TEXT("Geçit doluyor: %d sn"), FMath::CeilToInt32(Gate->GetWait())) } : FKraterKeyLine{ TEXT("E"), FString::Printf(TEXT("Geçidi aç: %s"), *Leads) },
			bLamp ? LampOff : Off };
	}
	if (TArray<FKraterKeyLine> Here = AskHere(Digger); !Here.IsEmpty())
	{
		return Here;
	}
	const FVector NearGallery = Digger.GetPawnViewLocation() - AKraterGallery::Place;
	const FVector SightLine = Digger.GetControlRotation().Vector();
	if (FMath::Abs(NearGallery.X) < 300 && NearGallery.Y > 0 && NearGallery.Y < 350 && NearGallery.Z < 300 && NearGallery.Z > 0 && SightLine.Y < -.25)
	{
		const FKraterRelics& Finds = Crew.Relics;
		const double AimX = NearGallery.X + SightLine.X * (5 - NearGallery.Y) / SightLine.Y;
		const int32 Bay = FMath::Clamp(FMath::FloorToInt(AimX / 88) + 3, 0, Finds.Count - 1);
		const FString Label = Finds.Has(Bay) ? FString::Printf(TEXT("%s   %s"), Finds.Name(Bay), Finds.Bonus(Bay))
			: FString::Printf(TEXT("Kazıda ara   •   %d m derinde"), Finds.Places.IsValidIndex(Bay) ? FMath::RoundToInt(-Finds.Places[Bay].Z) : 0);
		TArray<FKraterKeyLine> Lines = { { None, FString::Printf(TEXT("Eserler   %d / 6"), Finds.Total()) }, { None, Label } };
		if (Finds.Total() == Finds.Count)
		{
			Lines.Add({ TEXT("G"), TEXT("Kazı alanına bakıp sürüyü çağır") });
		}
		return Lines;
	}
	if (bLamp)
	{
		return { LampOff };
	}
	const auto OnBelt = [&](double Along) { return FKraterKeyLine{ None, Crew.Belt.Serves(Along) ? TEXT("Banda bağlı") : TEXT("Bandı yok") }; };
	if (const AKraterBridge* Bridge = Digger.GetPostInReach())
	{
		const bool bBack = Bridge->IsTurned(), bSwitch = Bridge->IsSwitchAimed(Digger.GetPawnViewLocation(), Digger.GetControlRotation().Vector());
		const TCHAR* Does = bSwitch ? bBack ? TEXT("Anahtarı ileri çevir") : TEXT("Anahtarı geri çevir") : bBack ? TEXT("Kovayı geri götür") : TEXT("Kovayı ileri götür");
		return { { TEXT("E"), Does }, { None, FString::Printf(TEXT("Kova %.0f m ileride"), Bridge->GetStop()) }, Off };
	}
	if (AKraterHoist* Hoist = Digger.GetHopperInReach())
	{
		const double Kg = Hoist->GetHopper().Kg;
		TArray<FKraterKeyLine> Lines = { Kg > 1 ? FKraterKeyLine{ TEXT("E"), FString::Printf(TEXT("Hazneden al: %s kg"), *KraterText::Amount(Kg)) } : FKraterKeyLine{ None, TEXT("Hazne boş") }, Off, OnBelt(Hoist->GetSpot().Along) };
		if (Hoist->CanSwing())
		{
			Lines.Insert({ TEXT("R"), TEXT("Kolu çevir") }, 1);
		}
		return Lines;
	}
	if (AKraterMole* Mole = Digger.GetMoleInReach())
	{
		const FKraterMoleWork& Work = Mole->GetWork();
		const FString Doing = Work.bBlocked ? TEXT("Köstebeğin yolu kapalı: çekil")
			: Work.bIdle && !Work.Mark ? TEXT("Köstebek hedef bekliyor")
			: Work.bIdle && Work.HardLayer != INDEX_NONE ? *FString::Printf(TEXT("%s çok sert: köstebeği yükselt"), KraterLayerNames[Work.HardLayer])
			: Work.bIdle ? TEXT("Yakında kristal kalmadı")
			: Work.State == FKraterMoleWork::Pours ? Work.Hopper.Kg > Mole->GetHopperCap() - 1 ? TEXT("Hazne dolu") : TEXT("Köstebek boşaltıyor")
			: Work.State == FKraterMoleWork::Back ? TEXT("Köstebek dönüyor") : Work.State == FKraterMoleWork::Digs ? TEXT("Köstebek kazıyor") : TEXT("Köstebek yolda");
		return { { None, Doing }, { TEXT("E"), FString::Printf(TEXT("Al: %s kg"), *KraterText::Amount(Work.Hopper.Kg)) }, { TEXT("F"), TEXT("Yol göster") }, Off, OnBelt(Mole->GetSpot().Along) };
	}
	if (const AKraterNest* Nest = Digger.GetNestInReach())
	{
		int32 Roofed = 0;
		for (const AKraterBore* Each : Crew.Bores)
		{
			Roofed += AKraterNest::IsRoofed(Crew, *Each, Digger.GetGround()->GetField());
		}
		const int32 Drones = Nest->GetPower().Count, Out = Nest->GetAway();
		TArray<FKraterKeyLine> Lines = { { None, Out == 0 ? FString(TEXT("Dronlar yük bekliyor")) : Drones == 1 ? FString(TEXT("Dron yolda")) : FString::Printf(TEXT("%d drondan %d tanesi yolda"), Drones, Out) } };
		if (Roofed > 0)
		{
			Lines.Add({ None, FString::Printf(TEXT("%d matkabın üstü kapalı: dron inemez"), Roofed) });
		}
		Lines.Add(Off);
		return Lines;
	}
	if (const AKraterCatcher* Catcher = Digger.GetCatcherInReach())
	{
		const FKraterCatcherWork& Work = Catcher->GetWork();
		const FString Doing = Work.State == FKraterCatcherWork::Full ? FString(Crew.Nests.IsEmpty() ? TEXT("Hazne dolu: boşalt") : TEXT("Hazne dolu, dronu bekliyor"))
			: Work.State == FKraterCatcherWork::Grinds ? FString(TEXT("Taşı öğütüyor")) : FString::Printf(TEXT("Sonraki taş: %d sn"), FMath::CeilToInt32(Catcher->GetWait()));
		return { { None, Doing }, { TEXT("E"), FString::Printf(TEXT("Al: %s / %s kg"), *KraterText::Amount(Work.Hopper.Kg), *KraterText::Amount(Catcher->GetPower().Cap)) }, Off };
	}
	if (AKraterBore* Bore = Digger.GetBoreInReach())
	{
		const FKraterBoreWork& Work = Bore->GetWork();
		const bool bNest = !Crew.Nests.IsEmpty(), bRoofed = bNest && AKraterNest::IsRoofed(Crew, *Bore, Digger.GetGround()->GetField());
		const bool bMoves = Digger.CanMove(*Bore), bComes = bNest && Bore->IsCalled();
		const TCHAR* Elsewhere = bMoves ? TEXT("dronla taşıt") : bRoofed ? TEXT("üstü kapalı, dron inemez, söküp taşı") : TEXT("söküp başka yere kur");
		const bool bHoist = Crew.Hoists.ContainsByPredicate([Bore](const AKraterHoist* Hoist) { return Hoist->Covers(Bore->GetActorLocation()); });
		const FString Doing = bComes ? TEXT("Dron taşımaya geliyor") : Work.State == FKraterBoreWork::Full ? bHoist ? TEXT("Dolu, vinci bekliyor") : bRoofed ? TEXT("Dolu, üstü kapalı: dron inemez") : bNest ? TEXT("Dolu, dronu bekliyor") : TEXT("Dolu, buraya uzanan vinç yok")
			: Work.State == FKraterBoreWork::Bottom ? *FString::Printf(TEXT("Ana kayaya vardı: %s"), Elsewhere)
			: Work.State == FKraterBoreWork::Hard ? *FString::Printf(TEXT("%s çok sert: matkabı yükselt ya da %s"), KraterLayerNames[Work.HardLayer], bMoves || Bore->GetRider() ? Elsewhere : TEXT("tepesine sarsıcı kur")) : bRoofed ? TEXT("Matkap kazıyor, üstü kapalı: dron inemez") : TEXT("Matkap kazıyor");
		const FKraterKeyLine Hand = { TEXT("E"), bMoves ? FString(bComes ? TEXT("Yerini Kendin Seç") : TEXT("Dronla Taşı")) : FString::Printf(TEXT("Al: %s / %s kg"), *KraterText::Amount(Work.Load.Kg), *KraterText::Amount(Bore->GetCap())) };
		return { { None, Doing }, Hand, Digger.GetRigInReach() == Bore ? Off : FKraterKeyLine{ TEXT("X"), TEXT("Sarsıcıyı sök") } };
	}
	if (const AKraterShaker* Shaker = Digger.GetShakerInReach())
	{
		const FKraterShakerWork& Work = Shaker->GetWork();
		const TCHAR* Elsewhere = Shaker->IsCalled() ? TEXT("dron taşımaya geliyor") : TEXT("söküp başka yere kur");
		return { { None, Shaker->IsStuck() ? FString::Printf(TEXT("Alttaki zemin sarsıcıya çok sert: %s"), Elsewhere) : Work.bWaits ? FString(TEXT("Buradaki zemin gevşek: kaz, sarsıcı aşağı insin")) : FString::Printf(TEXT("Sarsıcı kuruluyor: %%%d"), FMath::RoundToInt32(Work.Weight * 100)) }, Off };
	}
	if (const AKraterLaser* Laser = Digger.GetLaserInReach())
	{
		const FKraterLaserWork& Work = Laser->GetWork();
		const FString Doing = Laser->IsCalled() ? FString(TEXT("Dron taşımaya geliyor"))
			: Work.State == FKraterLaserWork::Comes ? FString(TEXT("Uydu geliyor: dairenin dışına çık"))
			: Work.State == FKraterLaserWork::Aims ? FString(TEXT("Lazer nişan alıyor"))
			: Work.State == FKraterLaserWork::Waits ? FString(TEXT("Dairenin içinde biri var: lazer bekliyor"))
			: Work.State == FKraterLaserWork::Hard ? FString::Printf(TEXT("%s çok sert: lazeri yükselt"), KraterLayerNames[FMath::Max(0, Work.HardLayer)])
			: Work.State == FKraterLaserWork::Bottom ? FString(TEXT("Ana kayaya vardı: söküp başka yere kur")) : FString::Printf(TEXT("Lazer kazıyor: %.0f m derinde"), FMath::Max(0.0, -Laser->GetStand().Foot.Z));
		return { { None, Doing }, Off };
	}
	return {};
}
