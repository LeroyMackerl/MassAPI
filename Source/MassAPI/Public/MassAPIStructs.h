/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#pragma once

#include "Runtime/Launch/Resources/Version.h"
#include "MassAPIVersion.h"
#include "MassEntityTypes.h"
#include "MassEntityManager.h"
#include "MassEntityTemplate.h"
#include "MassAPIEnums.h"
#include "MassEntityQuery.h"
#include <atomic>
#include "HAL/CriticalSection.h"
#include "HAL/PlatformMisc.h"
#include "Templates/UniquePtr.h"
#include "MassAPIFlagSettings.h"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// Legacy engine shims (UE 5.4/5.5) | 旧引擎垫片
// Types/concepts later engines provide natively. Inert by construction: nothing
// can derive FMassConstSharedFragment on 5.4 (the engine type does not exist),
// so CConstSharedFragment is always false there and every guarded path is dead.
// The fragment base classes are independent roots in ALL supported versions —
// the TIsDerivedFrom dispatch mirrors engine semantics exactly.
// | 后续引擎原生提供的类型/概念。构造上惰性：5.4 无引擎级 FMassConstSharedFragment，
//   不可能有类型派生自占位 —— CConstSharedFragment 恒为假，守卫路径全部死代码。
//   所有支持版本中片段基类均为独立根 —— TIsDerivedFrom 分发与引擎语义完全一致。
//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
#if !MASSAPI_ENGINE_AT_LEAST(5, 5)
// UE 5.4 — no const-shared vocabulary in the engine. | 5.4 引擎无常量共享词汇表。
struct FMassConstSharedFragment : public FMassFragment {};
struct FMassConstSharedFragmentBitSet { void Add(const UScriptStruct&) {} };
#endif

#if !MASSAPI_ENGINE_AT_LEAST(5, 6)
// UE 5.4/5.5 — StructTypesBitArray is private (5.4) / privately-owned with a
// non-const Debug accessor (5.5); intersect through the public array-form
// ExportTypes + Contains/Remove APIs instead of the raw bit AND. Set widths are
// tiny (composition descriptors), so the walk is negligible.
// | 5.4/5.5 —— 位数组不可公开访问；经公共数组形 ExportTypes + Contains/Remove 求交集。
//   组合描述符宽度极小，遍历可忽略。
namespace MassAPIImpl
{
	template<typename TBitSet>
	inline void IntersectBitSet(TBitSet& InOut, const TBitSet& In)
	{
		TArray<const UScriptStruct*, TInlineAllocator<16>> Current;
		InOut.ExportTypes(Current);
		for (const UScriptStruct* Type : Current)
		{
			if (!In.Contains(*Type))
			{
				InOut.Remove(*Type);
			}
		}
	}
}
#endif

// Visitor-form ExportTypes, version-portable: 5.4's TStructTypeBitSet only has
// the array-out overload; the TFunctionRef overload exists from 5.5. Centralizing
// here lets call sites keep the visitor form on every version.
// | 访问器形 ExportTypes 的跨版本实现：5.4 仅数组出参重载；TFunctionRef 重载 5.5 起
//   才有。集中于此，调用点在所有版本保持访问器形式。
namespace MassAPIImpl
{
template<typename TBitSet, typename TVisitor>
inline void ExportTypes(const TBitSet& Set, TVisitor&& Visit)
{
#if MASSAPI_ENGINE_AT_LEAST(5, 5)
	Set.ExportTypes([&Visit](const UScriptStruct* Type) { return Visit(Type); });
#else
	TArray<const UScriptStruct*, TInlineAllocator<16>> Types;
	Set.ExportTypes(Types);
	for (const UScriptStruct* Type : Types)
	{
		Visit(Type);
	}
#endif
}
} // namespace MassAPIImpl

#if !MASSAPI_ENGINE_AT_LEAST(5, 6)
// UE 5.4/5.5 — UE::Mass type-trait concepts + TAlwaysFalse (native from 5.6's
// MassEntityConcepts.h / MassEntityTypes.h). | 5.4/5.5 缺少概念与 TAlwaysFalse
// （5.6 起由 MassEntityConcepts.h / MassEntityTypes.h 原生提供）。
namespace UE::Mass
{
	template<typename T>
	concept CFragment = TIsDerivedFrom<typename TRemoveReference<T>::Type, FMassFragment>::Value;

	template<typename T>
	concept CTag = TIsDerivedFrom<typename TRemoveReference<T>::Type, FMassTag>::Value;

	template<typename T>
	concept CChunkFragment = TIsDerivedFrom<typename TRemoveReference<T>::Type, FMassChunkFragment>::Value;

	template<typename T>
	concept CSharedFragment = TIsDerivedFrom<typename TRemoveReference<T>::Type, FMassSharedFragment>::Value;

	template<typename T>
	concept CConstSharedFragment = TIsDerivedFrom<typename TRemoveReference<T>::Type, FMassConstSharedFragment>::Value;

	template<typename T>
	constexpr bool TAlwaysFalse = false;
}
#endif

