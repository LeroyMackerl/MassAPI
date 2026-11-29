/*
* Magnus Extension
* Author: Ember, All Rights Reserved.
*/

#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "StructViewerFilter.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SComboButton;
struct FStructMemberTreeNode;

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Generic Struct Picker Widget
class MAGNUS_API SStructPicker : public SCompoundWidget
{

public:

	//================ Delegates																				========

	// Callback delegate fired when a struct is picked
	DECLARE_DELEGATE_OneParam(FOnStructPicked, const UScriptStruct* /*SelectedStruct*/);

	//================ Slate.Arguments																			========

	SLATE_BEGIN_ARGS(SStructPicker)
		: _InitiallySelectedStruct(nullptr)
		, _AllowNoneOption(false)
		, _ShowSearchBox(true)
		, _StructFilter(nullptr)
	{}
		// Initially selected struct
		SLATE_ARGUMENT(const UScriptStruct*, InitiallySelectedStruct)

		// Whether selecting the "None" option is allowed
		SLATE_ARGUMENT(bool, AllowNoneOption)

		// Whether to show the search box
		SLATE_ARGUMENT(bool, ShowSearchBox)

		// Custom struct filter (optional — all structs shown when unset)
		SLATE_ARGUMENT(TSharedPtr<IStructViewerFilter>, StructFilter)

		// Callback when a struct is picked
		SLATE_EVENT(FOnStructPicked, OnStructPicked)

	SLATE_END_ARGS()

	//================ Construction																				========

	// Constructor
	SStructPicker();
	virtual ~SStructPicker();

	// Construct the widget
	void Construct(const FArguments& InArgs);

	//================ Widget.Creation																			========

	// Create the internal struct viewer widget
	TSharedRef<SWidget> CreateStructViewerWidget();

	// Create the version using the engine StructViewer module
	TSharedRef<SWidget> CreateUsingStructViewerModule();

	//================ Event.Handlers																			========

	// Handle the struct selection event
	void OnStructSelected(const UScriptStruct* InStruct);

	//================ Properties.State																			========

	// Currently selected struct
	const UScriptStruct* SelectedStruct;

	// Struct picked callback
	FOnStructPicked OnStructPicked;

	// Whether the "None" option is allowed
	bool bAllowNoneOption = false;

	// Whether to show the search box
	bool bShowSearchBox = false;

	// Custom filter
	TSharedPtr<IStructViewerFilter> CustomStructFilter;

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Generic struct filter (no restriction — allows every struct)
// Used by the StructViewer module
class MAGNUS_API FGenericStructFilter : public IStructViewerFilter
{

public:

	//================ Filter.Override																			========

	// Check whether the given struct should be shown
	virtual bool IsStructAllowed(
		const FStructViewerInitializationOptions& InInitOptions,
		const UScriptStruct* InStruct,
		TSharedRef<FStructViewerFilterFuncs> InFilterFuncs) override;

	// Check whether an unloaded struct should be shown
	virtual bool IsUnloadedStructAllowed(
		const FStructViewerInitializationOptions& InInitOptions,
		const FSoftObjectPath& InStructPath,
		TSharedRef<FStructViewerFilterFuncs> InFilterFuncs) override;

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#endif