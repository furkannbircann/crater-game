#include "SKraterCheats.h"
#include "KraterCheats.h"
#include "KraterDigger.h"
#include "KraterField.h"
#include "KraterText.h"
#include "KraterTuning.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#if UE_WITH_CHEAT_MANAGER

#define LOCTEXT_NAMESPACE "KraterCheats"

void SKraterCheats::Construct(const FArguments& Args, AKraterDigger* InDigger, UKraterCheats* InCheats)
{
	Digger = InDigger;
	Cheats = InCheats;
	for (double& At : UsedAt)
	{
		At = -1;
	}
	SetVisibility(EVisibility::Collapsed);
	ChildSlot
	[
		SNew(SBorder) // darkens the game behind it, and keeps the mouse from it
		.BorderImage(White())
		.BorderBackgroundColor(FLinearColor(0, 0, 0, 0.55f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(1300)
			[
				Frame(LOCTEXT("Title", "Hile ekranı"),
					SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Colour(Sheet)).Padding(FMargin(36, 22, 18, 20))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1)[MakeColumn(LOCTEXT("Toggles", "Aç / kapat"), 0, EKraterCheat::Toggles)]
						+ SHorizontalBox::Slot().FillWidth(1)[MakeColumn(LOCTEXT("Once", "Bir kerelik"), EKraterCheat::Toggles, EKraterCheat::Camp)]
						+ SHorizontalBox::Slot().FillWidth(1)[MakeColumn(LOCTEXT("Jumps", "Işınlan"), EKraterCheat::Camp, EKraterCheat::Count)]
					],
					LOCTEXT("Keys", "Tık ya da yön tuşları: seç    ·    Tık ya da Enter: uygula    ·    E: kapat"))
			]
		]
	];
}

TSharedRef<SWidget> SKraterCheats::MakeColumn(const FText& Name, int32 First, int32 End)
{
	TSharedRef<SVerticalBox> Column = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 18, 10)
		[
			SNew(STextBlock).Text(Name).Font(Letters(18, true)).ColorAndOpacity(Colour(Gold))
		];
	for (int32 Cheat = First; Cheat < End; Cheat++)
	{
		Column->AddSlot().AutoHeight().Padding(0, 0, 18, 8)[MakeButton(Cheat)];
	}
	return Column;
}

TSharedRef<SWidget> SKraterCheats::MakeButton(int32 Cheat)
{
	TSharedRef<SButton> Button = SNew(SButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
		.ContentPadding(FMargin(0))
		.OnClicked_Lambda([this, Cheat]
		{
			Press(Cheat);
			return FReply::Handled();
		});
	Buttons[Cheat] = Button;
	TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(18, 0, 12, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 2)
			[
				SNew(STextBlock).Text(GetName(Cheat)).Font(Letters(17, true)).ColorAndOpacity(Colour(Bright))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text_Lambda([this, Cheat] { return Describe(Cheat); }).Font(Letters(13, false)).AutoWrapText(true)
				.ColorAndOpacity_Lambda([this, Cheat] { return FSlateColor(Colour(Asking == Cheat ? Gold : Dim)); })
			]
		];
	if (Cheat < EKraterCheat::Toggles)
	{
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)
		[
			SNew(SBorder)
			.BorderImage(White())
			.BorderBackgroundColor_Lambda([this, Cheat] { return FSlateColor(Colour(IsOn(Cheat) ? Orange : Off)); })
			.Padding(FMargin(0))
			[
				SNew(SBox).WidthOverride(84).HeightOverride(36).HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text_Lambda([this, Cheat] { return IsOn(Cheat) ? LOCTEXT("On", "açık") : LOCTEXT("Off", "kapalı"); })
					.Font(Letters(15, true))
					.ColorAndOpacity_Lambda([this, Cheat] { return FSlateColor(Colour(IsOn(Cheat) ? Dark : Dim)); })
				]
			]
		];
	}
	Button->SetContent(
		SNew(SBorder)
		.BorderImage(White())
		.BorderBackgroundColor_Lambda([this, Cheat, Self = TWeakPtr<SWidget>(Button)] { return Lit(Self, UsedAt[Cheat]); })
		.Padding(FMargin(0))
		[
			SNew(SBox).HeightOverride(78)[Line]
		]);
	return Button;
}

