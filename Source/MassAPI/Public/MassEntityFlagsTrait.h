/*
* MassAPI
* Created: 2026
* Author: Leroy Works, All Rights Reserved.
*/

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTraitBase.h"
#include "MassEntityTemplateRegistry.h" // FMassEntityTemplateBuildContext (forward-declared in the trait base)
#include "MassAPIEnums.h"
#include "MassAPIStructs.h"
#include "MassEntityFlagsTrait.generated.h"

/**
 * Official-workflow wrapper for FEntityFlagFragment.
 * UMassEntityConfigAsset lists TRAITS only — raw fragments cannot be attached there.
 * This trait appends FEntityFlagFragment with the selected initial flags so
 * config-driven spawns (MassSpawner / MassEntityConfigAsset) get the same
 * initial-flags semantics as FEntityTemplate.Flags.
 * Flag bits carry NO built-in meaning — the consumer defines semantics
 * (see MassBattle's EBattleFlags for a full named overlay example).
 * Runtime reads/writes go through UMassAPISubsystem::GetEntityFlags /
 * SetEntityFlag etc. — in-place bit flips, zero archetype migration.
 */
UCLASS(meta = (DisplayName = "Entity Flags"))
class MASSAPI_API UMassEntityFlagsTrait : public UMassEntityTraitBase
{
	GENERATED_BODY()

protected:
	// Appends FEntityFlagFragment and folds InitialFlags into the two int64
	// halves (index semantics: 0-63 → Flags, 64-127 → FlagsHigh — FEntityFlagFragment::SetFlag
	// does the mapping). Idempotent with other flag writers: AddFragment_GetRef
	// never duplicates a fragment type.
	virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override
	{
		FEntityFlagFragment& Flags = BuildContext.AddFragment_GetRef<FEntityFlagFragment>();
		for (const EEntityFlags Flag : InitialFlags)
		{
			Flags.SetFlag(Flag);
		}
	}

	/** Initial flags set at build time — generic bit names; meaning is defined by */
	/** the consumer. */
	UPROPERTY(Category = "Mass", EditAnywhere)
	TArray<EEntityFlags> InitialFlags;
};
