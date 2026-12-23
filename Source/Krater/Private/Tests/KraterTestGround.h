#pragma once

#include "KraterField.h"
#include "KraterTuning.h"
#include "Misc/AutomationTest.h"

/** Shared by the Krater tests. */
namespace KraterTest
{
	constexpr EAutomationTestFlags Kind = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Untouched ground with the project's own tuning, nothing waiting to be drawn. */
	inline FKraterField MakeGround()
	{
		FKraterField Field;
		Field.Reset(*GetDefault<UKraterTuning>());
		Field.TakeDirty();
		return Field;
	}
}
