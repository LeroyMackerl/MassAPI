/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR
#include "SGraphPin.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "StructViewerFilter.h"
#endif

class SComboButton;
class UScriptStruct;

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#if WITH_EDITOR

 // Custom Pin Widget for selecting a Mass Fragment type in Blueprint nodes
class MASSAPIUNCOOKED_API SGraphPinMassFragmentType : public SGraphPin
{
public:

	//================ Slate.Arguments																				========

	SLATE_BEGIN_ARGS(SGraphPinMassFragmentType) {}
	SLATE_END_ARGS()

	//================ Construction																					========

	// Construct the widget
	void Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj);

	//================ Widget.Creation																				========

protected:

	// Override the base-class method to create the custom value-display widget
	virtual TSharedRef<SWidget> GetDefaultValueWidget() override;

	//================ Event.Handlers																				========

	// When the user clicks the dropdown button
	TSharedRef<SWidget> OnGetMenuContent();

	// When a Fragment is picked
	void OnFragmentPicked(const UScriptStruct* SelectedFragment);

	// Get the display text of the currently selected Fragment
	FText GetSelectedFragmentText() const;

	// Get the Tooltip of the currently selected Fragment
	FText GetSelectedFragmentTooltip() const;

	//================ Properties.UI																					========

	// Reference to the dropdown button
	TSharedPtr<SComboButton> ComboButton;

	// Get the currently selected Fragment
	const UScriptStruct* GetCurrentlySelectedFragment() const;

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Custom Pin Widget for selecting a general struct type in Blueprint nodes (not limited to Mass Fragments)
class MASSAPIUNCOOKED_API SGraphPinStructType : public SGraphPin
{
public:

	//================ Slate.Arguments																				========

	SLATE_BEGIN_ARGS(SGraphPinStructType) {}
	SLATE_END_ARGS()

	//================ Construction																					========

	// Construct the widget
	void Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj);

	//================ Widget.Creation																				========

protected:

	// Override the base-class method to create the custom value-display widget
	virtual TSharedRef<SWidget> GetDefaultValueWidget() override;

	//================ Event.Handlers																				========

	// When the user clicks the dropdown button
	TSharedRef<SWidget> OnGetMenuContent();

	// When a Struct is picked
	void OnStructPicked(const UScriptStruct* SelectedStruct);

	// Get the display text of the currently selected Struct
	FText GetSelectedStructText() const;

	// Get the Tooltip of the currently selected Struct
	FText GetSelectedStructTooltip() const;

	//================ Properties.UI																					========

	// Reference to the dropdown button
	TSharedPtr<SComboButton> ComboButton;

	// Get the currently selected Struct
	const UScriptStruct* GetCurrentlySelectedStruct() const;

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Mass Fragment filter
// Used by the StructViewer module; only shows Mass Fragment-related types
class MASSAPIUNCOOKED_API FMassFragmentStructFilter : public IStructViewerFilter
{

public:

	//================ Filter.Override																			========

	// Check whether the given Fragment should be displayed
	virtual bool IsStructAllowed(
		const FStructViewerInitializationOptions& InInitOptions,
		const UScriptStruct* InFragment,
		TSharedRef<FStructViewerFilterFuncs> InFilterFuncs) override;

	// Check whether an unloaded Fragment should be displayed
	virtual bool IsUnloadedStructAllowed(
		const FStructViewerInitializationOptions& InInitOptions,
		const FSoftObjectPath& InFragmentPath,
		TSharedRef<FStructViewerFilterFuncs> InFilterFuncs) override;

	//================ Filter.Utilities																			========

	// Check whether it is an allowed Mass Fragment type
	bool IsAllowedMassFragmentType(const UScriptStruct* InFragment) const;

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Custom Pin Widget for selecting a Mass Tag type in Blueprint nodes
class MASSAPIUNCOOKED_API SGraphPinMassTagType : public SGraphPin
{
public:

	//================ Slate.Arguments																				========

	SLATE_BEGIN_ARGS(SGraphPinMassTagType) {}
	SLATE_END_ARGS()

	//================ Construction																					========

	// Construct the widget
	void Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj);

	//================ Widget.Creation																				========

protected:

	// Override the base-class method to create the custom value-display widget
	virtual TSharedRef<SWidget> GetDefaultValueWidget() override;

	//================ Event.Handlers																				========

	// When the user clicks the dropdown button
	TSharedRef<SWidget> OnGetMenuContent();

	// When a Tag is picked
	void OnTagPicked(const UScriptStruct* SelectedTag);

	// Get the display text of the currently selected Tag
	FText GetSelectedTagText() const;

	// Get the Tooltip of the currently selected Tag
	FText GetSelectedTagTooltip() const;

	//================ Properties.UI																					========

	// Reference to the dropdown button
	TSharedPtr<SComboButton> ComboButton;

	// Get the currently selected Tag
	const UScriptStruct* GetCurrentlySelectedTag() const;

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Mass Tag filter
// Used by the StructViewer module; only shows Mass Tag-related types
class MASSAPIUNCOOKED_API FMassTagStructFilter : public IStructViewerFilter
{

public:

	//================ Filter.Override																			========

	// Check whether the given Tag should be displayed
	virtual bool IsStructAllowed(
		const FStructViewerInitializationOptions& InInitOptions,
		const UScriptStruct* InTag,
		TSharedRef<FStructViewerFilterFuncs> InFilterFuncs) override;

	// Check whether an unloaded Tag should be displayed
	virtual bool IsUnloadedStructAllowed(
		const FStructViewerInitializationOptions& InInitOptions,
		const FSoftObjectPath& InTagPath,
		TSharedRef<FStructViewerFilterFuncs> InFilterFuncs) override;

	//================ Filter.Utilities																			========

	// Check whether it is an allowed Mass Tag type
	bool IsAllowedMassTagType(const UScriptStruct* InTag) const;

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Custom Pin Widget for selecting named flags from the FlagRegistry settings
class MASSAPIUNCOOKED_API SGraphPinFlagNameList : public SGraphPin
{
public:

	//================ Slate.Arguments																				========

	SLATE_BEGIN_ARGS(SGraphPinFlagNameList) {}
	SLATE_END_ARGS()

	//================ Construction																					========

	void Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj);

	//================ Widget.Creation																				========

protected:

	virtual TSharedRef<SWidget> GetDefaultValueWidget() override;

	//================ Event.Handlers																				========

	TSharedRef<SWidget> OnGetMenuContent();

	void OnFlagNamePicked(FName SelectedFlagName);

	FText GetSelectedFlagNameText() const;

	FText GetSelectedFlagNameTooltip() const;

	//================ Options.Provider																			========

	// Build options list from settings registry
	static void RefreshFlagNameOptions(TArray<FName>& OutOptions);

	//================ Properties.UI																					========

	TSharedPtr<SComboButton> ComboButton;

	TArray<FName> FlagNameOptions;

	// Get currently selected flag name from pin DefaultValue
	FName GetCurrentlySelectedFlagName() const;

};

#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————