#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "KraterTuning.generated.h"

/**
 * Every tuning value of the dig, in metres, seconds and m/s.
 * Change them under Project Settings > Game > Krater; changes are saved to Config/DefaultGame.ini.
 * The starting values are the ones played in prototypes/krater/config.js.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Krater"))
class UKraterTuning : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The tool the player starts with; 1 is the small shovel, 10 the last tool. */
	UPROPERTY(Config, EditAnywhere, Category = "Tool", meta = (ClampMin = 1, ClampMax = 10))
	int32 ToolLevel = 1;

	/** Bite radius at level 1, and what each level adds. */
	UPROPERTY(Config, EditAnywhere, Category = "Tool", meta = (ClampMin = 0.4, ClampMax = 2))
	float ToolRadius = 0.72f;

	UPROPERTY(Config, EditAnywhere, Category = "Tool", meta = (ClampMin = 0, ClampMax = 0.4))
	float ToolRadiusStep = 0.05f;

	/** Seconds per bite, one entry for each tool level. */
	UPROPERTY(Config, EditAnywhere, Category = "Tool")
	TArray<float> ToolTime = { 0.46f, 0.405f, 0.26f, 0.242f, 0.225f, 0.209f, 0.194f, 0.181f, 0.168f, 0.156f };

	/** Hardest layer each tool level breaks: 0 dust, 1 clay, 2 blue rock, 3 basalt, 4 meteor iron, 5 void glass. */
	UPROPERTY(Config, EditAnywhere, Category = "Tool")
	TArray<int32> ToolMaxLayer = { 1, 1, 2, 2, 3, 3, 4, 4, 5, 5 };

	/** How far away the ground can be dug. */
	UPROPERTY(Config, EditAnywhere, Category = "Tool", meta = (ClampMin = 2, ClampMax = 8))
	float Reach = 4.4f;

	/** How far into the ground a bite sits, as a share of its radius. */
	UPROPERTY(Config, EditAnywhere, Category = "Tool", meta = (ClampMin = 0, ClampMax = 1))
	float BiteSink = 0.3f;

	/** Share of the bite radius kept in each layer, dust first. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground")
	TArray<float> LayerHardness = { 1.f, 0.92f, 0.8f, 0.72f, 0.66f, 0.6f };

	/** Depth where clay, blue rock, basalt, meteor iron and void glass start. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground")
	TArray<float> LayerDepth = { 6.f, 14.f, 24.f, 36.f, 48.f };

	/** How uneven a bite's edge is. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground", meta = (ClampMin = 0, ClampMax = 0.4))
	float BiteJag = 0.12f;

	/** How much of each bump around a bite is worn off. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground", meta = (ClampMin = 0, ClampMax = 1))
	float TidyWear = 0.6f;

	/** A loose piece of up to this many voxels falls whole. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground", meta = (ClampMin = 0, ClampMax = 2000))
	int32 TidyPiece = 500;

	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float Walk = 5.2f;

	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float RunFactor = 1.55f;

	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float Jump = 5.4f;

	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float Gravity = 14.f;

	/** Tallest ledge walked over without a jump. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float StepUp = 0.8f;

	/** Steepest ground that can be walked on, in degrees. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float WalkableAngle = 58.f;

	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float BodyRadius = 0.3f;

	/** Climbing speed while jump is held in the air, and how fast it is reached (m/s2). */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float JetSpeed = 3.8f;

	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float JetPush = 26.f;

	/** Degrees turned for each unit of mouse input; the engine already scales the mouse by 0.07. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float LookSpeed = 1.8f;

	/** Brightness of the head lamp; the sun is 9. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float LampBrightness = 6.f;

	virtual FName GetCategoryName() const override { return TEXT("Game"); }
};
