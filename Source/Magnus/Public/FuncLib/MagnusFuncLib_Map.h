/*
* Magnus Utilities
* Author: Ember, All Rights Reserved.
*/

#pragma once

#include "CoreMinimal.h"
#include "UObject/Script.h"
#include "UObject/ObjectMacros.h"
#include "UObject/UnrealType.h"
#include "UObject/ScriptMacros.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "MagnusFuncLib_Map.generated.h"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

UENUM()
enum class EMapTreeContainerType : uint8
{
	NoContainer   UMETA(DisplayName = "None"),
	Array         UMETA(DisplayName = "Array"),
	Map           UMETA(DisplayName = "Map"),
	Set           UMETA(DisplayName = "Set")
};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

UCLASS()
class MAGNUS_API UMagnusNodesFuncLib_MapHelper : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	//———————— GetPair																								————

	/**
	 * Gets the key and value of the entry at the given dense index (internal iteration order) of a Map of any key and value types.
	 * | 读取任意键值类型 Map 中按内部迭代顺序的第 Index 个条目的键与值。
	 * @param TargetMap  The map to read from (wildcard, any key and value types) | 要读取的 Map（通配，适用于任意键值类型）
	 * @param Index  Dense index of the entry, 0 to Num-1 | 条目的稠密索引，取值 0 到 Num-1
	 * @param Key  Output: key of the entry at Index | 输出：该位置条目的键
	 * @param Value  Output: value of the entry at Index | 输出：该位置条目的值
	 * @return  True if the index was in range and the pair was read | 索引在范围内且成功读取时返回 true
	 */
	UFUNCTION(BlueprintCallable, CustomThunk, meta=(DisplayName = "Get Pair", CompactNodeTitle = "GET PAIR", MapParam = "TargetMap", MapKeyParam = "Key", MapValueParam = "Value"), Category = "Utilities|Map")
	static bool Map_GetPair(const TMap<int32, int32>& TargetMap, int32 Index, int32& Key, int32& Value);

	DECLARE_FUNCTION(execMap_GetPair);

	static bool GenericMap_GetPair(const void* TargetMap, const FMapProperty* MapProperty, int32 Index, void* OutKeyPtr, void* OutValuePtr);

	//———————— GetKey																								————

	/**
	 * Gets the key of the entry at the given dense index (internal iteration order) of a Map of any key and value types.
	 * | 读取任意键值类型 Map 中按内部迭代顺序的第 Index 个条目的键。
	 * @param TargetMap  The map to read from (wildcard, any key and value types) | 要读取的 Map（通配，适用于任意键值类型）
	 * @param Index  Dense index of the entry, 0 to Num-1 | 条目的稠密索引，取值 0 到 Num-1
	 * @param Key  Output: key of the entry at Index | 输出：该位置条目的键
	 * @return  True if the index was in range and the key was read | 索引在范围内且成功读取时返回 true
	 */
	UFUNCTION(BlueprintPure, CustomThunk, meta=(DisplayName = "Get Key", CompactNodeTitle = "GET KEY", MapParam = "TargetMap", MapKeyParam = "Key"), Category = "Utilities|Map")
	static bool Map_GetKey(const TMap<int32, int32>& TargetMap, int32 Index, int32& Key);

	DECLARE_FUNCTION(execMap_GetKey);

	static bool GenericMap_GetKey(const void* TargetMap, const FMapProperty* MapProperty, int32 Index, void* OutKeyPtr);

	//———————— GetValue																								————

	/**
	 * Gets the value of the entry at the given dense index (internal iteration order) of a Map of any key and value types.
	 * | 读取任意键值类型 Map 中按内部迭代顺序的第 Index 个条目的值。
	 * @param TargetMap  The map to read from (wildcard, any key and value types) | 要读取的 Map（通配，适用于任意键值类型）
	 * @param Index  Dense index of the entry, 0 to Num-1 | 条目的稠密索引，取值 0 到 Num-1
	 * @param Value  Output: value of the entry at Index | 输出：该位置条目的值
	 * @return  True if the index was in range and the value was read | 索引在范围内且成功读取时返回 true
	 */
	UFUNCTION(BlueprintPure, CustomThunk, meta=(DisplayName = "Get Value", CompactNodeTitle = "GET VALUE", MapParam = "TargetMap", MapValueParam = "Value"), Category = "Utilities|Map")
	static bool Map_GetValue(const TMap<int32, int32>& TargetMap, int32 Index, int32& Value);

	DECLARE_FUNCTION(execMap_GetValue);

	static bool GenericMap_GetValue(const void* TargetMap, const FMapProperty* MapProperty, int32 Index, void* OutValuePtr);

	//———————— GetKeys																								————

	/**
	 * Gets all keys of a Map of any key and value types as an array, in internal iteration order.
	 * The output array is cleared before filling.
	 * | 将任意键值类型 Map 的全部键按内部迭代顺序导出为数组。填充前会先清空输出数组。
	 * @param TargetMap  The map to read from (wildcard, any key and value types) | 要读取的 Map（通配，适用于任意键值类型）
	 * @param Keys  Output: array receiving every key of the map | 输出：接收全部键的数组
	 */
	UFUNCTION(BlueprintPure, CustomThunk, meta=(DisplayName = "Get Keys", CompactNodeTitle = "GET KEYS", MapParam = "TargetMap", MapKeyParam = "Keys", AutoCreateRefTerm = "Keys"), Category = "Utilities|Map")
	static void Map_Keys(const TMap<int32, int32>& TargetMap, TArray<int32>& Keys);

	DECLARE_FUNCTION(execMap_Keys);

	static void GenericMap_Keys(const void* MapAddr, const FMapProperty* MapProperty, const void* ArrayAddr, const FArrayProperty* ArrayProperty);

	//———————— GetValues																							————

	/**
	 * Gets all values of a Map of any key and value types as an array, in internal iteration order.
	 * The output array is cleared before filling.
	 * | 将任意键值类型 Map 的全部值按内部迭代顺序导出为数组。填充前会先清空输出数组。
	 * @param TargetMap  The map to read from (wildcard, any key and value types) | 要读取的 Map（通配，适用于任意键值类型）
	 * @param Values  Output: array receiving every value of the map | 输出：接收全部值的数组
	 */
	UFUNCTION(BlueprintPure, CustomThunk, meta=(DisplayName = "Get Values", CompactNodeTitle = "GET VALUES", MapParam = "TargetMap", MapValueParam = "Values", AutoCreateRefTerm = "Values"), Category = "Utilities|Map")
	static void Map_Values(const TMap<int32, int32>& TargetMap, TArray<int32>& Values);

	DECLARE_FUNCTION(execMap_Values);

	static void GenericMap_Values(const void* MapAddr, const FMapProperty* MapProperty, const void* ArrayAddr, const FArrayProperty* ArrayProperty);

	//———————— GetPair		  																						————

	/**
	 * Gets the key and value of the entry at the given dense index of a Map of any key and value types.
	 * Used internally by the Magnus Map ForEach loop node.
	 * | 读取任意键值类型 Map 中指定稠密索引处条目的键与值。供 Magnus Map ForEach 循环节点内部使用。
	 * @param TargetMap  The map being iterated (wildcard, any key and value types) | 正在迭代的 Map（通配，适用于任意键值类型）
	 * @param Index  Dense index of the entry, 0 to Num-1 | 条目的稠密索引，取值 0 到 Num-1
	 * @param Key  Output: key of the entry at Index | 输出：该位置条目的键
	 * @param Value  Output: value of the entry at Index | 输出：该位置条目的值
	 * @return  True if the index was in range and the pair was read | 索引在范围内且成功读取时返回 true
	 */
	UFUNCTION(BlueprintCallable, CustomThunk, BlueprintInternalUseOnly, Category="Magnus|Loop", meta=(MapParam = "TargetMap", MapKeyParam = "Key", MapValueParam = "Value"))
	static bool MagnusLoop_Map_GetPair(const TMap<int32, int32>& TargetMap, int32 Index, int32& Key, int32& Value);

	DECLARE_FUNCTION(execMagnusLoop_Map_GetPair);

	static bool GenericMagnusLoop_Map_GetPair(const void* TargetMap, const FMapProperty* MapProperty, int32 Index, void* OutKeyPtr, void* OutValuePtr);

	//———————— ContainsValue																						————

	/**
	 * Checks whether any entry of a Map of any key and value types has a value equal to the given one.
	 * Linear scan, thread safe.
	 * | 检查任意键值类型的 Map 中是否存在值与给定值相等的条目。线性扫描，线程安全。
	 * @param TargetMap  The map to search (wildcard, any key and value types) | 要搜索的 Map（通配，适用于任意键值类型）
	 * @param Value  The value to look for | 要查找的值
	 * @return  True if at least one entry has an equal value | 至少存在一个相等值的条目时返回 true
	 */
	UFUNCTION(BlueprintPure, CustomThunk, meta=(DisplayName = "Contains Value", CompactNodeTitle = "CONTAINS VALUE", MapParam = "TargetMap", MapValueParam = "Value", AutoCreateRefTerm = "Value", BlueprintThreadSafe), Category = "Utilities|Map")
	static bool Map_ContainsValue(const TMap<int32, int32>& TargetMap, const int32& Value);

	DECLARE_FUNCTION(execMap_ContainsValue);

	static bool GenericMap_FindValue(const void* TargetMap, const FMapProperty* MapProperty, const FProperty* ValueProperty, const void* ValuePtr);

	//———————— GetKeysFromValue																						————

	/**
	 * Gets all keys whose value equals the given value from a Map of any key and value types.
	 * The output array is cleared before filling.
	 * | 获取任意键值类型 Map 中所有值等于给定值的键。填充前会先清空输出数组。
	 * @param TargetMap  The map to search (wildcard, any key and value types) | 要搜索的 Map（通配，适用于任意键值类型）
	 * @param Value  The value to match entries against | 用于匹配条目的值
	 * @param Keys  Output: array receiving every key whose value is equal | 输出：接收所有值相等的键的数组
	 */
	UFUNCTION(BlueprintPure, CustomThunk, meta=(DisplayName = "Get Keys From Value", CompactNodeTitle = "GET KEYS FROM VALUE", MapParam = "TargetMap", MapValueParam = "Value", MapKeyParam = "Keys", AutoCreateRefTerm = "Keys"), Category = "Utilities|Map")
	static void Map_KeysFromValue(const TMap<int32, int32>& TargetMap, int32 Value, TArray<int32>& Keys);

	DECLARE_FUNCTION(execMap_KeysFromValue);

	static void GenericMap_KeysFromValue(const void* MapAddr, const FMapProperty* MapProperty, const void* ArrayAddr, const FArrayProperty* ArrayProperty,  const FProperty* ValueProperty, const void* ValuePtr);

	//———————— RemoveEntries																						————

	/**
	 * Removes every entry whose key appears in the given key array from a Map of any key and value types.
	 * The map is modified in place. Returns false if any key from the array was not found in the map.
	 * | 从任意键值类型的 Map 中移除所有键出现在给定数组中的条目，原地修改。数组中任一键不存在于 Map 时返回 false。
	 * @param TargetMap  The map to modify (wildcard, any key and value types, passed by reference) | 要修改的 Map（通配，适用于任意键值类型，按引用传递）
	 * @param Keys  Array of keys whose entries should be removed | 要移除条目的键数组
	 * @return  True only if every key was found and removed | 全部键都找到并移除时才返回 true
	 */
	UFUNCTION(BlueprintCallable, CustomThunk, meta=(DisplayName = "Remove Entries", CompactNodeTitle = "REMOVE ENTRIES", MapParam = "TargetMap", MapKeyParam = "Keys",  AutoCreateRefTerm = "Keys"), Category = "Utilities|Map")
	static bool Map_RemoveEntries(const TMap<int32, int32>& TargetMap, const TArray<int32>& Keys);

	DECLARE_FUNCTION(execMap_RemoveEntries);

	static bool GenericMap_RemoveEntries(const void* MapAddr, const FMapProperty* MapProperty, const void* ArrayAddr, const FArrayProperty* ArrayProperty);

	//———————— RemoveEntriesWithValue																				————

	/**
	 * Removes every entry whose value equals the given value from a Map of any key and value types.
	 * The map is modified in place. Returns true if at least one entry was removed.
	 * | 从任意键值类型的 Map 中移除所有值等于给定值的条目，原地修改。至少移除一个条目时返回 true。
	 * @param TargetMap  The map to modify (wildcard, any key and value types, passed by reference) | 要修改的 Map（通配，适用于任意键值类型，按引用传递）
	 * @param Value  The value whose entries should be removed | 要移除条目的匹配值
	 * @return  True if at least one matching entry was removed | 至少移除一个匹配条目时返回 true
	 */
	UFUNCTION(BlueprintCallable, CustomThunk, meta=(DisplayName = "Remove Entries With Value", CompactNodeTitle = "REMOVE ENTRIES WITH VALUE", MapParam = "TargetMap", MapValueParam = "Value"), Category = "Utilities|Map")
	static bool Map_RemoveEntriesWithValue(const TMap<int32, int32>& TargetMap, const int32 Value);

	DECLARE_FUNCTION(execMap_RemoveEntriesWithValue);

	static bool GenericMap_RemoveEntriesWithValue(const void* MapAddr, const FMapProperty* MapProperty, const FProperty* ValueProperty, const void* ValuePtr);

	//———————— SetValueAt																							————

	/**
	 * Replaces the value of the entry at the given dense index (internal iteration order) of a Map of any key and value types,
	 * keeping its key unchanged. The map is modified in place.
	 * | 替换任意键值类型 Map 中按内部迭代顺序第 Index 个条目的值，键保持不变，原地修改。
	 * @param TargetMap  The map to modify (wildcard, any key and value types, passed by reference) | 要修改的 Map（通配，适用于任意键值类型，按引用传递）
	 * @param Index  Dense index of the entry, 0 to Num-1 | 条目的稠密索引，取值 0 到 Num-1
	 * @param Value  The new value to write at Index | 要写入该位置的新值
	 * @return  True if the index was in range and the value was written | 索引在范围内且成功写入时返回 true
	 */
	UFUNCTION(BlueprintCallable, CustomThunk, meta=(DisplayName = "Set Value At", MapParam = "TargetMap", MapValueParam = "Value"), Category = "Utilities|Map")
	static bool Map_SetValueAt(const TMap<int32, int32>& TargetMap, const int32 Index, const int32 Value);

	DECLARE_FUNCTION(execMap_SetValueAt);

	static bool GenericMap_SetValueAt(const void* MapAddr, const FMapProperty* MapProperty, const int32 Index, const void* ValuePtr);

	//———————— RandomItem																							————

	/**
	 * Gets a uniformly random key and value pair from a Map of any key and value types, using the global random stream.
	 * The map should be non-empty, results are undefined for an empty map.
	 * | 使用全局随机流从任意键值类型的 Map 中随机取一对键值。要求 Map 非空，空 Map 的行为未定义。
	 * @param TargetMap  The map to read from (wildcard, any key and value types) | 要读取的 Map（通配，适用于任意键值类型）
	 * @param Key  Output: key of the randomly chosen entry | 输出：随机选中条目的键
	 * @param Value  Output: value of the randomly chosen entry | 输出：随机选中条目的值
	 */
	UFUNCTION(BlueprintPure, CustomThunk, meta=(DisplayName = "Random Map Item", CompactNodeTitle = "RANDOM MAP ITEM", MapParam = "TargetMap", MapKeyParam = "Key", MapValueParam = "Value"), Category = "Utilities|Map")
	static void Map_RandomItem(const TMap<int32, int32>& TargetMap, int32& Key, int32& Value);

	DECLARE_FUNCTION(execMap_RandomItem);

	static void GenericMap_RandomItem(const void* MapAddr, const FMapProperty* MapProperty, void* OutKeyPtr, void* OutValuePtr);

	//———————— RandomMapItemFromStream																				————

	/**
	 * Gets a uniformly random key and value pair from a Map of any key and value types using the supplied random stream,
	 * making the pick reproducible. The stream state advances. The map should be non-empty.
	 * | 使用给定随机流从任意键值类型的 Map 中随机取一对键值，结果可复现。调用会推进随机流状态，且要求 Map 非空。
	 * @param TargetMap  The map to read from (wildcard, any key and value types) | 要读取的 Map（通配，适用于任意键值类型）
	 * @param RandomStream  The random stream to draw from, mutated in place | 用于抽取的随机流，原地推进
	 * @param Key  Output: key of the randomly chosen entry | 输出：随机选中条目的键
	 * @param Value  Output: value of the randomly chosen entry | 输出：随机选中条目的值
	 */
	UFUNCTION(BlueprintPure, CustomThunk, meta=(DisplayName = "Random Map Item From Stream", MapParam = "TargetMap", MapKeyParam = "Key", MapValueParam = "Value"), Category = "Utilities|Map")
	static void Map_RandomItemFromStream(const TMap<int32, int32>& TargetMap, UPARAM(Ref) FRandomStream& RandomStream, int32& Key, int32& Value);

	DECLARE_FUNCTION(execMap_RandomItemFromStream);

	static void GenericMap_RandomItemFromStream(const void* MapAddr, const FMapProperty* MapProperty, FRandomStream* RandomStream, void* OutKeyPtr, void* OutValuePtr);

	//———————— MapIdentical																							————

	/**
	 * Checks whether a Map of any key and value types contains exactly the same pairs as the parallel key and value arrays.
	 * Counts must match and every map pair must have a matching entry at the same index in both arrays.
	 * Used internally for Blueprint map equality.
	 * | 检查任意键值类型的 Map 是否与平行的键数组和值数组包含完全相同的键值对。数量必须一致，且每个 Map 条目都要在两数组相同下标处匹配。供蓝图 Map 相等性判断内部使用。
	 * @param MapA  The map to compare (wildcard, any key and value types) | 参与比较的 Map（通配，适用于任意键值类型）
	 * @param KeysB  Keys of the pairs to compare against, paired with ValuesB by index | 参与比较的键数组，与 ValuesB 按下标配对
	 * @param ValuesB  Values of the pairs to compare against, paired with KeysB by index | 参与比较的值数组，与 KeysB 按下标配对
	 * @return  True if both sides hold the same set of key and value pairs | 两侧键值对完全一致时返回 true
	 */
	UFUNCTION(BlueprintPure, BlueprintInternalUseOnly, CustomThunk, meta = (MapParam = "MapA", MapKeyParam = "KeysB", MapValueParam = "ValuesB"))
	static bool Map_Identical(const TMap<int32, int32>& MapA, const TArray<int32>& KeysB, const TArray<int32>& ValuesB);

	DECLARE_FUNCTION(execMap_Identical);

	static bool GenericMap_Identical(const void* MapAddr, const FMapProperty* MapProperty, const void* KeysBAddr, const FArrayProperty* KeysBProp, const void* ValuesBAddr, const FArrayProperty* ValuesBProp);

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