/**
 * Lock-free parallel gatherer with per-worker-slot buffering | 无锁并行收集器，使用per-worker-slot缓冲
 *
 * Each thread gets a private buffer via thread_local
 * caching — zero locks, zero atomics after the first access per thread per tick.
 * After the parallel loop, Merge() concatenates all worker buffers into Items.
 * | 受UE的FMassCommandBuffer在ParallelForEachEntityChunk中的per-worker FTaskContext
 * | 模式启发。每个线程通过thread_local缓存获得私有缓冲区 — 每线程每tick仅在首次访问
 * | 时执行一次原子操作，之后零锁零原子。并行循环结束后，Merge()将所有worker缓冲
 * | 区合并到Items中。
 *
 * Machines with more concurrent threads than MaxSlots (dual-socket workstations) transparently
 * grow into a hardware-sized overflow table — no crash, hot path unchanged. Unused slot capacity
 * costs nothing: allocation is per-arriving-thread and Merge/Reset loop to the used count only.
 * | 并发线程数超过 MaxSlots 的机器（双路工作站等）会透明地按硬件规模扩出一张溢出表 —
 * | 不崩溃、热路径不变。未用的槽容量零成本：分配按实际到达线程数，Merge/Reset 只循环到已用数。
 *
 * Usage | 使用:
 *   // Inside parallel-for: FParallelGatherer<T> Gatherer;
 *   Gatherer.GetThreadBuffer().Add(Item);  // lock-free | 无锁
 *   // After parallel-for:
 *   Gatherer.Merge();                      // collect all slots into Items | 收集所有slot到Items
 *   for (auto& Item : Gatherer.Items) { ... }
 *   Gatherer.Reset();                      // clear for next frame | 清空为下一帧准备
 */
template<typename T>
struct FParallelGatherer
{
	static constexpr int32 MaxSlots = 64;

	// Hot-path table: fixed inline array, never relocates. Only the first NumUsedSlots entries
	// are ever touched, so unused capacity has zero runtime cost. | 热路径表：固定内联数组，
	// 永不搬移。只有前 NumUsedSlots 个槽会被触碰，未用容量运行时零成本。
	TArray<T> Slots[MaxSlots];

	// Overflow table for machines with more concurrent threads than MaxSlots. Built lazily ONCE
	// on first overflow, sized to this machine's core count + margin. Pointer array: outer growth
	// never relocates the pointed-to TArrays, so TArray& references already handed to workers
	// stay valid. | 溢出表：并发线程超过 MaxSlots 的机器使用。首次溢出时惰性构建一次，
	// 按本机核数+余量定容。指针数组：外层增长不搬移被指向的 TArray，已发给 worker 的
	// TArray& 引用保持有效。
	TArray<TUniquePtr<TArray<T>>> OverflowSlots;
	FCriticalSection OverflowCS;               // guards OverflowSlots growth only | 仅保护溢出表构建
	std::atomic<bool> OverflowReady{ false };  // set after first build; acquire/release with OverflowCap | 建成后置位；与 OverflowCap 构成 acquire/release
	int32 OverflowCap = 0;                     // written under CS, valid after acquire-read of OverflowReady | 锁下写入，acquire 读 OverflowReady 后有效

	int32 NumUsedSlots = 0;  // incremented by FPlatformAtomics as threads claim slots | 线程认领槽位时原子递增
	int32 Generation = 0;    // incremented on Reset, invalidates TLS caches | Reset时递增，使TLS缓存失效

	// Unique per-instance TLS key — unlike the raw `this` pointer it cannot be reused by a new
	// instance at the same address (the Generation=0 collision hazard documented at
	// NetworkHashEntries). | 全局唯一实例 TLS 键 — 不同于裸 this 指针，不会被落在同地址的
	// 新实例复用（即 NetworkHashEntries 处注释记录的 Generation=0 碰撞隐患）。
	uint64 InstanceId = NextInstanceId();

	TArray<T> Items;  // merged output — populated by Merge() | 合并输出 — 由Merge()填充

	static uint64 NextInstanceId()
	{
		static std::atomic<uint64> Counter{ 0 };
		return Counter.fetch_add(1, std::memory_order_relaxed) + 1;
	}

	/** Returns this thread's private buffer — lock-free after first call per thread per tick | 返回此线程的私有缓冲区 — 每线程每tick首次调用后无锁 */
	TArray<T>& GetThreadBuffer()
	{
		thread_local TArray<T>* CachedSlot = nullptr;
		thread_local uint64 CachedInstanceId = 0;
		thread_local int32 CachedGeneration = -1;

		if (CachedInstanceId != InstanceId || CachedGeneration != Generation)
		{
			const int32 Slot = FPlatformAtomics::InterlockedIncrement(&NumUsedSlots) - 1;
			CachedSlot = (Slot < MaxSlots) ? &Slots[Slot] : AcquireOverflowSlot(Slot);
			CachedInstanceId = InstanceId;
			CachedGeneration = Generation;
		}
		return *CachedSlot;
	}

	/** Slot claim past the fixed table — lock-free once the overflow table exists. | 认领超出固定表的槽位 — 溢出表建成后此路径无锁。 */
	TArray<T>* AcquireOverflowSlot(const int32 Slot)
	{
		const int32 Index = Slot - MaxSlots;
		if (OverflowReady.load(std::memory_order_acquire))
		{
			if (Index < OverflowCap) { return OverflowSlots[Index].Get(); }
		}

		// Rare path: first overflow (or table too small) — build once, sized to real hardware.
		// | 罕见路径：首次溢出（或表太小）— 按真实硬件一次性构建。
		FScopeLock Lock(&OverflowCS);
		if (OverflowReady.load(std::memory_order_relaxed) && Index < OverflowCap)
		{
			return OverflowSlots[Index].Get();
		}

		ensureMsgf(false, TEXT("FParallelGatherer: %d concurrent threads exceeded the %d-slot table — building a hardware-sized overflow table (one-time)"), Slot + 1, MaxSlots);
		const int32 HardwareCap = FPlatformMisc::NumberOfCoresIncludingHyperthreads() + 8 - MaxSlots;
		const int32 NewCap = FMath::Max3(OverflowCap, HardwareCap, Index + 1) + 16; // slack to avoid re-growth | 余量避免再次扩容
		const int32 OldNum = OverflowSlots.Num();
		OverflowSlots.SetNum(NewCap);
		for (int32 i = OldNum; i < NewCap; ++i) { OverflowSlots[i] = MakeUnique<TArray<T>>(); }
		OverflowCap = NewCap;
		OverflowReady.store(true, std::memory_order_release);
		return OverflowSlots[Index].Get();
	}

