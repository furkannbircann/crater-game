#include "KraterTuning.h"
#include "Misc/Crc.h"

uint32 UKraterTuning::Sum() const
{
	FString All;
	for (TFieldIterator<FProperty> Field(GetClass()); Field; ++Field)
	{
		if (Field->HasAnyPropertyFlags(CPF_Config))
		{
			All += Field->GetName() + TEXT("=");
			for (int32 N = 0; N < Field->ArrayDim; N++)
			{
				Field->ExportTextItem_InContainer(All, this, nullptr, nullptr, PPF_None, nullptr);
			}
			All += TEXT("\n");
		}
	}
	return FCrc::StrCrc32(*All);
}
