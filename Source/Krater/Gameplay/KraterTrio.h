#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Styling/SlateBrush.h"
#include "KraterTrio.generated.h"

class USceneCaptureComponent2D;
class UStaticMeshComponent;

/** One robot in its pieces, and how each of them moves. */
struct FKraterCast
{
	struct FPiece
	{
		TObjectPtr<UStaticMeshComponent> Part;
		/** Where it is, at equal times from the start of the movement to its end, which is its start again. */
		TArray<FTransform> Keys;
	};
	TArray<FPiece> Pieces;

	/** Puts every piece where it is after this share of the movement. */
	void Move(double Share) const;
};

/**
 * The three robots of the start menu: one digs, one thinks, and the one in front turns its head. They are the game's own pieces with the light of the painted camp already on them
 * (in Blender, like the picture itself), seen by the painter's eye, so that they fit into the picture: all places are in units of the start menu's picture.
 */
UCLASS()
class AKraterTrio : public AActor
{
	GENERATED_BODY()

public:
	AKraterTrio();
	virtual void Tick(float Seconds) override;

	/** What the one in front turns its head to: degrees to the right of straight ahead, and down. It needs a moment to get there. */
	void Look(const FVector2D& Way) { Goal = Way; }
	void ShowLobby(bool bShow);
	void Seat(int32 Index, int32 Paint, FVector2D Aim);
#if !UE_BUILD_SHIPPING
	TOptional<FVector2f> TourCursor;
	double TourPitch() const;
#endif
	const FSlateBrush* GetLineup() const { return &Lineup; }
	static const FBox2f LobbyRoom;
	static constexpr float Centers[] = {498,840,1176,1532};

	/** The room on the picture of the two behind, and of the head in front. */
	static const FBox2f CrewRoom, HeadRoom;
	/** What is seen there, with the light already multiplied by how much is covered, and what is not covered as alpha. */
	const FSlateBrush* GetCrew() const { return &CrewPicture; }
	const FSlateBrush* GetHead() const { return &HeadPicture; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	FKraterCast Load(const TCHAR* Name, const TCHAR* Texture = nullptr);
	UPROPERTY()
	TObjectPtr<USceneCaptureComponent2D> LobbyEye;
	UPROPERTY(Transient)
	FSlateBrush Lineup;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;
	struct FSeat
	{
		FKraterCast Model;
		int32 Paint = -1;
		FVector2D Aim = FVector2D::ZeroVector, Angle = Aim, Velocity = Aim;
	};
	FSeat Seats[4];
	bool bLobby = false;
	/** The menu covers the whole screen, so the world behind it need not be drawn. */
	void Cover(bool bCovered) const;
	void Open(USceneCaptureComponent2D& Eye, const FBox2f& Room, TConstArrayView<const FKraterCast*> Seen, FSlateBrush& Picture);

	UPROPERTY()
	TObjectPtr<UMaterialInterface> Unlit;
	UPROPERTY()
	TObjectPtr<USceneCaptureComponent2D> CrewEye;
	UPROPERTY()
	TObjectPtr<USceneCaptureComponent2D> HeadEye;
	UPROPERTY(Transient)
	FSlateBrush CrewPicture;
	UPROPERTY(Transient)
	FSlateBrush HeadPicture;
	FKraterCast Digs, Thinks, Watches;
	FVector2D Goal = FVector2D(-20, 6), Head = Goal, Speed = FVector2D::ZeroVector;
};