	/** Concatenate all worker buffers into Items, in slot-allocation order. Determinism note:
	 *  lockstep consumers post-sort by (Category, UniqueID) after Merge, so slot capacity and
	 *  thread-to-slot assignment never affect results. | 将所有worker缓冲区按槽位分配顺序合并
	 *  到Items。确定性说明：锁步消费端在 Merge 后按 (Category, UniqueID) 排序，槽容量与
	 *  线程-槽位分配不影响结果。 */
	void Merge()
	{
		Items.Reset();
		for (int32 i = 0; i < NumUsedSlots; ++i)
		{
			if (i < MaxSlots)
			{
				if (Slots[i].Num() > 0)
				{
					Items.Append(MoveTemp(Slots[i]));
				}
			}
			else if (TArray<T>* Buf = OverflowSlots.IsValidIndex(i - MaxSlots) ? OverflowSlots[i - MaxSlots].Get() : nullptr)
			{
				if (Buf->Num() > 0)
				{
					Items.Append(MoveTemp(*Buf));
				}
			}
		}
		NumUsedSlots = 0;
		++Generation;
	}

	/** Clear all buffers for next frame | 清空所有缓冲区为下一帧准备 */
	void Reset()
	{
		Items.Reset();
		for (int32 i = 0; i < NumUsedSlots; ++i)
		{
			if (i < MaxSlots)
			{
				Slots[i].Reset();
			}
			else if (TArray<T>* Buf = OverflowSlots.IsValidIndex(i - MaxSlots) ? OverflowSlots[i - MaxSlots].Get() : nullptr)
			{
				Buf->Reset();
			}
		}
		NumUsedSlots = 0;
		++Generation;
	}
};

#include "MassAPIStructs.generated.h"


/**
 * FEntityHandle is a blueprintable wrapper of MassEntityHandle
 */
USTRUCT(BlueprintType)
struct MASSAPI_API FEntityHandle
{
	GENERATED_BODY()

public:
	FEntityHandle() = default;
	FORCEINLINE FEntityHandle(const FMassEntityHandle& MassHandle) : Index(MassHandle.Index), Serial(MassHandle.SerialNumber) {}

	FORCEINLINE operator FMassEntityHandle() const { return FMassEntityHandle(Index, Serial); }
	FORCEINLINE bool IsSet() const { return Index != 0 && Serial != 0; }
	FORCEINLINE bool IsEmptyHandle() const { return Index == 0 && Serial == 0; }
	FORCEINLINE void Reset() { Index = 0; Serial = 0; }

	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "MassAPI|EntityHandle")
	int32 Index = 0;

	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "MassAPI|EntityHandle")
	int32 Serial = 0;

	FORCEINLINE bool operator==(const FEntityHandle& Other) const { return Index == Other.Index && Serial == Other.Serial; }
	FORCEINLINE bool operator!=(const FEntityHandle& Other) const { return !(*this == Other); }
	FORCEINLINE friend uint32 GetTypeHash(const FEntityHandle& Handle) { return HashCombine(GetTypeHash(Handle.Index), GetTypeHash(Handle.Serial)); }
};

/**
 * (New) Stores dynamic flags without causing Archetype migration.
 * Uses two int64 bitmasks for 128 flags total (Flags for 0-63, FlagsHigh for 64-127).
 * Thread-safe implementation using atomic spinlock.
 */
USTRUCT(BlueprintType)
struct MASSAPI_API FEntityFlagFragment : public FMassFragment
{
	GENERATED_BODY()

private:
	// The spinlock flag, copied from FStatistics implementation
	mutable std::atomic<bool> LockFlag{ false };

public:
	/** Low flags (0-63) */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|Flags")
	int64 Flags = 0;

	/** High flags (64-127) */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|Flags")
	int64 FlagsHigh = 0;

	// --- Constructors & Operators (Required for std::atomic) ---

	FEntityFlagFragment() {};

	FEntityFlagFragment(const FEntityFlagFragment& Other)
	{
		Flags = Other.Flags;
		FlagsHigh = Other.FlagsHigh;
	}

	FEntityFlagFragment& operator=(const FEntityFlagFragment& Other)
	{
		if (this != &Other)
		{
			Flags = Other.Flags;
			FlagsHigh = Other.FlagsHigh;
		}
		return *this;
	}

	// --- Locking Mechanics ---

	void Lock() const
	{
		while (LockFlag.exchange(true, std::memory_order_acquire));
	}

	void Unlock() const
	{
		LockFlag.store(false, std::memory_order_release);
	}

	// --- Helper Methods for 128-bit Flag Support ---

	/** Returns true if the flag index is >= 64 (stored in FlagsHigh) */
	FORCEINLINE static bool IsHighFlag(const EEntityFlags Flag)
	{
		return static_cast<uint8>(Flag) >= 64;
	}

	/** Returns the local bit index (0-63) within the appropriate int64 */
	FORCEINLINE static uint8 GetLocalBitIndex(const EEntityFlags Flag)
	{
		return static_cast<uint8>(Flag) & 63;  // Equivalent to % 64
	}

	// --- Flag Operations ---

	/**
	 * (New) Checks if this Fragment has a specific flag set.
	 * Note: This is a read operation and currently technically lock-free.
	 */
	FORCEINLINE bool HasFlag(const EEntityFlags Flag) const
	{
		if (Flag >= EEntityFlags::EEntityFlags_MAX) return false;
		const uint8 LocalIndex = GetLocalBitIndex(Flag);
		const int64 Mask = (1LL << LocalIndex);
		return IsHighFlag(Flag) ? (FlagsHigh & Mask) != 0 : (Flags & Mask) != 0;
	}

