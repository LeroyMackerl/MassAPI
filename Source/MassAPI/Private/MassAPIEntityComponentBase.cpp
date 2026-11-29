/*
* MassAPI
* Created: 2026
* Author: Leroy Works, All Rights Reserved.
*/
#include "MassAPIEntityComponentBase.h"

DEFINE_LOG_CATEGORY_STATIC(LogMassAPIEntityComponent, Log, All);

bool UMassAPIEntityComponentBase::IsEntityInitialized() const
{
	// The base class owns no entity at all — a subclass that can spawn must override this.
	return false;
}

FEntityHandle UMassAPIEntityComponentBase::GetDataSourceEntity() const
{
	return FEntityHandle();
}

FEntityTemplateData UMassAPIEntityComponentBase::GetDataSourceTemplate()
{
	// Reaching here means the component was plugged into a node as a datasource but never taught where its
	// template lives, so the edit would silently vanish. Report it instead.
	UE_LOG(LogMassAPIEntityComponent, Warning, TEXT("%s: GetDataSourceTemplate is not implemented for class %s — template edits have nowhere to go"), *GetNameSafe(this), *GetNameSafe(GetClass()));
	return FEntityTemplateData();
}

void UMassAPIEntityComponentBase::SetDataSourceTemplate(const FEntityTemplateData& InTemplateData)
{
	UE_LOG(LogMassAPIEntityComponent, Warning, TEXT("%s: SetDataSourceTemplate is not implemented for class %s — the edited template is discarded"), *GetNameSafe(this), *GetNameSafe(GetClass()));
}