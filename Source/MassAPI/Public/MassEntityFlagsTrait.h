/*
* MassAPI
* Created: 2026
* Author: Leroy Works, All Rights Reserved.
*/

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTraitBase.h"
#include "MassEntityTemplateRegistry.h" // FMassEntityTemplateBuildContext (forward-declared in the trait base) | 定义 BuildTemplate 的上下文类型（基类仅前向声明）
#include "MassAPIEnums.h"
#include "MassAPIStructs.h"
#include "MassEntityFlagsTrait.generated.h"

/**
 * Official-workflow wrapper for FEntityFlagFragment. | FEntityFlagFragment 的官方工作流封装。
 *
 * UMassEntityConfigAsset lists TRAITS only — raw fragments cannot be attached there. | 官方配置资产（UMassEntityConfigAsset）只能挂 trait，不能挂裸 fragment ——
 * This trait appends FEntityFlagFragment with the selected initial flags so | 本 trait 向模板追加 FEntityFlagFragment 并写入所选初始旗标，
 * config-driven spawns (MassSpawner / MassEntityConfigAsset) get the same | 使配置驱动的生成获得与 FEntityTemplate.Flags 完全一致的
 * initial-flags semantics as FEntityTemplate.Flags. | 初始旗标语义。
 *
 * Flag bits carry NO built-in meaning — the consumer defines semantics | 旗标位本身无内建语义 —— 语义由消费方定义
 * (see MassBattle's EBattleFlags for a full named overlay example). | （MassBattle 的 EBattleFlags 是完整的命名覆层范例）。
 * Runtime reads/writes go through UMassAPISubsystem::GetEntityFlags / | 运行时读走 UMassAPISubsystem::GetEntityFlags，
 * SetEntityFlag etc. — in-place bit flips, zero archetype migration. | 写走 SetEntityFlag 等 —— 原位翻位，零原型迁移。
 */
UCLASS(meta = (DisplayName = "Entity Flags"))
class MASSAPI_API UMassEntityFlagsTrait : public UMassEntityTraitBase
{
	GENERATED_BODY()

protected:
	// Appends FEntityFlagFragment and folds InitialFlags into the two int64 | 追加 FEntityFlagFragment 并把 InitialFlags 折进两个 int64
	// halves (index semantics: 0-63 → Flags, 64-127 → FlagsHigh — FEntityFlagFragment::SetFlag | （索引语义：0-63 → Flags，64-127 → FlagsHigh —— 由
	// does the mapping). Idempotent with other flag writers: AddFragment_GetRef | FEntityFlagFragment::SetFlag 完成映射）。与其余旗标写入幂等：
	// never duplicates a fragment type. | AddFragment_GetRef 不重复添加同型片段。
	virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override
	{
		FEntityFlagFragment& Flags = BuildContext.AddFragment_GetRef<FEntityFlagFragment>();
		for (const EEntityFlags Flag : InitialFlags)
		{
			Flags.SetFlag(Flag);
		}
	}

	/** Initial flags set at build time — generic bit names; meaning is defined by | 生成时置位的初始旗标 —— 泛型位名，语义由消费方定义。 */
	/** the consumer. */
	UPROPERTY(Category = "Mass", EditAnywhere)
	TArray<EEntityFlags> InitialFlags;
};