	/**
	 * (New) Sets a specific flag on this Fragment.
	 * Thread-safe: Uses Lock/Unlock, but checks first to avoid unnecessary locking.
	 */
	FORCEINLINE void SetFlag(const EEntityFlags Flag)
	{
		if (Flag >= EEntityFlags::EEntityFlags_MAX) return;

		// OPTIMIZATION: If the flag is already set, do not wait for a lock.
		if (HasFlag(Flag))
		{
			return;
		}

		Lock(); // Enter Critical Section

		const uint8 LocalIndex = GetLocalBitIndex(Flag);
		const int64 Mask = (1LL << LocalIndex);
		if (IsHighFlag(Flag))
		{
			FlagsHigh |= Mask;
		}
		else
		{
			Flags |= Mask;
		}

		Unlock(); // Exit Critical Section
	}

	/**
	 * (New) Clears a specific flag on this Fragment.
	 * Thread-safe: Uses Lock/Unlock, but checks first to avoid unnecessary locking.
	 */
	FORCEINLINE void ClearFlag(const EEntityFlags Flag)
	{
		if (Flag >= EEntityFlags::EEntityFlags_MAX) return;

		// OPTIMIZATION: If the flag is already clear, do not wait for a lock.
		if (!HasFlag(Flag))
		{
			return;
		}

		Lock(); // Enter Critical Section

		const uint8 LocalIndex = GetLocalBitIndex(Flag);
		const int64 Mask = (1LL << LocalIndex);
		if (IsHighFlag(Flag))
		{
			FlagsHigh &= ~Mask;
		}
		else
		{
			Flags &= ~Mask;
		}

		Unlock(); // Exit Critical Section
	}

	/**
	 * (New) Sets or Clears a specific flag based on a boolean value.
	 * Thread-safe: Uses Lock/Unlock, but checks first to avoid unnecessary locking.
	 */
	FORCEINLINE void SetFlagValue(const EEntityFlags Flag, const bool bValue)
	{
		if (Flag >= EEntityFlags::EEntityFlags_MAX) return;

		// OPTIMIZATION: If the current state already matches bValue, do nothing.
		if (HasFlag(Flag) == bValue)
		{
			return;
		}

		Lock(); // Enter Critical Section

		const uint8 LocalIndex = GetLocalBitIndex(Flag);
		const int64 Mask = (1LL << LocalIndex);
		if (bValue)
		{
			if (IsHighFlag(Flag))
			{
				FlagsHigh |= Mask;
			}
			else
			{
				Flags |= Mask;
			}
		}
		else
		{
			if (IsHighFlag(Flag))
			{
				FlagsHigh &= ~Mask;
			}
			else
			{
				Flags &= ~Mask;
			}
		}

		Unlock(); // Exit Critical Section
	}

	// --- FName-based flag operations | 基于FName的旗标操作 ---

	FORCEINLINE bool HasFlagByName(const FName FlagName) const
	{
		const EEntityFlags Resolved = UMassAPIFlagSettings::ResolveFlag(FlagName);
		return (Resolved != EEntityFlags::EEntityFlags_MAX) && HasFlag(Resolved);
	}

	FORCEINLINE void SetFlagByName(const FName FlagName)
	{
		const EEntityFlags Resolved = UMassAPIFlagSettings::ResolveFlag(FlagName);
		if (Resolved != EEntityFlags::EEntityFlags_MAX)
		{
			SetFlag(Resolved);
		}
	}

	FORCEINLINE void ClearFlagByName(const FName FlagName)
	{
		const EEntityFlags Resolved = UMassAPIFlagSettings::ResolveFlag(FlagName);
		if (Resolved != EEntityFlags::EEntityFlags_MAX)
		{
			ClearFlag(Resolved);
		}
	}

	FORCEINLINE void SetFlagValueByName(const FName FlagName, const bool bValue)
	{
		const EEntityFlags Resolved = UMassAPIFlagSettings::ResolveFlag(FlagName);
		if (Resolved != EEntityFlags::EEntityFlags_MAX)
		{
			SetFlagValue(Resolved, bValue);
		}
	}
};

#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 7
template<>
struct TMassFragmentTraits<FEntityFlagFragment>
{
	static constexpr bool AuthorAcceptsItsNotTriviallyCopyable = true;
};
#endif

/**
 * FEntityQuery allows for individual entity fragment and tag composition matching
 */
USTRUCT(BlueprintType)
struct MASSAPI_API FEntityQuery
{
	GENERATED_BODY()

public:
	// ----------- Constructors -----------

	FEntityQuery()
	{
		MarkCacheDirty();
	}

	FEntityQuery(bool bUpdateCache)
	{
		if (bUpdateCache) MarkCacheDirty();
		else ClearDirtyFlags();
	}

	FEntityQuery(
		TArray<TObjectPtr<UScriptStruct>> InAll,
		TArray<TObjectPtr<UScriptStruct>> InAny,
		TArray<TObjectPtr<UScriptStruct>> InNone,
		bool bUpdateCache = true
	)
		: AllList(MoveTemp(InAll))
		, AnyList(MoveTemp(InAny))
		, NoneList(MoveTemp(InNone))
	{
		if (bUpdateCache) { MarkCacheDirty(); UpdateCache(); }
		else ClearDirtyFlags();
	}

	// ----------- Fluent API -----------

	template<typename... TArgs>
	FORCEINLINE FEntityQuery& All()&
	{
		(CheckType<TArgs>(), ...);
		(AllList.Add(TArgs::StaticStruct()), ...);
		MarkCacheDirty();
		return *this;
	}
	template<typename... TArgs>
	FORCEINLINE FEntityQuery&& All()&&
	{
		MarkCacheDirty();
		return MoveTemp(this->All<TArgs...>());
	}

	template<typename... TArgs>
	FORCEINLINE FEntityQuery& Any()&
	{
		(CheckType<TArgs>(), ...);
		(AnyList.Add(TArgs::StaticStruct()), ...);
		MarkCacheDirty();
		return *this;
	}
	template<typename... TArgs>
	FORCEINLINE FEntityQuery&& Any()&&
	{
		MarkCacheDirty();
		return MoveTemp(this->Any<TArgs...>());
	}

