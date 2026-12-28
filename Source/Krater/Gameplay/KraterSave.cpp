#include "KraterSave.h"
#include "KraterField.h"
#include "KraterGear.h"
#include "KraterStock.h"
#include "KraterUpgrades.h"
#include "Compression/OodleDataCompressionUtil.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "Serialization/StructuredArchive.h"

// A save keeps these by their place in the list. A new one goes to the end, or every save there is would open with the wrong things.
static_assert(EKraterUpgrade::Tool == 0 && EKraterUpgrade::Bag == 1 && EKraterUpgrade::Jet == 2 && EKraterUpgrade::Furnace == 3 && EKraterUpgrade::Hoist == 4
	&& EKraterUpgrade::Belt == 5 && EKraterUpgrade::Shaker == 6 && EKraterUpgrade::Bore == 7 && EKraterUpgrade::Mole == 8 && EKraterUpgrade::Tank == 9 && EKraterUpgrade::Scanner == 10
	&& EKraterUpgrade::Pump == 11 && EKraterUpgrade::Charger == 12 && EKraterUpgrade::Gate == 13 && EKraterUpgrade::Nest == 14
	&& EKraterUpgrade::Catcher == 15 && EKraterUpgrade::Laser == 16 && EKraterUpgrade::Bridge == 17);
static_assert(EKraterMachine::Hoist == 0 && EKraterMachine::Belt == 1 && EKraterMachine::Shaker == 2 && EKraterMachine::Bore == 3 && EKraterMachine::Mole == 4 && EKraterMachine::Gate == 5 && EKraterMachine::Nest == 6
	&& EKraterMachine::Catcher == 7 && EKraterMachine::Laser == 8 && EKraterMachine::Bridge == 9);
static_assert(EKraterGear::Lamp == 0 && EKraterGear::Mirror == 1);
static_assert(EKraterLayer::Dust == 0 && EKraterLayer::Clay == 1 && EKraterLayer::BlueRock == 2 && EKraterLayer::Basalt == 3 && EKraterLayer::MeteorIron == 4 && EKraterLayer::VoidGlass == 5);
static_assert(EKraterCrystal::Turquoise == 0 && EKraterCrystal::Gold == 1 && EKraterCrystal::StarGlass == 2 && EKraterCrystal::Iridium == 3 && EKraterCrystal::Nebula == 4);

namespace
{
	/** What a save begins with. */
	constexpr uint32 SaveSign = 0x5254524B; // KRTR
	/** Goes up with everything new that is kept, so that an older game, which would lose it, leaves the file alone. */
	constexpr int32 Newest = 17;

	/** A field's name with its kind: what was once a number is not read into a list. */
	FString NameOf(const FProperty& Field)
	{
		return Field.GetName() + TEXT(" ") + Field.GetClass()->GetName();
	}

	/** Writes or reads the value of a field. Inside of it, too, only what is marked, and that by its name. */
	void PassField(FArchive& Bytes, const FProperty& Field, void* Value)
	{
		FObjectAndNameAsStringProxyArchive Ar(Bytes, false);
		Ar.ArIsSaveGame = true;
		for (int32 N = 0; N < Field.ArrayDim; N++)
		{
			Field.SerializeItem(FStructuredArchiveFromArchive(Ar).GetSlot(), static_cast<uint8*>(Value) + N * Field.GetElementSize());
		}
	}
}

FKraterCopy::FKraterCopy(const UObject& Object) : Class(Object.GetClass()->GetPathName())
{
	for (TFieldIterator<FProperty> Field(Object.GetClass()); Field; ++Field)
	{
		if (Field->HasAnyPropertyFlags(CPF_SaveGame))
		{
			Fields.Emplace(*Field, FDefaultConstructedPropertyElement(*Field));
			Field->CopyCompleteValue(Fields.Last().Value.GetObjAddress(), Field->ContainerPtrToValuePtr<void>(&Object));
		}
	}
}

FKraterRecord FKraterCopy::Write() const
{
	FKraterRecord Record = { Class };
	for (const auto& [Field, Value] : Fields)
	{
		FMemoryWriter Bytes(Record.Fields.Add(NameOf(*Field)));
		PassField(Bytes, *Field, Value.GetObjAddress());
	}
	return Record;
}