void SKraterCheats::Press(int32 Cheat)
{
	if (!Digger.IsValid() || !Cheats.IsValid())
	{
		return;
	}
	Chosen = Cheat;
	const bool bAsks = Cheat == EKraterCheat::StartOver || (Cheat == EKraterCheat::GoBack && Aside);
	Asking = bAsks && Asking != Cheat ? Cheat : INDEX_NONE;
	Digger->Tap();
	if (Asking == Cheat)
	{
		return;
	}
	if (Cheats->Use(Cheat))
	{
		UsedAt[Cheat] = FSlateApplication::Get().GetCurrentTime();
		PaidAt = Cheat == EKraterCheat::Money || Cheat == EKraterCheat::GiveMoney ? UsedAt[Cheat] : PaidAt;
	}
	Aside = Cheats->GetAside();
}

FText SKraterCheats::GetName(int32 Cheat)
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	switch (Cheat)
	{
	case EKraterCheat::Money: return LOCTEXT("Money", "Sınırsız para");
	case EKraterCheat::Bag: return LOCTEXT("Bag", "Dolmayan çanta");
	case EKraterCheat::Fuel: return LOCTEXT("Fuel", "Bitmeyen yakıt");
	case EKraterCheat::Tool: return LOCTEXT("Tool", "Süper kazma");
	case EKraterCheat::Speed: return LOCTEXT("Speed", "Hızlı makineler");
	case EKraterCheat::GiveMoney: return LOCTEXT("GiveMoney", "Para ver");
	case EKraterCheat::OpenLocks: return LOCTEXT("OpenLocks", "Bütün kilitleri aç");
	case EKraterCheat::GiveMachines: return LOCTEXT("GiveMachines", "Her makineden bir tane");
	case EKraterCheat::RaiseLevels: return LOCTEXT("RaiseLevels", "Bütün seviyeler en üste");
	case EKraterCheat::SkipHours: return FText::Format(LOCTEXT("SkipHours", "Saati {0} saat ileri al"), FMath::RoundToInt32(Tune.CheatHours));
	case EKraterCheat::StartOver: return LOCTEXT("StartOver", "Baştan başla");
	case EKraterCheat::GoBack: return LOCTEXT("GoBack", "Önceki kazıya dön");
	case EKraterCheat::Moon: return LOCTEXT("Moon", "Ay");
	case EKraterCheat::Burst: return LOCTEXT("Burst", "Ayı patlat");
	case EKraterCheat::Seal: return LOCTEXT("Seal", "Işığı dibe indir");
	case EKraterCheat::Sky: return LOCTEXT("Sky", "Göğü aç");
	case EKraterCheat::Giant: return LOCTEXT("Giant", "Dev seni görsün");
	case EKraterCheat::SmallWorld: return LOCTEXT("SmallWorld", "Kristal sende");
	case EKraterCheat::Camp: return LOCTEXT("Camp", "Kamp");
	case EKraterCheat::Maze: return LOCTEXT("Maze", "Yıldız labirenti");
	case EKraterCheat::Core: return LOCTEXT("Core", "Çekirdek");
	case EKraterCheat::Ring: return LOCTEXT("Ring", "Ayın üstü");
	default: return FText::FromString(KraterLayerNames[EKraterLayer::Dust + Cheat - EKraterCheat::Camp]);
	}
}

