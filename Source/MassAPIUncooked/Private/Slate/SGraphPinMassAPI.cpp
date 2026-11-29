/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#include "Slate/SGraphPinMassAPI.h"

#if WITH_EDITOR
#include "Slate/SStructPicker.h"
#include "MassEntityTypes.h"
#include "MassAPIFlagSettings.h"
#include "MassAPIVersion.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraph/EdGraphSchema.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "ScopedTransaction.h"
#include "Widgets/Input/SComboBox.h"
#endif

#define LOCTEXT_NAMESPACE "SGraphPinMassAPI"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#if WITH_EDITOR

//================ SGraphPinMassFragmentType																		========

//================ Construction																					========

void SGraphPinMassFragmentType::Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj)
{
	// Call the base class Construct
	SGraphPin::Construct(SGraphPin::FArguments(), InGraphPinObj);
}

//================ Widget.Creation																				========

TSharedRef<SWidget> SGraphPinMassFragmentType::GetDefaultValueWidget()
{
	// Create a combo button to display and pick the Fragment
	return SAssignNew(ComboButton, SComboButton)
		.OnGetMenuContent(this, &SGraphPinMassFragmentType::OnGetMenuContent)
		.ContentPadding(FMargin(2.0f, 2.0f))
		.ButtonContent()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(1.0f)
			[
				SNew(STextBlock)
				.Text(this, &SGraphPinMassFragmentType::GetSelectedFragmentText)
				.ToolTipText(this, &SGraphPinMassFragmentType::GetSelectedFragmentTooltip)
				.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")))
			]
		];
}

//================ Event.Handlers																				========

TSharedRef<SWidget> SGraphPinMassFragmentType::OnGetMenuContent()
{
	// Get the currently selected Fragment
	const UScriptStruct* CurrentFragment = GetCurrentlySelectedFragment();

	// Create a Fragment Picker (uses SStructPicker + custom filter)
	return SNew(SBox)
		.MinDesiredWidth(480.f)
		.MaxDesiredHeight(480.f)
		[
			SNew(SStructPicker)
			.InitiallySelectedStruct(CurrentFragment)
			.AllowNoneOption(true)
			.ShowSearchBox(true)
			.StructFilter(MakeShared<FMassFragmentStructFilter>())
			.OnStructPicked(this, &SGraphPinMassFragmentType::OnFragmentPicked)
		];
}

void SGraphPinMassFragmentType::OnFragmentPicked(const UScriptStruct* SelectedFragment)
{
	if (GraphPinObj)
	{
		// Create a transaction to support undo/redo
		const FScopedTransaction Transaction(LOCTEXT("ChangeFragmentType", "Change Fragment Type"));
		GraphPinObj->Modify();

		// Set the new Fragment type
		GraphPinObj->DefaultObject = const_cast<UScriptStruct*>(SelectedFragment);

		// Notify the Schema that the value changed
		if (const UEdGraphSchema* Schema = GraphPinObj->GetSchema())
		{
			Schema->TrySetDefaultObject(*GraphPinObj, const_cast<UScriptStruct*>(SelectedFragment));
		}

		// Fire the pin value changed event
		if (GraphPinObj->GetOwningNode())
		{
			GraphPinObj->GetOwningNode()->PinDefaultValueChanged(GraphPinObj);
		}

		// Close the dropdown menu
		if (ComboButton.IsValid())
		{
			ComboButton->SetIsOpen(false);
		}
	}
}

FText SGraphPinMassFragmentType::GetSelectedFragmentText() const
{
	const UScriptStruct* CurrentFragment = GetCurrentlySelectedFragment();

	if (::IsValid(CurrentFragment))
	{
		// Show the Fragment name
		return FText::FromString(CurrentFragment->GetName());
	}

	// Show a placeholder when nothing is selected
	return LOCTEXT("SelectFragmentPlaceholder", "Select Fragment...");
}

