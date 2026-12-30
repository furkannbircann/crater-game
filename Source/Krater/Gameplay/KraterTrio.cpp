#include "KraterTrio.h"
#include "KraterShapes.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "ImageUtils.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// The painter's eye, the same as that of the picture's camera in Blender: how many units of the picture a metre has a metre away, where the middle and the horizon are, and how high the eye is
	constexpr double EyeLens = 2080, EyeMiddle = 960, EyeHorizon = 170, EyeHeight = 1.95;
	/** The joint of the head in front, in metres to the right, ahead and up, and which way straight ahead is: towards who sits before the screen. */
	const FVector Neck(0.69916, 2.48892, 1.65199);
	constexpr double Straight = -15.45305;
	/** How long a load of ground and a thought take, in seconds. */
	constexpr double DigTime = 2.4, ThinkTime = 7;

	/** From the modeller's metres, to the right, ahead and up, to the engine's. */
	FVector ToWorld(const FVector& Place)
	{
		return FVector(Place.Y, Place.X, Place.Z) * 100;
	}
}

const FBox2f AKraterTrio::CrewRoom(FVector2f(1095, 130), FVector2f(2000, 850)), AKraterTrio::HeadRoom(FVector2f(1270, 60), FVector2f(1810, 520));

void FKraterCast::Move(double Share) const
{
	for (const FPiece& Piece : Pieces)
	{
		const double At = FMath::Frac(Share) * Piece.Keys.Num();
		const int32 Key = FMath::Min(int32(At), Piece.Keys.Num() - 1);
		FTransform Now;
		Now.Blend(Piece.Keys[Key], Piece.Keys[(Key + 1) % Piece.Keys.Num()], At - Key);
		Piece.Part->SetRelativeTransform(Now);
	}
}

AKraterTrio::AKraterTrio()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Plain(TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
	Unlit = Plain.Object;
	LobbyEye = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("LobbyEye"));
	CrewEye = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("CrewEye"));
	HeadEye = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("HeadEye"));
	for (USceneCaptureComponent2D* Eye : { CrewEye.Get(), HeadEye.Get(), LobbyEye.Get() })
	{
		Eye->SetupAttachment(RootComponent);
		Eye->CaptureSource = SCS_SceneColorHDR;
		Eye->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
		Eye->bCaptureOnMovement = Eye->bCaptureEveryFrame = false; // Tick does it: the engine would do it only together with the world
		Eye->ShowFlags.SetLighting(false);
		Eye->ShowFlags.SetFog(false);
		Eye->ShowFlags.SetAtmosphere(false);
		Eye->ShowFlags.SetAntiAliasing(false);
	}
}

void AKraterTrio::BeginPlay()
{
	Super::BeginPlay();
	Cover(true);
	Digs = Load(TEXT("Work"));
	Thinks = Load(TEXT("Think"));
	Watches = Load(TEXT("Head"));
	Open(*CrewEye, CrewRoom, { &Digs, &Thinks }, CrewPicture);
	Open(*HeadEye, HeadRoom, { &Watches }, HeadPicture);
	Tick(0);
}

FKraterCast AKraterTrio::Load(const TCHAR* Name, const TCHAR* Texture)
{
	FKraterCast Cast;
	const FString File = FPaths::ProjectContentDir() / TEXT("Krater/Interface/Menu/Robots") / Name;
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *(File + TEXT(".bin"))))
	{
		return Cast;
	}
	UMaterialInstanceDynamic* Coat = UMaterialInstanceDynamic::Create(Unlit, this);
	Coat->SetTextureParameterValue(TEXT("SlateUI"), FImageUtils::ImportFileAsTexture2D(File + (Texture ? Texture : TEXT("")) + TEXT(".png")));
	FMemoryReader In(Bytes);
	const auto Take = [&In](auto& Into, int32 Count)
	{
		Into.SetNumUninitialized(Count);
		In.Serialize(Into.GetData(), Count * sizeof(Into[0]));
	};
	int32 Pieces = 0, Keys = 0;
	In << Pieces << Keys;
	for (int32 N = 0; N < Pieces; N++)
	{
		int32 Points = 0, Sides = 0;
		In << Points << Sides;
		TArray<float> Numbers, Ways; // for each point its place and its place on the picture; for each key a place, a turn and a size
		TArray<int32> Corners;
		Take(Numbers, Points * 5);
		Take(Corners, Sides);
		Take(Ways, Keys * 10);
		TArray<FVector> Places;
		TArray<FVector2f> Sheet;
		for (const float* At = Numbers.GetData(); Places.Num() < Points; At += 5)
		{
			Places.Add(ToWorld(FVector(At[0], At[1], At[2])));
			Sheet.Add(FVector2f(At[3], At[4]));
		}
		FKraterCast::FPiece Piece;
		Piece.Part = NewObject<UStaticMeshComponent>(this);
		Piece.Part->SetupAttachment(RootComponent);
		Piece.Part->SetStaticMesh(UKraterShapes::MakePainted(Piece.Part, Places, Sheet, Corners));
		Piece.Part->SetMaterial(0, Coat);
		Piece.Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece.Part->SetCastShadow(false);
		Piece.Part->bVisibleInSceneCaptureOnly = true;
		Piece.Part->RegisterComponent();
		for (const float* At = Ways.GetData(); Piece.Keys.Num() < Keys; At += 10)
		{
			Piece.Keys.Emplace(FQuat(-At[4], -At[3], -At[5], At[6]), ToWorld(FVector(At[0], At[1], At[2] - EyeHeight)), FVector(At[8], At[7], At[9])); // the modeller's axes turn the other way
		}
		Cast.Pieces.Add(MoveTemp(Piece));
	}
	return Cast;
}