	template<typename... TArgs>
	FORCEINLINE FEntityQuery& None()&
	{
		(CheckType<TArgs>(), ...);
		(NoneList.Add(TArgs::StaticStruct()), ...);
		MarkCacheDirty();
		return *this;
	}
	template<typename... TArgs>
	FORCEINLINE FEntityQuery&& None()&&
	{
		MarkCacheDirty();
		return MoveTemp(this->None<TArgs...>());
	}

	// ----------- UPROPERTIES -----------

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|Query")
	TArray<TObjectPtr<UScriptStruct>> AllList;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|Query")
	TArray<TObjectPtr<UScriptStruct>> AnyList;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|Query")
	TArray<TObjectPtr<UScriptStruct>> NoneList;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|Flags")
	TArray<FName> AllFlagsList;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|Flags")
	TArray<FName> AnyFlagsList;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|Flags")
	TArray<FName> NoneFlagsList;

private:
	// Composition Descriptors (RESTORED)
	mutable FMassArchetypeCompositionDescriptor AllComposition;
	mutable FMassArchetypeCompositionDescriptor AnyComposition;
	mutable FMassArchetypeCompositionDescriptor NoneComposition;

	// Bitmask Cache (Low flags 0-63)
	mutable int64 AllFlagsBitmask_Cache = 0;
	mutable int64 AnyFlagsBitmask_Cache = 0;
	mutable int64 NoneFlagsBitmask_Cache = 0;

	// Bitmask Cache (High flags 64-127)
	mutable int64 AllFlagsBitmaskHigh_Cache = 0;
	mutable int64 AnyFlagsBitmaskHigh_Cache = 0;
	mutable int64 NoneFlagsBitmaskHigh_Cache = 0;

	// Dirty Flags
	mutable bool bIsAllCompDirty = false;
	mutable bool bIsAnyCompDirty = false;
	mutable bool bIsNoneCompDirty = false;
	mutable bool bIsFlagsCacheDirty = false;

	// Config signature captured whenever a cache piece is built; a mismatch on access means a
	// config list was mutated externally (e.g. from Blueprint, which cannot call MarkCacheDirty),
	// so all caches are re-marked dirty and rebuilt. | 每当一块缓存构建完成时记录的配置签名；
	// | 访问时不一致 ⇒ 配置列表被外部修改（如蓝图 — 蓝图无法调用 MarkCacheDirty）⇒ 全部缓存重新标脏重建。
	mutable uint64 CachedConfigSignature = 0;

public:
	// ----------- Public Interface -----------

	// [RESTORED] Composition Accessors
	const FMassArchetypeCompositionDescriptor& GetAllComposition() const
	{
		RefreshCacheIfConfigChanged();
		if (bIsAllCompDirty) { BuildCompositionFromStructs(AllComposition, AllList); bIsAllCompDirty = false; CachedConfigSignature = ComputeConfigSignature(); }
		return AllComposition;
	}
	const FMassArchetypeCompositionDescriptor& GetAnyComposition() const
	{
		RefreshCacheIfConfigChanged();
		if (bIsAnyCompDirty) { BuildCompositionFromStructs(AnyComposition, AnyList); bIsAnyCompDirty = false; CachedConfigSignature = ComputeConfigSignature(); }
		return AnyComposition;
	}
	const FMassArchetypeCompositionDescriptor& GetNoneComposition() const
	{
		RefreshCacheIfConfigChanged();
		if (bIsNoneCompDirty) { BuildCompositionFromStructs(NoneComposition, NoneList); bIsNoneCompDirty = false; CachedConfigSignature = ComputeConfigSignature(); }
		return NoneComposition;
	}

	// Flag Accessors (Low flags 0-63)
	int64 GetAllFlagsBitmask() const { RefreshCacheIfConfigChanged(); if (bIsFlagsCacheDirty) BuildFlagsCache(); return AllFlagsBitmask_Cache; }
	int64 GetAnyFlagsBitmask() const { RefreshCacheIfConfigChanged(); if (bIsFlagsCacheDirty) BuildFlagsCache(); return AnyFlagsBitmask_Cache; }
	int64 GetNoneFlagsBitmask() const { RefreshCacheIfConfigChanged(); if (bIsFlagsCacheDirty) BuildFlagsCache(); return NoneFlagsBitmask_Cache; }

	// Flag Accessors (High flags 64-127)
	int64 GetAllFlagsBitmaskHigh() const { RefreshCacheIfConfigChanged(); if (bIsFlagsCacheDirty) BuildFlagsCache(); return AllFlagsBitmaskHigh_Cache; }
	int64 GetAnyFlagsBitmaskHigh() const { RefreshCacheIfConfigChanged(); if (bIsFlagsCacheDirty) BuildFlagsCache(); return AnyFlagsBitmaskHigh_Cache; }
	int64 GetNoneFlagsBitmaskHigh() const { RefreshCacheIfConfigChanged(); if (bIsFlagsCacheDirty) BuildFlagsCache(); return NoneFlagsBitmaskHigh_Cache; }

	/** * Returns a native FMassEntityQuery bound to the provided EntityManager.
	 * Note: We cannot cache the bound query itself because the Manager can change,
	 * but we reuse the struct lists to populate it efficiently.
	 */
	FMassEntityQuery GetNativeQuery(const TSharedPtr<FMassEntityManager>& EntityManager) const
	{
		// 1. Create Bound Query — the EntityManager-taking constructor is 5.6+;
		//    5.4/5.5 default-construct and populate requirements directly.
		//    | 构造绑定查询 —— 接 EntityManager 的构造函数为 5.6+；5.4/5.5 默认构造后直接填需求。
#if MASSAPI_ENGINE_AT_LEAST(5, 6)
		FMassEntityQuery NativeQuery(EntityManager);
#else
		FMassEntityQuery NativeQuery;
#endif

		// 2. Populate Requirements
		ConfigureQuery(NativeQuery);

		return NativeQuery;
	}

