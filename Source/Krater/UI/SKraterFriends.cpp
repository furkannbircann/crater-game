#include "SKraterFriends.h"
#include "KraterDigger.h"
#include "KraterGameState.h"
#include "KraterLook.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerState.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "KraterFriends"

void SKraterFriends::Construct(const FArguments& Args, AKraterDigger* InDigger, UKraterParty* InParty)
{
	Digger = InDigger;
	Party = InParty;
	SetVisibility(EVisibility::Collapsed);
	const auto IsTold = [this] { return Digger.IsValid() && !Digger->GetNotice().IsEmpty(); };
	ChildSlot
	[
		SNew(SBorder) // darkens the game behind it, and keeps the mouse from it
		.BorderImage(White())
		.BorderBackgroundColor(FLinearColor(0, 0, 0, 0.55f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(900).HeightOverride(780)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SImage).Image(FKraterLook::Drawing(TEXT("Panel")))
				]
				+ SOverlay::Slot().VAlign(VAlign_Top).Padding(116, 46, 116, 0) // between the bolts
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(LOCTEXT("Title", "Arkadaşlar")).Font(FKraterLook::Letters(EKraterLetters::Heavy, 44)).ColorAndOpacity(Cream())
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)
					[
						SNew(SImage).Image(FKraterLook::Drawing(TEXT("Coins")))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this] { return FText::Format(LOCTEXT("Money", "{0} para"), Amount(Crew() ? Crew()->Purse() : 0)); })
						.Font(FKraterLook::Letters(EKraterLetters::Heavy, 32))
						.ColorAndOpacity(Colour(Gold))
					]
				]
				+ SOverlay::Slot().Padding(60, 110, 60, 104)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBox).HeightOverride(17)[SNew(SImage).Image(FKraterLook::Drawing(TEXT("ShopLine")))]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(8, 8, 8, 10)
					[
						SNew(STextBlock).Text(this, &SKraterFriends::Describe).Font(FKraterLook::Letters(EKraterLetters::Bold, 23)).AutoWrapText(true).ColorAndOpacity(Colour(Gold))
					]
					+ SVerticalBox::Slot().FillHeight(1)[SAssignNew(Rows, SScrollBox)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)[MakeEnd()]
				]
				+ SOverlay::Slot().VAlign(VAlign_Bottom).Padding(116, 0, 116, 56)
				[
					Fitted(SNew(STextBlock)
						.Text_Lambda([this, IsTold, Keys = LOCTEXT("Keys", "Tık ya da yön tuşları: seç    ·    Tık ya da Enter: davet et    ·    Tab: kapat")] { return IsTold() ? FText::FromString(Digger->GetNotice()) : Keys; })
						.Font(FKraterLook::Letters(EKraterLetters::Bold, 20))
						.ColorAndOpacity_Lambda([IsTold] { return IsTold() ? FSlateColor(Colour(Gold)) : Cream(); }))
				]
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

bool SKraterFriends::IsPicked(const TWeakPtr<SWidget>& Button) const
{
	const TSharedPtr<SWidget> On = Button.Pin();
	if (!On || On->IsHovered() || !On->HasKeyboardFocus())
	{
		return On && On->IsHovered();
	}
	for (const TPair<FString, TSharedPtr<SWidget>>& One : Buttons)
	{
		if (One.Value->IsHovered())
		{
			return false;
		}
	}
	return !End->IsHovered();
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
		if (CountPlayers() >= Digger->GetWorld()->GetAuthGameMode()->GameSession->MaxPlayers)
		{
			return LOCTEXT("Full", "Ekip dolu. Bir oyuncu ayrıldığında davet gönderebilirsin.");
		}
		return FText::Format(LOCTEXT("Opened", "Yalnızca davetliler katılabilir • {0} / {1} kişi."), CountPlayers(), Digger->GetWorld()->GetAuthGameMode()->GameSession->MaxPlayers);
	}
	return !Shown ? LOCTEXT("Asking", "Arkadaşların soruluyor") : Shown->IsEmpty() ? LOCTEXT("Nobody", "Çevrimiçi arkadaşın yok.") : LOCTEXT("Closed", "İlk davetle oda açılır. Yalnızca davet ettiğin arkadaşların katılabilir.");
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
			Rows->AddSlot().Padding(0, 0, 12, 0)[MakeRow(Friend)];
		}
	}
}

