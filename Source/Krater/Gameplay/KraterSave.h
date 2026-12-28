#pragma once

#include "CoreMinimal.h"
#include "Serialization/CustomVersion.h"
#include "UObject/ObjectVersion.h"
#include "UObject/UnrealType.h"

/** One object as it is kept: the path of its class, and its fields that are marked SaveGame, each by its name. */
struct FKraterRecord
{
	FString Class;
	TMap<FString, TArray<uint8>> Fields;

	friend FArchive& operator<<(FArchive& Ar, FKraterRecord& Record) { return Ar << Record.Class << Record.Fields; }
};

/** The marked fields of an object at one moment. Copying them takes next to no time, so the game can go on while they are written in the background. */
class FKraterCopy
{
public:
	explicit FKraterCopy(const UObject& Object);
	FKraterRecord Write() const;

private:
	FString Class;
	TArray<TPair<const FProperty*, FDefaultConstructedPropertyElement>> Fields;
};

/** What came of opening a save. */
enum class EKraterOpening : uint8
{
	/** There is none: this dig is new. */
	None,
	Last,
	/** The last one could not be opened, but the one before it. */
	Before,
	/** None of them could. This dig is new, and they are put aside. */
	Failed,
	/** A file is there that can be neither read nor put aside. Whoever writes now would lose it. */
	Stuck
};

/**
 * A dig in a file. The file before it stays beside it, and a file that cannot be opened is put aside and never deleted.
 * Implements design/game-brief.md, Features: "Otomatik kayıt; çekirdekten sonra da oynanır".
 */
struct FKraterSave
{
	/** What FKraterField::Pack gave. */
	TArray<uint8> Ground;
	/** The same for the moon, or nothing while that has no ground. */
	TArray<uint8> Moon;
	/** Everything else, in any order. */
	TArray<FKraterRecord> Records;

	/** Writes it beside the file that is there, and changes the two only when all of it is on the disk. False when that did not work. Can run in the background. */
	bool Write(const FString& File);

	/** Opens the last file, or else the one before it. Fits says whether the ground that was read can be used. */
	EKraterOpening Open(const FString& File, TFunctionRef<bool()> Fits);

	/** Gives an object what a record holds for it. What it does not hold stays as it is. */
	void Give(const FKraterRecord& Record, UObject& Object) const;

private:
	/** False when these bytes are no whole save, or one of a newer game. */
	bool Read(TArray<uint8> Bytes);
	void Pass(FArchive& Ar, int32 Version);

	/** The engine that wrote it, for a later one to know how to read it. */
	FPackageFileVersion Engine = GPackageFileUEVersion;
	FCustomVersionContainer Parts = FCurrentCustomVersions::GetAll();
};