void FKraterSave::Give(const FKraterRecord& Record, UObject& Object) const
{
	for (TFieldIterator<FProperty> Field(Object.GetClass()); Field; ++Field)
	{
		if (const TArray<uint8>* Kept = Field->HasAnyPropertyFlags(CPF_SaveGame) ? Record.Fields.Find(NameOf(**Field)) : nullptr)
		{
			FMemoryReader Bytes(*Kept);
			Bytes.SetUEVer(Engine);
			Bytes.SetCustomVersions(Parts);
			PassField(Bytes, **Field, Field->ContainerPtrToValuePtr<void>(&Object));
		}
	}
}

void FKraterSave::Pass(FArchive& Ar, int32 Version)
{
	Ar << Engine;
	Parts.Serialize(Ar);
	Ar << Ground << Records;
	if (Version >= 14)
	{
		Ar << Moon;
	}
}

bool FKraterSave::Write(const FString& File)
{
	TArray<uint8> Body, Squeezed, Bytes, Written;
	FMemoryWriter In(Body);
	Pass(In, Newest);
	FOodleCompressedArray::CompressTArray(Squeezed, Body, FOodleDataCompression::ECompressor::Kraken, FOodleDataCompression::ECompressionLevel::Fast);
	FMemoryWriter Out(Bytes);
	uint32 Head = SaveSign, Check = FCrc::MemCrc32(Squeezed.GetData(), Squeezed.Num());
	int32 Version = Newest;
	Out << Head << Version << Check;
	Bytes.Append(Squeezed);

	const FString New = FPaths::ChangeExtension(File, TEXT("new.sav")), Before = FPaths::ChangeExtension(File, TEXT("before.sav"));
	IPlatformFile& Disk = FPlatformFileManager::Get().GetPlatformFile();
	Disk.CreateDirectoryTree(*FPaths::GetPath(File));
	TUniquePtr<IFileHandle> Handle(Disk.OpenWrite(*New));
	if (!Handle || !Handle->Write(Bytes.GetData(), Bytes.Num()) || !Handle->Flush(true)) // or a power cut could leave the new name on an empty file
	{
		return false;
	}
	Handle.Reset();
	IFileManager& Files = IFileManager::Get();
	return FFileHelper::LoadFileToArray(Written, *New) && Written == Bytes && (!Files.FileExists(*File) || Files.Move(*Before, *File)) && Files.Move(*File, *New);
}

bool FKraterSave::Read(TArray<uint8> Bytes)
{
	uint32 Head = 0, Check = 0;
	int32 Version = 0;
	FMemoryReader Start(Bytes);
	Start << Head << Version << Check;
	if (Start.IsError() || Head != SaveSign || Version > Newest)
	{
		return false;
	}
	Bytes.RemoveAt(0, Start.Tell());
	TArray<uint8> Body;
	if (Check != FCrc::MemCrc32(Bytes.GetData(), Bytes.Num()) || !FOodleCompressedArray::DecompressToTArray(Body, Bytes))
	{
		return false;
	}
	FMemoryReader In(Body);
	Pass(In, Version);
	return !In.IsError();
}

EKraterOpening FKraterSave::Open(const FString& File, TFunctionRef<bool()> Fits)
{
	IFileManager& Files = IFileManager::Get();
	EKraterOpening Opening = EKraterOpening::None;
	for (const FString& Name : { File, FPaths::ChangeExtension(File, TEXT("before.sav")) })
	{
		if (!Files.FileExists(*Name))
		{
			continue;
		}
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *Name, FILEREAD_Silent))
		{
			return EKraterOpening::Stuck;
		}
		if (Read(MoveTemp(Bytes)) && Fits())
		{
			return Opening == EKraterOpening::None ? EKraterOpening::Last : EKraterOpening::Before;
		}
		*this = FKraterSave();
		Opening = EKraterOpening::Failed;
		if (!Files.Move(*FString::Printf(TEXT("%s.%s.broken"), *Name, *FDateTime::Now().ToString()), *Name))
		{
			return EKraterOpening::Stuck;
		}
	}
	return Opening;
}
