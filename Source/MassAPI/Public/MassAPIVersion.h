/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*
* Centralized version-conditional macros for UE 5.6 / 5.7 / 5.8+ | 集中式版本条件宏
* Every translation unit that includes MassAPIStructs.h or MassAPISubsystem.h gets these.
*/

#pragma once

#include "Runtime/Launch/Resources/Version.h"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// Version helper | 版本助手
//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
#ifndef MASSAPI_ENGINE_AT_LEAST
#define MASSAPI_ENGINE_AT_LEAST(Major, Minor) \
	(ENGINE_MAJOR_VERSION > (Major) || (ENGINE_MAJOR_VERSION == (Major) && ENGINE_MINOR_VERSION >= (Minor)))
#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// Bit-set accessor macros (deprecated per-type bit sets → unified FMassElementBitSet) | 位集访问宏
//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 8
// UE 5.8+ unified bit set — Contains is on the composition descriptor directly.
// GetFragments() etc. exist but are deprecated and their Contains() returns void.
#define GET_TAGS GetElementsBitSet().Get<FMassTagBitSet>()
#define GET_FRAGMENTS GetElementsBitSet().Get<FMassFragmentBitSet>()
#define GET_CHUNK_FRAGMENTS GetElementsBitSet().Get<FMassChunkFragmentBitSet>()
#define GET_SHARED_FRAGMENTS GetElementsBitSet().Get<FMassSharedFragmentBitSet>()
#define GET_CONST_SHARED_FRAGMENTS GetElementsBitSet().Get<FMassConstSharedFragmentBitSet>()
#define CONTAINS_FRAGMENT(Comp, TypePtr)     Comp.Contains(TypePtr)
#define CONTAINS_TAG(Comp, TypePtr)          Comp.Contains(TypePtr)
#define CONTAINS_CHUNK(Comp, TypePtr)        Comp.Contains(TypePtr)
#define CONTAINS_SHARED(Comp, TypePtr)       Comp.Contains(TypePtr)
#define CONTAINS_CONST_SHARED(Comp, TypePtr) Comp.Contains(TypePtr)
#define CONTAINS_T_FRAGMENT(Comp, T)         Comp.Contains<T>()
#define CONTAINS_T_TAG(Comp, T)              Comp.Contains<T>()
#define CONTAINS_T_CHUNK(Comp, T)            Comp.Contains<T>()
#define CONTAINS_T_SHARED(Comp, T)           Comp.Contains<T>()
#define CONTAINS_T_CONST_SHARED(Comp, T)     Comp.Contains<T>()
#elif ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 7
// UE 5.7 accessor methods
#define GET_TAGS GetTags()
#define GET_FRAGMENTS GetFragments()
#define GET_CHUNK_FRAGMENTS GetChunkFragments()
#define GET_SHARED_FRAGMENTS GetSharedFragments()
#define GET_CONST_SHARED_FRAGMENTS GetConstSharedFragments()
#define CONTAINS_FRAGMENT(Comp, TypePtr)     Comp.GET_FRAGMENTS.Contains(*TypePtr)
#define CONTAINS_TAG(Comp, TypePtr)          Comp.GET_TAGS.Contains(*TypePtr)
#define CONTAINS_CHUNK(Comp, TypePtr)        Comp.GET_CHUNK_FRAGMENTS.Contains(*TypePtr)
#define CONTAINS_SHARED(Comp, TypePtr)       Comp.GET_SHARED_FRAGMENTS.Contains(*TypePtr)
#define CONTAINS_CONST_SHARED(Comp, TypePtr) Comp.GET_CONST_SHARED_FRAGMENTS.Contains(*TypePtr)
#define CONTAINS_T_FRAGMENT(Comp, T)         Comp.GET_FRAGMENTS.Contains<T>()
#define CONTAINS_T_TAG(Comp, T)              Comp.GET_TAGS.Contains<T>()
#define CONTAINS_T_CHUNK(Comp, T)            Comp.GET_CHUNK_FRAGMENTS.Contains<T>()
#define CONTAINS_T_SHARED(Comp, T)           Comp.GET_SHARED_FRAGMENTS.Contains<T>()
#define CONTAINS_T_CONST_SHARED(Comp, T)     Comp.GET_CONST_SHARED_FRAGMENTS.Contains<T>()
#elif ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 5
// UE 5.5/5.6 direct member access
#define GET_TAGS Tags
#define GET_FRAGMENTS Fragments
#define GET_CHUNK_FRAGMENTS ChunkFragments
#define GET_SHARED_FRAGMENTS SharedFragments
#define GET_CONST_SHARED_FRAGMENTS ConstSharedFragments
#define CONTAINS_FRAGMENT(Comp, TypePtr)     Comp.GET_FRAGMENTS.Contains(*TypePtr)
#define CONTAINS_TAG(Comp, TypePtr)          Comp.GET_TAGS.Contains(*TypePtr)
#define CONTAINS_CHUNK(Comp, TypePtr)        Comp.GET_CHUNK_FRAGMENTS.Contains(*TypePtr)
#define CONTAINS_SHARED(Comp, TypePtr)       Comp.GET_SHARED_FRAGMENTS.Contains(*TypePtr)
#define CONTAINS_CONST_SHARED(Comp, TypePtr) Comp.GET_CONST_SHARED_FRAGMENTS.Contains(*TypePtr)
#define CONTAINS_T_FRAGMENT(Comp, T)         Comp.GET_FRAGMENTS.Contains<T>()
#define CONTAINS_T_TAG(Comp, T)              Comp.GET_TAGS.Contains<T>()
#define CONTAINS_T_CHUNK(Comp, T)            Comp.GET_CHUNK_FRAGMENTS.Contains<T>()
#define CONTAINS_T_SHARED(Comp, T)           Comp.GET_SHARED_FRAGMENTS.Contains<T>()
#define CONTAINS_T_CONST_SHARED(Comp, T)     Comp.GET_CONST_SHARED_FRAGMENTS.Contains<T>()
#else
// UE 5.4 — no const-shared fragment support in the engine. The CONST_SHARED
// macros degrade to never-pruning stubs; every const-shared code path is
// compiled out via MASSAPI_ENGINE_AT_LEAST(5,5) guards at the call sites.
// | UE 5.4 —— 引擎无常量共享片段支持。CONST_SHARED 宏退化为永不剪枝的占位；
//   所有常量共享路径在调用点经 MASSAPI_ENGINE_AT_LEAST(5,5) 守卫编出。
#define GET_TAGS Tags
#define GET_FRAGMENTS Fragments
#define GET_CHUNK_FRAGMENTS ChunkFragments
#define GET_SHARED_FRAGMENTS SharedFragments
#define GET_CONST_SHARED_FRAGMENTS           ConstSharedFragments /* unused on 5.4 — no such member exists | 5.4 无此成员，不得引用 */
#define CONTAINS_FRAGMENT(Comp, TypePtr)     Comp.GET_FRAGMENTS.Contains(*TypePtr)
#define CONTAINS_TAG(Comp, TypePtr)          Comp.GET_TAGS.Contains(*TypePtr)
#define CONTAINS_CHUNK(Comp, TypePtr)        Comp.GET_CHUNK_FRAGMENTS.Contains(*TypePtr)
#define CONTAINS_SHARED(Comp, TypePtr)       Comp.GET_SHARED_FRAGMENTS.Contains(*TypePtr)
#define CONTAINS_CONST_SHARED(Comp, TypePtr) (true) /* no const-shared on 5.4 — never prune | 5.4 无常量共享，永不剪枝 */
#define CONTAINS_T_FRAGMENT(Comp, T)         Comp.GET_FRAGMENTS.Contains<T>()
#define CONTAINS_T_TAG(Comp, T)              Comp.GET_TAGS.Contains<T>()
#define CONTAINS_T_CHUNK(Comp, T)            Comp.GET_CHUNK_FRAGMENTS.Contains<T>()
#define CONTAINS_T_SHARED(Comp, T)           Comp.GET_SHARED_FRAGMENTS.Contains<T>()
#define CONTAINS_T_CONST_SHARED(Comp, T)     (true) /* no const-shared on 5.4 — never prune | 5.4 无常量共享，永不剪枝 */
#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// Version-conditional macros for Add / Remove / HasAll / HasAny | 版本条件宏
//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 8
// UE 5.8+ TNotNull API | 5.8+ TNotNull API
#define BIT_SET_ADD(BitSet, Ptr)              BitSet.Add(Ptr)
#define ENTITY_MANAGER_REMOVE_SHARED(Manager, Handle, Type)        (Manager)->RemoveSharedFragmentFromEntity(Handle, Type)
#define ENTITY_MANAGER_REMOVE_CONST_SHARED(Manager, Handle, Type)  (Manager)->RemoveConstSharedFragmentFromEntity(Handle, Type)
#define TEMPLATE_ADD_TAG(Template, Type)      Template.AddTag(Type)
#define TEMPLATE_ADD_FRAGMENT(Template, Type) Template.AddFragment(TNotNull<const UScriptStruct*>(Type))
#define TEMPLATE_REMOVE_TAG(Template, Type)   Template.RemoveTag(Type)
#define TEMPLATE_HAS_FRAGMENT(Data, Type)     Data->HasFragment(TNotNull<const UScriptStruct*>(Type))
#define TEMPLATE_HAS_SHARED(Data, Type)       Data->HasSharedFragment(TNotNull<const UScriptStruct*>(Type))
#define TEMPLATE_HAS_CONST_SHARED(Data, Type) Data->HasConstSharedFragment(TNotNull<const UScriptStruct*>(Type))
#define HAS_ALL_COMPOSITION(ThisComp, OtherComp)  (ThisComp).HasAll(OtherComp)
#define HAS_ANY_COMPOSITION(ThisComp, OtherComp)  (ThisComp).GetElementsBitSet().HasAny((OtherComp).GetElementsBitSet())
#elif ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 7
// UE 5.7 reference API | 5.7 引用 API
#define BIT_SET_ADD(BitSet, Ptr)              BitSet.Add(*(Ptr))
#define ENTITY_MANAGER_REMOVE_SHARED(Manager, Handle, Type)        (Manager)->RemoveSharedFragmentFromEntity(Handle, *(Type))
#define ENTITY_MANAGER_REMOVE_CONST_SHARED(Manager, Handle, Type)  (Manager)->RemoveConstSharedFragmentFromEntity(Handle, *(Type))
#define TEMPLATE_ADD_TAG(Template, Type)      Template.AddTag(*(Type))
#define TEMPLATE_ADD_FRAGMENT(Template, Type) Template.AddFragment(*(Type))
#define TEMPLATE_REMOVE_TAG(Template, Type)   Template.RemoveTag(*(Type))
#define TEMPLATE_HAS_FRAGMENT(Data, Type)     Data->HasFragment(*(Type))
#define TEMPLATE_HAS_SHARED(Data, Type)       Data->HasSharedFragment(*(Type))
#define TEMPLATE_HAS_CONST_SHARED(Data, Type) Data->HasConstSharedFragment(*(Type))
#define HAS_ALL_COMPOSITION(ThisComp, OtherComp) 	((ThisComp).GET_FRAGMENTS.HasAll((OtherComp).GET_FRAGMENTS) && 	 (ThisComp).GET_TAGS.HasAll((OtherComp).GET_TAGS) && 	 (ThisComp).GET_CHUNK_FRAGMENTS.HasAll((OtherComp).GET_CHUNK_FRAGMENTS) && 	 (ThisComp).GET_SHARED_FRAGMENTS.HasAll((OtherComp).GET_SHARED_FRAGMENTS) && 	 (ThisComp).GET_CONST_SHARED_FRAGMENTS.HasAll((OtherComp).GET_CONST_SHARED_FRAGMENTS))
#define HAS_ANY_COMPOSITION(ThisComp, OtherComp) 	((ThisComp).GET_FRAGMENTS.HasAny((OtherComp).GET_FRAGMENTS) || 	 (ThisComp).GET_TAGS.HasAny((OtherComp).GET_TAGS) || 	 (ThisComp).GET_CHUNK_FRAGMENTS.HasAny((OtherComp).GET_CHUNK_FRAGMENTS) || 	 (ThisComp).GET_SHARED_FRAGMENTS.HasAny((OtherComp).GET_SHARED_FRAGMENTS) || 	 (ThisComp).GET_CONST_SHARED_FRAGMENTS.HasAny((OtherComp).GET_CONST_SHARED_FRAGMENTS))
#else
// < UE 5.7 direct member access | 5.7 以下直接成员访问
#define BIT_SET_ADD(BitSet, Ptr)              BitSet.Add(*(Ptr))
#if MASSAPI_ENGINE_AT_LEAST(5, 6)
#define ENTITY_MANAGER_REMOVE_SHARED(Manager, Handle, Type)        (Manager)->RemoveSharedFragmentFromEntity(Handle, *(Type))
#define ENTITY_MANAGER_REMOVE_CONST_SHARED(Manager, Handle, Type)  (Manager)->RemoveConstSharedFragmentFromEntity(Handle, *(Type))
#else
// ≤5.5: entity-level shared-fragment removal APIs do not exist — degrade to
// "not removed" (callers return false). | ≤5.5 无实体级共享片段移除 API —— 退化为
// “未移除”（调用方返回 false）。
#define ENTITY_MANAGER_REMOVE_SHARED(Manager, Handle, Type)        (false)
#define ENTITY_MANAGER_REMOVE_CONST_SHARED(Manager, Handle, Type)  (false)
#endif
#define TEMPLATE_ADD_TAG(Template, Type)      Template.AddTag(*(Type))
#define TEMPLATE_ADD_FRAGMENT(Template, Type) Template.AddFragment(*(Type))
#define TEMPLATE_REMOVE_TAG(Template, Type)   Template.RemoveTag(*(Type))
#define TEMPLATE_HAS_FRAGMENT(Data, Type)     Data->HasFragment(*(Type))
#define TEMPLATE_HAS_SHARED(Data, Type)       Data->HasSharedFragment(*(Type))
#define TEMPLATE_HAS_CONST_SHARED(Data, Type) Data->HasConstSharedFragment(*(Type))
#if MASSAPI_ENGINE_AT_LEAST(5, 5)
#define HAS_ALL_COMPOSITION(ThisComp, OtherComp) 	((ThisComp).GET_FRAGMENTS.HasAll((OtherComp).GET_FRAGMENTS) && 	 (ThisComp).GET_TAGS.HasAll((OtherComp).GET_TAGS) && 	 (ThisComp).GET_CHUNK_FRAGMENTS.HasAll((OtherComp).GET_CHUNK_FRAGMENTS) && 	 (ThisComp).GET_SHARED_FRAGMENTS.HasAll((OtherComp).GET_SHARED_FRAGMENTS) && 	 (ThisComp).GET_CONST_SHARED_FRAGMENTS.HasAll((OtherComp).GET_CONST_SHARED_FRAGMENTS))
#define HAS_ANY_COMPOSITION(ThisComp, OtherComp) 	((ThisComp).GET_FRAGMENTS.HasAny((OtherComp).GET_FRAGMENTS) || 	 (ThisComp).GET_TAGS.HasAny((OtherComp).GET_TAGS) || 	 (ThisComp).GET_CHUNK_FRAGMENTS.HasAny((OtherComp).GET_CHUNK_FRAGMENTS) || 	 (ThisComp).GET_SHARED_FRAGMENTS.HasAny((OtherComp).GET_SHARED_FRAGMENTS) || 	 (ThisComp).GET_CONST_SHARED_FRAGMENTS.HasAny((OtherComp).GET_CONST_SHARED_FRAGMENTS))
#else
// UE 5.4 — composition has no ConstSharedFragments member | 5.4 的 composition 无该成员
#define HAS_ALL_COMPOSITION(ThisComp, OtherComp) 	((ThisComp).GET_FRAGMENTS.HasAll((OtherComp).GET_FRAGMENTS) && 	 (ThisComp).GET_TAGS.HasAll((OtherComp).GET_TAGS) && 	 (ThisComp).GET_CHUNK_FRAGMENTS.HasAll((OtherComp).GET_CHUNK_FRAGMENTS) && 	 (ThisComp).GET_SHARED_FRAGMENTS.HasAll((OtherComp).GET_SHARED_FRAGMENTS))
#define HAS_ANY_COMPOSITION(ThisComp, OtherComp) 	((ThisComp).GET_FRAGMENTS.HasAny((OtherComp).GET_FRAGMENTS) || 	 (ThisComp).GET_TAGS.HasAny((OtherComp).GET_TAGS) || 	 (ThisComp).GET_CHUNK_FRAGMENTS.HasAny((OtherComp).GET_CHUNK_FRAGMENTS) || 	 (ThisComp).GET_SHARED_FRAGMENTS.HasAny((OtherComp).GET_SHARED_FRAGMENTS))
#endif
#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// Shared-fragment factory | 共享片段工厂
// FMassEntityManager::GetOrCreateSharedFragment(value) exists from 5.5; 5.4 only
// has the ByHash form (explicit type + ctor args). Hash via the engine-canonical
// StructCrc32. | 值形工厂为 5.5+；5.4 仅 ByHash 形式（显式类型 + 构造参数）。
// 哈希用引擎标准的 StructCrc32。
//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
#if MASSAPI_ENGINE_AT_LEAST(5, 5)
	#define MASSAPI_GET_OR_CREATE_SHARED(ManagerRef, ValueRef) \
		(ManagerRef)->GetOrCreateSharedFragment(ValueRef)