FText SGraphPinMassFragmentType::GetSelectedFragmentTooltip() const
{
	const UScriptStruct* CurrentFragment = GetCurrentlySelectedFragment();

	if (::IsValid(CurrentFragment))
	{
		// Show the full Fragment path
		return FText::FromString(CurrentFragment->GetPathName());
	}

	return LOCTEXT("SelectFragmentTooltip", "Click to select a Mass Fragment type");
}

//================ Properties.UI																					========

const UScriptStruct* SGraphPinMassFragmentType::GetCurrentlySelectedFragment() const
{
	if (GraphPinObj && GraphPinObj->DefaultObject)
	{
		return Cast<UScriptStruct>(GraphPinObj->DefaultObject);
	}

	return nullptr;
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ SGraphPinStructType																			========

//================ Construction																					========

void SGraphPinStructType::Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj)
{
	// Call the base class Construct
	SGraphPin::Construct(SGraphPin::FArguments(), InGraphPinObj);
}

//================ Widget.Creation																				========

TSharedRef<SWidget> SGraphPinStructType::GetDefaultValueWidget()
{
	// Create a combo button to display and pick the Struct
	return SAssignNew(ComboButton, SComboButton)
		.OnGetMenuContent(this, &SGraphPinStructType::OnGetMenuContent)
		.ContentPadding(FMargin(2.0f, 2.0f))
		.ButtonContent()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(1.0f)
			[
				SNew(STextBlock)
				.Text(this, &SGraphPinStructType::GetSelectedStructText)
				.ToolTipText(this, &SGraphPinStructType::GetSelectedStructTooltip)
				.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")))
			]
		];
}

//================ Event.Handlers																				========

TSharedRef<SWidget> SGraphPinStructType::OnGetMenuContent()
{
	// Get the currently selected Struct
	const UScriptStruct* CurrentStruct = GetCurrentlySelectedStruct();

	// Create a generic Struct Picker
	return SNew(SBox)
		.MinDesiredWidth(480.f)
		.MaxDesiredHeight(480.f)
		[
			SNew(SStructPicker)
			.InitiallySelectedStruct(CurrentStruct)
			.AllowNoneOption(true)
			.ShowSearchBox(true)
			.OnStructPicked(this, &SGraphPinStructType::OnStructPicked)
		];
}

void SGraphPinStructType::OnStructPicked(const UScriptStruct* SelectedStruct)
{
	if (GraphPinObj)
	{
		// Create a transaction to support undo/redo
		const FScopedTransaction Transaction(LOCTEXT("ChangeStructType", "Change Struct Type"));
		GraphPinObj->Modify();

		// Set the new Struct type
		GraphPinObj->DefaultObject = const_cast<UScriptStruct*>(SelectedStruct);

		// Notify the Schema that the value changed
		if (const UEdGraphSchema* Schema = GraphPinObj->GetSchema())
		{
			Schema->TrySetDefaultObject(*GraphPinObj, const_cast<UScriptStruct*>(SelectedStruct));
		}

		// Fire the pin value changed event
		if (GraphPinObj->GetOwningNode())
		{
			GraphPinObj->GetOwningNode()->PinDefaultValueChanged(GraphPinObj);
		}

		// Close the dropdown menu
		if (ComboButton.IsValid())
		{
			ComboButton->SetIsOpen(false);
		}
	}
}

FText SGraphPinStructType::GetSelectedStructText() const
{
	const UScriptStruct* CurrentStruct = GetCurrentlySelectedStruct();

	if (::IsValid(CurrentStruct))
	{
		// Show the Struct name
		return FText::FromString(CurrentStruct->GetName());
	}

	// Show a placeholder when nothing is selected
	return LOCTEXT("SelectStructPlaceholder", "Select Struct...");
}

FText SGraphPinStructType::GetSelectedStructTooltip() const
{
	const UScriptStruct* CurrentStruct = GetCurrentlySelectedStruct();

	if (::IsValid(CurrentStruct))
	{
		// Show the full Struct path
		return FText::FromString(CurrentStruct->GetPathName());
	}

	return LOCTEXT("SelectStructTooltip", "Click to select a Struct type");
}

//================ Properties.UI																					========

