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
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Misc", meta = (DefaultToSelf = "WorldContext", DisplayName = "Flush Mass Commands", Keywords = "flush mass commands deferred"))
	static void FlushMassCommands(const UObject* WorldContext);

	//================ Entity Operations																		========

	/**
	 * Checks if the provided entity handle refers to a valid and active entity.
	 * @param EntityHandle  The handle of the entity to check
	 * @return  True if the entity is valid and active, false otherwise
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", BlueprintPure, meta = (DefaultToSelf = "WorldContext", DisplayName = "IsValid (EntityHandle)", Keywords = "valid isvalid mass entity check active exists"))
	static bool IsValid(const UObject* WorldContext, const FEntityHandle& EntityHandle);

	/**
	 * Returns true if both entity handles refer to the same entity.
	 * @param A  First handle to compare
	 * @param B  Second handle to compare
	 * @return  True if A and B identify the same entity
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", BlueprintPure, meta = (DisplayName = "Equal (EntityHandle)", CompactNodeTitle = "==", Keywords = "equal same compare entity handle =="))
	static bool EqualEqual_EntityHandle(const FEntityHandle& A, const FEntityHandle& B);

	/**
	 * Returns true if the entity handles refer to different entities.
	 * @param A  First handle to compare
	 * @param B  Second handle to compare
	 * @return  True if A and B identify different entities
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", BlueprintPure, meta = (DisplayName = "Not Equal (EntityHandle)", CompactNodeTitle = "!=", Keywords = "not equal different compare entity handle !="))
	static bool NotEqual_EntityHandle(const FEntityHandle& A, const FEntityHandle& B);

	//———————— Destroy.Entity																						————

	/**
	 * Destroys a specific entity. In deferred mode the destruction is queued in the command buffer and applied on flush.
	 * @param EntityHandle  The handle of the entity to destroy
	 * @param bDeferred  If true, the destruction is queued via the command buffer, otherwise it happens immediately
	 * @param OnFinished  Optional delegate executed when the operation completes (immediately or after deferred flush)
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", meta = (DefaultToSelf = "WorldContext", DisplayName = "Destroy Entity", Keywords = "destroy delete remove kill mass entity", AutoCreateRefTerm = "OnFinished"))
	static void DestroyEntity(const UObject* WorldContext, const FEntityHandle& EntityHandle, const bool bDeferred, const FOnMassDeferredFinished OnFinished);

	/**
	 * Destroys a batch of entities in one call. In deferred mode the whole batch is queued and applied on flush.
	 * @param EntityHandles  Array of entity handles to destroy
	 * @param bDeferred  If true, the destruction is queued via the command buffer, otherwise it happens immediately
	 * @param OnFinished  Optional delegate executed for EACH entity when the operation completes
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", meta = (DefaultToSelf = "WorldContext", DisplayName = "Destroy Entities", Keywords = "destroy delete remove kill batch mass entity array", AutoCreateRefTerm = "OnFinished"))
	static void DestroyEntities(const UObject* WorldContext, const TArray<FEntityHandle>& EntityHandles, const bool bDeferred, const FOnMassDeferredFinished OnFinished);

	//================ Entity Building																			========

	/**
	 * Builds a single entity based on the provided template data.
	 * In deferred mode the entity handle is reserved immediately and the entity is fully created on flush, so the returned handle is usable right away.
	 * @param TemplateData  The template data defining the entity's composition and initial values
	 * @param bDeferred  If true, creation is queued via the command buffer, otherwise it happens immediately
	 * @param OnFinished  Optional delegate executed when the operation completes
	 * @return  The handle to the newly created (or reserved) entity
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", meta = (DefaultToSelf = "WorldContext", DisplayName = "Build Entity From Template Data", Keywords = "spawn create make construct build mass entity template", AutoCreateRefTerm = "OnFinished"))
	static FEntityHandle BuildEntityFromTemplateData(const UObject* WorldContext, UPARAM(ref) const FEntityTemplateData& TemplateData, const bool bDeferred, const FOnMassDeferredFinished OnFinished);

	/**
	 * Builds multiple copies of an entity from one template data entry.
	 * In deferred mode all handles are reserved immediately and the entities are created on flush.
	 * @param Quantity  The number of entities to spawn
	 * @param TemplateData  The template data defining the entities' composition and initial values
	 * @param bDeferred  If true, creation is queued via the command buffer, otherwise it happens immediately
	 * @param OnFinished  Optional delegate executed for EACH entity when the operation completes
	 * @return  An array of handles to the newly created (or reserved) entities
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", meta = (DefaultToSelf = "WorldContext", DisplayName = "Build Entities From Template Data", Keywords = "spawn create make construct build batch mass entity template array", AutoCreateRefTerm = "OnFinished"))
	static TArray<FEntityHandle> BuildEntitiesFromTemplateData(const UObject* WorldContext, int32 Quantity, UPARAM(ref) const FEntityTemplateData& TemplateData, const bool bDeferred, const FOnMassDeferredFinished OnFinished);

	/**
	 * Builds one entity per template data entry in the provided array, each with its own composition.
	 * In deferred mode all handles are reserved immediately and the entities are created on flush.
	 * @param TemplateDatas  Array of template data, each defining a unique entity's composition and initial values
	 * @param bDeferred  If true, creation is queued via the command buffer, otherwise it happens immediately
	 * @param OnFinished  Optional delegate executed for EACH entity when the operation completes
	 * @return  An array of handles to the newly created (or reserved) entities, one per template
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Entity", meta = (DefaultToSelf = "WorldContext", DisplayName = "Build Entities From Template Data Array", Keywords = "spawn create make construct build batch mass entity template array multiple", AutoCreateRefTerm = "OnFinished"))
	static TArray<FEntityHandle> BuildEntitiesFromTemplateDataArray(const UObject* WorldContext, UPARAM(ref) const TArray<FEntityTemplateData>& TemplateDatas, const bool bDeferred, const FOnMassDeferredFinished OnFinished);

	//================ Entity Querying & BP Processors															========

	/**
	 * Checks if a specific entity matches the provided query criteria.
	 * @param EntityHandle  The entity to check
	 * @param Query  The query rules (All, Any, None tags, fragments and flags)
	 * @return  True if the entity matches the query, false otherwise
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Query", BlueprintPure, meta = (DefaultToSelf = "WorldContext", DisplayName = "Match Entity Query", Keywords = "match query filter check mass entity"))
	static bool MatchEntityQuery(const UObject* WorldContext, const FEntityHandle& EntityHandle, UPARAM(ref) const FEntityQuery& Query);

	/**
	 * Splits an array of entity handles into matching and unmatching arrays based on the provided query.
	 * Invalid entities are placed into the unmatching array.
	 * @param EntityHandles  The entities to test against the query
	 * @param Query  The query rules (All, Any, None tags, fragments and flags)
	 * @param MatchingHandles  Output array of entities that match the query
	 * @param UnmatchingHandles  Output array of entities that do NOT match the query (or are invalid)
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Query", meta = (DefaultToSelf = "WorldContext", DisplayName = "Match Entities Query", Keywords = "match query filter check split partition mass entity entities array"))
	static void MatchEntitiesQuery(const UObject* WorldContext, const TArray<FEntityHandle>& EntityHandles, UPARAM(ref) const FEntityQuery& Query, TArray<FEntityHandle>& MatchingHandles, TArray<FEntityHandle>& UnmatchingHandles);

	/**
	 * Counts how many entities in the world match the provided query.
	 * @param Query  The query rules
	 * @return  The number of matching entities
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Query", meta = (DefaultToSelf = "WorldContext", DisplayName = "Get Num Matching Entities", Keywords = "get count num number query filter mass entity entities"))
	static int32 GetNumMatchingEntities(const UObject* WorldContext, UPARAM(ref) const FEntityQuery& Query);

	/**
	 * Retrieves all entities that match the provided query.
	 * Warning: can return a very large array and hurt performance, prefer Get Num Matching Entities or the ForEach loop for prototyping only.
	 * @param Query  The query rules
	 * @return  An array of handles for all matching entities
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Query", meta = (DefaultToSelf = "WorldContext", DisplayName = "Get Matching Entities", Keywords = "get find query filter mass entity entities array list"))
	static TArray<FEntityHandle> GetMatchingEntities(const UObject* WorldContext, UPARAM(ref) const FEntityQuery& Query);

	/**
	 * Begins a ForEach iteration over entities matching the Query.
	 * Stores the entity list on the subsystem and returns a cursor ID.
	 * Used internally by the ForEachMatchingEntities K2Node.
	 * @param Query  The query rules selecting the entities to iterate
	 * @return  Cursor ID to pass to AdvanceEntityForEach
	 */
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "MassAPI|Query", meta = (DefaultToSelf = "WorldContext"))
	static int32 BeginEntityForEach(const UObject* WorldContext, UPARAM(ref) const FEntityQuery& Query);

	/**
	 * Advances the ForEach cursor. Returns true and populates OutElement and OutIndex
	 * when a next entity exists. Returns false once iteration is complete and cleans up the cursor state automatically.
	 * Used internally by the ForEachMatchingEntities K2Node.
	 * @param IterId  Cursor ID returned by BeginEntityForEach
	 * @param OutElement  Output: handle of the current entity in this step
	 * @param OutIndex  Output: zero-based iteration index of the current entity
	 * @return  True if a new element was fetched, false when iteration is finished
	 */
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "MassAPI|Query", meta = (DefaultToSelf = "WorldContext"))
	static bool AdvanceEntityForEach(const UObject* WorldContext, int32 IterId, FEntityHandle& OutElement, int32& OutIndex);

	/**
	 * Begins a ForEach iteration over a TArray of entity handles.
	 * Copies the array and returns a cursor ID.
	 * Used internally by the ForEachEntityHandle K2Node.
	 * @param Array  The entity handle array to iterate
	 * @return  Cursor ID to pass to AdvanceEntityHandleArrayForEach
	 */
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "MassAPI|Query", meta = (DefaultToSelf = "WorldContext"))
	static int32 BeginEntityHandleArrayForEach(const UObject* WorldContext, const TArray<FEntityHandle>& Array);

	/**
	 * Advances the entity handle array ForEach cursor. Same semantics as AdvanceEntityForEach.
	 * Used internally by the ForEachEntityHandle K2Node.
	 * @param IterId  Cursor ID returned by BeginEntityHandleArrayForEach
	 * @param OutElement  Output: handle of the current entity in this step
	 * @param OutIndex  Output: zero-based iteration index of the current entity
	 * @return  True if a new element was fetched, false when iteration is finished
	 */
	UFUNCTION(BlueprintCallable, BlueprintInternalUseOnly, Category = "MassAPI|Query", meta = (DefaultToSelf = "WorldContext"))
	static bool AdvanceEntityHandleArrayForEach(const UObject* WorldContext, int32 IterId, FEntityHandle& OutElement, int32& OutIndex);

	//================ TemplateData Operations																	========

	/**
	 * Converts a Blueprint-defined Entity Template struct into runtime Template Data ready for spawning.
	 * @param Template  The source Blueprint template struct
	 * @return  The compiled entity template data ready for spawning
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Template", meta = (DefaultToSelf = "WorldContext", DisplayName = "Get Template Data", Keywords = "get make retrieve template data mass"))
	static FEntityTemplateData GetTemplateData(const UObject* WorldContext, UPARAM(ref) const FEntityTemplate& Template);

	/**
	 * Auto-cast converter that transforms a Template struct into runtime Template Data.
	 * @param Template  The source template
	 * @return  The converted template data
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Template", BlueprintPure, meta = (DefaultToSelf = "WorldContext", DisplayName = "Template To Template Data", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast template data mass auto"))
	static FEntityTemplateData Conv_TemplateToTemplateData(const UObject* WorldContext, UPARAM(ref) const FEntityTemplate& Template);

	/**
	 * Checks if the template data is empty or invalid.
	 * @param TemplateData  The template data to check
	 * @return  True if the data is empty or invalid, false otherwise
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Template", BlueprintPure, meta = (DisplayName = "IsEmpty (TemplateData)", Keywords = "check is empty valid template data mass"))
	static bool IsEmpty_TemplateData(UPARAM(ref) const FEntityTemplateData& TemplateData);

	//================ Entity Snapshot Operations																========

	/**
	 * Takes a snapshot of a live entity's full composition and returns it as a Blueprint-friendly FEntityTemplate.
	 * Captures all tags, fragments with current values, shared fragments, const shared fragments and flags.
	 * FEntityFlagFragment is decomposed into the Flags array for round-trip compatibility with GetTemplateData.
	 * @param EntityHandle  The entity to snapshot
	 * @param bSuccess  Output: true if the snapshot succeeded (entity valid and read)
	 * @return  An FEntityTemplate populated with the entity's current composition and values
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Template", meta = (DefaultToSelf = "WorldContext", DisplayName = "Make Template Data From Entity", Keywords = "make snapshot read capture entity template composition mass"))
	static FEntityTemplate MakeTemplateDataFromEntity(const UObject* WorldContext, const FEntityHandle& EntityHandle, bool& bSuccess);

	/**
	 * Takes a snapshot of multiple live entities' compositions and returns them as Blueprint-friendly FEntityTemplates.
	 * Invalid entities are skipped with a warning logged, so the result array may be shorter than the input.
	 * @param EntityHandles  The array of entity handles to snapshot
	 * @return  An array of FEntityTemplate structs, one per valid input entity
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
	 * @param InDouble  The double value to convert
	 * @return  The value as a float
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Math", BlueprintPure, meta = (DisplayName = "To Float (Double)", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast float double mass auto"))
	static float Conv_DoubleToFloat(double InDouble);

	/**
	 * Auto-cast converter from FVector to FVector3f (double to float precision).
	 * @param InVector  The vector to convert
	 * @return  The single-precision vector
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Math", BlueprintPure, meta = (DisplayName = "To Vector3f (Vector)", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast vector vector3f mass auto"))
	static FVector3f Conv_VectorToVector3f(FVector InVector);

	/**
	 * Auto-cast converter from FQuat to FQuat4f (double to float precision).
	 * @param InQuat  The quaternion to convert
	 * @return  The single-precision quaternion
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Math", BlueprintPure, meta = (DisplayName = "To Quat4f (Quat)", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast quat quat4f mass auto"))
	static FQuat4f Conv_QuatToQuat4f(FQuat InQuat);

	/**
	 * Auto-cast converter from FRotator to FRotator3f (double to float precision).
	 * @param InRotator  The rotator to convert
	 * @return  The single-precision rotator
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Math", BlueprintPure, meta = (DisplayName = "To Rotator3f (Rotator)", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast rotator rotator3f mass auto"))
	static FRotator3f Conv_RotatorToRotator3f(FRotator InRotator);

	/**
	 * Auto-cast converter from FTransform to FTransform3f (double to float precision).
	 * @param InTransform  The transform to convert
	 * @return  The single-precision transform
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Math", BlueprintPure, meta = (DisplayName = "To Transform3f (Transform)", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast transform transform3f mass auto"))
	static FTransform3f Conv_TransformToTransform3f(FTransform InTransform);

	/**
	 * Auto-cast converter from FVector2D to FVector2f (double to float precision).
	 * @param InVector2D  The 2D vector to convert
	 * @return  The single-precision 2D vector
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Math", BlueprintPure, meta = (DisplayName = "To Vector2f (Vector2D)", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast vector2d vector2f mass auto"))
	static FVector2f Conv_Vector2DToVector2f(FVector2D InVector2D);

	/**
	 * Auto-cast converter from FVector4 to FVector4f (double to float precision).
	 * @param InVector4  The 4D vector to convert
	 * @return  The single-precision 4D vector
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Math", BlueprintPure, meta = (DisplayName = "To Vector4f (Vector4)", CompactNodeTitle = "->", BlueprintAutocast, Keywords = "convert cast vector4 vector4f mass auto"))
	static FVector4f Conv_Vector4ToVector4f(FVector4 InVector4);


	//================ Fragment Operations																		========

	//———————— Set.Fragment.Entity (Unified for Fragment/SharedFragment/ConstSharedFragment)								————

	/**
	 * Unified function to set a Fragment, SharedFragment or ConstSharedFragment on an entity.
	 * The node automatically adapts to the type of struct connected to InFragment.
	 * @param EntityHandle  The entity to modify
	 * @param FragmentType  The script struct of the fragment
	 * @param InFragment  The value to set, wildcard struct pin
	 * @param bDeferred  If true, the operation is queued via the command buffer
	 * @param bSuccess  Output: true if the operation succeeded
	 * @param OnFinished  Optional delegate executed when the operation completes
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
	 * @param TemplateData  The template data to modify, edited in place
	 * @param FragmentType  The script struct of the fragment
	 * @param InFragment  The value to set, wildcard struct pin
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", CustomThunk, BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", CustomStructureParam = "InFragment", AutoCreateRefTerm = "InFragment", Keywords = "set add update fragment shared const unified template mass value"))
	static void SetFragment_Template_Unified(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* FragmentType, const FGenericStruct& InFragment);

	static void Generic_SetFragment_Template_Unified(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* FragmentType, const void* InFragmentPtr);
	DECLARE_FUNCTION(execSetFragment_Template_Unified);

	//———————— Get.Fragment.Entity (Unified for Fragment/SharedFragment/ConstSharedFragment)								————

	/**
	 * Unified function to retrieve a Fragment, SharedFragment or ConstSharedFragment from an entity.
	 * @param EntityHandle  The entity to read from
	 * @param FragmentType  The script struct of the fragment to retrieve
	 * @param OutFragment  Output: struct holding the retrieved data, wildcard pin
	 * @param bSuccess  Output: true if the fragment was found and retrieved
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintPure, CustomThunk, BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", CustomStructureParam = "OutFragment", AutoCreateRefTerm = "OutFragment", Keywords = "get read retrieve getfragment gf mass entity fragment shared const unified value"))
	static void GetFragment_Entity_Unified(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType, FGenericStruct& OutFragment, bool& bSuccess);

	static void Generic_GetFragment_Entity_Unified(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType, void* OutFragmentPtr, bool& bSuccess);
	DECLARE_FUNCTION(execGetFragment_Entity_Unified);

	//———————— Get.Fragment.Template																				————

	/**
	 * Unified function to retrieve a Fragment, SharedFragment or ConstSharedFragment from Template Data.
	 * @param TemplateData  The template data to read from
	 * @param FragmentType  The script struct of the fragment to retrieve
	 * @param OutFragment  Output: struct holding the retrieved data, wildcard pin
	 * @param bSuccess  Output: true if the fragment was found
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintPure, CustomThunk, BlueprintInternalUseOnly, meta = (CustomStructureParam = "OutFragment", AutoCreateRefTerm = "OutFragment", Keywords = "get read retrieve fragment shared const unified template mass value"))
	static void GetFragment_Template_Unified(UPARAM(ref) const FEntityTemplateData& TemplateData, UScriptStruct* FragmentType, FGenericStruct& OutFragment, bool& bSuccess);

	static void Generic_GetFragment_Template_Unified(UPARAM(ref) const FEntityTemplateData& TemplateData, UScriptStruct* FragmentType, void* OutFragmentPtr, bool& bSuccess);
	DECLARE_FUNCTION(execGetFragment_Template_Unified);

	//———————— Remove.Fragment.Entity (Unified for Fragment/SharedFragment/ConstSharedFragment)							————

	/**
	 * Removes a Fragment, SharedFragment or ConstSharedFragment from an entity.
	 * @param EntityHandle  The entity to modify
	 * @param FragmentType  The type of fragment to remove
	 * @param bDeferred  If true, the operation is queued via the command buffer
	 * @param OnFinished  Optional delegate executed when the operation completes
	 * @return  True if the fragment was successfully removed, false otherwise
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "remove delete clear fragment mass entity"))
	static bool RemoveFragment_Entity_Unified(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType, bool bDeferred, FOnMassDeferredFinished OnFinished);

	//———————— Remove.Fragment.Template (Unified for Fragment/SharedFragment/ConstSharedFragment)					————

	/**
	 * Removes a Fragment, SharedFragment or ConstSharedFragment from Template Data.
	 * @param TemplateData  The template data to modify, edited in place
	 * @param FragmentType  The type of fragment to remove
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "remove delete clear fragment shared const unified template mass"))
	static void RemoveFragment_Template_Unified(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* FragmentType);

	//———————— Has.Fragment.Entity																							————

	/**
	 * Checks if an entity has a specific Fragment, SharedFragment or ConstSharedFragment.
	 * @param EntityHandle  The entity to check
	 * @param FragmentType  The type of fragment to check for
	 * @return  True if the entity has the fragment, false otherwise
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, BlueprintPure, meta = (DefaultToSelf = "WorldContext", Keywords = "has check exist fragment shared const unified mass entity"))
	static bool HasFragment_Entity_Unified(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* FragmentType);

	//———————— Has.Fragment.Template																				————

	/**
	 * Checks if Template Data contains a specific Fragment, SharedFragment or ConstSharedFragment.
	 * @param TemplateData  The template data to check
	 * @param FragmentType  The type of fragment to check for
	 * @return  True if the template contains the fragment, false otherwise
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, BlueprintPure, meta = (DefaultToSelf = "WorldContext", Keywords = "has check exist fragment shared const unified template mass"))
	static bool HasFragment_Template_Unified(UPARAM(ref) const FEntityTemplateData& TemplateData, UScriptStruct* FragmentType);

	//================ Tag Operations																			========

	//———————— Add.Tag.Entity																								————

	/**
	 * Adds a Tag to an entity. Adding a tag the entity already has is a no-op.
	 * @param EntityHandle  The entity to modify
	 * @param TagType  The type of tag to add
	 * @param bDeferred  If true, the operation is queued via the command buffer
	 * @param OnFinished  Optional delegate executed when the operation completes
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "add set tag mass entity"))
	static void AddTag_Entity(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* TagType, bool bDeferred, FOnMassDeferredFinished OnFinished);

	//———————— Add.Tag.Template																						————

	/**
	 * Adds a Tag to Template Data, edited in place. Adding an existing tag is a no-op.
	 * @param TemplateData  The template data to modify
	 * @param TagType  The type of tag to add
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, meta = (Keywords = "add set tag template mass"))
	static void AddTag_Template(UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* TagType);

	//———————— Remove.Tag.Entity																							————

	/**
	 * Removes a Tag from an entity. Removing a tag the entity does not have is a no-op.
	 * @param EntityHandle  The entity to modify
	 * @param TagType  The type of tag to remove
	 * @param bDeferred  If true, the operation is queued via the command buffer
	 * @param OnFinished  Optional delegate executed when the operation completes
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "remove delete clear tag mass entity"))
	static void RemoveTag_Entity(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* TagType, bool bDeferred, FOnMassDeferredFinished OnFinished);

	//———————— Remove.Tag.Template																					————

	/**
	 * Removes a Tag from Template Data, edited in place. Removing an absent tag is a no-op.
	 * @param TemplateData  The template data to modify
	 * @param TagType  The type of tag to remove
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, meta = (Keywords = "remove delete clear tag template mass"))
	static void RemoveTag_Template(UPARAM(ref) FEntityTemplateData& TemplateData, UScriptStruct* TagType);

	//———————— Has.Tag.Entity																								————

	/**
	 * Checks if an entity has a specific Tag.
	 * @param EntityHandle  The entity to check
	 * @param TagType  The type of tag to check for
	 * @return  True if the entity has the tag, false otherwise
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, BlueprintPure, meta = (DefaultToSelf = "WorldContext", Keywords = "has check exist tag mass entity"))
	static bool HasTag_Entity(const UObject* WorldContext, const FEntityHandle& EntityHandle, UScriptStruct* TagType);

	//———————— Has.Tag.Template																						————

	/**
	 * Checks if Template Data contains a specific Tag.
	 * @param TemplateData  The template data to check
	 * @param TagType  The type of tag to check for
	 * @return  True if the template contains the tag, false otherwise
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Composition", BlueprintInternalUseOnly, BlueprintPure, meta = (DefaultToSelf = "WorldContext", Keywords = "has check exist tag template mass"))
	static bool HasTag_Template(UPARAM(ref) const FEntityTemplateData& TemplateData, UScriptStruct* TagType);

	//================ Flag Operations																			========

	//———————— Has.Flag.Entity																								————

	/**
	 * Checks if a specific Entity Flag is set on an entity.
	 * Requires the entity to carry FEntityFlagFragment (add it via the entity template).
	 * @param EntityHandle  The entity to check
	 * @param FlagToTest  The flag enum value to check for
	 * @return  True if the flag is set, false otherwise
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, BlueprintPure, meta = (DefaultToSelf = "WorldContext", Keywords = "has check exist flag bitmask mass entity"))
	static bool HasFlag_Entity(const UObject* WorldContext, const FEntityHandle& EntityHandle, EEntityFlags FlagToTest);

	//———————— Has.Flag.Template																					————

	/**
	 * Checks if a specific Entity Flag is set in Template Data.
	 * Requires the template to contain FEntityFlagFragment, otherwise returns false.
	 * @param TemplateData  The template data to check
	 * @param FlagToTest  The flag enum value to check for
	 * @return  True if the flag is set, false otherwise
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, BlueprintPure, meta = (DefaultToSelf = "WorldContext", Keywords = "has check exist flag bitmask template mass"))
	static bool HasFlag_Template(UPARAM(ref) const FEntityTemplateData& TemplateData, EEntityFlags FlagToTest);

	//———————— Get.Flags.Entity																							————

	/**
	 * Retrieves the raw integer bitmask of flags from an entity.
	 * @param WorldContext The context object.
	 * @param EntityHandle The entity to read from.
	 * @return The low 64-bit flag mask (flags 0-63); the high 64 bits are not exposed through this interface.
	 */
	static int64 GetFlag_Entity(const UObject* WorldContext, const FEntityHandle& EntityHandle);

	//———————— Get.Flags.Template																					————

	/**
	 * Retrieves the raw integer bitmask of flags from Template Data.
	 * @param TemplateData The template data to read from.
	 * @return The low 64-bit flag mask (flags 0-63) of the template; the high 64 bits are not exposed through this interface.
	 */
	static int64 GetFlag_Template(UPARAM(ref) const FEntityTemplateData& TemplateData);

	//———————— Set.Flag.Entity																								————

	/**
	 * Sets a specific Entity Flag (bitmask) on an entity.
	 * Requires the entity to carry FEntityFlagFragment (add it via the entity template).
	 * @param EntityHandle  The entity to modify
	 * @param FlagToSet  The flag enum value to set
	 * @param bDeferred  If true, the operation is queued via the command buffer
	 * @param OnFinished  Optional delegate executed when the operation completes
	 * @return  Immediate mode returns the validation result; deferred mode returns true as long as the entity is valid and the enum is in range — a missing flag fragment is silently skipped at flush time
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "set add update flag bitmask mass entity", AutoCreateRefTerm = "OnFinished"))
	static bool SetFlag_Entity(const UObject* WorldContext, const FEntityHandle& EntityHandle, EEntityFlags FlagToSet, bool bDeferred, FOnMassDeferredFinished OnFinished);

	//———————— Set.Flag.Template																					————

	/**
	 * Sets a specific Entity Flag (bitmask) in Template Data, edited in place.
	 * Creates or updates FEntityFlagFragment inside the template as needed.
	 * @param TemplateData  The template data to modify
	 * @param FlagToSet  The flag enum value to set
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "set add update flag bitmask template mass"))
	static void SetFlag_Template(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, EEntityFlags FlagToSet);

	//———————— Clear.Flag.Entity																							————

	/**
	 * Clears a specific Entity Flag on an entity.
	 * Requires the entity to carry FEntityFlagFragment (add it via the entity template).
	 * @param EntityHandle  The entity to modify
	 * @param FlagToClear  The flag enum value to clear
	 * @param bDeferred  If true, the operation is queued via the command buffer
	 * @param OnFinished  Optional delegate executed when the operation completes
	 * @return  Immediate mode returns the validation result; deferred mode returns true as long as the entity is valid and the enum is in range — a missing flag fragment is silently skipped at flush time
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "clear remove delete flag bitmask mass entity", AutoCreateRefTerm = "OnFinished"))
	static bool ClearFlag_Entity(const UObject* WorldContext, const FEntityHandle& EntityHandle, EEntityFlags FlagToClear, bool bDeferred, FOnMassDeferredFinished OnFinished);

	//———————— Clear.Flag.Template																					————

	/**
	 * Clears a specific Entity Flag in Template Data, edited in place.
	 * Writes back unconditionally: when the fragment is missing, a new all-zero
	 * FEntityFlagFragment is added (changing the template composition) — the same
	 * creates-or-updates behavior as SetFlag_Template.
	 * @param TemplateData  The template data to modify
	 * @param FlagToClear  The flag enum value to clear
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "clear remove delete flag bitmask template mass"))
	static void ClearFlag_Template(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, EEntityFlags FlagToClear);

	//================ Flag Operations (FName-Based)                                                            ========

	//———————— Has.Flag.ByName.Entity                                                                           ————

	/**
	 * Checks if a named Entity Flag is set on an entity.
	 * The flag name is resolved through the FName flag registry in MassAPI Flag developer settings,
	 * and the entity must carry FEntityFlagFragment. Returns false for unregistered names or missing fragments.
	 * @param EntityHandle  The entity to check
	 * @param FlagName  Name of the flag to look up in the settings registry
	 * @return  True if the flag is registered and set on the entity
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, BlueprintPure, meta = (DefaultToSelf = "WorldContext", Keywords = "has check exist flag fname mass entity"))
	static bool HasFlag_EntityByName(const UObject* WorldContext, const FEntityHandle& EntityHandle, FName FlagName);

	//———————— Has.Flag.ByName.Template                                                                         ————

	/**
	 * Checks if a named Entity Flag is set in Template Data.
	 * The flag name is resolved through the FName flag registry in MassAPI Flag developer settings,
	 * and the template must contain FEntityFlagFragment. Returns false for unregistered names.
	 * @param TemplateData  The template data to check
	 * @param FlagName  Name of the flag to look up in the settings registry
	 * @return  True if the flag is registered and set in the template
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, BlueprintPure, meta = (Keywords = "has check exist flag fname template mass"))
	static bool HasFlag_TemplateByName(UPARAM(ref) const FEntityTemplateData& TemplateData, FName FlagName);

	//———————— Set.Flag.ByName.Entity                                                                           ————

	/**
	 * Sets a named Entity Flag on an entity.
	 * The flag name is resolved through the FName flag registry in MassAPI Flag developer settings.
	 * Returns false and does nothing when the name is not registered or the entity lacks FEntityFlagFragment.
	 * @param EntityHandle  The entity to modify
	 * @param FlagName  Name of the flag to look up in the settings registry
	 * @param bDeferred  If true, the operation is queued via the command buffer
	 * @param OnFinished  Optional delegate executed when the operation completes
	 * @return  True if the flag was resolved and set
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", AutoCreateRefTerm = "OnFinished", Keywords = "set add update flag fname mass entity"))
	static bool SetFlag_EntityByName(const UObject* WorldContext, const FEntityHandle& EntityHandle, FName FlagName, bool bDeferred, FOnMassDeferredFinished OnFinished);

	//———————— Set.Flag.ByName.Template                                                                         ————

	/**
	 * Sets a named Entity Flag in Template Data, edited in place.
	 * The flag name is resolved through the FName flag registry in MassAPI Flag developer settings.
	 * Does nothing when the name is not registered.
	 * @param TemplateData  The template data to modify
	 * @param FlagName  Name of the flag to look up in the settings registry
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "set add update flag fname template mass"))
	static void SetFlag_TemplateByName(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, FName FlagName);

	//———————— Clear.Flag.ByName.Entity                                                                         ————

	/**
	 * Clears a named Entity Flag on an entity.
	 * The flag name is resolved through the FName flag registry in MassAPI Flag developer settings.
	 * Returns false and does nothing when the name is not registered or the entity lacks FEntityFlagFragment.
	 * @param EntityHandle  The entity to modify
	 * @param FlagName  Name of the flag to look up in the settings registry
	 * @param bDeferred  If true, the operation is queued via the command buffer
	 * @param OnFinished  Optional delegate executed when the operation completes
	 * @return  True if the flag was resolved and cleared
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", AutoCreateRefTerm = "OnFinished", Keywords = "clear remove delete flag fname mass entity"))
	static bool ClearFlag_EntityByName(const UObject* WorldContext, const FEntityHandle& EntityHandle, FName FlagName, bool bDeferred, FOnMassDeferredFinished OnFinished);

	//———————— Clear.Flag.ByName.Template                                                                       ————

	/**
	 * Clears a named Entity Flag in Template Data, edited in place.
	 * The flag name is resolved through the FName flag registry in MassAPI Flag developer settings.
	 * Does nothing when the name is not registered.
	 * @param TemplateData  The template data to modify
	 * @param FlagName  Name of the flag to look up in the settings registry
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|Flag", BlueprintInternalUseOnly, meta = (DefaultToSelf = "WorldContext", Keywords = "clear remove delete flag fname template mass"))
	static void ClearFlag_TemplateByName(const UObject* WorldContext, UPARAM(ref) FEntityTemplateData& TemplateData, FName FlagName);

};