	// Declared const (the flags are mutable) so const accessors can re-mark dirty when the
	// config signature changed. | 声明为 const（脏标记为 mutable），使 const 访问器能在配置签名变化时重新标脏。
	FORCEINLINE void MarkCacheDirty() const
	{
		bIsAllCompDirty = true;
		bIsAnyCompDirty = true;
		bIsNoneCompDirty = true;
		bIsFlagsCacheDirty = true;
	}

private:
	// ----------- Private Helpers -----------

	/** FNV-1a fold over the 6 config arrays — detects count/order/element edits.
	 *  | 对 6 个配置数组做 FNV-1a 折叠 — 检测数量/顺序/元素修改。 */
	uint64 ComputeConfigSignature() const
	{
		uint64 H = 14695981039346656037ull;
		auto FoldValue = [&H](uint64 V) { H = (H ^ V) * 1099511628211ull; };
		auto FoldStructs = [&FoldValue](const TArray<TObjectPtr<UScriptStruct>>& List)
		{
			FoldValue(static_cast<uint64>(List.Num()));
			for (const TObjectPtr<UScriptStruct>& S : List) { FoldValue(reinterpret_cast<uint64>(S.Get())); }
		};
		auto FoldNames = [&FoldValue](const TArray<FName>& List)
		{
			FoldValue(static_cast<uint64>(List.Num()));
			for (const FName& N : List) { FoldValue(GetTypeHash(N)); }
		};
		FoldStructs(AllList); FoldStructs(AnyList); FoldStructs(NoneList);
		FoldNames(AllFlagsList); FoldNames(AnyFlagsList); FoldNames(NoneFlagsList);
		return H;
	}

	/** Blueprint mutates the config lists directly (there is no way to call MarkCacheDirty
	 *  from BP); comparing signatures on access keeps the lazy caches correct with zero user
	 *  action. | 蓝图会直接修改配置列表（BP 无法调用 MarkCacheDirty）；访问时比对签名，
	 *  无需用户任何操作即可保持惰性缓存正确。 */
	FORCEINLINE void RefreshCacheIfConfigChanged() const
	{
		if (CachedConfigSignature != ComputeConfigSignature())
		{
			MarkCacheDirty();
		}
	}

	void ClearDirtyFlags()
	{
		bIsAllCompDirty = false;
		bIsAnyCompDirty = false;
		bIsNoneCompDirty = false;
		bIsFlagsCacheDirty = false;
	}

	void UpdateCache() const
	{
		if (bIsAllCompDirty) { BuildCompositionFromStructs(AllComposition, AllList); bIsAllCompDirty = false; }
		if (bIsAnyCompDirty) { BuildCompositionFromStructs(AnyComposition, AnyList); bIsAnyCompDirty = false; }
		if (bIsNoneCompDirty) { BuildCompositionFromStructs(NoneComposition, NoneList); bIsNoneCompDirty = false; }
		if (bIsFlagsCacheDirty) { BuildFlagsCache(); }
		CachedConfigSignature = ComputeConfigSignature();
	}

	/** Helper to populate a native query from our lists */
	void ConfigureQuery(FMassEntityQuery& OutQuery) const
	{
		auto AddReqs = [&](const TArray<TObjectPtr<UScriptStruct>>& List, EMassFragmentPresence TagP, EMassFragmentPresence FragP, EMassFragmentAccess Access)
			{
				for (const TObjectPtr<UScriptStruct>& Struct : List)
				{
					if (!Struct) continue;
					if (Struct->IsChildOf(FMassTag::StaticStruct())) { OutQuery.AddTagRequirement(*Struct, TagP); }
					else if (Struct->IsChildOf(FMassSharedFragment::StaticStruct()))
					{
#if MASSAPI_ENGINE_AT_LEAST(5, 6)
						OutQuery.AddSharedRequirement(Struct, Access, FragP);
#else
						// ≤5.5 has no runtime-typed (UScriptStruct*) shared requirement API — only
						// the template form. Skip with a warning. | ≤5.5 无运行期类型（UScriptStruct*）
						// 的 shared 需求 API —— 仅模板形式。跳过并告警。
						UE_LOG(LogTemp, Warning, TEXT("AddReqs: runtime-typed SharedFragment requirements are not supported on UE 5.4/5.5 — skipped '%s'"), *Struct->GetName());
#endif
					}
					else if (Struct->IsChildOf(FMassConstSharedFragment::StaticStruct()))
					{
#if MASSAPI_ENGINE_AT_LEAST(5, 5)
						OutQuery.AddConstSharedRequirement(Struct, FragP);
#endif
					}
					else if (Struct->IsChildOf(FMassChunkFragment::StaticStruct()))
					{
#if MASSAPI_ENGINE_AT_LEAST(5, 6)
						OutQuery.AddChunkRequirement(Struct, Access, FragP);
#else
						// ≤5.5 has no runtime-typed chunk requirement API either. | ≤5.5 亦无
						// 运行期类型的 chunk 需求 API。
						UE_LOG(LogTemp, Warning, TEXT("AddReqs: runtime-typed ChunkFragment requirements are not supported on UE 5.4/5.5 — skipped '%s'"), *Struct->GetName());
#endif
					}
					else if (Struct->IsChildOf(FMassFragment::StaticStruct())) { OutQuery.AddRequirement(Struct, Access, FragP); }
				}
			};

		AddReqs(AllList, EMassFragmentPresence::All, EMassFragmentPresence::All, EMassFragmentAccess::ReadOnly);
		AddReqs(AnyList, EMassFragmentPresence::Any, EMassFragmentPresence::Any, EMassFragmentAccess::ReadOnly);
		AddReqs(NoneList, EMassFragmentPresence::None, EMassFragmentPresence::None, EMassFragmentAccess::None);
	}

