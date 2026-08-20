/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MassAPISubsystem.h"
#include "MassAPIEnums.h"
#include "MassAPIStructs.h"
#include "MassAPIFlagSettings.h"
#include "MassAPIFuncLib.generated.h"


// Forward declaration for the generic struct placeholder used in CustomThunks
struct FGenericStruct;

// Delegate to fire when a deferred command finishes
DECLARE_DYNAMIC_DELEGATE_OneParam(FOnMassDeferredFinished, FEntityHandle, EntityHandle);

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

/**
 * A Blueprint function library providing utility functions for interacting with Mass entities.
 */
UCLASS()
class MASSAPI_API UMassAPIFuncLib : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	/**
	 * Immediately applies all deferred commands queued in the MassAPI command buffer.
	 * Call this when queued deferred operations must take effect within the same frame.
	 * | 立即执行 MassAPI 命令缓冲区中已排队的全部延迟命令。
	 * 需要让排队的延迟操作当帧生效时调用。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Misc", meta = (DefaultToSelf = "WorldContext", DisplayName = "Flush Mass Commands", Keywords = "flush mass commands deferred"))
	static void FlushMassCommands(const UObject* WorldContext);

	//================ Entity Operations																		========

	/**
	 * Checks if the provided entity handle refers to a valid and active entity.
	 * | 检查给定实体句柄是否指向有效且存活的实体。
	 * @param EntityHandle  The handle of the entity to check | 要检查的实体句柄
	 * @return  True if the entity is valid and active, false otherwise | 实体有效且存活返回 true，否则返回 false
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", BlueprintPure, meta = (DefaultToSelf = "WorldContext", DisplayName = "IsValid (EntityHandle)", Keywords = "valid isvalid mass entity check active exists"))
	static bool IsValid(const UObject* WorldContext, const FEntityHandle& EntityHandle);

	/**
	 * Returns true if both entity handles refer to the same entity.
	 * | 判断两个实体句柄是否指向同一个实体。
	 * @param A  First handle to compare | 参与比较的第一个句柄
	 * @param B  Second handle to compare | 参与比较的第二个句柄
	 * @return  True if A and B identify the same entity | A 与 B 为同一实体时返回 true
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", BlueprintPure, meta = (DisplayName = "Equal (EntityHandle)", CompactNodeTitle = "==", Keywords = "equal same compare entity handle =="))
	static bool EqualEqual_EntityHandle(const FEntityHandle& A, const FEntityHandle& B);

	/**
	 * Returns true if the entity handles refer to different entities.
	 * | 判断两个实体句柄是否指向不同实体。
	 * @param A  First handle to compare | 参与比较的第一个句柄
	 * @param B  Second handle to compare | 参与比较的第二个句柄
	 * @return  True if A and B identify different entities | A 与 B 为不同实体时返回 true
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", BlueprintPure, meta = (DisplayName = "Not Equal (EntityHandle)", CompactNodeTitle = "!=", Keywords = "not equal different compare entity handle !="))
	static bool NotEqual_EntityHandle(const FEntityHandle& A, const FEntityHandle& B);

	//———————— Destroy.Entity																						————

	/**
	 * Destroys a specific entity. In deferred mode the destruction is queued in the command buffer and applied on flush.
	 * | 销毁指定实体。延迟模式下销毁操作先进入命令缓冲区，待刷新时执行。
	 * @param EntityHandle  The handle of the entity to destroy | 要销毁的实体句柄
	 * @param bDeferred  If true, the destruction is queued via the command buffer, otherwise it happens immediately | 为 true 时经命令缓冲区排队销毁，否则立即销毁
	 * @param OnFinished  Optional delegate executed when the operation completes (immediately or after deferred flush) | 操作完成时（立即执行或延迟刷新后）触发的可选委托
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", meta = (DefaultToSelf = "WorldContext", DisplayName = "Destroy Entity", Keywords = "destroy delete remove kill mass entity", AutoCreateRefTerm = "OnFinished"))
	static void DestroyEntity(const UObject* WorldContext, const FEntityHandle& EntityHandle, const bool bDeferred, const FOnMassDeferredFinished OnFinished);

	/**
	 * Destroys a batch of entities in one call. In deferred mode the whole batch is queued and applied on flush.
	 * | 一次性批量销毁多个实体。延迟模式下整批操作进入命令缓冲区，待刷新时执行。
	 * @param EntityHandles  Array of entity handles to destroy | 要销毁的实体句柄数组
	 * @param bDeferred  If true, the destruction is queued via the command buffer, otherwise it happens immediately | 为 true 时经命令缓冲区排队销毁，否则立即销毁
	 * @param OnFinished  Optional delegate executed for EACH entity when the operation completes | 每个实体销毁完成时各触发一次的可选委托
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", meta = (DefaultToSelf = "WorldContext", DisplayName = "Destroy Entities", Keywords = "destroy delete remove kill batch mass entity array", AutoCreateRefTerm = "OnFinished"))
	static void DestroyEntities(const UObject* WorldContext, const TArray<FEntityHandle>& EntityHandles, const bool bDeferred, const FOnMassDeferredFinished OnFinished);

	//================ Entity Building																			========

	/**
	 * Builds a single entity based on the provided template data.
	 * In deferred mode the entity handle is reserved immediately and the entity is fully created on flush, so the returned handle is usable right away.
	 * | 根据模板数据构建单个实体。延迟模式下句柄立即预留、实体待刷新时完成创建，因此返回的句柄可即刻使用。
	 * @param TemplateData  The template data defining the entity's composition and initial values | 定义实体组合方式与初始值的模板数据
	 * @param bDeferred  If true, creation is queued via the command buffer, otherwise it happens immediately | 为 true 时经命令缓冲区排队创建，否则立即创建
	 * @param OnFinished  Optional delegate executed when the operation completes | 操作完成时触发的可选委托
	 * @return  The handle to the newly created (or reserved) entity | 新建（或已预留）实体的句柄
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", meta = (DefaultToSelf = "WorldContext", DisplayName = "Build Entity From Template Data", Keywords = "spawn create make construct build mass entity template", AutoCreateRefTerm = "OnFinished"))
	static FEntityHandle BuildEntityFromTemplateData(const UObject* WorldContext, UPARAM(ref) const FEntityTemplateData& TemplateData, const bool bDeferred, const FOnMassDeferredFinished OnFinished);

	/**
	 * Builds multiple copies of an entity from one template data entry.
	 * In deferred mode all handles are reserved immediately and the entities are created on flush.
	 * | 用同一条模板数据批量构建多个相同实体。延迟模式下全部句柄立即预留、实体待刷新时批量创建。
	 * @param Quantity  The number of entities to spawn | 要生成的实体数量
	 * @param TemplateData  The template data defining the entities' composition and initial values | 定义实体组合方式与初始值的模板数据
	 * @param bDeferred  If true, creation is queued via the command buffer, otherwise it happens immediately | 为 true 时经命令缓冲区排队创建，否则立即创建
	 * @param OnFinished  Optional delegate executed for EACH entity when the operation completes | 每个实体创建完成时各触发一次的可选委托
	 * @return  An array of handles to the newly created (or reserved) entities | 新建（或已预留）实体句柄的数组
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", meta = (DefaultToSelf = "WorldContext", DisplayName = "Build Entities From Template Data", Keywords = "spawn create make construct build batch mass entity template array", AutoCreateRefTerm = "OnFinished"))
	static TArray<FEntityHandle> BuildEntitiesFromTemplateData(const UObject* WorldContext, int32 Quantity, UPARAM(ref) const FEntityTemplateData& TemplateData, const bool bDeferred, const FOnMassDeferredFinished OnFinished);

	/**
	 * Builds one entity per template data entry in the provided array, each with its own composition.
	 * In deferred mode all handles are reserved immediately and the entities are created on flush.
	 * | 依次按数组中的每条模板数据各构建一个实体，各自拥有独立的组合方式。延迟模式下句柄立即预留、实体待刷新时创建。
	 * @param TemplateDatas  Array of template data, each defining a unique entity's composition and initial values | 模板数据数组，每条定义一个独立实体的组合与初始值
	 * @param bDeferred  If true, creation is queued via the command buffer, otherwise it happens immediately | 为 true 时经命令缓冲区排队创建，否则立即创建
	 * @param OnFinished  Optional delegate executed for EACH entity when the operation completes | 每个实体创建完成时各触发一次的可选委托
	 * @return  An array of handles to the newly created (or reserved) entities, one per template | 新建（或已预留）实体句柄的数组，与模板一一对应
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", meta = (DefaultToSelf = "WorldContext", DisplayName = "Build Entities From Template Data Array", Keywords = "spawn create make construct build batch mass entity template array multiple", AutoCreateRefTerm = "OnFinished"))
	static TArray<FEntityHandle> BuildEntitiesFromTemplateDataArray(const UObject* WorldContext, UPARAM(ref) const TArray<FEntityTemplateData>& TemplateDatas, const bool bDeferred, const FOnMassDeferredFinished OnFinished);

	//================ Entity Querying & BP Processors															========

	/**
	 * Checks if a specific entity matches the provided query criteria.
	 * | 检查指定实体是否满足给定的查询条件。
	 * @param EntityHandle  The entity to check | 要检查的实体
	 * @param Query  The query rules (All, Any, None tags, fragments and flags) | 查询规则（All、Any、None 的标签、片段与旗标）
	 * @return  True if the entity matches the query, false otherwise | 实体满足查询条件返回 true，否则返回 false
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Query", BlueprintPure, meta = (DefaultToSelf = "WorldContext", DisplayName = "Match Entity Query", Keywords = "match query filter check mass entity"))
	static bool MatchEntityQuery(const UObject* WorldContext, const FEntityHandle& EntityHandle, UPARAM(ref) const FEntityQuery& Query);

	/**
	 * Splits an array of entity handles into matching and unmatching arrays based on the provided query.
	 * Invalid entities are placed into the unmatching array.
	 * | 按查询条件把实体句柄数组拆分为匹配与不匹配两组。无效实体会归入不匹配数组。
	 * @param EntityHandles  The entities to test against the query | 要接受查询检验的实体数组
	 * @param Query  The query rules (All, Any, None tags, fragments and flags) | 查询规则（All、Any、None 的标签、片段与旗标）
	 * @param MatchingHandles  Output array of entities that match the query | 输出：满足查询条件的实体数组
	 * @param UnmatchingHandles  Output array of entities that do NOT match the query (or are invalid) | 输出：不满足查询条件或无效的实体数组
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Query", meta = (DefaultToSelf = "WorldContext", DisplayName = "Match Entities Query", Keywords = "match query filter check split partition mass entity entities array"))
	static void MatchEntitiesQuery(const UObject* WorldContext, const TArray<FEntityHandle>& EntityHandles, UPARAM(ref) const FEntityQuery& Query, TArray<FEntityHandle>& MatchingHandles, TArray<FEntityHandle>& UnmatchingHandles);

	/**
	 * Counts how many entities in the world match the provided query.
	 * | 统计世界中满足查询条件的实体数量。
	 * @param Query  The query rules | 查询规则
	 * @return  The number of matching entities | 满足条件的实体数量
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Query", meta = (DefaultToSelf = "WorldContext", DisplayName = "Get Num Matching Entities", Keywords = "get count num number query filter mass entity entities"))
	static int32 GetNumMatchingEntities(const UObject* WorldContext, UPARAM(ref) const FEntityQuery& Query);

	/**
	 * Retrieves all entities that match the provided query.
	 * Warning: can return a very large array and hurt performance, prefer Get Num Matching Entities or the ForEach loop for prototyping only.
	 * | 获取世界中所有满足查询条件的实体。警告：结果可能非常大而影响性能，仅建议原型期使用，正式逻辑请改用数量查询或 ForEach 循环。
	 * @param Query  The query rules | 查询规则
	 * @return  An array of handles for all matching entities | 所有匹配实体句柄组成的数组
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Query", meta = (DefaultToSelf = "WorldContext", DisplayName = "Get Matching Entities", Keywords = "get find query filter mass entity entities array list"))
	static TArray<FEntityHandle> GetMatchingEntities(const UObject* WorldContext, UPARAM(ref) const FEntityQuery& Query);

	/**
	 * Begins a ForEach iteration over entities matching the Query.
	 * Stores the entity list on the subsystem and returns a cursor ID.
	 * Used internally by the ForEachMatchingEntities K2Node.
	 * | 开始对满足查询条件的实体进行 ForEach 迭代。实体列表保存在子系统上并返回游标 ID。
	 * 供 ForEachMatchingEntities K2Node 内部使用。
	 * @param Query  The query rules selecting the entities to iterate | 选择参与迭代实体的查询规则
	 * @return  Cursor ID to pass to AdvanceEntityForEach | 传给 AdvanceEntityForEach 的游标 ID
	 */
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "MassAPI|Query", meta = (DefaultToSelf = "WorldContext"))
	static int32 BeginEntityForEach(const UObject* WorldContext, UPARAM(ref) const FEntityQuery& Query);

	/**
	 * Advances the ForEach cursor. Returns true and populates OutElement and OutIndex
	 * when a next entity exists. Returns false once iteration is complete and cleans up the cursor state automatically.
	 * Used internally by the ForEachMatchingEntities K2Node.
	 * | 推进 ForEach 游标。存在下一个实体时返回 true 并填充 OutElement 与 OutIndex，
	 * 迭代结束时返回 false 并自动清理游标状态。供 ForEachMatchingEntities K2Node 内部使用。
	 * @param IterId  Cursor ID returned by BeginEntityForEach | BeginEntityForEach 返回的游标 ID
	 * @param OutElement  Output: handle of the current entity in this step | 输出：本步迭代的当前实体句柄
	 * @param OutIndex  Output: zero-based iteration index of the current entity | 输出：当前实体的迭代序号（从 0 开始）
	 * @return  True if a new element was fetched, false when iteration is finished | 取到新元素返回 true，迭代结束返回 false
	 */
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "MassAPI|Query", meta = (DefaultToSelf = "WorldContext"))
	static bool AdvanceEntityForEach(const UObject* WorldContext, int32 IterId, FEntityHandle& OutElement, int32& OutIndex);

	/**
	 * Begins a ForEach iteration over a TArray of entity handles.
	 * Copies the array and returns a cursor ID.
	 * Used internally by the ForEachEntityHandle K2Node.
	 * | 开始对实体句柄数组进行 ForEach 迭代。复制该数组并返回游标 ID。
	 * 供 ForEachEntityHandle K2Node 内部使用。
	 * @param Array  The entity handle array to iterate | 要迭代的实体句柄数组
	 * @return  Cursor ID to pass to AdvanceEntityHandleArrayForEach | 传给 AdvanceEntityHandleArrayForEach 的游标 ID
	 */
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "MassAPI|Query", meta = (DefaultToSelf = "WorldContext"))
	static int32 BeginEntityHandleArrayForEach(const UObject* WorldContext, const TArray<FEntityHandle>& Array);

	/**
	 * Advances the entity handle array ForEach cursor. Same semantics as AdvanceEntityForEach.
	 * Used internally by the ForEachEntityHandle K2Node.
	 * | 推进实体句柄数组的 ForEach 游标，语义与 AdvanceEntityForEach 相同。
	 * 供 ForEachEntityHandle K2Node 内部使用。
	 * @param IterId  Cursor ID returned by BeginEntityHandleArrayForEach | BeginEntityHandleArrayForEach 返回的游标 ID
	 * @param OutElement  Output: handle of the current entity in this step | 输出：本步迭代的当前实体句柄
	 * @param OutIndex  Output: zero-based iteration index of the current entity | 输出：当前实体的迭代序号（从 0 开始）
	 * @return  True if a new element was fetched, false when iteration is finished | 取到新元素返回 true，迭代结束返回 false
	 */
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "MassAPI|Query", meta = (DefaultToSelf = "WorldContext"))
	static bool AdvanceEntityHandleArrayForEach(const UObject* WorldContext, int32 IterId, FEntityHandle& OutElement, int32& OutIndex);

	//================ TemplateData Operations																	========

	/**
	 * Converts a Blueprint-defined Entity Template struct into runtime Template Data ready for spawning.
	 * | 将蓝图定义的实体模板结构体转换为可直接用于生成的运行时模板数据。
	 * @param Template  The source Blueprint template struct | 来源蓝图模板结构体
	 * @return  The compiled entity template data ready for spawning | 编译完成、可用于生成的实体模板数据
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Template", meta = (DefaultToSelf = "WorldContext", DisplayName = "Get Template Data", Keywords = "get make retrieve template data mass"))
	static FEntityTemplateData GetTemplateData(const UObject* WorldContext, UPARAM(ref) const FEntityTemplate& Template);

	/**
	 * Auto-cast converter that transforms a Template struct into runtime Template Data.
	 * | 自动转换节点：把模板结构体转换为运行时模板数据。
	 * @param Template  The source template | 来源模板结构体
	 * @return  The converted template data | 转换得到的模板数据
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Template", BlueprintPure, meta = (DefaultToSelf = "WorldContext", DisplayName = "Template To Template Data", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast template data mass auto"))
	static FEntityTemplateData Conv_TemplateToTemplateData(const UObject* WorldContext, UPARAM(ref) const FEntityTemplate& Template);

	/**
	 * Checks if the template data is empty or invalid.
	 * | 检查模板数据是否为空或无效。
	 * @param TemplateData  The template data to check | 要检查的模板数据
	 * @return  True if the data is empty or invalid, false otherwise | 数据为空或无效返回 true，否则返回 false
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Template", BlueprintPure, meta = (DisplayName = "IsEmpty (TemplateData)", Keywords = "check is empty valid template data mass"))
	static bool IsEmpty_TemplateData(UPARAM(ref) const FEntityTemplateData& TemplateData);

	//================ Entity Snapshot Operations																========

	/**
	 * Takes a snapshot of a live entity's full composition and returns it as a Blueprint-friendly FEntityTemplate.
	 * Captures all tags, fragments with current values, shared fragments, const shared fragments and flags.
	 * FEntityFlagFragment is decomposed into the Flags array for round-trip compatibility with GetTemplateData.
	 * | 为存活实体的完整组合拍摄快照并返回蓝图友好的 FEntityTemplate。
	 * 捕获全部标签、片段（含当前值）、共享片段、常量共享片段与旗标。
	 * FEntityFlagFragment 会被拆解到 Flags 数组，以便与 GetTemplateData 往返兼容。
	 * @param EntityHandle  The entity to snapshot | 要拍摄快照的实体
	 * @param bSuccess  Output: true if the snapshot succeeded (entity valid and read) | 输出：快照成功（实体有效并完成读取）时为 true
	 * @return  An FEntityTemplate populated with the entity's current composition and values | 记录实体当前组合与取值的 FEntityTemplate
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Template", meta = (DefaultToSelf = "WorldContext", DisplayName = "Make Template Data From Entity", Keywords = "make snapshot read capture entity template composition mass"))
	static FEntityTemplate MakeTemplateDataFromEntity(const UObject* WorldContext, const FEntityHandle& EntityHandle, bool& bSuccess);

	/**
	 * Takes a snapshot of multiple live entities' compositions and returns them as Blueprint-friendly FEntityTemplates.
	 * Invalid entities are skipped with a warning logged, so the result array may be shorter than the input.
	 * | 为多个存活实体的组合拍摄快照并返回蓝图友好的 FEntityTemplate 数组。
	 * 无效实体会被跳过并输出警告，因此结果数组可能比输入短。
	 * @param EntityHandles  The array of entity handles to snapshot | 要拍摄快照的实体句柄数组
	 * @return  An array of FEntityTemplate structs, one per valid input entity | FEntityTemplate 数组，每个有效实体对应一项
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Template", meta = (DefaultToSelf = "WorldContext", DisplayName = "Make Template Data From Entities", Keywords = "make snapshot read capture entity template composition mass batch array"))
	static TArray<FEntityTemplate> MakeTemplateDataFromEntities(const UObject* WorldContext, const TArray<FEntityHandle>& EntityHandles);

private:

	/** Internal helper: snapshots a single validated entity into an FEntityTemplate. Caller must have validated entity and manager. */
	static FEntityTemplate SnapshotEntityToTemplate(FMassEntityManager& EntityManager, const FMassEntityHandle& MassHandle);