const UScriptStruct* SGraphPinStructType::GetCurrentlySelectedStruct() const
{
	if (GraphPinObj && GraphPinObj->DefaultObject)
	{
		return Cast<UScriptStruct>(GraphPinObj->DefaultObject);
	}

	return nullptr;
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ FMassFragmentStructFilter																		========

bool FMassFragmentStructFilter::IsStructAllowed(
	const FStructViewerInitializationOptions& InInitOptions,
	const UScriptStruct* InFragment,
	TSharedRef<FStructViewerFilterFuncs> InFilterFuncs)
{
	if (!::IsValid(InFragment))
	{
		return false;
	}

	// Check whether it is an allowed Mass Fragment type
	return IsAllowedMassFragmentType(InFragment);
}

bool FMassFragmentStructFilter::IsUnloadedStructAllowed(
	const FStructViewerInitializationOptions& InInitOptions,
	const FSoftObjectPath& InFragmentPath,
	TSharedRef<FStructViewerFilterFuncs> InFilterFuncs)
{
	// User-defined structs support no inheritance, so they can never be a Mass Fragment subclass
	// All Mass Fragments are C++ native structs loaded at startup
	// Therefore return false here, filtering out all unloaded structs
	return false;
}

//================ Filter.Utilities																				========

bool FMassFragmentStructFilter::IsAllowedMassFragmentType(const UScriptStruct* InFragment) const
{
	if (!::IsValid(InFragment))
	{
		return false;
	}

	// Get the Mass Fragment base types
	static const UScriptStruct* MassFragmentStruct = FMassFragment::StaticStruct();
	static const UScriptStruct* MassChunkFragmentStruct = FMassChunkFragment::StaticStruct();
	static const UScriptStruct* MassSharedFragmentStruct = FMassSharedFragment::StaticStruct();
#if MASSAPI_ENGINE_AT_LEAST(5, 5)
	static const UScriptStruct* MassConstSharedFragmentStruct = FMassConstSharedFragment::StaticStruct();
#endif

	// Check whether it inherits from one of these 4 Fragment types
	const bool bIsMassFragment = InFragment->IsChildOf(MassFragmentStruct);
	const bool bIsChunkFragment = InFragment->IsChildOf(MassChunkFragmentStruct);
	const bool bIsSharedFragment = InFragment->IsChildOf(MassSharedFragmentStruct);
#if MASSAPI_ENGINE_AT_LEAST(5, 5)
	const bool bIsConstSharedFragment = InFragment->IsChildOf(MassConstSharedFragmentStruct);
	return bIsMassFragment || bIsChunkFragment || bIsSharedFragment || bIsConstSharedFragment;
#else
	// 5.4: no engine const-shared type exists.
	return bIsMassFragment || bIsChunkFragment || bIsSharedFragment;
#endif
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ SGraphPinMassTagType																				========

//================ Construction																					========

void SGraphPinMassTagType::Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj)
{
	// Call the base class Construct
	SGraphPin::Construct(SGraphPin::FArguments(), InGraphPinObj);
}

//================ Widget.Creation																				========

TSharedRef<SWidget> SGraphPinMassTagType::GetDefaultValueWidget()
{
	// Create a combo button to display and pick the Tag
	return SAssignNew(ComboButton, SComboButton)
		.OnGetMenuContent(this, &SGraphPinMassTagType::OnGetMenuContent)
		.ContentPadding(FMargin(2.0f, 2.0f))
		.ButtonContent()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(1.0f)
			[
				SNew(STextBlock)
				.Text(this, &SGraphPinMassTagType::GetSelectedTagText)
				.ToolTipText(this, &SGraphPinMassTagType::GetSelectedTagTooltip)
				.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")))
			]
		];
}

//================ Event.Handlers																				========