#else
	#define MASSAPI_GET_OR_CREATE_SHARED(ManagerRef, ValueRef) \
		(ManagerRef)->template GetOrCreateSharedFragmentByHash<std::decay_t<decltype(ValueRef)>>(UE::StructUtils::GetStructCrc32(FConstStructView::Make(ValueRef)), ValueRef)
#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// Shared-fragment value collection append | 共享片段值集合追加
// FMassArchetypeSharedFragmentValues::Add exists from 5.6; 5.4/5.5 use the
// named AddSharedFragment / AddConstSharedFragment members.
// | Add 为 5.6+；5.4/5.5 用具名成员 AddSharedFragment / AddConstSharedFragment。
//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
#if MASSAPI_ENGINE_AT_LEAST(5, 6)
	#define MASSAPI_SHARED_VALUES_ADD_MUTABLE(ValuesRef, StructRef) (ValuesRef).Add(StructRef)
	#define MASSAPI_SHARED_VALUES_ADD_CONST(ValuesRef, StructRef)   (ValuesRef).Add(StructRef)
#else
	#define MASSAPI_SHARED_VALUES_ADD_MUTABLE(ValuesRef, StructRef) (ValuesRef).AddSharedFragment(StructRef)
	#define MASSAPI_SHARED_VALUES_ADD_CONST(ValuesRef, StructRef)   (ValuesRef).AddConstSharedFragment(StructRef)
