/*
* MassAPI
* Created: 2026
* Author: Leroy Works, All Rights Reserved.
*/
#include "MassAPIAffinity.h"
#include "HAL/IConsoleManager.h" // FAutoConsoleCommand / FConsoleCommandWithArgsDelegate — required in packaged game target where unity include chains differ
#include "HAL/RunnableThread.h"
#include "HAL/ThreadManager.h"
#include "MassEntityTypes.h" // LogMass category

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <Windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace MassAPIImpl
{
	// Scheduler worker naming from Scheduler.cpp: "%s Worker #%d" / "%s Worker (Standby #%d)".
	// Matching on the suffix keeps every prefixed variant (Foreground/Background/TaskThread…)
	// while excluding GameThread / RenderThread / RHI / our own pool threads.
	static bool IsTaskWorkerName(const FString& ThreadName)
	{
		return ThreadName.Contains(TEXT(" Worker #")) || ThreadName.Contains(TEXT(" Worker (Standby"));
	}

	// ThreadId → original affinity mask, captured at pin time for exact restore.
	static TMap<uint32, uint64> GPinnedWorkerMasks;

#if PLATFORM_WINDOWS
	static bool SetThreadAffinityById(const uint32 ThreadId, const uint64 Mask, uint64& OutPreviousMask)
	{
		::HANDLE ThreadHandle = ::OpenThread(THREAD_SET_INFORMATION | THREAD_QUERY_INFORMATION, false, ThreadId);
		if (ThreadHandle == nullptr) return false;
		const ::DWORD_PTR Previous = ::SetThreadAffinityMask(ThreadHandle, static_cast<::DWORD_PTR>(Mask));
		::CloseHandle(ThreadHandle);
		if (Previous == 0) return false;
		OutPreviousMask = static_cast<uint64>(Previous);
		return true;
	}
#endif
} // namespace MassAPIImpl

using namespace MassAPIImpl;

int32 MassApiPinTaskWorkers(uint64 AffinityMask)
{
#if PLATFORM_WINDOWS
	const uint64 ProcessMask = MassApiGetProcessAffinityMask();
	const uint64 ClampedMask = AffinityMask & ProcessMask;
	if (ClampedMask == 0)
	{
		UE_LOG(LogMass, Warning, TEXT("[Affinity] MassApiPinTaskWorkers: empty mask after intersecting with process mask 0x%016llx"), ProcessMask);
		return 0;
	}
	int32 PinnedCount = 0;
	FThreadManager::Get().ForEachThread([&ClampedMask, &PinnedCount](const uint32 ThreadId, FRunnableThread* Thread)
	{
		if (Thread == nullptr || IsTaskWorkerName(Thread->GetThreadName()) == false) return;
		uint64 PreviousMask = 0;
		if (SetThreadAffinityById(ThreadId, ClampedMask, PreviousMask))
		{
			GPinnedWorkerMasks.FindOrAdd(ThreadId) = PreviousMask; // only the first pin remembers the true original
			++PinnedCount;
			UE_LOG(LogMass, Warning, TEXT("[Affinity] pinned '%s' (tid=%u) to 0x%016llx (was 0x%016llx)"), *Thread->GetThreadName(), ThreadId, ClampedMask, PreviousMask);
		}
		else
		{
			UE_LOG(LogMass, Warning, TEXT("[Affinity] FAILED to pin '%s' (tid=%u)"), *Thread->GetThreadName(), ThreadId);
		}
	});
	return PinnedCount;
#else
	UE_LOG(LogMass, Warning, TEXT("[Affinity] MassApiPinTaskWorkers is Windows-only"));
	return 0;
#endif
}

int32 MassApiResetTaskWorkerAffinity()
{
#if PLATFORM_WINDOWS
	int32 RestoredCount = 0;
	for (const TPair<uint32, uint64>& Pair : GPinnedWorkerMasks)
	{
		uint64 Ignored = 0;
		if (SetThreadAffinityById(Pair.Key, Pair.Value, Ignored)) { ++RestoredCount; }
	}
	GPinnedWorkerMasks.Reset();
	UE_LOG(LogMass, Warning, TEXT("[Affinity] restored %d worker threads to original masks"), RestoredCount);
	return RestoredCount;
#else
	return 0;
#endif
}

