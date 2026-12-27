#include "KraterSign.h"
#include "KraterLook.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** How high the letters are drawn, in points, and a line of them in the picture, in pixels. */
	constexpr float SignPoints = 72, LineHigh = 120;
	/** The light round the tubes: how far it reaches in pixels, and how strong each of its layers is. */
	struct FHalo { int32 Edge; float Strength; };
	constexpr FHalo Halos[] = { { 34, 0.05f }, { 25, 0.07f }, { 17, 0.10f }, { 10, 0.18f }, { 5, 0.75f } };
	/** How much brighter than white the tubes are, so that they bloom. */
	constexpr float Bright = 3.2f;
	constexpr float LampStrength = 1.6f;
}

UKraterSign::UKraterSign()
{
	SetDrawAtDesiredSize(true);
	SetBlendMode(EWidgetBlendMode::Transparent);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCastShadow(false);
	SetRedrawTime(0.5f); // the letters hardly ever change
}

UKraterSign* UKraterSign::Hang(USceneComponent* On, const TAttribute<FText>& Text, const FColor& Colour, const FVector& Place, double Yaw, double Tall, bool bLights)
{
	UKraterSign* Sign = NewObject<UKraterSign>(On->GetOwner());
	Sign->SetupAttachment(On);
	const FLinearColor Ink = FLinearColor::FromSRGBColor(Colour);
	const TSharedRef<SOverlay> Layers = SNew(SOverlay);
	const auto Add = [&](int32 Edge, const FLinearColor& Paint)
	{
		FSlateFontInfo Letters = FKraterLook::Neon(SignPoints);
		Letters.OutlineSettings = FFontOutlineSettings(Edge, Paint);
		Layers->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Text(Text).Font(Letters).ColorAndOpacity(Paint)];
	};
	for (const FHalo& Halo : Halos)
	{
		Add(Halo.Edge, Ink.CopyWithNewOpacity(Halo.Strength));
	}
	Add(0, FMath::Lerp(Ink, FLinearColor::White, 0.72f)); // the gas in the middle of a tube is nearly white
	Sign->SetSlateWidget(Layers);
	Sign->SetRelativeLocationAndRotation(Place, FRotator(0, Yaw, 0));
	Sign->SetRelativeScale3D(FVector(Tall / LineHigh));
	Sign->Seed = GetTypeHash(On->GetOwner()->GetFName());
	Sign->RegisterComponent();
	if (bLights)
	{
		Sign->Lamp = NewObject<UPointLightComponent>(On->GetOwner());
		Sign->Lamp->SetupAttachment(On);
		Sign->Lamp->SetRelativeLocation(Place + FRotator(0, Yaw, 0).RotateVector(FVector(35, 0, -10)));
		Sign->Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Sign->Lamp->SetIntensity(LampStrength);
		Sign->Lamp->SetLightColor(Colour);
		Sign->Lamp->SetAttenuationRadius(320);
		Sign->Lamp->SetCastShadows(false);
		Sign->Lamp->MaxDrawDistance = 4000;
		Sign->Lamp->MaxDistanceFadeRange = 800;
		Sign->Lamp->RegisterComponent();
	}
	return Sign;
}

float UKraterSign::GetShine(double Seconds, int32 Seed)
{
	constexpr double Every = 19, Long = 0.7;
	const double Since = FMath::Fmod(Seconds + (Seed & 1023) * 0.37, Every);
	return Since < Long && FMath::Frac(Since * 7.3 + 0.4 * FMath::Sin(Since * 31)) < 0.45 ? 0.35f : 1.f;
}

void UKraterSign::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const float Shine = GetShine(GetWorld()->GetTimeSeconds(), Seed);
	if (Shine != Shown)
	{
		Shown = Shine;
		SetTintColorAndOpacity(FLinearColor(Bright * Shine, Bright * Shine, Bright * Shine));
		if (Lamp)
		{
			Lamp->SetIntensity(LampStrength * Shine);
		}
	}
}
