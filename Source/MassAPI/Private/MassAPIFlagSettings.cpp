/*
* MassAPI
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#include "MassAPIFlagSettings.h"
#include "HAL/CriticalSection.h"

DEFINE_LOG_CATEGORY_STATIC(LogMassAPIFlagSettings, Log, All);

namespace
{
// Every by-name flag call funnels through ResolveFlag, so reporting per call would flood the log
// from per-frame work and command-buffer flushes. One report per distinct name for the process
// lifetime is enough to point at the typo.
FCriticalSection GFlagNameReportGuard;
TSet<FName> GReportedUnknownFlagNames;

// A missing CDO turns every by-name call into a silent no-op, so it gets the same one-shot
// treatment instead of an error on every call.
bool GbReportedMissingSettings = false;
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

EEntityFlags UMassAPIFlagSettings::ResolveFlag(FName FlagName)
{
	const UMassAPIFlagSettings* Settings = GetDefault<UMassAPIFlagSettings>();
	if (!::IsValid(Settings))
	{
		bool bShouldReport = false;
		{
			FScopeLock Lock(&GFlagNameReportGuard);
			bShouldReport = !GbReportedMissingSettings;
			GbReportedMissingSettings = true;
		}
		if (bShouldReport)
		{
			UE_LOG(LogMassAPIFlagSettings, Error, TEXT("[FLAG_REGISTRY] MassAPI flag settings are unavailable (no CDO); every by-name flag operation was skipped"));
		}
		return EEntityFlags::EEntityFlags_MAX;
	}
	if (const EEntityFlags* Found = Settings->FlagRegistry.Find(FlagName))
	{
		return *Found;
	}

	// Resolution can run on a command-buffer flush thread, so the one-shot set needs its own lock.
	// The return contract stays EEntityFlags_MAX so existing callers keep skipping the operation.
	{
		FScopeLock Lock(&GFlagNameReportGuard);
		if (GReportedUnknownFlagNames.Contains(FlagName))
		{
			return EEntityFlags::EEntityFlags_MAX;
		}
		GReportedUnknownFlagNames.Add(FlagName);
	}
	UE_LOG(LogMassAPIFlagSettings, Error, TEXT("[FLAG_REGISTRY] unknown flag name '%s' - not in Project Settings > Plugins > MassAPI Flags > Flag Registry; the by-name operation was skipped (typo, or the registry entry was renamed)."), *FlagName.ToString());
	return EEntityFlags::EEntityFlags_MAX;
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