TSharedRef<SWidget> SGraphPinMassTagType::OnGetMenuContent()
{
	// Get the currently selected Tag
	const UScriptStruct* CurrentTag = GetCurrentlySelectedTag();

	// Create a Tag Picker (uses SStructPicker + custom filter)
	return SNew(SBox)
		.MinDesiredWidth(480.f)
		.MaxDesiredHeight(480.f)
		[
			SNew(SStructPicker)
			.InitiallySelectedStruct(CurrentTag)
			.AllowNoneOption(true)
			.ShowSearchBox(true)
			.StructFilter(MakeShared<FMassTagStructFilter>())
			.OnStructPicked(this, &SGraphPinMassTagType::OnTagPicked)
		];
}

void SGraphPinMassTagType::OnTagPicked(const UScriptStruct* SelectedTag)
{
	if (GraphPinObj)
	{
		// Create a transaction to support undo/redo
		const FScopedTransaction Transaction(LOCTEXT("ChangeTagType", "Change Tag Type"));
		GraphPinObj->Modify();

		// Set the new Tag type
		GraphPinObj->DefaultObject = const_cast<UScriptStruct*>(SelectedTag);

		// Notify the Schema that the value changed
		if (const UEdGraphSchema* Schema = GraphPinObj->GetSchema())
		{
			Schema->TrySetDefaultObject(*GraphPinObj, const_cast<UScriptStruct*>(SelectedTag));
		}

		// Fire the pin value changed event
		if (GraphPinObj->GetOwningNode())
		{
			GraphPinObj->GetOwningNode()->PinDefaultValueChanged(GraphPinObj);
		}

		// Close the dropdown menu
		if (ComboButton.IsValid())
		{
			ComboButton->SetIsOpen(false);
		}
	}
}

FText SGraphPinMassTagType::GetSelectedTagText() const
{
	const UScriptStruct* CurrentTag = GetCurrentlySelectedTag();

	if (::IsValid(CurrentTag))
	{
		// Show the Tag name
		return FText::FromString(CurrentTag->GetName());
	}

	// Show a placeholder when nothing is selected
	return LOCTEXT("SelectTagPlaceholder", "Select Tag...");
}

FText SGraphPinMassTagType::GetSelectedTagTooltip() const
{
	const UScriptStruct* CurrentTag = GetCurrentlySelectedTag();

	if (::IsValid(CurrentTag))
	{
		// Show the full Tag path
		return FText::FromString(CurrentTag->GetPathName());
	}

	return LOCTEXT("SelectTagTooltip", "Click to select a Mass Tag type");
}

//================ Properties.UI																					========

const UScriptStruct* SGraphPinMassTagType::GetCurrentlySelectedTag() const
{
	if (GraphPinObj && GraphPinObj->DefaultObject)
	{
		return Cast<UScriptStruct>(GraphPinObj->DefaultObject);
	}

	return nullptr;
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ FMassTagStructFilter																			========

bool FMassTagStructFilter::IsStructAllowed(
	const FStructViewerInitializationOptions& InInitOptions,
	const UScriptStruct* InTag,
	TSharedRef<FStructViewerFilterFuncs> InFilterFuncs)
{
	if (!::IsValid(InTag))
	{
		return false;
	}

	// Check whether it is an allowed Mass Tag type
	return IsAllowedMassTagType(InTag);
}

bool FMassTagStructFilter::IsUnloadedStructAllowed(
	const FStructViewerInitializationOptions& InInitOptions,
	const FSoftObjectPath& InTagPath,
	TSharedRef<FStructViewerFilterFuncs> InFilterFuncs)
{
	// User-defined structs support no inheritance, so they can never be a Mass Tag subclass
	// All Mass Tags are C++ native structs loaded at startup
	// Therefore return false here, filtering out all unloaded structs
	return false;
}

//================ Filter.Utilities																				========

bool FMassTagStructFilter::IsAllowedMassTagType(const UScriptStruct* InTag) const
{
	if (!::IsValid(InTag))
	{
		return false;
	}

	// Get the Mass Tag base type
	static const UScriptStruct* MassTagStruct = FMassTag::StaticStruct();

	// Check whether it inherits from FMassTag
	return InTag->IsChildOf(MassTagStruct);
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ SGraphPinFlagNameList

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

void SGraphPinFlagNameList::Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj)
{
	SGraphPin::Construct(SGraphPin::FArguments(), InGraphPinObj);
	RefreshFlagNameOptions(FlagNameOptions);
}

TSharedRef<SWidget> SGraphPinFlagNameList::GetDefaultValueWidget()
{
	return SAssignNew(ComboButton, SComboButton)
		.OnGetMenuContent(this, &SGraphPinFlagNameList::OnGetMenuContent)
		.ContentPadding(FMargin(2.0f, 2.0f))
		.ButtonContent()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(1.0f)
			[
				SNew(STextBlock)
				.Text(this, &SGraphPinFlagNameList::GetSelectedFlagNameText)
				.ToolTipText(this, &SGraphPinFlagNameList::GetSelectedFlagNameTooltip)
				.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")))
			]
		];
}