TSharedRef<SWidget> SKraterFriends::MakeRow(const FKraterPal& Friend)
{
	TSharedRef<SButton> Button = SNew(SPlainButton)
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
	const auto IsOn = [this, Self = TWeakPtr<SWidget>(Button)] { return IsPicked(Self); };
	const auto Ink = [IsOn](float Alpha) { return IsOn() ? Engraved() : Cream(Alpha); };
	Button->SetContent(
		SNew(SBox).HeightOverride(76)
		[
			SNew(SOverlay)
			+ SOverlay::Slot().Padding(-5, -6, -5, -8) // the shadow of the plate lies outside
			[
				SNew(SImage).Image(FKraterLook::Drawing(TEXT("RowLong"))).Visibility_Lambda([IsOn] { return IsOn() ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
			]
			+ SOverlay::Slot().VAlign(VAlign_Bottom).Padding(12, 0, 8, 0)
			[
				SNew(SBox).HeightOverride(1)[SNew(SImage).Image(White()).ColorAndOpacity_Lambda([IsOn] { return Cream(IsOn() ? 0 : 0.35f); })]
			]
			+ SOverlay::Slot()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(28, 0, 12, 0)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(Friend.Name)).Font(FKraterLook::Letters(EKraterLetters::Heavy, 27)).ColorAndOpacity_Lambda([Ink] { return Ink(1); }).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(Friend.bPlays ? LOCTEXT("Plays", "Crater oynuyor") : LOCTEXT("Online", "çevrimiçi")).Font(FKraterLook::Letters(EKraterLetters::Bold, 19)).ColorAndOpacity_Lambda([Ink] { return Ink(0.8f); })
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 30, 0)
				[
					SNew(SBox).WidthOverride(164).HeightOverride(54)
					[
						SNew(SOverlay)
						+ SOverlay::Slot()
						[
							SNew(SImage).Image(FKraterLook::Drawing(TEXT("ShopChalk"))).ColorAndOpacity_Lambda([Ink] { return Ink(1); }).Visibility_Lambda([IsOffered] { return IsOffered() ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
						]
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text_Lambda([this, Friend] { return IsHere(Friend) ? LOCTEXT("Here", "kazında") : Party->HasInvited(Friend) ? LOCTEXT("Invited", "davet gitti") : LOCTEXT("Invite", "davet et"); })
							.Font(FKraterLook::Letters(EKraterLetters::Heavy, 22))
							.ColorAndOpacity_Lambda([Ink, IsOffered] { return Ink(IsOffered() ? 1 : 0.7f); })
						]
					]
				]
			]
		]);
	return Button;
}

TSharedRef<SWidget> SKraterFriends::MakeEnd()
{
	TSharedRef<SButton> Button = SNew(SPlainButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
		.ContentPadding(FMargin(0))
		.Visibility_Lambda([this] { return Party.IsValid() && (IsGuest() || Party->IsOpen()) ? EVisibility::Visible : EVisibility::Hidden; })
		.OnClicked_Lambda([this]
		{
			PressEnd();
			return FReply::Handled();
		});
	End = Button;
	const auto IsOn = [this, Self = TWeakPtr<SWidget>(Button)] { return IsPicked(Self); };
	Button->SetContent(
		SNew(SBox).HeightOverride(76)
		[
			SNew(SOverlay)
			+ SOverlay::Slot().Padding(-5, -6, -5, -8)
			[
				SNew(SImage).Image(FKraterLook::Drawing(TEXT("RowLong"))).Visibility_Lambda([IsOn] { return IsOn() ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
			]
			+ SOverlay::Slot()
			[
				SNew(SImage).Image(FKraterLook::Drawing(TEXT("ChalkLong"))).ColorAndOpacity_Lambda([IsOn] { return Cream(IsOn() ? 0 : 1); })
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(40, 0, 40, 0)
			[
				Fitted(SNew(STextBlock)
					.Text_Lambda([this] { return bAsking ? LOCTEXT("Sure", "Arkadaşların kendi kazılarına döner. Emin misin? Bir daha bas") : IsGuest() ? LOCTEXT("Home", "Kendi kazına dön") : LOCTEXT("Close", "Kazıyı kapat"); })
					.Font(FKraterLook::Letters(EKraterLetters::Heavy, 24))
					.ColorAndOpacity_Lambda([this, IsOn] { return IsOn() ? Engraved() : bAsking ? FSlateColor(Colour(Gold)) : Cream(); }))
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