#endif
//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// Mutable bit-set intersection (∩) for aggregate composition pruning | 可变位集交集(聚合 composition 剪枝用)
// In-place AND of InComp's bits into InOutComp, on the publicly-accessible underlying TBitArray | 将 InComp 的位就地 AND 进 InOutComp,
// (TStructTypeBitSet::StructTypesBitArray). Verified against engine sources: | 作用于公开的底层 TBitArray(TStructTypeBitSet::StructTypesBitArray)。已对照引擎源码验证:
//   5.6 — public member (Comp.Fragments); 5.7 — non-const accessor (Comp.GetFragments(), mutable overload); | 5.6 公开成员;5.7 非 const 访问器;
//   5.8 — unified FMassElementBitSet via non-const GetElementsBitSet() — single AND covers ALL element | 5.8 统一位集经非 const GetElementsBitSet() ——
//         kinds, faster than per-type; per-type access is deprecated there and must not be written. | 单次 AND 覆盖全部元素类型(更快);该版本逐类型访问已废弃,不可用于写。
//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 8
#define BIT_SET_INTERSECT_COMPOSITION(InOutComp, InComp) \
	(InOutComp).GetElementsBitSet().StructTypesBitArray.CombineWithBitwiseAND((InComp).GetElementsBitSet().StructTypesBitArray, EBitwiseOperatorFlags::MaxSize)
