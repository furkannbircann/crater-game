#include "SKraterFriends.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerState.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "KraterFriends"

void SKraterFriends::Construct(const FArguments& Args, AKraterDigger* InDigger, UKraterParty* InParty)
{
	Digger = InDigger;
	Party = InParty;
	SetVisibility(EVisibility::Collapsed);
	ChildSlot
	[
		SNew(SBorder) // darkens the game behind it, and keeps the mouse from it
		.BorderImage(White())
		.BorderBackgroundColor(FLinearColor(0, 0, 0, 0.55f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(860)
			[
				Frame(LOCTEXT("Title", "Arkadaşlar"),
					SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Colour(Sheet)).Padding(FMargin(36, 22, 36, 20))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 16)
						[
							SNew(STextBlock).Text(this, &SKraterFriends::Describe).Font(Letters(17, true)).AutoWrapText(true).ColorAndOpacity(Colour(Gold))
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SBox).HeightOverride(430)[SAssignNew(Rows, SScrollBox)]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 16, 0, 0)[MakeEnd()]
					],
					LOCTEXT("Keys", "Tık ya da yön tuşları: seç    ·    Tık ya da Enter: davet et    ·    Tab: kapat"))
			]
		]
	];
}

bool SKraterFriends::IsGuest() const
{
	return Digger.IsValid() && Digger->GetWorld()->IsNetMode(NM_Client);
}

int32 SKraterFriends::CountPlayers() const
{
	return Crew() ? Crew()->PlayerArray.Num() : 1;
}

bool SKraterFriends::IsHere(const FKraterPal& Friend) const
{
	return Crew() && Crew()->PlayerArray.ContainsByPredicate([&Friend](const APlayerState* Player) { return Player && Player->GetUniqueId().ToString() == Friend.Account; });
}

FText SKraterFriends::Describe() const
{
	if (!Party.IsValid() || !Digger.IsValid())
	{
		return FText::GetEmpty();
	}
	if (IsGuest())
	{
		return FText::Format(LOCTEXT("Guest", "Arkadaşının kazısındasın: {0} kişisiniz. Davetleri oyunu kuran gönderir."), CountPlayers());
	}
	if (!Party->HasService())
	{
		return LOCTEXT("NoSteam", "Steam kapalı: Steam'i aç, sonra oyunu yeniden başlat.");
	}
	if (Party->IsOpen())
	{
		return FText::Format(LOCTEXT("Opened", "Kazın arkadaşlarına açık: {0} / {1} kişi."), CountPlayers(), Digger->GetWorld()->GetAuthGameMode()->GameSession->MaxPlayers);
	}
	return !Shown ? LOCTEXT("Asking", "Arkadaşların soruluyor") : Shown->IsEmpty() ? LOCTEXT("Nobody", "Çevrimiçi arkadaşın yok.") : LOCTEXT("Closed", "Kazın kapalı: ilk davet onu yalnız arkadaşlarına açar.");
}

void SKraterFriends::ShowRows()
{
	Shown = Party->GetFriends();
	Rows->ClearChildren();
	Buttons.Reset();
	if (Shown && !IsGuest())
	{
		for (const FKraterPal& Friend : *Shown)
		{
			Rows->AddSlot().Padding(0, 0, 12, 8)[MakeRow(Friend)];
		}
	}
}

TSharedRef<SWidget> SKraterFriends::MakeRow(const FKraterPal& Friend)
{
	TSharedRef<SButton> Button = SNew(SButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
		.ContentPadding(FMargin(0))
		.OnClicked_Lambda([this, Friend]
		{
			Digger->Tap();
			bAsking = false;
			if (!IsHere(Friend))
			{
				Party->Invite(Friend);
			}
			return FReply::Handled();
		});
	Buttons.Add(Friend.Account, Button);
	const auto IsOffered = [this, Friend] { return !Party->HasInvited(Friend) && !IsHere(Friend); };
	Button->SetContent(
		SNew(SBorder)
		.BorderImage(White())
		.BorderBackgroundColor_Lambda([Self = TWeakPtr<SWidget>(Button)] { return Lit(Self, -1); })
		.Padding(FMargin(0))
		[
			SNew(SBox).HeightOverride(66)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(18, 0, 12, 0)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 2)
					[
						SNew(STextBlock).Text(FText::FromString(Friend.Name)).Font(Letters(17, true)).ColorAndOpacity(Colour(Bright)).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(Friend.bPlays ? LOCTEXT("Plays", "Krater oynuyor") : LOCTEXT("Online", "çevrimiçi")).Font(Letters(13, false)).ColorAndOpacity(Colour(Dim))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)
				[
					SNew(SBorder)
					.BorderImage(White())
					.BorderBackgroundColor_Lambda([IsOffered] { return FSlateColor(Colour(IsOffered() ? Orange : Off)); })
					.Padding(FMargin(0))
					[
						SNew(SBox).WidthOverride(130).HeightOverride(36).HAlign(HAlign_Center).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text_Lambda([this, Friend] { return IsHere(Friend) ? LOCTEXT("Here", "kazında") : Party->HasInvited(Friend) ? LOCTEXT("Invited", "davet gitti") : LOCTEXT("Invite", "davet et"); })
							.Font(Letters(15, true))
							.ColorAndOpacity_Lambda([IsOffered] { return FSlateColor(Colour(IsOffered() ? Dark : Dim)); })
						]
					]
				]
			]
		]);
	return Button;
}