bool MassApiSetProcessAffinity(uint64 AffinityMask)
{
#if PLATFORM_WINDOWS
	const uint64 ProcessMask = MassApiGetProcessAffinityMask();
	const uint64 ClampedMask = AffinityMask & ProcessMask;
	if (ClampedMask == 0) return false;
	const bool bOk = ::SetProcessAffinityMask(::GetCurrentProcess(), static_cast<::DWORD_PTR>(ClampedMask)) != 0;
	UE_LOG(LogMass, Warning, TEXT("[Affinity] process affinity -> 0x%016llx (%s)"), ClampedMask, bOk ? TEXT("ok") : TEXT("FAILED"));
	return bOk;
#else
	return false;
#endif
}

uint64 MassApiGetProcessAffinityMask()
{
#if PLATFORM_WINDOWS
	::ULONG_PTR ProcessMask = 0, SystemMask = 0;
	if (::GetProcessAffinityMask(::GetCurrentProcess(), &ProcessMask, &SystemMask) != 0) { return static_cast<uint64>(ProcessMask); }
#endif
	return 0;
}

bool MassApiSetReservedCores(int32 NumPhysicalCoresToReserve)
{
#if PLATFORM_WINDOWS
	// Physical-core topology: one RelationProcessorCore entry per physical core, its mask
	// covering the hyperthread siblings.
	::DWORD InfoSize = 0;
	if (::GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &InfoSize) == 0 && ::GetLastError() != ERROR_INSUFFICIENT_BUFFER) return false;
	TArray<uint8> InfoBuffer;
	InfoBuffer.SetNumUninitialized(InfoSize);
	if (::GetLogicalProcessorInformationEx(RelationProcessorCore, reinterpret_cast<::SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(InfoBuffer.GetData()), &InfoSize) == 0) return false;

	static uint64 OriginalMask = 0; // captured on the first call — N=0 restores it
	const uint64 CurrentMask = MassApiGetProcessAffinityMask();
	if (CurrentMask == 0) return false;
	if (OriginalMask == 0) { OriginalMask = CurrentMask; }

	TArray<uint64> PhysicalCoreMasks;
	for (int32 Offset = 0; Offset < (int32)InfoSize;)
	{
		const ::SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX* Entry = reinterpret_cast<const ::SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(InfoBuffer.GetData() + Offset);
		if (Entry->Relationship == RelationProcessorCore)
		{
			uint64 CoreLogicalMask = 0; // single-processor-group scope — see header note
			for (uint16 GroupIndex = 0; GroupIndex < Entry->Processor.GroupCount; ++GroupIndex)
			{
				CoreLogicalMask |= static_cast<uint64>(Entry->Processor.GroupMask[GroupIndex].Mask);
			}
			PhysicalCoreMasks.Add(CoreLogicalMask);
		}
		Offset += Entry->Size;
	}
	// Drop from the tail = highest logical indices = the LAST physical cores (the engine keeps
	// low cores for game/RHI/render). Keep at least one physical core for the game.
	PhysicalCoreMasks.Sort([](const uint64 A, const uint64 B) { return FMath::CountTrailingZeros64(A) < FMath::CountTrailingZeros64(B); });
	const int32 ToDrop = FMath::Clamp(NumPhysicalCoresToReserve, 0, PhysicalCoreMasks.Num() - 1);

	uint64 NewMask = NumPhysicalCoresToReserve <= 0 ? OriginalMask : CurrentMask;
	for (int32 CoreIndex = PhysicalCoreMasks.Num() - ToDrop; CoreIndex < PhysicalCoreMasks.Num(); ++CoreIndex)
	{
		NewMask &= ~PhysicalCoreMasks[CoreIndex];
	}
	const bool bOk = MassApiSetProcessAffinity(NewMask);
	UE_LOG(LogMass, Warning, TEXT("[Affinity] reserved %d physical cores — game mask now 0x%016llx (%d physical cores kept)"), ToDrop, NewMask, PhysicalCoreMasks.Num() - ToDrop);
	return bOk;
