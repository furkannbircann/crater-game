#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Layout/Geometry.h"
#include "Styling/SlateBrush.h"

class FSlateStyleSet;
class FSlateWindowElementList;

/** How thick the letters are. */
enum class EKraterLetters : uint8 { Regular, Bold, Heavy };

/**
 * The letters, inks and drawings that the whole interface shares. Slate knows them under the name Krater.
 * Implements docs/superpowers/specs/2026-12-27-interface-design.md, "Yazı tipi".
 */
struct FKraterLook
{
	/** What the module registers. */
	static TSharedRef<FSlateStyleSet> Make();

	/** Letters this many units high, on a view of 1080 units, with a dark edge this thick: over the game they are read on ground of any colour. */
	static FSlateFontInfo Letters(EKraterLetters Weight, float Size, int32 Edge = 0);
	/** Letters bent out of glass tube, for signs in the world, this many points high. */
	static FSlateFontInfo Neon(float Points);
	/** One of the drawings in Content/Krater/Interface. */
	static const FSlateBrush* Drawing(FName Name);
	static FLinearColor Ink(const TCHAR* Hex) { return FLinearColor::FromSRGBColor(FColor::FromHex(Hex)); }

	static constexpr const TCHAR* Cream = TEXT("fff3dc"), * Dark = TEXT("241009"), * Orange = TEXT("ff9a2e"), * Warn = TEXT("ffb95e"), * Board = TEXT("2a1710"), * Faint = TEXT("cfb49a"), * Shade = TEXT("b98d5a");
	/** The edge round letters that stand over the game. */
	static constexpr int32 Rim = 3;
};

/** A key of the keyboard, or a button, and what it does here. Without a key the line is only told. */
struct FKraterKeyLine
{
	FString Key;
	FString Line;
};

/** Draws into a widget, each thing over the one before it. Places are in the widget's own units, from its upper left corner. */
struct FKraterPen
{
	FSlateWindowElementList& Out;
	const FGeometry& Area;
	int32 Layer;

	/** Puts letters with the top of their line here, or their middle or their end when Along is 0.5 or 1. Says how wide they are. */
	float Write(const FString& Text, float X, float Y, const FSlateFontInfo& Letters, const FLinearColor& Ink, float Along = 0);
	void Line(TArray<FVector2f> Points, const FLinearColor& Ink, float Thick);
	/** A box with round corners: upper left, upper right, lower right, lower left. */
	void Box(float X, float Y, float Wide, float Tall, const FLinearColor& Ink, const FVector4& Round = FVector4(0, 0, 0, 0));
	void Draw(const FSlateBrush* Brush, float X, float Y, float Wide, float Tall, const FLinearColor& Ink = FLinearColor::White);
	/** Fills the shape between an upper and a lower line, both from left to right with as many points, with a picture that lies over this place, or with one ink. */
	void Fill(TConstArrayView<FVector2f> Upper, TConstArrayView<FVector2f> Lower, const FLinearColor& Ink, const FSlateBrush* Picture = nullptr, const FBox2f& Over = FBox2f(FVector2f(0), FVector2f(1)));
	/** A plate that is this wide by nature. When it has to be wider or narrower only its middle gives way, between its ends of these widths. */
	void Plate(const FSlateBrush* Brush, float X, float Y, float Wide, float Tall, float Nature, float Left, float Right);
	/** The uppermost line of a picture, over all of this room. */
	void Top(const FSlateBrush* Brush, const FBox2f& Room);
	/** A picture that the game takes of itself all the time. */
	void Live(const FSlateBrush* Brush, const FBox2f& Room);
	/** Lets an ink fade out from the left side of a place to its right side. */
	void Fade(float X, float Y, float Wide, float Tall, const FLinearColor& Ink);
	/** The mark that points at a place: with its tip there, to the left or to the right. */
	void Tip(float X, float Y, float Long, float Tall, const FLinearColor& Ink, bool bToTheRight, float Edge = 4);
	/** The cap of a key. Says how wide it is, or how wide it would be. */
	float Cap(const FString& Key, float X, float Y, bool bDraws = true);
	/** Keys and what they do in one line, with the tops of the caps here. Along is as in Write. Says how wide they are. */
	float Keys(TConstArrayView<FKraterKeyLine> Lines, float X, float Y, float Size, EKraterLetters Weight, float Along, const TCHAR* Ink = FKraterLook::Cream);
	static float Measure(const FString& Text, const FSlateFontInfo& Letters);
};