UCLASS()
class MAGNUS_API UMagnusFuncLib_MapTree : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

	//================ Constant																					========

	static constexpr int32 MaxSupportedMapSize = TNumericLimits<int32>::Max();

	//================ ToolFunction																				========

	static FArrayProperty* FindArrayPropertyByName(const FStructProperty* StructProp,const FName& TargetName);
	static FSetProperty* FindSetPropertyByName(const FStructProperty* StructProp,const FName& TargetName);
	static FMapProperty* FindMapPropertyByName(const FStructProperty* StructProp,const FName& TargetName);

public:

	//================ MapTree																					========

	//———————— ArrayItem.Add																						————

	/**
	 * Appends an item to the Array member named MemberName inside the struct value stored at Key, in a Map of any key type with struct values.
	 * MemberName is matched case-insensitively against the struct's array properties. If Key is absent, a default struct value is created and inserted first.
	 * Duplicate checks prevent adding the same item twice. A warning is logged when no matching array member exists.
	 * | 在键为任意类型、值为结构体的 Map 中，向 Key 对应结构体值内名为 MemberName 的数组成员追加元素。
	 * MemberName 与结构体数组属性名忽略大小写匹配。Key 不存在时会先创建默认结构体值并插入。
	 * 追加前做去重检查以避免重复元素。找不到对应数组成员时输出警告。
	 * @param TargetMap  The map to operate on (wildcard key type, struct values, modified in place) | 要操作的 Map（键为通配类型，值为结构体，原地修改）
	 * @param Key  Key of the struct value holding the target array | 目标数组所在结构体值的键
	 * @param MemberName  Name of the Array member inside the value struct | 值结构体内数组成员的名称
	 * @param Item  The item to append, type matches the array element | 要追加的元素，类型与数组元素一致
	 */
	UFUNCTION(BlueprintCallable, /*BlueprintInternalUseOnly,*/ CustomThunk,
		meta=(Category = "Magnus|MapTree",DisplayName = "Add Array Item By Name",CompactNodeTitle = "ADD ITEM",MapParam = "TargetMap",MapKeyParam = "Key",CustomStructureParam = "Item",AutoCreateRefTerm = "Key, MemberName, Item"))
	static void MapTree_AddArrayItem(const TMap<int32, int32>& TargetMap, const int32& Key, const FName& MemberName, const int32& Item);
	DECLARE_FUNCTION(execMapTree_AddArrayItem);
	static void GenericMapTree_AddArrayItem(const void* TargetMap, const FMapProperty* MapProperty, const void* KeyPtr, const FName& MemberName, const void* ItemPtr);

	//———————— ArrayItem.Remove																						————

	/**
	 * Removes all items equal to Item from the Array member named MemberName inside the struct value stored at Key, in a Map of any key type with struct values.
	 * Does nothing when Key is absent or MemberName matches no array member.
	 * | 在键为任意类型、值为结构体的 Map 中，从 Key 对应结构体值内名为 MemberName 的数组成员移除所有等于 Item 的元素。
	 * Key 不存在或 MemberName 无匹配数组成员时不做任何修改。
	 * @param TargetMap  The map to operate on (wildcard key type, struct values, modified in place) | 要操作的 Map（键为通配类型，值为结构体，原地修改）
	 * @param Key  Key of the struct value holding the target array | 目标数组所在结构体值的键
	 * @param MemberName  Name of the Array member inside the value struct | 值结构体内数组成员的名称
	 * @param Item  The item whose equal occurrences are removed | 要移除的等值元素
	 */
	UFUNCTION(BlueprintCallable, /*BlueprintInternalUseOnly,*/ CustomThunk,
		meta=(Category = "Magnus|MapTree",DisplayName = "Remove Array Item By Name",CompactNodeTitle = "REMOVE ITEM",MapParam = "TargetMap",MapKeyParam = "Key",CustomStructureParam = "Item",AutoCreateRefTerm = "Key, MemberName, Item"))
	static void MapTree_RemoveArrayItem(const TMap<int32, int32>& TargetMap, const int32& Key, const FName& MemberName, const int32& Item);
	DECLARE_FUNCTION(execMapTree_RemoveArrayItem);
	static void GenericMapTree_RemoveArrayItem(const void* TargetMap, const FMapProperty* MapProperty, const void* KeyPtr, const FName& MemberName, const void* ItemPtr);

	//———————— ArrayItem.Contains																					————

	/**
	 * Checks whether the Array member named MemberName inside the struct value stored at Key contains an item equal to Item.
	 * Returns false when Key is absent, MemberName matches no array member or no equal item exists.
	 * | 检查键为任意类型、值为结构体的 Map 中，Key 对应结构体值内名为 MemberName 的数组成员是否包含等于 Item 的元素。
	 * Key 不存在、MemberName 无匹配数组成员或不存在相等元素时返回 false。
	 * @param TargetMap  The map to check (wildcard key type, struct values) | 要检查的 Map（键为通配类型，值为结构体）
	 * @param Key  Key of the struct value holding the target array | 目标数组所在结构体值的键
	 * @param MemberName  Name of the Array member inside the value struct | 值结构体内数组成员的名称
	 * @param Item  The item to look for | 要查找的元素
	 * @return  True if the key exists and the array member contains an equal item | 键存在且数组成员包含相等元素时返回 true
	 */
	UFUNCTION(BlueprintPure, /*BlueprintInternalUseOnly,*/ CustomThunk,
		meta=(Category = "Magnus|MapTree",DisplayName = "Contains Array Item By Name",CompactNodeTitle = "CONTAINS",MapParam = "TargetMap",MapKeyParam = "Key",CustomStructureParam = "Item",AutoCreateRefTerm = "Key, MemberName, Item"))
	static bool MapTree_ContainsArrayItem(const TMap<int32, int32>& TargetMap, const int32& Key, const FName& MemberName, const int32& Item);
	DECLARE_FUNCTION(execMapTree_ContainsArrayItem);
	static bool GenericMapTree_ContainsArrayItem(const void* TargetMap, const FMapProperty* MapProperty, const void* KeyPtr, const FName& MemberName, const void* ItemPtr);

	//———————— SetItem.Add																							————

	/**
	 * Adds an element to the Set member named MemberName inside the struct value stored at Key, in a Map of any key type with struct values.
	 * Set semantics deduplicate automatically. If Key is absent, a default struct value is created and inserted first.
	 * | 在键为任意类型、值为结构体的 Map 中，向 Key 对应结构体值内名为 MemberName 的集合成员添加元素。
	 * 集合语义自动去重。Key 不存在时会先创建默认结构体值并插入。
	 * @param TargetMap  The map to operate on (wildcard key type, struct values, modified in place) | 要操作的 Map（键为通配类型，值为结构体，原地修改）
	 * @param Key  Key of the struct value holding the target set | 目标集合所在结构体值的键
	 * @param MemberName  Name of the Set member inside the value struct | 值结构体内集合成员的名称
	 * @param Item  The element to add, type matches the set element | 要添加的元素，类型与集合元素一致
	 */
	UFUNCTION(BlueprintCallable, /*BlueprintInternalUseOnly,*/ CustomThunk,
		meta=(Category = "Magnus|MapTree",DisplayName = "Add Set Item By Name",CompactNodeTitle = "ADD ITEM",MapParam = "TargetMap",MapKeyParam = "Key",CustomStructureParam = "Item",AutoCreateRefTerm = "Key, MemberName, Item"))
	static void MapTree_AddSetItem(const TMap<int32, int32>& TargetMap, const int32& Key, const FName& MemberName, const int32& Item);
	DECLARE_FUNCTION(execMapTree_AddSetItem);
	static void GenericMapTree_AddSetItem(const void* TargetMap, const FMapProperty* MapProperty, const void* KeyPtr, const FName& MemberName, const void* ItemPtr);

	//———————— SetItem.Remove																						————

	/**
	 * Removes an element from the Set member named MemberName inside the struct value stored at Key, in a Map of any key type with struct values.
	 * Does nothing when Key is absent, MemberName matches no set member or the element is not present.
	 * | 在键为任意类型、值为结构体的 Map 中，从 Key 对应结构体值内名为 MemberName 的集合成员移除元素。
	 * Key 不存在、MemberName 无匹配集合成员或元素不存在时不做任何修改。
	 * @param TargetMap  The map to operate on (wildcard key type, struct values, modified in place) | 要操作的 Map（键为通配类型，值为结构体，原地修改）
	 * @param Key  Key of the struct value holding the target set | 目标集合所在结构体值的键
	 * @param MemberName  Name of the Set member inside the value struct | 值结构体内集合成员的名称
	 * @param Item  The element to remove | 要移除的元素
	 */
	UFUNCTION(BlueprintCallable, /*BlueprintInternalUseOnly,*/ CustomThunk,
		meta=(Category = "Magnus|MapTree",DisplayName = "Remove Set Item By Name",CompactNodeTitle = "REMOVE ITEM",MapParam = "TargetMap",MapKeyParam = "Key",CustomStructureParam = "Item",AutoCreateRefTerm = "Key, MemberName, Item"))
	static void MapTree_RemoveSetItem(const TMap<int32, int32>& TargetMap, const int32& Key, const FName& MemberName, const int32& Item);
	DECLARE_FUNCTION(execMapTree_RemoveSetItem);
	static void GenericMapTree_RemoveSetItem(const void* TargetMap, const FMapProperty* MapProperty, const void* KeyPtr, const FName& MemberName, const void* ItemPtr);

	//———————— SetItem.Contains																						————

	/**
	 * Checks whether the Set member named MemberName inside the struct value stored at Key contains an element equal to Item.
	 * Returns false when Key is absent, MemberName matches no set member or the element is not present.
	 * | 检查键为任意类型、值为结构体的 Map 中，Key 对应结构体值内名为 MemberName 的集合成员是否包含等于 Item 的元素。
	 * Key 不存在、MemberName 无匹配集合成员或元素不存在时返回 false。
	 * @param TargetMap  The map to check (wildcard key type, struct values) | 要检查的 Map（键为通配类型，值为结构体）
	 * @param Key  Key of the struct value holding the target set | 目标集合所在结构体值的键
	 * @param MemberName  Name of the Set member inside the value struct | 值结构体内集合成员的名称
	 * @param Item  The element to look for | 要查找的元素
	 * @return  True if the key exists and the set member contains an equal element | 键存在且集合成员包含相等元素时返回 true
	 */
	UFUNCTION(BlueprintPure, /*BlueprintInternalUseOnly,*/ CustomThunk,
		meta=(Category = "Magnus|MapTree",DisplayName = "Contains Set Item By Name",CompactNodeTitle = "CONTAINS",MapParam = "TargetMap",MapKeyParam = "Key",CustomStructureParam = "Item",AutoCreateRefTerm = "Key, MemberName, Item"))
	static bool MapTree_ContainsSetItem(const TMap<int32, int32>& TargetMap, const int32& Key, const FName& MemberName, const int32& Item);
	DECLARE_FUNCTION(execMapTree_ContainsSetItem);
	static bool GenericMapTree_ContainsSetItem(const void* TargetMap, const FMapProperty* MapProperty, const void* KeyPtr, const FName& MemberName, const void* ItemPtr);

	//———————— MapItem.Add																							————

	/**
	 * Adds a SubKey and Value pair to the Map member named MemberName inside the struct value stored at Key, in a Map of any key type with struct values.
	 * An existing pair under SubKey is overridden. If Key is absent, a default struct value is created and inserted first.
	 * | 在键为任意类型、值为结构体的 Map 中，向 Key 对应结构体值内名为 MemberName 的映射成员添加 SubKey 到 Value 的键值对。
	 * SubKey 已存在时覆盖旧值。Key 不存在时会先创建默认结构体值并插入。
	 * @param TargetMap  The map to operate on (wildcard key type, struct values, modified in place) | 要操作的 Map（键为通配类型，值为结构体，原地修改）
	 * @param Key  Key of the struct value holding the target inner map | 目标内层映射所在结构体值的键
	 * @param MemberName  Name of the Map member inside the value struct | 值结构体内映射成员的名称
	 * @param SubKey  Key to insert in the inner map, type matches its key type | 要插入内层映射的键，类型与其键类型一致
	 * @param Value  Value to insert in the inner map, type matches its value type | 要插入内层映射的值，类型与其值类型一致
	 */
	UFUNCTION(BlueprintCallable, /*BlueprintInternalUseOnly,*/ CustomThunk,
		meta=(Category = "Magnus|MapTree",DisplayName = "Add Map Item By Name",CompactNodeTitle = "ADD ITEM",MapParam = "TargetMap",MapKeyParam = "Key",CustomStructureParam = "SubKey,Value",AutoCreateRefTerm = "Key, MemberName, SubKey, Value"))
	static void MapTree_AddMapItem(const TMap<int32, int32>& TargetMap, const int32& Key, const FName& MemberName, const int32& SubKey, const int32& Value);
	DECLARE_FUNCTION(execMapTree_AddMapItem);
	static void GenericMapTree_AddMapItem(const void* TargetMap, const FMapProperty* MapProperty, const void* KeyPtr, const FName& MemberName, const void* SubKeyPtr, const void* ValuePtr);

	//———————— MapItem.Remove																						————

	/**
	 * Removes the pair under SubKey from the Map member named MemberName inside the struct value stored at Key, in a Map of any key type with struct values.
	 * Does nothing when Key is absent, MemberName matches no map member or SubKey is not present.
	 * | 在键为任意类型、值为结构体的 Map 中，从 Key 对应结构体值内名为 MemberName 的映射成员移除 SubKey 对应的键值对。
	 * Key 不存在、MemberName 无匹配映射成员或 SubKey 不存在时不做任何修改。
	 * @param TargetMap  The map to operate on (wildcard key type, struct values, modified in place) | 要操作的 Map（键为通配类型，值为结构体，原地修改）
	 * @param Key  Key of the struct value holding the target inner map | 目标内层映射所在结构体值的键
	 * @param MemberName  Name of the Map member inside the value struct | 值结构体内映射成员的名称
	 * @param SubKey  Key of the pair to remove from the inner map | 要从内层映射移除的键
	 */
	UFUNCTION(BlueprintCallable, /*BlueprintInternalUseOnly,*/ CustomThunk,
		meta=(Category = "Magnus|MapTree",DisplayName = "Remove Map Item By Name",CompactNodeTitle = "REMOVE ITEM",MapParam = "TargetMap",MapKeyParam = "Key",CustomStructureParam = "SubKey",AutoCreateRefTerm = "Key, MemberName, SubKey"))
	static void MapTree_RemoveMapItem(const TMap<int32, int32>& TargetMap, const int32& Key, const FName& MemberName, const int32& SubKey);
	DECLARE_FUNCTION(execMapTree_RemoveMapItem);
	static void GenericMapTree_RemoveMapItem(const void* TargetMap, const FMapProperty* MapProperty, const void* KeyPtr, const FName& MemberName, const void* SubKeyPtr);

	//———————— MapItem.Contains																						————

	/**
	 * Checks whether the Map member named MemberName inside the struct value stored at Key contains a pair under SubKey whose value equals Value.
	 * Returns false when Key is absent, MemberName matches no map member, SubKey is missing or the value differs.
	 * | 检查键为任意类型、值为结构体的 Map 中，Key 对应结构体值内名为 MemberName 的映射成员是否含有 SubKey 且对应值等于 Value。
	 * Key 不存在、MemberName 无匹配映射成员、SubKey 不存在或值不相等时返回 false。
	 * @param TargetMap  The map to check (wildcard key type, struct values) | 要检查的 Map（键为通配类型，值为结构体）
	 * @param Key  Key of the struct value holding the target inner map | 目标内层映射所在结构体值的键
	 * @param MemberName  Name of the Map member inside the value struct | 值结构体内映射成员的名称
	 * @param SubKey  Key of the pair to look up in the inner map | 要在内层映射中查找的键
	 * @param Value  Expected value of the pair | 期望的键值对取值
	 * @return  True if the pair exists with an equal value | 存在取值相等的键值对时返回 true
	 */
	UFUNCTION(BlueprintPure, /*BlueprintInternalUseOnly,*/ CustomThunk,
		meta=(Category = "Magnus|MapTree",DisplayName = "Contains Map Item By Name",CompactNodeTitle = "CONTAINS",MapParam = "TargetMap",MapKeyParam = "Key",CustomStructureParam = "SubKey,Value",AutoCreateRefTerm = "Key, MemberName, SubKey, Value"))
	static bool MapTree_ContainsMapItem(const TMap<int32, int32>& TargetMap, const int32& Key, const FName& MemberName, const int32& SubKey, const int32& Value);
	DECLARE_FUNCTION(execMapTree_ContainsMapItem);
	static bool GenericMapTree_ContainsMapItem(const void* TargetMap, const FMapProperty* MapProperty, const void* KeyPtr, const FName& MemberName, const void* SubKeyPtr, const void* ValuePtr);

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
