#include "SKraterEnding.h"
#include "KraterLook.h"

int32 SKraterEnding::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const
{
	const TOptional<float> Shown = Now.GetShown();
	if (!Shown)
	{
		return Layer;
	}
	const float Strength = Now.GetStrength();
	const auto Ink = [Strength](const TCHAR* Hex, float Share = 1) { return FKraterLook::Ink(Hex).CopyWithNewOpacity(Strength * Share); };
	const auto Come = [&](float From) { return FMath::SmoothStep(0.f, 0.6f, *Shown - From); }; // the lines come one after the other
	const FVector2f Size(Geometry.GetLocalSize());
	const float Row = 44, Middle = Size.X / 2, Top = Size.Y * 0.2f, Rows = Top + 150, Said = Rows + Row * Now.Lines.Num() + 14;
	const float Each = (FKraterEnding::Whole - FKraterEnding::Alone) / (Now.Lines.Num() + 1);

	const FSlateFontInfo About = FKraterLook::Letters(EKraterLetters::Regular, 27), Says = FKraterLook::Letters(EKraterLetters::Bold, 27);
	float Half = 270;
	for (const auto& [What, Number] : Now.Lines) // the names of a crew can be long
	{
		Half = FMath::Max(Half, (FKraterPen::Measure(What, About) + FKraterPen::Measure(Number, Says) + 130) / 2);
	}
	FKraterPen Pen{ Out, Geometry, Layer };
	Pen.Box(Middle - Half, Top - 34, Half * 2, Said + 122 - Top, Ink(FKraterLook::Board, 0.84f * Come(FKraterEnding::Alone)), FVector4(18, 18, 18, 18));
	Pen.Write(TEXT("Son."), Middle, Top, FKraterLook::Letters(EKraterLetters::Heavy, 92, FKraterLook::Rim), Ink(FKraterLook::Cream), 0.5f);
	for (int32 N = 0; N < Now.Lines.Num(); N++)
	{
		const float Here = Come(FKraterEnding::Alone + Each * (N + 0.5f)), Y = Rows + Row * N;
		Pen.Write(Now.Lines[N].Key, Middle - Half + 40, Y, About, Ink(FKraterLook::Faint, Here));
		Pen.Write(Now.Lines[N].Value, Middle + Half - 40, Y, Says, Ink(FKraterLook::Cream, Here), 1);
	}
	Pen.Write(TEXT("Kazı sürüyor."), Middle, Said, FKraterLook::Letters(EKraterLetters::Bold, 30), Ink(FKraterLook::Orange, Come(FKraterEnding::Whole - Each * 0.5f)), 0.5f);
	Pen.Write(TEXT("Enter: kapat"), Middle, Said + 46, FKraterLook::Letters(EKraterLetters::Regular, 20), Ink(FKraterLook::Faint, Come(FKraterEnding::Whole)), 0.5f);
	return Pen.Layer;
}