#elif MASSAPI_ENGINE_AT_LEAST(5, 6)
#define BIT_SET_INTERSECT_COMPOSITION(InOutComp, InComp) \
	(InOutComp).GET_FRAGMENTS.StructTypesBitArray.CombineWithBitwiseAND((InComp).GET_FRAGMENTS.StructTypesBitArray, EBitwiseOperatorFlags::MaxSize); \
	(InOutComp).GET_TAGS.StructTypesBitArray.CombineWithBitwiseAND((InComp).GET_TAGS.StructTypesBitArray, EBitwiseOperatorFlags::MaxSize); \
	(InOutComp).GET_CHUNK_FRAGMENTS.StructTypesBitArray.CombineWithBitwiseAND((InComp).GET_CHUNK_FRAGMENTS.StructTypesBitArray, EBitwiseOperatorFlags::MaxSize); \
	(InOutComp).GET_SHARED_FRAGMENTS.StructTypesBitArray.CombineWithBitwiseAND((InComp).GET_SHARED_FRAGMENTS.StructTypesBitArray, EBitwiseOperatorFlags::MaxSize); \
	(InOutComp).GET_CONST_SHARED_FRAGMENTS.StructTypesBitArray.CombineWithBitwiseAND((InComp).GET_CONST_SHARED_FRAGMENTS.StructTypesBitArray, EBitwiseOperatorFlags::MaxSize)
