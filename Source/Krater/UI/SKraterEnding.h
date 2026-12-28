#pragma once

#include "KraterEnding.h"
#include "Widgets/SLeafWidget.h"

/** Draws the end of the story over the game: the word alone, and then its card. It takes neither the mouse nor the keys. */
class SKraterEnding : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SKraterEnding) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args) {}
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

	FKraterEnding Now;
};