	void BuildFlagsCache() const
	{
		// Reset all caches
		AllFlagsBitmask_Cache = 0; AnyFlagsBitmask_Cache = 0; NoneFlagsBitmask_Cache = 0;
		AllFlagsBitmaskHigh_Cache = 0; AnyFlagsBitmaskHigh_Cache = 0; NoneFlagsBitmaskHigh_Cache = 0;

		// Resolve FName flags via settings registry | 通过设置注册表解析 FName 旗标
		if (const UMassAPIFlagSettings* Settings = GetDefault<UMassAPIFlagSettings>())
		{
			auto SetFlagBit = [&](int64& LowMask, int64& HighMask, const FName& FlagName)
			{
				if (const EEntityFlags* Flag = Settings->FlagRegistry.Find(FlagName))
				{
					const uint8 Index = static_cast<uint8>(*Flag);
					if (Index >= 64) { HighMask |= (1LL << (Index - 64)); }
					else { LowMask |= (1LL << Index); }
				}
			};
			for (const FName& FlagName : AllFlagsList) { SetFlagBit(AllFlagsBitmask_Cache, AllFlagsBitmaskHigh_Cache, FlagName); }
			for (const FName& FlagName : AnyFlagsList) { SetFlagBit(AnyFlagsBitmask_Cache, AnyFlagsBitmaskHigh_Cache, FlagName); }
			for (const FName& FlagName : NoneFlagsList) { SetFlagBit(NoneFlagsBitmask_Cache, NoneFlagsBitmaskHigh_Cache, FlagName); }
		}

		bIsFlagsCacheDirty = false;
		CachedConfigSignature = ComputeConfigSignature();
	}

	void BuildCompositionFromStructs(FMassArchetypeCompositionDescriptor& OutComp, const TArray<TObjectPtr<UScriptStruct>>& Structs) const
	{
		FMassFragmentBitSet F; FMassTagBitSet T; FMassChunkFragmentBitSet C; FMassSharedFragmentBitSet S; FMassConstSharedFragmentBitSet CS;
		for (const TObjectPtr<UScriptStruct>& St : Structs)
		{
			if (!IsValid(St.Get())) continue;
			if (St->IsChildOf(FMassFragment::StaticStruct())) BIT_SET_ADD(F, St);
			else if (St->IsChildOf(FMassTag::StaticStruct())) BIT_SET_ADD(T, St);
			else if (St->IsChildOf(FMassChunkFragment::StaticStruct())) BIT_SET_ADD(C, St);
			else if (St->IsChildOf(FMassSharedFragment::StaticStruct())) BIT_SET_ADD(S, St);
			else if (St->IsChildOf(FMassConstSharedFragment::StaticStruct())) BIT_SET_ADD(CS, St);
		}
#if MASSAPI_ENGINE_AT_LEAST(5, 5)
		OutComp = FMassArchetypeCompositionDescriptor(MoveTemp(F), MoveTemp(T), MoveTemp(C), MoveTemp(S), MoveTemp(CS));
#else
		// 5.4's descriptor constructor takes 4 bit sets — no const-shared. | 5.4 的
		// 描述符构造为 4 位集 —— 无常量共享。
		OutComp = FMassArchetypeCompositionDescriptor(MoveTemp(F), MoveTemp(T), MoveTemp(C), MoveTemp(S));
#endif
	}

	template<typename T>
	static constexpr void CheckType()
	{
		static_assert(
			TIsDerivedFrom<T, FMassFragment>::IsDerived || TIsDerivedFrom<T, FMassTag>::IsDerived ||
			TIsDerivedFrom<T, FMassChunkFragment>::IsDerived || TIsDerivedFrom<T, FMassSharedFragment>::IsDerived ||
			TIsDerivedFrom<T, FMassConstSharedFragment>::IsDerived,
			"Template arguments must be derived from FMassFragment, FMassTag, etc."
			);
	}
};

// ----------- Fluent Query Builder | 流式查询构建器 -----------

// Compile-time access tags — short, collision-resistant | 编译期读写标签，简短防冲突
template<EMassFragmentAccess Val>
struct FAccessTag { static constexpr EMassFragmentAccess Value = Val; };

inline constexpr FAccessTag<EMassFragmentAccess::ReadOnly>  MARO;  // MassAPI ReadOnly
inline constexpr FAccessTag<EMassFragmentAccess::ReadWrite> MARW;  // MassAPI ReadWrite

/**
 * Fluent API for configuring FMassEntityQuery from processor ConfigureQueries.
 * Groups fragments by (Presence, Access) with variadic template packs,
 * auto-detects Tags/Shared/ConstShared for type-safe dispatch.
 *
 * Usage | 用法:
 *   FEntityQueryBuilder(EntityQuery)
 *       .All<FAgentTag, FAITag>()                 // Tags: access ignored | 标签：忽略读写
 *       .All<FLocating, FRotating>(MARW)          // ReadWrite
 *       .All<FScaling, FCollider>(MARO)           // ReadOnly
 *       .RegisterWithProcessor(*this);
 */
struct FEntityQueryBuilder
{
	FMassEntityQuery& Query;

	explicit FEntityQueryBuilder(FMassEntityQuery& InQuery) : Query(InQuery) {}

	template<typename... TArgs, typename TAccess = decltype(MARO)>
	FEntityQueryBuilder& All(TAccess = MARO)
	{
		(AddSingle<TArgs, TAccess::Value>(EMassFragmentPresence::All), ...);
		return *this;
	}

	template<typename... TArgs, typename TAccess = decltype(MARO)>
	FEntityQueryBuilder& Any(TAccess = MARO)
	{
		(AddSingle<TArgs, TAccess::Value>(EMassFragmentPresence::Any), ...);
		return *this;
	}