public:

	//================ Math Conversions																			========

	/**
	 * Auto-cast converter from Double to Float (possible precision loss).
	 * | 自动转换节点：Double 转 Float（可能损失精度）。
	 * @param InDouble  The double value to convert | 要转换的 double 值
	 * @return  The value as a float | 转换后的 float 值
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Math", BlueprintPure, meta = (DisplayName = "To Float (Double)", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast float double mass auto"))
	static float Conv_DoubleToFloat(double InDouble);

	/**
	 * Auto-cast converter from FVector to FVector3f (double to float precision).
	 * | 自动转换节点：FVector 转 FVector3f（双精度转单精度）。
	 * @param InVector  The vector to convert | 要转换的向量
	 * @return  The single-precision vector | 转换后的单精度向量
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Math", BlueprintPure, meta = (DisplayName = "To Vector3f (Vector)", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast vector vector3f mass auto"))
	static FVector3f Conv_VectorToVector3f(FVector InVector);

	/**
	 * Auto-cast converter from FQuat to FQuat4f (double to float precision).
	 * | 自动转换节点：FQuat 转 FQuat4f（双精度转单精度）。
	 * @param InQuat  The quaternion to convert | 要转换的四元数
	 * @return  The single-precision quaternion | 转换后的单精度四元数
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Math", BlueprintPure, meta = (DisplayName = "To Quat4f (Quat)", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast quat quat4f mass auto"))
	static FQuat4f Conv_QuatToQuat4f(FQuat InQuat);

	/**
	 * Auto-cast converter from FRotator to FRotator3f (double to float precision).
	 * | 自动转换节点：FRotator 转 FRotator3f（双精度转单精度）。
	 * @param InRotator  The rotator to convert | 要转换的旋转
	 * @return  The single-precision rotator | 转换后的单精度旋转
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Math", BlueprintPure, meta = (DisplayName = "To Rotator3f (Rotator)", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast rotator rotator3f mass auto"))
	static FRotator3f Conv_RotatorToRotator3f(FRotator InRotator);

	/**
	 * Auto-cast converter from FTransform to FTransform3f (double to float precision).
	 * | 自动转换节点：FTransform 转 FTransform3f（双精度转单精度）。
	 * @param InTransform  The transform to convert | 要转换的变换
	 * @return  The single-precision transform | 转换后的单精度变换
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Math", BlueprintPure, meta = (DisplayName = "To Transform3f (Transform)", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast transform transform3f mass auto"))
	static FTransform3f Conv_TransformToTransform3f(FTransform InTransform);

	/**
	 * Auto-cast converter from FVector2D to FVector2f (double to float precision).
	 * | 自动转换节点：FVector2D 转 FVector2f（双精度转单精度）。
	 * @param InVector2D  The 2D vector to convert | 要转换的二维向量
	 * @return  The single-precision 2D vector | 转换后的单精度二维向量
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Math", BlueprintPure, meta = (DisplayName = "To Vector2f (Vector2D)", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast vector2d vector2f mass auto"))
	static FVector2f Conv_Vector2DToVector2f(FVector2D InVector2D);

	/**
	 * Auto-cast converter from FVector4 to FVector4f (double to float precision).
	 * | 自动转换节点：FVector4 转 FVector4f（双精度转单精度）。
	 * @param InVector4  The 4D vector to convert | 要转换的四维向量
	 * @return  The single-precision 4D vector | 转换后的单精度四维向量
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Math", BlueprintPure, meta = (DisplayName = "To Vector4f (Vector4)", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast vector4 vector4f mass auto"))
	static FVector4f Conv_Vector4ToVector4f(FVector4 InVector4);


	//================ Fragment Operations																		========

	//———————— Set.Fragment.Entity (Unified for Fragment/SharedFragment/ConstSharedFragment)								————

	/**
	 * Unified function to set a Fragment, SharedFragment or ConstSharedFragment on an entity.
	 * The node automatically adapts to the type of struct connected to InFragment.
	 * | 统一设置实体上的片段、共享片段或常量共享片段。节点会根据连接到 InFragment 的结构体类型自动适配。
	 * @param EntityHandle  The entity to modify | 要修改的实体
	 * @param FragmentType  The script struct of the fragment | 片段的脚本结构体类型
	 * @param InFragment  The value to set, wildcard struct pin | 要设置的值，通配结构体引脚
	 * @param bDeferred  If true, the operation is queued via the command buffer | 为 true 时经命令缓冲区排队执行
	 * @param bSuccess  Output: true if the operation succeeded | 输出：操作成功时为 true
	 * @param OnFinished  Optional delegate executed when the operation completes | 操作完成时触发的可选委托
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", CustomThunk, BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", CustomStructureParam = "InFragment", AutoCreateRefTerm = "InFragment", Keywords = "set add update fragment unified mass entity value"))
	static void SetFragment_Entity_Unified(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType, const FGenericStruct& InFragment, bool bDeferred, bool& bSuccess, FOnMassDeferredFinished OnFinished);

	/**
	 * Generic implementation for setting a fragment on an entity.
	 */
	static void Generic_SetFragment_Entity_Unified(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType, const void* InFragmentPtr, bool bDeferred, bool& bSuccess, FOnMassDeferredFinished OnFinished);
	DECLARE_FUNCTION(execSetFragment_Entity_Unified);

	//———————— Set.Fragment.Template (Unified for Fragment/SharedFragment/ConstSharedFragment)						————

	/**
	 * Unified function to set a Fragment, SharedFragment or ConstSharedFragment in Template Data.
	 * Adds a new entry or overrides the existing one of the same type.
	 * | 统一在模板数据中设置片段、共享片段或常量共享片段。同类型条目存在则覆盖，否则新增。
	 * @param TemplateData  The template data to modify, edited in place | 要修改的模板数据，原地修改
	 * @param FragmentType  The script struct of the fragment | 片段的脚本结构体类型
	 * @param InFragment  The value to set, wildcard struct pin | 要设置的值，通配结构体引脚
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", CustomThunk, BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", CustomStructureParam = "InFragment", AutoCreateRefTerm = "InFragment", Keywords = "set add update fragment shared const unified template mass value"))
	static void SetFragment_Template_Unified(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* FragmentType, const FGenericStruct& InFragment);

	static void Generic_SetFragment_Template_Unified(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* FragmentType, const void* InFragmentPtr);
	DECLARE_FUNCTION(execSetFragment_Template_Unified);

	//———————— Get.Fragment.Entity (Unified for Fragment/SharedFragment/ConstSharedFragment)								————

	/**
	 * Unified function to retrieve a Fragment, SharedFragment or ConstSharedFragment from an entity.
	 * | 统一从实体读取片段、共享片段或常量共享片段。
	 * @param EntityHandle  The entity to read from | 要读取的实体
	 * @param FragmentType  The script struct of the fragment to retrieve | 要读取的片段脚本结构体类型
	 * @param OutFragment  Output: struct holding the retrieved data, wildcard pin | 输出：接收读取数据的结构体，通配引脚
	 * @param bSuccess  Output: true if the fragment was found and retrieved | 输出：找到并成功读取片段时为 true
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintPure, CustomThunk, BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", CustomStructureParam = "OutFragment", AutoCreateRefTerm = "OutFragment", Keywords = "get read retrieve getfragment gf mass entity fragment shared const unified value"))
	static void GetFragment_Entity_Unified(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType, FGenericStruct& OutFragment, bool& bSuccess);

	static void Generic_GetFragment_Entity_Unified(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType, void* OutFragmentPtr, bool& bSuccess);
	DECLARE_FUNCTION(execGetFragment_Entity_Unified);

	//———————— Get.Fragment.Template																				————

	/**
	 * Unified function to retrieve a Fragment, SharedFragment or ConstSharedFragment from Template Data.
	 * | 统一从模板数据读取片段、共享片段或常量共享片段。
	 * @param TemplateData  The template data to read from | 要读取的模板数据
	 * @param FragmentType  The script struct of the fragment to retrieve | 要读取的片段脚本结构体类型
	 * @param OutFragment  Output: struct holding the retrieved data, wildcard pin | 输出：接收读取数据的结构体，通配引脚
	 * @param bSuccess  Output: true if the fragment was found | 输出：找到片段时为 true
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintPure, CustomThunk, BlueprintInternalUseOnly, meta = (CustomStructureParam = "OutFragment", AutoCreateRefTerm = "OutFragment", Keywords = "get read retrieve fragment shared const unified template mass value"))
	static void GetFragment_Template_Unified(UPARAM(ref) const FEntityTemplateData& TemplateData, UScriptStruct* FragmentType, FGenericStruct& OutFragment, bool& bSuccess);

	static void Generic_GetFragment_Template_Unified(UPARAM(ref) const FEntityTemplateData& TemplateData, UScriptStruct* FragmentType, void* OutFragmentPtr, bool& bSuccess);
	DECLARE_FUNCTION(execGetFragment_Template_Unified);

	//———————— Remove.Fragment.Entity (Unified for Fragment/SharedFragment/ConstSharedFragment)							————

	/**
	 * Removes a Fragment, SharedFragment or ConstSharedFragment from an entity.
	 * | 从实体移除片段、共享片段或常量共享片段。
	 * @param EntityHandle  The entity to modify | 要修改的实体
	 * @param FragmentType  The type of fragment to remove | 要移除的片段类型
	 * @param bDeferred  If true, the operation is queued via the command buffer | 为 true 时经命令缓冲区排队执行
	 * @param OnFinished  Optional delegate executed when the operation completes | 操作完成时触发的可选委托
	 * @return  True if the fragment was successfully removed, false otherwise | 成功移除返回 true，否则返回 false
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "remove delete clear fragment mass entity"))
	static bool RemoveFragment_Entity_Unified(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType, bool bDeferred, FOnMassDeferredFinished OnFinished);

	//———————— Remove.Fragment.Template (Unified for Fragment/SharedFragment/ConstSharedFragment)					————

	/**
	 * Removes a Fragment, SharedFragment or ConstSharedFragment from Template Data.
	 * | 从模板数据移除片段、共享片段或常量共享片段。
	 * @param TemplateData  The template data to modify, edited in place | 要修改的模板数据，原地修改
	 * @param FragmentType  The type of fragment to remove | 要移除的片段类型
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "remove delete clear fragment shared const unified template mass"))
	static void RemoveFragment_Template_Unified(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* FragmentType);

	//———————— Has.Fragment.Entity																							————

	/**
	 * Checks if an entity has a specific Fragment, SharedFragment or ConstSharedFragment.
	 * | 检查实体是否拥有指定的片段、共享片段或常量共享片段。
	 * @param EntityHandle  The entity to check | 要检查的实体
	 * @param FragmentType  The type of fragment to check for | 要检查的片段类型
	 * @return  True if the entity has the fragment, false otherwise | 实体拥有该片段返回 true，否则返回 false
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, BlueprintPure, meta = (DefaultToSelf = "WorldContext", Keywords = "has check exist fragment shared const unified mass entity"))
	static bool HasFragment_Entity_Unified(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType);

	//———————— Has.Fragment.Template																				————

	/**
	 * Checks if Template Data contains a specific Fragment, SharedFragment or ConstSharedFragment.
	 * | 检查模板数据是否包含指定的片段、共享片段或常量共享片段。
	 * @param TemplateData  The template data to check | 要检查的模板数据
	 * @param FragmentType  The type of fragment to check for | 要检查的片段类型
	 * @return  True if the template contains the fragment, false otherwise | 模板包含该片段返回 true，否则返回 false
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, BlueprintPure, meta = (DefaultToSelf = "WorldContext", Keywords = "has check exist fragment shared const unified template mass"))
	static bool HasFragment_Template_Unified(UPARAM(ref) const FEntityTemplateData& TemplateData, UScriptStruct* FragmentType);

	//================ Tag Operations																			========

	//———————— Add.Tag.Entity																								————

	/**
	 * Adds a Tag to an entity. Adding a tag the entity already has is a no-op.
	 * | 为实体添加标签。重复添加已有标签不会产生副作用。
	 * @param EntityHandle  The entity to modify | 要修改的实体
	 * @param TagType  The type of tag to add | 要添加的标签类型
	 * @param bDeferred  If true, the operation is queued via the command buffer | 为 true 时经命令缓冲区排队执行
	 * @param OnFinished  Optional delegate executed when the operation completes | 操作完成时触发的可选委托
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "add set tag mass entity"))
	static void AddTag_Entity(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* TagType, bool bDeferred, FOnMassDeferredFinished OnFinished);

	//———————— Add.Tag.Template																						————

	/**
	 * Adds a Tag to Template Data, edited in place. Adding an existing tag is a no-op.
	 * | 向模板数据添加标签，原地修改。重复添加已有标签不会产生副作用。
	 * @param TemplateData  The template data to modify | 要修改的模板数据
	 * @param TagType  The type of tag to add | 要添加的标签类型
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, meta = (Keywords = "add set tag template mass"))
	static void AddTag_Template(UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* TagType);

	//———————— Remove.Tag.Entity																							————

	/**
	 * Removes a Tag from an entity. Removing a tag the entity does not have is a no-op.
	 * | 从实体移除标签。移除不存在的标签不会产生副作用。
	 * @param EntityHandle  The entity to modify | 要修改的实体
	 * @param TagType  The type of tag to remove | 要移除的标签类型
	 * @param bDeferred  If true, the operation is queued via the command buffer | 为 true 时经命令缓冲区排队执行
	 * @param OnFinished  Optional delegate executed when the operation completes | 操作完成时触发的可选委托
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "remove delete clear tag mass entity"))
	static void RemoveTag_Entity(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* TagType, bool bDeferred, FOnMassDeferredFinished OnFinished);

	//———————— Remove.Tag.Template																					————

	/**
	 * Removes a Tag from Template Data, edited in place. Removing an absent tag is a no-op.
	 * | 从模板数据移除标签，原地修改。移除不存在的标签不会产生副作用。
	 * @param TemplateData  The template data to modify | 要修改的模板数据
	 * @param TagType  The type of tag to remove | 要移除的标签类型
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, meta = (Keywords = "remove delete clear tag template mass"))
	static void RemoveTag_Template(UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* TagType);

	//———————— Has.Tag.Entity																								————

	/**
	 * Checks if an entity has a specific Tag.
	 * | 检查实体是否拥有指定标签。
	 * @param EntityHandle  The entity to check | 要检查的实体
	 * @param TagType  The type of tag to check for | 要检查的标签类型
	 * @return  True if the entity has the tag, false otherwise | 实体拥有该标签返回 true，否则返回 false
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, BlueprintPure, meta = (DefaultToSelf = "WorldContext", Keywords = "has check exist tag mass entity"))
	static bool HasTag_Entity(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* TagType);

	//———————— Has.Tag.Template																						————

	/**
	 * Checks if Template Data contains a specific Tag.
	 * | 检查模板数据是否包含指定标签。
	 * @param TemplateData  The template data to check | 要检查的模板数据
	 * @param TagType  The type of tag to check for | 要检查的标签类型
	 * @return  True if the template contains the tag, false otherwise | 模板包含该标签返回 true，否则返回 false
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, BlueprintPure, meta = (DefaultToSelf = "WorldContext", Keywords = "has check exist tag template mass"))
	static bool HasTag_Template(UPARAM(ref) const FEntityTemplateData& TemplateData, UScriptStruct* TagType);

	//================ Flag Operations																			========

	//———————— Has.Flag.Entity																								————

	/**
	 * Checks if a specific Entity Flag is set on an entity.
	 * Requires the entity to carry FEntityFlagFragment (add it via the entity template).
	 * | 检查实体上是否设置了指定旗标。要求实体带有 FEntityFlagFragment（需通过实体模板添加），否则始终返回 false。
	 * @param EntityHandle  The entity to check | 要检查的实体
	 * @param FlagToTest  The flag enum value to check for | 要检查的旗标枚举值
	 * @return  True if the flag is set, false otherwise | 旗标已设置返回 true，否则返回 false
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, BlueprintPure, meta = (DefaultToSelf = "WorldContext", Keywords = "has check exist flag bitmask mass entity"))
	static bool HasFlag_Entity(const UObject* WorldContext, const FEntityHandle& EntityHandle, EEntityFlags FlagToTest);

	//———————— Has.Flag.Template																					————

	/**
	 * Checks if a specific Entity Flag is set in Template Data.
	 * Requires the template to contain FEntityFlagFragment, otherwise returns false.
	 * | 检查模板数据中是否设置了指定旗标。要求模板含有 FEntityFlagFragment，否则始终返回 false。
	 * @param TemplateData  The template data to check | 要检查的模板数据
	 * @param FlagToTest  The flag enum value to check for | 要检查的旗标枚举值
	 * @return  True if the flag is set, false otherwise | 旗标已设置返回 true，否则返回 false
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, BlueprintPure, meta = (DefaultToSelf = "WorldContext", Keywords = "has check exist flag bitmask template mass"))
	static bool HasFlag_Template(UPARAM(ref) const FEntityTemplateData& TemplateData, EEntityFlags FlagToTest);

	//———————— Get.Flags.Entity																							————

	/**
	 * Retrieves the raw integer bitmask of flags from an entity.
	 * @param WorldContext The context object.
	 * @param EntityHandle The entity to read from.
	 * @return The bitmask representing all set flags.
	 */
	static int64 GetFlag_Entity(const UObject* WorldContext, const FEntityHandle& EntityHandle);

	//———————— Get.Flags.Template																					————

	/**
	 * Retrieves the raw integer bitmask of flags from Template Data.
	 * @param TemplateData The template data to read from.
	 * @return The bitmask representing all set flags in the template.
	 */
	static int64 GetFlag_Template(UPARAM(ref) const FEntityTemplateData& TemplateData);

	//———————— Set.Flag.Entity																								————

	/**
	 * Sets a specific Entity Flag (bitmask) on an entity.
	 * Requires the entity to carry FEntityFlagFragment (add it via the entity template).
	 * | 在实体上设置指定旗标（位掩码）。要求实体带有 FEntityFlagFragment（需通过实体模板添加）。
	 * @param EntityHandle  The entity to modify | 要修改的实体
	 * @param FlagToSet  The flag enum value to set | 要设置的旗标枚举值
	 * @param bDeferred  If true, the operation is queued via the command buffer | 为 true 时经命令缓冲区排队执行
	 * @param OnFinished  Optional delegate executed when the operation completes | 操作完成时触发的可选委托
	 * @return  True if the flag was set, false if the entity is invalid or lacks the flag fragment | 设置成功返回 true，实体无效或缺少旗标片段返回 false
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "set add update flag bitmask mass entity", AutoCreateRefTerm = "OnFinished"))
	static bool SetFlag_Entity(const UObject* WorldContext, const FEntityHandle& EntityHandle, EEntityFlags FlagToSet, bool bDeferred, FOnMassDeferredFinished OnFinished);

	//———————— Set.Flag.Template																					————

	/**
	 * Sets a specific Entity Flag (bitmask) in Template Data, edited in place.
	 * Creates or updates FEntityFlagFragment inside the template as needed.
	 * | 在模板数据中设置指定旗标（位掩码），原地修改。必要时会在模板内创建或更新 FEntityFlagFragment。
	 * @param TemplateData  The template data to modify | 要修改的模板数据
	 * @param FlagToSet  The flag enum value to set | 要设置的旗标枚举值
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "set add update flag bitmask template mass"))
	static void SetFlag_Template(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, EEntityFlags FlagToSet);

	//———————— Clear.Flag.Entity																							————

	/**
	 * Clears a specific Entity Flag on an entity.
	 * Requires the entity to carry FEntityFlagFragment (add it via the entity template).
	 * | 清除实体上的指定旗标。要求实体带有 FEntityFlagFragment（需通过实体模板添加）。
	 * @param EntityHandle  The entity to modify | 要修改的实体
	 * @param FlagToClear  The flag enum value to clear | 要清除的旗标枚举值
	 * @param bDeferred  If true, the operation is queued via the command buffer | 为 true 时经命令缓冲区排队执行
	 * @param OnFinished  Optional delegate executed when the operation completes | 操作完成时触发的可选委托
	 * @return  True if successful, false if the entity is invalid or lacks the flag fragment | 成功返回 true，实体无效或缺少旗标片段返回 false
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "clear remove delete flag bitmask mass entity", AutoCreateRefTerm = "OnFinished"))
	static bool ClearFlag_Entity(const UObject* WorldContext, const FEntityHandle& EntityHandle, EEntityFlags FlagToClear, bool bDeferred, FOnMassDeferredFinished OnFinished);

	//———————— Clear.Flag.Template																					————

	/**
	 * Clears a specific Entity Flag in Template Data, edited in place.
	 * Updates the FEntityFlagFragment stored in the template, doing nothing when absent.
	 * | 清除模板数据中的指定旗标，原地修改。更新模板内的 FEntityFlagFragment，不存在时不做任何事。
	 * @param TemplateData  The template data to modify | 要修改的模板数据
	 * @param FlagToClear  The flag enum value to clear | 要清除的旗标枚举值
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "clear remove delete flag bitmask template mass"))
	static void ClearFlag_Template(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, EEntityFlags FlagToClear);

	//================ Flag Operations (FName-Based)                                                            ========

	//———————— Has.Flag.ByName.Entity                                                                           ————

	/**
	 * Checks if a named Entity Flag is set on an entity.
	 * The flag name is resolved through the FName flag registry in MassAPI Flag developer settings,
	 * and the entity must carry FEntityFlagFragment. Returns false for unregistered names or missing fragments.
	 * | 按名称检查实体上是否设置了指定旗标。旗标名通过 MassAPI Flags 开发者设置中的 FName 旗标注册表解析，
	 * 且实体必须带有 FEntityFlagFragment。名称未注册或缺少片段时返回 false。
	 * @param EntityHandle  The entity to check | 要检查的实体
	 * @param FlagName  Name of the flag to look up in the settings registry | 要在设置注册表中查找的旗标名称
	 * @return  True if the flag is registered and set on the entity | 旗标已注册并在实体上设置时返回 true
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, BlueprintPure, meta = (DefaultToSelf = "WorldContext", Keywords = "has check exist flag fname mass entity"))
	static bool HasFlag_EntityByName(const UObject* WorldContext, const FEntityHandle& EntityHandle, FName FlagName);

	//———————— Has.Flag.ByName.Template                                                                         ————

	/**
	 * Checks if a named Entity Flag is set in Template Data.
	 * The flag name is resolved through the FName flag registry in MassAPI Flag developer settings,
	 * and the template must contain FEntityFlagFragment. Returns false for unregistered names.
	 * | 按名称检查模板数据中是否设置了指定旗标。旗标名通过 MassAPI Flags 开发者设置中的 FName 旗标注册表解析，
	 * 且模板需含有 FEntityFlagFragment。名称未注册时返回 false。
	 * @param TemplateData  The template data to check | 要检查的模板数据
	 * @param FlagName  Name of the flag to look up in the settings registry | 要在设置注册表中查找的旗标名称
	 * @return  True if the flag is registered and set in the template | 旗标已注册并在模板中设置时返回 true
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, BlueprintPure, meta = (Keywords = "has check exist flag fname template mass"))
	static bool HasFlag_TemplateByName(UPARAM(ref) const FEntityTemplateData& TemplateData, FName FlagName);

	//———————— Set.Flag.ByName.Entity                                                                           ————

	/**
	 * Sets a named Entity Flag on an entity.
	 * The flag name is resolved through the FName flag registry in MassAPI Flag developer settings.
	 * Returns false and does nothing when the name is not registered or the entity lacks FEntityFlagFragment.
	 * | 按名称在实体上设置旗标。旗标名通过 MassAPI Flags 开发者设置中的 FName 旗标注册表解析。
	 * 名称未注册或实体缺少 FEntityFlagFragment 时返回 false 且不做任何修改。
	 * @param EntityHandle  The entity to modify | 要修改的实体
	 * @param FlagName  Name of the flag to look up in the settings registry | 要在设置注册表中查找的旗标名称
	 * @param bDeferred  If true, the operation is queued via the command buffer | 为 true 时经命令缓冲区排队执行
	 * @param OnFinished  Optional delegate executed when the operation completes | 操作完成时触发的可选委托
	 * @return  True if the flag was resolved and set | 旗标解析并设置成功返回 true
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", AutoCreateRefTerm = "OnFinished", Keywords = "set add update flag fname mass entity"))
	static bool SetFlag_EntityByName(const UObject* WorldContext, const FEntityHandle& EntityHandle, FName FlagName, bool bDeferred, FOnMassDeferredFinished OnFinished);

	//———————— Set.Flag.ByName.Template                                                                         ————

	/**
	 * Sets a named Entity Flag in Template Data, edited in place.
	 * The flag name is resolved through the FName flag registry in MassAPI Flag developer settings.
	 * Does nothing when the name is not registered.
	 * | 按名称在模板数据中设置旗标，原地修改。旗标名通过 MassAPI Flags 开发者设置中的 FName 旗标注册表解析。
	 * 名称未注册时不做任何修改。
	 * @param TemplateData  The template data to modify | 要修改的模板数据
	 * @param FlagName  Name of the flag to look up in the settings registry | 要在设置注册表中查找的旗标名称
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "set add update flag fname template mass"))
	static void SetFlag_TemplateByName(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, FName FlagName);

	//———————— Clear.Flag.ByName.Entity                                                                         ————

	/**
	 * Clears a named Entity Flag on an entity.
	 * The flag name is resolved through the FName flag registry in MassAPI Flag developer settings.
	 * Returns false and does nothing when the name is not registered or the entity lacks FEntityFlagFragment.
	 * | 按名称清除实体上的旗标。旗标名通过 MassAPI Flags 开发者设置中的 FName 旗标注册表解析。
	 * 名称未注册或实体缺少 FEntityFlagFragment 时返回 false 且不做任何修改。
	 * @param EntityHandle  The entity to modify | 要修改的实体
	 * @param FlagName  Name of the flag to look up in the settings registry | 要在设置注册表中查找的旗标名称
	 * @param bDeferred  If true, the operation is queued via the command buffer | 为 true 时经命令缓冲区排队执行
	 * @param OnFinished  Optional delegate executed when the operation completes | 操作完成时触发的可选委托
	 * @return  True if the flag was resolved and cleared | 旗标解析并清除成功返回 true
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", AutoCreateRefTerm = "OnFinished", Keywords = "clear remove delete flag fname mass entity"))
	static bool ClearFlag_EntityByName(const UObject* WorldContext, const FEntityHandle& EntityHandle, FName FlagName, bool bDeferred, FOnMassDeferredFinished OnFinished);

	//———————— Clear.Flag.ByName.Template                                                                       ————

	/**
	 * Clears a named Entity Flag in Template Data, edited in place.
	 * The flag name is resolved through the FName flag registry in MassAPI Flag developer settings.
	 * Does nothing when the name is not registered.
	 * | 按名称清除模板数据中的旗标，原地修改。旗标名通过 MassAPI Flags 开发者设置中的 FName 旗标注册表解析。
	 * 名称未注册时不做任何修改。
	 * @param TemplateData  The template data to modify | 要修改的模板数据
	 * @param FlagName  Name of the flag to look up in the settings registry | 要在设置注册表中查找的旗标名称
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "clear remove delete flag fname template mass"))
	static void ClearFlag_TemplateByName(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, FName FlagName);


	//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
	// Deprecated Functions
	//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

public:

	//———————————————————Tag Ops

	/**
	 * Deprecated, use HasTag_Entity instead. Checks if an entity has a specific Tag. | 已弃用，请改用 HasTag_Entity。检查实体是否拥有指定标签。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "HasMassTag(Deprecated)", BlueprintPure, meta = (DeprecatedFunction, DeprecationMessage = "Use HasTag_Entity instead.", DefaultToSelf = "WorldContext"))
	static bool HasTag(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* TagType);

	/**
	 * Deprecated, use AddTag_Entity instead. Adds a Tag to an entity. | 已弃用，请改用 AddTag_Entity。为实体添加标签。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "AddMassTag(Deprecated)", meta = (DeprecatedFunction, DeprecationMessage = "Use AddTag_Entity instead.", DefaultToSelf = "WorldContext"))
	static void AddTag(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* TagType);

	/**
	 * Deprecated, use RemoveTag_Entity instead. Removes a Tag from an entity. | 已弃用，请改用 RemoveTag_Entity。从实体移除标签。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "RemoveMassTag(Deprecated)", meta = (DeprecatedFunction, DeprecationMessage = "Use RemoveTag_Entity instead.", DefaultToSelf = "WorldContext"))
	static void RemoveTag(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* TagType);

	/**
	 * Deprecated, use HasTag_Template instead. Checks if Template Data contains a specific Tag. | 已弃用，请改用 HasTag_Template。检查模板数据是否包含指定标签。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "HasMassTag_Template(Deprecated)", BlueprintPure, meta = (DeprecatedFunction, DeprecationMessage = "Use HasTag_Template instead."))
	static bool HasTag_TemplateData(UPARAM(ref) const FEntityTemplateData& TemplateData, UScriptStruct* TagType);

	/**
	 * Deprecated, use AddTag_Template instead. Adds a Tag to Template Data. | 已弃用，请改用 AddTag_Template。向模板数据添加标签。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "AddMassTag_Template(Deprecated)", meta = (DeprecatedFunction, DeprecationMessage = "Use AddTag_Template instead."))
	static void AddTag_TemplateData(UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* TagType);

	/**
	 * Deprecated, use RemoveTag_Template instead. Removes a Tag from Template Data. | 已弃用，请改用 RemoveTag_Template。从模板数据移除标签。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "RemoveMassTag_Template(Deprecated)", meta = (DeprecatedFunction, DeprecationMessage = "Use RemoveTag_Template instead."))
	static void RemoveTag_TemplateData(UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* TagType);

	//———————————————————Fragment Ops

	/**
	 * Deprecated, use HasFragment_Entity_Unified instead. Checks if an entity has a specific Fragment. | 已弃用，请改用 HasFragment_Entity_Unified。检查实体是否拥有指定片段。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "HasMassFragment(Deprecated)", BlueprintPure, meta = (DeprecatedFunction, DeprecationMessage = "Use HasFragment_Entity_Unified instead.", DefaultToSelf = "WorldContext"))
	static bool HasFragment(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType);

	/**
	 * Deprecated, use RemoveFragment_Entity_Unified instead. Removes a Fragment from an entity. | 已弃用，请改用 RemoveFragment_Entity_Unified。从实体移除片段。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "RemoveMassFragment(Deprecated)", meta = (DeprecatedFunction, DeprecationMessage = "Use RemoveFragment_Entity_Unified instead.", DefaultToSelf = "WorldContext"))
	static bool RemoveFragment(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType);

	/**
	 * Deprecated, use GetFragment_Entity_Unified instead. Gets a Fragment value from an entity. | 已弃用，请改用 GetFragment_Entity_Unified。从实体读取片段值。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintPure, CustomThunk, BlueprintInternalUseOnly, meta = (DeprecatedFunction, DeprecationMessage = "Use GetFragment_Entity_Unified instead.", DefaultToSelf = "WorldContext", CustomStructureParam = "OutFragment", AutoCreateRefTerm = "OutFragment"))
	static void GetFragment(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType, FGenericStruct& OutFragment, bool& bSuccess);
	DECLARE_FUNCTION(execGetFragment);

	/**
	 * Deprecated, use SetFragment_Entity_Unified instead. Sets a Fragment value on an entity. | 已弃用，请改用 SetFragment_Entity_Unified。在实体上设置片段值。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", CustomThunk, BlueprintInternalUseOnly, meta = (DeprecatedFunction, DeprecationMessage = "Use SetFragment_Entity_Unified instead.", DefaultToSelf = "WorldContext", CustomStructureParam = "InFragment", AutoCreateRefTerm = "InFragment"))
	static void SetFragment(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType, const FGenericStruct& InFragment, bool& bSuccess);
	DECLARE_FUNCTION(execSetFragment);

	/**
	 * Deprecated, use HasFragment_Template_Unified instead. Checks if Template Data contains a specific Fragment. | 已弃用，请改用 HasFragment_Template_Unified。检查模板数据是否包含指定片段。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "HasMassFragment_Template(Deprecated)", BlueprintPure, meta = (DeprecatedFunction, DeprecationMessage = "Use HasFragment_Template_Unified instead."))
	static bool HasFragment_TemplateData(UPARAM(ref) const FEntityTemplateData& TemplateData, UScriptStruct* FragmentType);

	/**
	 * Deprecated, use RemoveFragment_Template_Unified instead. Removes a Fragment from Template Data. | 已弃用，请改用 RemoveFragment_Template_Unified。从模板数据移除片段。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "RemoveMassFragment_Template(Deprecated)", meta = (DeprecatedFunction, DeprecationMessage = "Use RemoveFragment_Template_Unified instead."))
	static void RemoveFragmentInTemplate(UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* FragmentType);

	/**
	 * Deprecated, use GetFragment_Template_Unified instead. Gets a Fragment value from Template Data. | 已弃用，请改用 GetFragment_Template_Unified。从模板数据读取片段值。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintPure, CustomThunk, BlueprintInternalUseOnly, meta = (DeprecatedFunction, DeprecationMessage = "Use GetFragment_Template_Unified instead.", CustomStructureParam = "OutFragment", AutoCreateRefTerm = "OutFragment"))
	static void GetFragmentFromTemplate(UPARAM(ref) const FEntityTemplateData& TemplateData, UScriptStruct* FragmentType, FGenericStruct& OutFragment, bool& bSuccess);
	DECLARE_FUNCTION(execGetFragmentFromTemplate);

	/**
	 * Deprecated, use SetFragment_Template_Unified instead. Sets a Fragment value in Template Data. | 已弃用，请改用 SetFragment_Template_Unified。在模板数据中设置片段值。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", CustomThunk, BlueprintInternalUseOnly, meta = (DeprecatedFunction, DeprecationMessage = "Use SetFragment_Template_Unified instead.", DefaultToSelf = "WorldContext", CustomStructureParam = "InFragment", AutoCreateRefTerm = "InFragment"))
	static void SetFragmentInTemplate(UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* FragmentType, const FGenericStruct& InFragment);
	DECLARE_FUNCTION(execSetFragmentInTemplate);

	//———————————————————SharedFragment Ops

	// Missing HasSharedFragment

	/**
	 * Deprecated, use RemoveFragment_Entity_Unified instead. Removes a Shared Fragment from an entity. | 已弃用，请改用 RemoveFragment_Entity_Unified。从实体移除共享片段。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "RemoveSharedFragment(Deprecated)", meta = (DeprecatedFunction, DeprecationMessage = "Use RemoveFragment_Entity_Unified instead.", DefaultToSelf = "WorldContext"))
	static bool RemoveSharedFragment(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType);

	/**
	 * Deprecated, use GetFragment_Entity_Unified instead. Gets a Shared Fragment value from an entity. | 已弃用，请改用 GetFragment_Entity_Unified。从实体读取共享片段值。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintPure, CustomThunk, BlueprintInternalUseOnly, meta = (DeprecatedFunction, DeprecationMessage = "Use GetFragment_Entity_Unified instead.", DefaultToSelf = "WorldContext", CustomStructureParam = "OutFragment", AutoCreateRefTerm = "OutFragment"))
	static void GetSharedFragment(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType, FGenericStruct& OutFragment, bool& bSuccess);
	DECLARE_FUNCTION(execGetSharedFragment);

	/**
	 * Deprecated, use SetFragment_Entity_Unified instead. Sets a Shared Fragment value on an entity. | 已弃用，请改用 SetFragment_Entity_Unified。在实体上设置共享片段值。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", CustomThunk, BlueprintInternalUseOnly, meta = (DeprecatedFunction, DeprecationMessage = "Use SetFragment_Entity_Unified instead.", DefaultToSelf = "WorldContext", CustomStructureParam = "InFragment", AutoCreateRefTerm = "InFragment"))
	static void SetSharedFragment(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType, const FGenericStruct& InFragment, bool& bSuccess);
	DECLARE_FUNCTION(execSetSharedFragment);

	// Missing HasSharedFragmentInTemplate

	/**
	 * Deprecated, use RemoveFragment_Template_Unified instead. Removes a Shared Fragment from Template Data. | 已弃用，请改用 RemoveFragment_Template_Unified。从模板数据移除共享片段。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "RemoveSharedFragment_Template(Deprecated)", meta = (DeprecatedFunction, DeprecationMessage = "Use RemoveFragment_Template_Unified instead.", DefaultToSelf = "WorldContext"))
	static void RemoveSharedFragmentInTemplate(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* FragmentType);

	// Missing GetSharedFragmentInTemplate

	/**
	 * Deprecated, use SetFragment_Template_Unified instead. Sets a Shared Fragment value in Template Data. | 已弃用，请改用 SetFragment_Template_Unified。在模板数据中设置共享片段值。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", CustomThunk, BlueprintInternalUseOnly, meta = (DeprecatedFunction, DeprecationMessage = "Use SetFragment_Template_Unified instead.", DefaultToSelf = "WorldContext", CustomStructureParam = "InFragment", AutoCreateRefTerm = "InFragment"))
	static void SetSharedFragmentInTemplate(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* FragmentType, const FGenericStruct& InFragment);
	DECLARE_FUNCTION(execSetSharedFragmentInTemplate);


	//———————————————————ConstSharedFragment Ops

	// Missing HasConstSharedFragment

	/**
	 * Deprecated, use RemoveFragment_Entity_Unified instead. Removes a Const Shared Fragment from an entity. | 已弃用，请改用 RemoveFragment_Entity_Unified。从实体移除常量共享片段。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "RemoveConstSharedFragment(Deprecated)", meta = (DeprecatedFunction, DeprecationMessage = "Use RemoveFragment_Entity_Unified instead.", DefaultToSelf = "WorldContext"))
	static bool RemoveConstSharedFragment(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType);

	/**
	 * Deprecated, use GetFragment_Entity_Unified instead. Gets a Const Shared Fragment value from an entity. | 已弃用，请改用 GetFragment_Entity_Unified。从实体读取常量共享片段值。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintPure, CustomThunk, BlueprintInternalUseOnly, meta = (DeprecatedFunction, DeprecationMessage = "Use GetFragment_Entity_Unified instead.", DefaultToSelf = "WorldContext", CustomStructureParam = "OutFragment", AutoCreateRefTerm = "OutFragment"))
	static void GetConstSharedFragment(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType, FGenericStruct& OutFragment, bool& bSuccess);
	DECLARE_FUNCTION(execGetConstSharedFragment);

	/**
	 * Deprecated, use SetFragment_Entity_Unified instead. Sets a Const Shared Fragment value on an entity. | 已弃用，请改用 SetFragment_Entity_Unified。在实体上设置常量共享片段值。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", CustomThunk, BlueprintInternalUseOnly, meta = (DeprecatedFunction, DeprecationMessage = "Use SetFragment_Entity_Unified instead.", DefaultToSelf = "WorldContext", CustomStructureParam = "InFragment", AutoCreateRefTerm = "InFragment"))
	static void SetConstSharedFragment(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType, const FGenericStruct& InFragment, bool& bSuccess);
	DECLARE_FUNCTION(execSetConstSharedFragment);

	// Missing HasSharedFragmentInTemplate

	/**
	 * Deprecated, use RemoveFragment_Template_Unified instead. Removes a Const Shared Fragment from Template Data. | 已弃用，请改用 RemoveFragment_Template_Unified。从模板数据移除常量共享片段。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "RemoveConstSharedFragment_Template(Deprecated)", meta = (DeprecatedFunction, DeprecationMessage = "Use RemoveFragment_Template_Unified instead.", DefaultToSelf = "WorldContext"))
	static void RemoveConstSharedFragmentInTemplate(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* FragmentType);

	// Missing GetSharedFragmentInTemplate

	/**
	 * Deprecated, use SetFragment_Template_Unified instead. Sets a Const Shared Fragment value in Template Data. | 已弃用，请改用 SetFragment_Template_Unified。在模板数据中设置常量共享片段值。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", CustomThunk, BlueprintInternalUseOnly, meta = (DeprecatedFunction, DeprecationMessage = "Use SetFragment_Template_Unified instead.", DefaultToSelf = "WorldContext", CustomStructureParam = "InFragment", AutoCreateRefTerm = "InFragment"))
	static void SetConstSharedFragmentInTemplate(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* FragmentType, const FGenericStruct& InFragment);
	DECLARE_FUNCTION(execSetConstSharedFragmentInTemplate);

	//———————————————————Flag Ops

	// --- Entity Flag Renames ---

	/**
	 * Deprecated, use HasFlag_Entity instead. Checks a flag on an entity. | 已弃用，请改用 HasFlag_Entity。检查实体上的旗标。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "HasEntityFlag(Deprecated)", BlueprintPure, meta = (DeprecatedFunction, DeprecationMessage = "Use HasFlag_Entity instead.", DefaultToSelf = "WorldContext"))
	static bool HasEntityFlag(const UObject* WorldContext, const FEntityHandle& EntityHandle, EEntityFlags FlagToTest);

	/**
	 * Deprecated, use ClearFlag_Entity instead. Clears a flag on an entity. | 已弃用，请改用 ClearFlag_Entity。清除实体上的旗标。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "ClearEntityFlag(Deprecated)", meta = (DeprecatedFunction, DeprecationMessage = "Use ClearFlag_Entity instead.", DefaultToSelf = "WorldContext"))
	static bool ClearEntityFlag(const UObject* WorldContext, const FEntityHandle& EntityHandle, EEntityFlags FlagToClear);

	/**
	 * Deprecated, use SetFlag_Entity instead. Sets a flag on an entity. | 已弃用，请改用 SetFlag_Entity。设置实体上的旗标。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "SetEntityFlag(Deprecated)", meta = (DeprecatedFunction, DeprecationMessage = "Use SetFlag_Entity instead.", DefaultToSelf = "WorldContext"))
	static bool SetEntityFlag(const UObject* WorldContext, const FEntityHandle& EntityHandle, EEntityFlags FlagToSet);

	// --- Template Data Renames ---

	/**
	 * Deprecated, use HasFlag_Template instead. Checks a flag in Template Data. | 已弃用，请改用 HasFlag_Template。检查模板数据中的旗标。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "HasEntityFlag_Template(Deprecated)", BlueprintPure, meta = (DeprecatedFunction, DeprecationMessage = "Use HasFlag_Template instead."))
	static bool HasTemplateFlag(UPARAM(ref) const FEntityTemplateData& TemplateData, EEntityFlags FlagToTest);

	/**
	 * Deprecated, use ClearFlag_Template instead. Clears a flag in Template Data. | 已弃用，请改用 ClearFlag_Template。清除模板数据中的旗标。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "ClearEntityFlag_Template(Deprecated)", meta = (DeprecatedFunction, DeprecationMessage = "Use ClearFlag_Template instead."))
	static void ClearTemplateFlag(UPARAM(ref) FEntityTemplateData& TemplateData, EEntityFlags FlagToClear);

	/**
	 * Deprecated, use SetFlag_Template instead. Sets a flag in Template Data. | 已弃用，请改用 SetFlag_Template。设置模板数据中的旗标。
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|ZDeprecated", BlueprintInternalUseOnly, DisplayName = "SetEntityFlag_Template(Deprecated)", meta = (DeprecatedFunction, DeprecationMessage = "Use SetFlag_Template instead."))
	static void SetTemplateFlag(UPARAM(ref) FEntityTemplateData& TemplateData, EEntityFlags FlagToSet);

};