#else
	return false;
#endif
}

//-----------------------------------------------------------------------------
// Console commands
//-----------------------------------------------------------------------------
static FAutoConsoleCommand GCmdPinTaskWorkers(
	TEXT("massapi.PinTaskWorkers"),
	TEXT("<CoreCount> [StartCore] or <0xMask> — pins scheduler worker threads (ParallelForEachEntityChunk/ParallelFor executors) to the given cores; game/render/RHI threads stay unrestricted. StartCore defaults to 2 (engine reserves cores 0-1)."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
	{
		if (Args.Num() < 1)
		{
			UE_LOG(LogMass, Warning, TEXT("[Affinity] usage: massapi.PinTaskWorkers <CoreCount> [StartCore] | <0xMask>"));
			return;
		}
		uint64 Mask = 0;
		if (Args[0].StartsWith(TEXT("0x")) || Args[0].StartsWith(TEXT("0X")))
		{
			Mask = FCString::Strtoui64(*Args[0], nullptr, 0);
		}
		else
		{
			const int32 CoreCount = FMath::Max(1, FCString::Atoi(*Args[0]));
			const int32 StartCore = Args.Num() > 1 ? FMath::Max(0, FCString::Atoi(*Args[1])) : 2;
			const uint64 CountMask = CoreCount >= 64 ? MAX_uint64 : ((uint64(1) << CoreCount) - 1);
			Mask = CountMask << StartCore;
		}
		const int32 Pinned = MassApiPinTaskWorkers(Mask);
		UE_LOG(LogMass, Warning, TEXT("[Affinity] massapi.PinTaskWorkers: %d workers pinned to mask 0x%016llx"), Pinned, Mask);
	}));

static FAutoConsoleCommand GCmdResetTaskWorkers(
	TEXT("massapi.ResetTaskWorkers"),
	TEXT("Restores pinned scheduler workers to their original affinity masks."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>&)
	{
		MassApiResetTaskWorkerAffinity();
	}));

static FAutoConsoleCommand GCmdSetProcessAffinity(
	TEXT("massapi.SetProcessAffinity"),
	TEXT("<0xMask> — OS-level affinity for the WHOLE process (every thread, incl. game/render)."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
	{
		if (Args.Num() < 1 || (Args[0].StartsWith(TEXT("0x")) == false && Args[0].StartsWith(TEXT("0X")) == false))
		{
			UE_LOG(LogMass, Warning, TEXT("[Affinity] usage: massapi.SetProcessAffinity <0xMask> (current: 0x%016llx)"), MassApiGetProcessAffinityMask());
			return;
		}
		MassApiSetProcessAffinity(FCString::Strtoui64(*Args[0], nullptr, 0));
	}));

static FAutoConsoleCommand GCmdSetReservedCores(
	TEXT("massapi.SetReservedCores"),
	TEXT("<N> — user-friendly: gives up the LAST N PHYSICAL cores (with hyperthread siblings) to other software; no masks needed. 0 restores."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
	{
		if (Args.Num() < 1)
		{
			UE_LOG(LogMass, Warning, TEXT("[Affinity] usage: massapi.SetReservedCores <NumPhysicalCores> (current process mask: 0x%016llx)"), MassApiGetProcessAffinityMask());
			return;
		}
		MassApiSetReservedCores(FMath::Max(0, FCString::Atoi(*Args[0])));
	}));

static FAutoConsoleCommand GCmdListThreads(
	TEXT("massapi.ListThreads"),
	TEXT("Lists every registered thread with name/id — affinity targeting discovery."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>&)
	{
		FThreadManager::Get().ForEachThread([](const uint32 ThreadId, FRunnableThread* Thread)
		{
			UE_LOG(LogMass, Warning, TEXT("[Affinity] thread tid=%u name='%s'%s"), ThreadId, Thread ? *Thread->GetThreadName() : TEXT("?"), (Thread && IsTaskWorkerName(Thread->GetThreadName())) ? TEXT("  <task-worker>") : TEXT(""));
		});
	}));