	template<typename... TArgs, typename TAccess = decltype(MARO)>
	FEntityQueryBuilder& None(TAccess = MARO)
	{
		(AddSingle<TArgs, TAccess::Value>(EMassFragmentPresence::None), ...);
		return *this;
	}

	template<typename... TArgs, typename TAccess = decltype(MARO)>
	FEntityQueryBuilder& Optional(TAccess = MARO)
	{
		(AddSingle<TArgs, TAccess::Value>(EMassFragmentPresence::Optional), ...);
		return *this;
	}

	void RegisterWithProcessor(UMassProcessor& Processor)
	{
		Query.RegisterWithProcessor(Processor);
	}

	// Template — resolves to Processor.RegisterQuery() at call site | 模板 — 在调用点解析为Processor.RegisterQuery()
	template<typename T>
	void RegisterQuery(T& Processor)
	{
		Processor.RegisterQuery(Query);
	}

private:
	template<typename T, EMassFragmentAccess Access>
	void AddSingle(EMassFragmentPresence Presence)
	{
		if constexpr (TIsDerivedFrom<T, FMassTag>::IsDerived)
		{
			// Tag — silently ignore Access | 标签 — 静默忽略读写
			Query.AddTagRequirement<T>(Presence);
		}
		else if constexpr (TIsDerivedFrom<T, FMassConstSharedFragment>::IsDerived)
		{
			// ConstSharedFragment + ReadWrite = compile-time error | 常量共享片段 + 写入 = 编译期报错
			static_assert(Access != EMassFragmentAccess::ReadWrite,
				"ConstSharedFragment cannot be ReadWrite. Omit () or use ReadOnly. | 常量共享片段不支持 ReadWrite。请省略 () 或使用 ReadOnly。");
			Query.AddConstSharedRequirement<T>(Presence);
		}
		else if constexpr (TIsDerivedFrom<T, FMassSharedFragment>::IsDerived)
		{
			Query.AddSharedRequirement<T>(Access, Presence);
		}
		else if constexpr (TIsDerivedFrom<T, FMassChunkFragment>::IsDerived)
		{
			Query.AddChunkRequirement<T>(Access, Presence);
		}
		else
		{
			Query.AddRequirement<T>(Access, Presence);
		}
	}
};

/**
 * A Blueprint-accessible wrapper for defining entity templates in the editor.
 * This struct allows designers to compose entity templates by adding tags and fragments
 * with their initial values, which can then be converted to FMassEntityTemplateData in C++.
 */
USTRUCT(BlueprintType)
struct MASSAPI_API FEntityTemplate
{
	GENERATED_BODY()

public:

	/** List of tags to add to the entity. Since tags have no data, you just need to add an entry of the desired tag type. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|Template", meta = (BaseStruct = "/Script/MassEntity.MassTag", Tooltip = "List of tags to add to the entity. Since tags have no data, you just need to add an entry of the desired tag type."))
	TArray<FInstancedStruct> Tags;

	/** List of fragments with their initial values. Only structs derived from FMassFragment are allowed. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|Template", meta = (BaseStruct = "/Script/MassEntity.MassFragment", Tooltip = "List of fragments with their initial values. Only structs derived from FMassFragment are allowed."))
	TArray<FInstancedStruct> Fragments;

	/** List of mutable shared fragments with their initial values. Only structs derived from FMassSharedFragment are allowed. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|Template", meta = (BaseStruct = "/Script/MassEntity.MassSharedFragment", Tooltip = "List of mutable shared fragments with their initial values. Only structs derived from FMassSharedFragment are allowed."))
	TArray<FInstancedStruct> MutableSharedFragments;

	/** List of constant shared fragments with their initial values. Only structs derived from FMassConstSharedFragment are allowed. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|Template", meta = (BaseStruct = "/Script/MassEntity.MassConstSharedFragment", Tooltip = "List of constant shared fragments with their initial values. Only structs derived from FMassConstSharedFragment are allowed."))
	TArray<FInstancedStruct> ConstSharedFragments;

	/** List of initial flags to set on the entity. These will be packed into an FEntityFlagFragment. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|Template", meta = (Tooltip = "List of initial flags to set on the entity. These will be converted into an FEntityFlagFragment bitmask."))
	TArray<EEntityFlags> Flags;

	/**
	 * Gathers the data from this struct and populates an FMassEntityTemplateData instance.
	 * This function should be called from C++ to convert the Blueprint-defined template into
	 * a format that the MassEntityManager can use to create entities.
	 * @param OutTemplateData The FMassEntityTemplateData to populate.
	 * @param EntityManager A reference to the active FMassEntityManager, required for creating shared fragment instances.
	 */
	void GetTemplateData(FMassEntityTemplateData& OutTemplateData, FMassEntityManager& EntityManager) const;
};

/**
 * A Blueprint-accessible wrapper for FMassEntityTemplateData.
 * This struct acts as a handle to the underlying template data, allowing it
 * to be created and modified via Blueprint nodes before being used to build entities.
 */
USTRUCT(BlueprintType)
struct MASSAPI_API FEntityTemplateData
{
	GENERATED_BODY()

public:
	FEntityTemplateData()
		: DataPtr(nullptr)
	{
	}

	FEntityTemplateData(TSharedPtr<FMassEntityTemplateData> InData)
		: DataPtr(InData)
	{
	}

	/** Checks if the handle points to valid data */
	bool IsValid() const { return DataPtr.IsValid(); }

	/** Provides direct access to the underlying FMassEntityTemplateData */
	FMassEntityTemplateData* Get() const { return DataPtr.Get(); }

private:
	// Use a shared pointer to manage the lifetime of the native FMassEntityTemplateData object.
	TSharedPtr<FMassEntityTemplateData> DataPtr;
};