void AKraterTrio::EndPlay(const EEndPlayReason::Type Reason)
{
	Cover(false);
	Super::EndPlay(Reason);
}

void AKraterTrio::Cover(bool bCovered) const
{
	if (UGameViewportClient* Screen = GetWorld()->GetGameViewport())
	{
		Screen->bDisableWorldRendering = bCovered;
	}
}

void AKraterTrio::Open(USceneCaptureComponent2D& Eye, const FBox2f& Room, TConstArrayView<const FKraterCast*> Seen, FSlateBrush& Picture)
{
	const FVector2D Size(Room.GetSize()), At(Room.GetCenter());
	constexpr int32 Fine = 2; // twice as many pixels as a screen of 1080 lines: that smooths the edges
	Eye.TextureTarget = UKismetRenderingLibrary::CreateRenderTarget2D(this, Size.X * Fine, Size.Y * Fine, RTF_RGBA16f, FLinearColor(0, 0, 0, 1));
	Eye.bUseCustomProjectionMatrix = true;
	Eye.CustomProjectionMatrix = FMatrix(FPlane(2 * EyeLens / Size.X, 0, 0, 0), FPlane(0, 2 * EyeLens / Size.Y, 0, 0), FPlane(2 * (EyeMiddle - At.X) / Size.X, 2 * (At.Y - EyeHorizon) / Size.Y, 0, 1), FPlane(0, 0, 10, 0));
	for (const FKraterCast* Cast : Seen)
	{
		for (const FKraterCast::FPiece& Piece : Cast->Pieces)
		{
			Eye.ShowOnlyComponents.Add(Piece.Part);
		}
	}
	Picture.SetResourceObject(Eye.TextureTarget);
	Picture.ImageSize = FVector2f(Room.GetSize());
}

const FBox2f AKraterTrio::LobbyRoom(FVector2f(330,160),FVector2f(1700,732));

void AKraterTrio::ShowLobby(bool bShow)
{
	bLobby = bShow;
	if (!bShow || LobbyEye->TextureTarget) { return; }
	Seats[0].Model = Load(TEXT("Lobby"), TEXT("0"));
	if (Seats[0].Model.Pieces.Num() != 6) { return; }
	Paints.Add(Cast<UMaterialInstanceDynamic>(Seats[0].Model.Pieces[0].Part->GetMaterial(0)));
	for (int32 I = 1; I < 4; ++I)
	{
		auto* Paint = UMaterialInstanceDynamic::Create(Unlit, this);
		const FString Path = FPaths::ProjectContentDir() / FString::Printf(TEXT("Krater/Interface/Menu/Robots/Lobby%d.png"),I);
		Paint->SetTextureParameterValue(TEXT("SlateUI"), FImageUtils::ImportFileAsTexture2D(Path));
		Paints.Add(Paint);
		Seats[I].Model = Seats[0].Model;
		for (auto& Piece : Seats[I].Model.Pieces)
		{
			auto* Part = NewObject<UStaticMeshComponent>(this);
			Part->SetupAttachment(RootComponent);
			Part->SetStaticMesh(Piece.Part->GetStaticMesh());
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Part->SetCastShadow(false);
			Part->bVisibleInSceneCaptureOnly = true;
			Part->RegisterComponent();
			Piece.Part = Part;
		}
	}
	Open(*LobbyEye,LobbyRoom,{&Seats[0].Model,&Seats[1].Model,&Seats[2].Model,&Seats[3].Model},Lineup);
	for (auto& Slot : Seats)
	{
		for (auto& Piece : Slot.Model.Pieces) { Piece.Part->SetVisibility(false); }
	}
}

