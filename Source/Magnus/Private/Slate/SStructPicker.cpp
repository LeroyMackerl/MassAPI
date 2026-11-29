// Copyright 2026 Ember. All Rights Reserved.

#if WITH_EDITOR


#include "Slate/SStructPicker.h"
#include "StructViewerModule.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Views/STreeView.h"
#include "Widgets/Views/STableRow.h"
#include "Modules/ModuleManager.h"
#include "UObject/UnrealType.h"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Construction																					========

SStructPicker::SStructPicker()
	: SelectedStruct(nullptr)
	, bAllowNoneOption(false)
	, bShowSearchBox(true)
{
}

SStructPicker::~SStructPicker()
{
}

void SStructPicker::Construct(const FArguments& InArgs)
{
	SelectedStruct = InArgs._InitiallySelectedStruct;
	OnStructPicked = InArgs._OnStructPicked;
	bAllowNoneOption = InArgs._AllowNoneOption;
	bShowSearchBox = InArgs._ShowSearchBox;
	CustomStructFilter = InArgs._StructFilter;

	// Create the widget using the engine StructViewer module
	ChildSlot
	[
		CreateUsingStructViewerModule()
	];
}

//================ Widget.Creation																				========

TSharedRef<SWidget> SStructPicker::CreateStructViewerWidget()
{
	// Kept for a possible future custom implementation
	return CreateUsingStructViewerModule();
}

TSharedRef<SWidget> SStructPicker::CreateUsingStructViewerModule()
{
	// Configure the StructViewer initialization options
	FStructViewerInitializationOptions Options;

	// Set Picker mode (single selection)
	Options.Mode = EStructViewerMode::StructPicker;

	// Use the tree view to show the inheritance hierarchy
	Options.DisplayMode = EStructViewerDisplayMode::TreeView;

	// Show unloaded structs
	Options.bShowUnloadedStructs = true;

	// Whether to show the "None" option
	Options.bShowNoneOption = bAllowNoneOption;

	// Collapse root nodes by default
	Options.bExpandRootNodes = false;

	// Allow dynamic struct loading
	Options.bEnableStructDynamicLoading = true;

	// Show struct names
	Options.NameTypeToDisplay = EStructViewerNameTypeToDisplay::StructName;

	// Set the initially selected struct
	Options.SelectedStruct = SelectedStruct;

	// Show view options
	Options.bAllowViewOptions = true;

	// Show the background border
	Options.bShowBackgroundBorder = true;

	// Use the user-provided filter if present, else the default generic filter
	Options.StructFilter = CustomStructFilter.IsValid()
		? CustomStructFilter
		: MakeShared<FGenericStructFilter>();

	// Load the StructViewer module
	FStructViewerModule& StructViewerModule = FModuleManager::LoadModuleChecked<FStructViewerModule>("StructViewer");

	// Create the StructViewer widget
	return StructViewerModule.CreateStructViewer(
		Options,
		FOnStructPicked::CreateSP(this, &SStructPicker::OnStructSelected)
	);
}

//================ Event.Handlers																				========

void SStructPicker::OnStructSelected(const UScriptStruct* InStruct)
{
	SelectedStruct = InStruct;

	// Invoke the user-provided callback
	if (OnStructPicked.IsBound())
		OnStructPicked.Execute(InStruct);
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Filter.Override																				========

bool FGenericStructFilter::IsStructAllowed(
	const FStructViewerInitializationOptions& InInitOptions,
	const UScriptStruct* InStruct,
	TSharedRef<FStructViewerFilterFuncs> InFilterFuncs)
{
	// Allow every struct
	return InStruct != nullptr;
}

bool FGenericStructFilter::IsUnloadedStructAllowed(
	const FStructViewerInitializationOptions& InInitOptions,
	const FSoftObjectPath& InStructPath,
	TSharedRef<FStructViewerFilterFuncs> InFilterFuncs)
{
	// Allow every unloaded struct (including user-defined structs)
	return true;
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————


#endif