#elif MASSAPI_ENGINE_AT_LEAST(5, 5)
// UE 5.5 — StructTypesBitArray privately owned; intersect via the public
// ExportTypes/Contains/Remove helper (MassAPIImpl::IntersectBitSet).
// 5 bit sets incl. const-shared. | 5.5 —— 经公共 API 助手求交集（含常量共享）。
#define BIT_SET_INTERSECT_COMPOSITION(InOutComp, InComp) \
	MassAPIImpl::IntersectBitSet((InOutComp).GET_FRAGMENTS, (InComp).GET_FRAGMENTS); \
	MassAPIImpl::IntersectBitSet((InOutComp).GET_TAGS, (InComp).GET_TAGS); \
	MassAPIImpl::IntersectBitSet((InOutComp).GET_CHUNK_FRAGMENTS, (InComp).GET_CHUNK_FRAGMENTS); \
	MassAPIImpl::IntersectBitSet((InOutComp).GET_SHARED_FRAGMENTS, (InComp).GET_SHARED_FRAGMENTS); \
	MassAPIImpl::IntersectBitSet((InOutComp).GET_CONST_SHARED_FRAGMENTS, (InComp).GET_CONST_SHARED_FRAGMENTS)
#else
// UE 5.4 — plugin StructUtils, protected array; same public-API intersection,
// 4 bit sets (no const-shared). | 5.4 —— 同一公共 API 交集，4 位集（无常量共享）。
#define BIT_SET_INTERSECT_COMPOSITION(InOutComp, InComp) \
	MassAPIImpl::IntersectBitSet((InOutComp).GET_FRAGMENTS, (InComp).GET_FRAGMENTS); \
	MassAPIImpl::IntersectBitSet((InOutComp).GET_TAGS, (InComp).GET_TAGS); \
	MassAPIImpl::IntersectBitSet((InOutComp).GET_CHUNK_FRAGMENTS, (InComp).GET_CHUNK_FRAGMENTS); \
	MassAPIImpl::IntersectBitSet((InOutComp).GET_SHARED_FRAGMENTS, (InComp).GET_SHARED_FRAGMENTS)
