/*
* MassAPI
* Created: 2026
* Author: Leroy Works, All Rights Reserved.
*/
#pragma once

#include "CoreMinimal.h"

//-----------------------------------------------------------------------------
// Thread affinity control — in-engine replacement for external launcher scripts
//-----------------------------------------------------------------------------
// 5.6 facts this builds on: the rewritten LowLevelTasks scheduler exposes NO
// runtime worker-count knob (TaskGraph.NumWorkerThreadsToIgnore is a dead stub — its
// StallForTuning is empty), and the base worker count is fixed at startup. Worker threads
// ARE FRunnableThreads registered in FThreadManager, so per-thread affinity via
// OpenThread+SetThreadAffinityMask is the one effective lever that needs no engine change:
// pin ONLY the task-graph workers (where ParallelForEachEntityChunk / ParallelFor run) and
// the game thread / render thread / RHI keep the whole machine.
//-----------------------------------------------------------------------------

/** Pins every scheduler-worker thread (names "Xxx Worker #N" / "Xxx Worker (Standby #N)") to the mask. Originals are remembered for ResetTaskWorkerAffinity. Returns the number of threads pinned. */
MASSAPI_API int32 MassApiPinTaskWorkers(uint64 AffinityMask);

/** Restores every previously pinned worker thread to its original affinity mask. Returns the number of threads restored. */
MASSAPI_API int32 MassApiResetTaskWorkerAffinity();

/** Whole-process affinity (OS-level: constrains EVERY thread including game/render). Mask is intersected with the current process mask. */
MASSAPI_API bool MassApiSetProcessAffinity(uint64 AffinityMask);

/**
 * User-friendly reservation: gives up the LAST N PHYSICAL cores (with their hyperthread
 * siblings) to other software by removing them from the process affinity — no masks to
 * write. N=0 restores the original mask captured on the first call. Returns false on
 * failure. Single processor group (≤64 logical cores) only.
 */
MASSAPI_API bool MassApiSetReservedCores(int32 NumPhysicalCoresToReserve);

/** Current process affinity mask (0 on failure / unsupported platform). */
MASSAPI_API uint64 MassApiGetProcessAffinityMask();