TSharedRef<SWidget> SGraphPinFlagNameList::OnGetMenuContent()
{
	// Refresh options from settings (designer may have added flags since last open)
	RefreshFlagNameOptions(FlagNameOptions);

	return SNew(SBox)
		.MinDesiredWidth(280.f)
		.MaxDesiredHeight(400.f)
		[
			SNew(SComboBox<FName>)
			.OptionsSource(&FlagNameOptions)
			.InitiallySelectedItem(GetCurrentlySelectedFlagName())
			.OnSelectionChanged_Lambda([this](FName Item, ESelectInfo::Type)
			{
				OnFlagNamePicked(Item);
			})
			.OnGenerateWidget_Lambda([](FName Item) -> TSharedRef<SWidget>
			{
				return SNew(SBox)
					.Padding(FMargin(6.0f, 3.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromName(Item))
						.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")))
					];
			})
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { return GetSelectedFlagNameText(); })
				.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")))
			]
		];
}

void SGraphPinFlagNameList::OnFlagNamePicked(FName SelectedFlagName)
{
	if (GraphPinObj)
	{
		const FScopedTransaction Transaction(LOCTEXT("ChangeFlagName", "Change Flag Name"));
		GraphPinObj->Modify();

		// Write FName string to DefaultValue
		GraphPinObj->DefaultValue = SelectedFlagName.ToString();

		if (const UEdGraphSchema* Schema = GraphPinObj->GetSchema())
		{
			Schema->TrySetDefaultValue(*GraphPinObj, SelectedFlagName.ToString());
		}

		if (GraphPinObj->GetOwningNode())
		{
			GraphPinObj->GetOwningNode()->PinDefaultValueChanged(GraphPinObj);
		}

		if (ComboButton.IsValid())
		{
			ComboButton->SetIsOpen(false);
		}
	}
}

FText SGraphPinFlagNameList::GetSelectedFlagNameText() const
{
	const FName Current = GetCurrentlySelectedFlagName();
	if (!Current.IsNone())
	{
		return FText::FromName(Current);
	}
	return LOCTEXT("SelectFlagPlaceholder", "Select Flag...");
}

FText SGraphPinFlagNameList::GetSelectedFlagNameTooltip() const
{
	const FName Current = GetCurrentlySelectedFlagName();
	if (!Current.IsNone())
	{
		return FText::FromName(Current);
	}
	return LOCTEXT("SelectFlagTooltip", "Click to select a flag name from Project Settings");
}

void SGraphPinFlagNameList::RefreshFlagNameOptions(TArray<FName>& OutOptions)
{
	OutOptions.Reset();
	if (const UMassAPIFlagSettings* Settings = GetDefault<UMassAPIFlagSettings>())
	{
		Settings->FlagRegistry.GetKeys(OutOptions);
		// Sort for consistent UI
		OutOptions.Sort([](const FName& A, const FName& B) { return A.FastLess(B); });
	}
}

FName SGraphPinFlagNameList::GetCurrentlySelectedFlagName() const
{
	if (GraphPinObj && !GraphPinObj->DefaultValue.IsEmpty())
	{
		return FName(*GraphPinObj->DefaultValue);
	}
	return NAME_None;
}

#endif // WITH_EDITOR

#undef LOCTEXT_NAMESPACE

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