TSharedRef<SWidget> SKraterFriends::MakeEnd()
{
	TSharedRef<SButton> Button = SNew(SButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
		.ContentPadding(FMargin(0))
		.Visibility_Lambda([this] { return Party.IsValid() && (IsGuest() || Party->IsOpen()) ? EVisibility::Visible : EVisibility::Hidden; })
		.OnClicked_Lambda([this]
		{
			PressEnd();
			return FReply::Handled();
		});
	End = Button;
	Button->SetContent(
		SNew(SBorder)
		.BorderImage(White())
		.BorderBackgroundColor_Lambda([this, Self = TWeakPtr<SWidget>(Button)] { return Lit(Self, EndedAt); })
		.Padding(FMargin(0))
		[
			SNew(SBox).HeightOverride(52).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this] { return bAsking ? LOCTEXT("Sure", "Arkadaşların kendi kazılarına döner. Emin misin? Bir daha bas") : IsGuest() ? LOCTEXT("Home", "Kendi kazına dön") : LOCTEXT("Close", "Kazıyı kapat"); })
				.Font(Letters(16, true))
				.ColorAndOpacity_Lambda([this] { return FSlateColor(Colour(bAsking ? Gold : Bright)); })
			]
		]);
	return Button;
}

void SKraterFriends::PressEnd()
{
	Digger->Tap();
	if (IsGuest())
	{
		Party->GoHome();
		return;
	}
	bAsking = !bAsking && CountPlayers() > 1;
	if (!bAsking)
	{
		Party->Close();
		EndedAt = FSlateApplication::Get().GetCurrentTime();
		FSlateApplication::Get().SetAllUserFocus(SharedThis(this), EFocusCause::SetDirectly); // the button that had it is gone
	}
}

void SKraterFriends::Open()
{
	SKraterScreen::Open();
	bAsking = false;
	AskedAt = 0;
	ShowRows();
}

void SKraterFriends::Tick(const FGeometry& Geometry, const double Now, const float DeltaSeconds)
{
	SKraterScreen::Tick(Geometry, Now, DeltaSeconds);
	constexpr double AgainAfter = 5;
	if (!Party.IsValid() || !Digger.IsValid())
	{
		return;
	}
	if (Now - AskedAt > AgainAfter)
	{
		AskedAt = Now;
		Party->AskFriends();
	}
	if (Party->GetFriends() != Shown)
	{
		FString Chosen;
		for (const TPair<FString, TSharedPtr<SWidget>>& One : Buttons)
		{
			Chosen = One.Value->HasKeyboardFocus() ? One.Key : Chosen;
		}
		const bool bHeld = !Chosen.IsEmpty() || HasKeyboardFocus();
		ShowRows();
		if (bHeld)
		{
			const TSharedPtr<SWidget>* Same = Buttons.Find(Chosen);
			FSlateApplication::Get().SetAllUserFocus(Same ? *Same : SharedThis(this), EFocusCause::SetDirectly);
		}
	}
}

FReply SKraterFriends::OnFocusReceived(const FGeometry& Geometry, const FFocusEvent& Event)
{
	const TSharedPtr<SWidget> First = Shown && !Shown->IsEmpty() ? Buttons.FindRef((*Shown)[0].Account) : End->GetVisibility().IsVisible() ? End : nullptr;
	return First ? FReply::Handled().SetUserFocus(First.ToSharedRef(), Event.GetCause()) : FReply::Handled();
}

FNavigationReply SKraterFriends::OnNavigation(const FGeometry& Geometry, const FNavigationEvent& Event)
{
	bAsking = false;
	return FNavigationReply::Stop(); // the arrows find the next button by themselves, but never leave the screen
}

FReply SKraterFriends::OnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Tab) // before the buttons, to which it means the next one
	{
		bClosing |= !Event.IsRepeat();
		return FReply::Handled();
	}
	return SKraterScreen::OnPreviewKeyDown(Geometry, Event);
}

#undef LOCTEXT_NAMESPACE
