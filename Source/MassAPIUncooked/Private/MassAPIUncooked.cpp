/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#include "MassAPIUncooked.h"
#include "Slate/MassAPIPinFactory.h"
#include "Slate/MassBattleFlagPropertyCustomization.h"
#include "EdGraphUtilities.h"
#include "PropertyEditorModule.h"
#include "Modules/ModuleManager.h"    // Required for IMPLEMENT_MODULE
#include "Templates/SharedPointer.h"  // Required for MakeShareable

#define LOCTEXT_NAMESPACE "FMassAPIUncookedModule"

void FMassAPIUncookedModule::StartupModule()
{
	// Register Pin Factory
	MassAPIPinFactory = MakeShareable(new FMassAPIPinFactory());
	FEdGraphUtilities::RegisterVisualPinFactory(MassAPIPinFactory);

	// Register property customization for query struct flag arrays
	FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	PropertyModule.RegisterCustomPropertyTypeLayout("FEntityQuery", FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FMassBattleFlagPropertyCustomization::MakeInstance));
	PropertyModule.RegisterCustomPropertyTypeLayout("FMassBattleQuery", FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FMassBattleFlagPropertyCustomization::MakeInstance));
}

void FMassAPIUncookedModule::ShutdownModule()
{
	// Unregister Pin Factory
	if (MassAPIPinFactory.IsValid())
	{
		FEdGraphUtilities::UnregisterVisualPinFactory(MassAPIPinFactory);
		MassAPIPinFactory.Reset();
	}

	// Unregister property customizations
	if (FModuleManager::Get().IsModuleLoaded("PropertyEditor"))
	{
		FPropertyEditorModule& PropertyModule = FModuleManager::GetModuleChecked<FPropertyEditorModule>("PropertyEditor");
		PropertyModule.UnregisterCustomPropertyTypeLayout("FEntityQuery");
		PropertyModule.UnregisterCustomPropertyTypeLayout("FMassBattleQuery");
	}
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FMassAPIUncookedModule, MassAPIUncooked)