FText SKraterCheats::Describe(int32 Cheat) const
{
	const UKraterTuning& Tune = *GetDefault<UKraterTuning>();
	if (!Crew())
	{
		return FText::GetEmpty();
	}
	if (Asking == Cheat)
	{
		return LOCTEXT("Sure", "Emin misin? Bir daha bas");
	}
	switch (Cheat)
	{
	case EKraterCheat::Money: return LOCTEXT("MoneyDoes", "Alırken para eksilmez.");
	case EKraterCheat::Bag: return LOCTEXT("BagDoes", "İstediğin kadar taşırsın.");
	case EKraterCheat::Fuel: return LOCTEXT("FuelDoes", "Herkesin tankı ve kafa fenerinin pili dolu kalır.");
	case EKraterCheat::Tool: return LOCTEXT("ToolDoes", "Her katmanı büyük ve hızlı kazar.");
	case EKraterCheat::Speed: return FText::Format(LOCTEXT("SpeedDoes", "Bütün makineler {0} kat hızlı çalışır."), Tune.CheatSpeed);
	case EKraterCheat::GiveMoney: return FText::Format(LOCTEXT("GiveMoneyDoes", "Her basışta {0} para."), Amount(Tune.CheatMoney));
	case EKraterCheat::OpenLocks:
	{
		int32 Open = 0, Sold = 0;
		for (int32 Machine = 0; Machine < EKraterMachine::Count; Machine++)
		{
			Open += Crew()->Stock.bOpen[Machine];
			Sold += FKraterStock::BuildPrice(Machine, 0, Tune).IsSet();
		}
		return FText::Format(LOCTEXT("OpenLocksDoes", "Makineler satışa açılır: {0} / {1} açık."), Open, Sold);
	}
	case EKraterCheat::GiveMachines: return LOCTEXT("GiveMachinesDoes", "Kemerine gelir, 4 ile kur.");
	case EKraterCheat::RaiseLevels: return LOCTEXT("RaiseLevelsDoes", "Alet, çanta, jetpack, tank, fırın ve makineler.");
	case EKraterCheat::SkipHours: return FText::Format(LOCTEXT("SkipHoursDoes", "Şimdi {0}."), FText::FromString(KraterText::Clock(Crew()->GetDay().Hour)));
	case EKraterCheat::StartOver: return Aside ? LOCTEXT("StartOverAgain", "Yeni bir kazı başlar, önceki kazın durur.") : LOCTEXT("StartOverDoes", "Yeni bir kazı başlar, bu kazın saklanır.");
	case EKraterCheat::GoBack: return Aside ? FText::Format(LOCTEXT("GoBackDoes", "{0} kaydı geri gelir."), FText::FromString(Aside->ToString(TEXT("%d.%m.%Y %H:%M")))) : LOCTEXT("GoBackTo", "Henüz hile kullanmadın.");
	case EKraterCheat::Moon: return FText::Format(LOCTEXT("MoonDoes", "{0} ton toprak ekler. Çekirdek elinde: E ile yerine koy."), FMath::RoundToInt32(Tune.CheatMoon / 1000));
	case EKraterCheat::Giant: return LOCTEXT("GiantDoes", "Gök açık olur, dev eğilip kristalini bırakır.");
	case EKraterCheat::SmallWorld: return LOCTEXT("SmallWorldDoes", "Devin kristaliyle sunağın önündesin: E ile minik dünyaya bırak.");
	case EKraterCheat::Sky: return LOCTEXT("SkyDoes", "Mühür uyanmış, çizgiler dağılmış olur: 14 saniye sonra gök açılır.");
	case EKraterCheat::Seal: return LOCTEXT("SealDoes", "Kuyu açar, üç ayna takar: altın mühür uyanır, yanındasın.");
	case EKraterCheat::Burst: return LOCTEXT("BurstDoes", "Ay patlar, yıldız doğar, aynalar elinde olur. Yeni ay: Ayın üstü.");
	case EKraterCheat::Camp: return LOCTEXT("CampDoes", "Fırının önü.");
	case EKraterCheat::Maze: return LOCTEXT("MazeDoes", "Çekirdeğin mühür odası. Çıkınca buraya dönersin.");
	case EKraterCheat::Core: return LOCTEXT("CoreDoes", "Mührü kırılır, seni odasında bekler.");
	case EKraterCheat::Ring: return LOCTEXT("RingDoes", "Halka açılır, onun ayağına inersin.");
	default:
	{
		const int32 Layer = EKraterLayer::Dust + Cheat - EKraterCheat::Camp;
		return FText::Format(LOCTEXT("LayerDoes", "{0} metrenin altı, küçük bir oyuk açar."), FMath::RoundToInt32(Tune.LayerDepth.IsValidIndex(Layer - 1) ? Tune.LayerDepth[Layer - 1] : 0.f));
	}
	}
}

bool SKraterCheats::IsOn(int32 Cheat) const
{
	return Crew() && Crew()->bCheat[Cheat];
}

void SKraterCheats::Open()
{
	SKraterScreen::Open();
	Asking = INDEX_NONE;
	Aside = Cheats.IsValid() ? Cheats->GetAside() : TOptional<FDateTime>();
}

FReply SKraterCheats::OnFocusReceived(const FGeometry& Geometry, const FFocusEvent& Event)
{
	return FReply::Handled().SetUserFocus(Buttons[Chosen].ToSharedRef(), Event.GetCause());
}

FNavigationReply SKraterCheats::OnNavigation(const FGeometry& Geometry, const FNavigationEvent& Event)
{
	Asking = INDEX_NONE;
	return FNavigationReply::Stop(); // the arrows find the next button by themselves, but never leave the screen
}

#undef LOCTEXT_NAMESPACE

#endif