#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// Composition union append | 组合并集追加
// FMassArchetypeCompositionDescriptor::Append exists from 5.6; 5.4/5.5 union the
// public per-type bit sets through operator+= (available in all versions).
// | Append 为 5.6+；5.4/5.5 经 operator+= 逐位集并集（各版本均有）。
//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
#if MASSAPI_ENGINE_AT_LEAST(5, 6)
	#define MASSAPI_COMPOSITION_APPEND(Dst, Src) \
		(Dst).Append(Src)
#else
	#define MASSAPI_COMPOSITION_APPEND(Dst, Src) \
		(Dst).GET_FRAGMENTS += (Src).GET_FRAGMENTS; \
		(Dst).GET_TAGS += (Src).GET_TAGS; \
		(Dst).GET_CHUNK_FRAGMENTS += (Src).GET_CHUNK_FRAGMENTS; \
		(Dst).GET_SHARED_FRAGMENTS += (Src).GET_SHARED_FRAGMENTS
#endif
//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// Non-trivially-copyable fragment opt-out (UE 5.7+) | 非平凡可复制片段退出声明
//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 7
	#define MASS_FRAGMENT_ACCEPT_NOT_TRIVIALLY_COPYABLE(FragmentType) \
		template<> \
		struct TMassFragmentTraits<FragmentType> \
		{ \
			enum \
			{ \
				AuthorAcceptsItsNotTriviallyCopyable = true \
			}; \
		};
#else
	#define MASS_FRAGMENT_ACCEPT_NOT_TRIVIALLY_COPYABLE(FragmentType)
#endif