void AKraterTrio::Seat(int32 Index, int32 Paint, FVector2D Aim)
{
	FSeat& Slot = Seats[Index];
	Slot.Aim = Aim;
	if (Slot.Paint == Paint || !LobbyEye->TextureTarget) { return; }
	Slot.Paint = Paint;
	for (auto& Piece : Slot.Model.Pieces)
	{
		Piece.Part->SetVisibility(Paints.IsValidIndex(Paint));
		if (Paints.IsValidIndex(Paint)) { Piece.Part->SetMaterial(0, Paints[Paint]); }
	}
}

#if !UE_BUILD_SHIPPING
double AKraterTrio::TourPitch() const
{
	if (Seats[0].Model.Pieces.Num() < 2) { return 0; }
	return (-Seats[0].Model.Pieces[1].Part->GetRelativeRotation().Vector()).Rotation().Pitch;
}
#endif

void AKraterTrio::Tick(float Seconds)
{
	Super::Tick(Seconds);
	if (bLobby && LobbyEye->TextureTarget)
	{
		// All four robots share one camera and the same pixels per metre at the platforms.
		constexpr double Scale = 245;
		for (int32 I = 0; I < 4; ++I)
		{
			FSeat& Slot = Seats[I];
			if (Slot.Paint < 0) { continue; }
			FMath::CriticallyDampedSmoothing(Slot.Angle,Slot.Velocity,Slot.Aim,FVector2D::ZeroVector,FMath::Min(Seconds,.05f),.22f);
			const FVector Base = ToWorld(FVector((Centers[I]-EyeMiddle)/Scale,EyeLens/Scale,(EyeHorizon-700)/Scale));
			const FQuat Facing(FVector::ZAxisVector,FMath::Atan2(Base.Y,Base.X));
			const double Time = GetWorld()->GetRealTimeSeconds()*(1.42+.09*I)+I*2.3;
			const auto Pivot = [&](int32 Part)
			{
				return Slot.Model.Pieces[Part].Keys[0].GetLocation()+FVector(0,0,EyeHeight*100);
			};
			const auto Pose = [&](int32 Part, FVector Location, FQuat Rotation)
			{
				Slot.Model.Pieces[Part].Part->SetRelativeLocationAndRotation(Base+Facing.RotateVector(Location),Facing*Rotation);
			};
			Pose(0,Pivot(0),FQuat::Identity);
			// The face points along local -X. Positive pitch lowers that axis.
			Pose(1,Pivot(1),FRotator(Slot.Angle.Y,-Slot.Angle.X,1.4*FMath::Sin(Time*.7)).Quaternion());
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const int32 ArmIndex = 2+Side*2;
				const double Sign = Side ? -1. : 1.;
				const double Sway = FMath::Sin(Time+Side*2);
				const bool Bent = I%2 == Side;
				const FQuat Shoulder = FQuat(FVector::YAxisVector,FMath::DegreesToRadians((Bent ? 6. : -4.)+Sway*2))
					* FQuat(FVector::XAxisVector,FMath::DegreesToRadians(Sign*((Bent ? 18. : 16.)+Sway)));
				const FQuat Elbow = Shoulder * FQuat(FVector::YAxisVector,FMath::DegreesToRadians((Bent ? 5.+I*5 : -27.)+Sway*2))
					* FQuat(FVector::ZAxisVector,FMath::DegreesToRadians(Sign*(Bent ? -34. : -12.)));
				Pose(ArmIndex,Pivot(ArmIndex),Shoulder);
				Pose(ArmIndex+1,Pivot(ArmIndex)+Shoulder.RotateVector(Pivot(ArmIndex+1)-Pivot(ArmIndex)),Elbow);
			}
		}
		LobbyEye->CaptureScene();
		return;
	}
	const double Now = GetWorld()->GetRealTimeSeconds();
	Digs.Move(Now / DigTime);
	Thinks.Move(Now / ThinkTime);
	FMath::CriticallyDampedSmoothing(Head, Speed, Goal, FVector2D::ZeroVector, FMath::Min(Seconds, 0.05f), 0.22f);
	for (const FKraterCast::FPiece& Piece : Watches.Pieces)
	{
		// Straight ahead the modeller's X is to the right: nodding is about that, which is the engine's Y
		const FQuat Turn(FVector::ZAxisVector, FMath::DegreesToRadians(-(Straight + Head.X))), Nod(FVector::YAxisVector, FMath::DegreesToRadians(-Head.Y));
		Piece.Part->SetRelativeLocationAndRotation(ToWorld(Neck - FVector(0, 0, EyeHeight)), Turn * Nod);
	}
	CrewEye->CaptureScene();
	HeadEye->CaptureScene();
}
