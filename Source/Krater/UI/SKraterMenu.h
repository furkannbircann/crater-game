#pragma once

#include "SKraterScreen.h"
#include "KraterDigger.h"
#include "KraterOptions.h"

struct FKraterPen;

/**
 * The start menu, and the one that Escape opens. Behind both is the same page of settings. It draws itself, and the arrow keys, W and S, the mouse or a gamepad move through it.
 * Implements docs/superpowers/specs/2026-12-27-interface-design.md, "Menü".
 */
class SKraterMenu : public SKraterScreen
{
public:
	SLATE_BEGIN_ARGS(SKraterMenu) {}
	SLATE_END_ARGS()

	/** InPlace is EKraterShop::Front or EKraterShop::Menu. */
	void Construct(const FArguments& Args, AKraterDigger* InDigger, EKraterShop InPlace);

	virtual void Open() override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event) override { return OnMouseButtonDown(Geometry, Event); }
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;

	/** How the robot in front turns its head to look at a place on the screen: degrees to the right, and down. */
	static FVector2D HeadFor(const FVector2f& At);

private:
	/** All that can be chosen, from the top of each page down. */
	enum class ELine : uint8 { Go, Settings, Quit, Volume, Look, View, Gauges, Screen, Resolution, Quality, Sync, Anew, Back, Solo, Host, Return, Leave, Paint, Ready, Launch, Invite2, Invite3, Invite4 };
	enum class EPage : uint8 { Main, Modes, Lobby, Exit };
	EPage Page = EPage::Main;
	FVector2f LobbyCursor = FVector2f(960,540);
	TOptional<uint8> PreviewPaint;
	bool bJoiningDig = false;
	enum class ELaunch : uint8 { Idle, ChooseDig, ConfirmNew, Travelling, Failed };
	ELaunch LaunchStep = ELaunch::Idle;
	void PaintLobby(FKraterPen& Pen) const;
	void GoBack();
	/** Where a slider goes from and to, and how far one press of a key moves it. */
	struct FRange { float Low, High, Step; };

	TArray<ELine> GetLines() const;
	/** The room that a line has, in units of the screen. */
	static FBox2f GetRoom(ELine Line);
	TOptional<ELine> FindLine(const FVector2f& Place) const;
	/** The words among which a line lets the player choose. Empty for all others. */
	static TConstArrayView<const TCHAR*> GetWords(ELine Line);
	static FBox2f GetWordRoom(ELine Line, int32 Word);
	static int32 GetWord(ELine Line);
	static void SetWord(ELine Line, int32 Word);

	static bool IsSlider(ELine Line) { return Line >= ELine::Volume && Line <= ELine::Gauges; }
	static FRange GetRange(ELine Line);
	static float& ValueOf(FKraterOptions& Options, ELine Line);
	void SetValue(ELine Line, float Value) const;
	void Drag(float X) const;

	void Choose(ELine Line);
	/** Moves the chosen slider or word one step to a side. */
	void Shift(int32 Way);
	void Press();
	void Turn(bool bToSettings);
	/** What the player goes on with. */
	FString Describe() const;
	bool IsGuest() const;

	/** What is behind both pages: the painted camp, or the game that waits. */
	/** Where the menu lies on the screen: on one less wide than 16:9 the start menu is smaller and stands on its lower edge, so that all three robots are seen. */
	FGeometry Stage(const FGeometry& Geometry) const;
	void PaintBack(FKraterPen& Pen, const FVector2f& Size) const;
	/** One digs, one thinks, and the one in front turns its head to what the player points at. */
	void PaintRobots(FKraterPen& Pen) const;
	void PaintList(FKraterPen& Pen) const;
	void PaintSettings(FKraterPen& Pen) const;

	EKraterShop Place = EKraterShop::Menu;
	ELine Chosen = ELine::Go;
	/** What the robot in front looks at: the mouse, or the line that the keys chose. */
	FVector2f Watched = FVector2f(616, 583);
	/** When it was chosen, in Slate's seconds. */
	double ChosenAt = 0;
	bool bSettings = false;
	/** A key or button went down on the chosen line, which does what it says as that comes up: so the game does not see the same press. */
	bool bPressing = false;
	bool bDragging = false;
	/** Whether the line that ends this dig waits for a second press. */
	bool bAsking = false;
};
