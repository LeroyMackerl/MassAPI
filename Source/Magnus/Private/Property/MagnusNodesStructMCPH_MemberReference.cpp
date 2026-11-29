/*
* Magnus Utilities
* Author: Ember, All Rights Reserved.
*/

#include "Property/MagnusNodesStruct.h"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#if WITH_EDITOR


// Define the current struct type for MCPH_THIS_CLASS macro
#define MCPH_CURRENT_STRUCT FStructMemberReference

BEGIN_MCPH_IMPLEMENT(FStructMemberReference)

MCPH_HEADER_IMPLEMENT
{
	// Save the main property handle
	this->MainPropertyHandle = PropertyHandle;

// Get child property handle
StructTypeHandle = PropertyHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FStructMemberReference, StructType));
MemberPathHandle = PropertyHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FStructMemberReference, MemberPath));

// Load filter from Meta
LoadFilterFromMeta();

// Get current struct type
if (StructTypeHandle.IsValid())
{
	UObject* StructObject = nullptr;
	StructTypeHandle->GetValue(StructObject);
	CurrentStructType = Cast<UScriptStruct>(StructObject);

	// Watch for StructType changes
	StructTypeHandle->SetOnPropertyValueChanged(
		FSimpleDelegate::CreateSP(this, &MCPH_THIS_CLASS::OnStructTypeChanged)
	);
}

/* // Build the header row
HeaderRow
	.NameContent()
	[
		PropertyHandle->CreatePropertyNameWidget()
	]
	.ValueContent()
	.MinDesiredWidth(300.0f)
	.MaxDesiredWidth(600.0f)
	[
		SNew(SHorizontalBox)
// Show current value
		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		.VAlign(VAlign_Center)
		.Padding(2.0f)
		[
			SNew(STextBlock)
			.Text(this, &MCPH_THIS_CLASS::GetCurrentValueText)
			.Font(IDetailLayoutBuilder::GetDetailFont())
		]
	];*/
}

MCPH_CHILDREN_IMPLEMENT
{
	// Build only first-level member rows (filter applied)
	BuildFirstLevelMemberRows(ChildBuilder);
}

void MCPH_THIS_CLASS::BuildFirstLevelMemberRows(IDetailChildrenBuilder& ChildBuilder)
{
	// Re-read the struct type each time (ensure latest value)
	UScriptStruct* StructType = nullptr;
	if (StructTypeHandle.IsValid())
	{
		UObject* StructObject = nullptr;
		StructTypeHandle->GetValue(StructObject);
		StructType = Cast<UScriptStruct>(StructObject);

		// Update the cache in sync
		CurrentStructType = StructType;
	}

	if (!::IsValid(StructType))
		return;

	// Iterate first-level members only
	for (TFieldIterator<FProperty> It(StructType); It; ++It)
	{
		FProperty* Property = *It;
		if (!Property)
			continue;

		// ====== Apply filter
		if (!ShouldShowProperty(Property))
			continue;

		FString PropertyName = Property->GetName();
		FString PropertyType = Property->GetCPPType();
		FText PropertyDisplayName = Property->GetDisplayNameText();

		// Create a radio-button row
		ChildBuilder.AddCustomRow(PropertyDisplayName)
			.NameContent()
			[
				SNew(SHorizontalBox)
					// CheckBox
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SNew(SCheckBox)
							.IsChecked_Lambda([this, PropertyName]()
								{
									return IsPathSelected(PropertyName)
										? ECheckBoxState::Checked
										: ECheckBoxState::Unchecked;
								})
							.OnCheckStateChanged_Lambda([this, PropertyName](ECheckBoxState NewState)
								{
									if (NewState == ECheckBoxState::Checked)
									{
										SetSelectedPath(PropertyName);
									}
								})
					]
				// Member name
				+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					.Padding(FMargin(5, 0))
					[
						SNew(STextBlock)
							.Text(PropertyDisplayName)
							.Font(IDetailLayoutBuilder::GetDetailFont())
					]
			]
		.ValueContent()
			[
				// Type information
				SNew(STextBlock)
					.Text(FText::FromString(PropertyType))
					.Font(IDetailLayoutBuilder::GetDetailFont())
					.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
			];
	}
}

void MCPH_THIS_CLASS::OnStructTypeChanged()
{
	// Update the current struct type
	if (StructTypeHandle.IsValid())
	{
		UObject* StructObject = nullptr;
		StructTypeHandle->GetValue(StructObject);
		CurrentStructType = Cast<UScriptStruct>(StructObject);
	}

	// Clear the member path
	if (MemberPathHandle.IsValid())
	{
		MemberPathHandle->SetValue(FString());
	}
}

bool MCPH_THIS_CLASS::IsPathSelected(const FString& Path) const
{
	if (!MemberPathHandle.IsValid())
		return false;

	FString CurrentPath;
	MemberPathHandle->GetValue(CurrentPath);
	return CurrentPath == Path;
}

void MCPH_THIS_CLASS::SetSelectedPath(const FString& Path)
{
	if (!MemberPathHandle.IsValid())
		return;

	MemberPathHandle->SetValue(Path);
}

FText MCPH_THIS_CLASS::GetCurrentValueText() const
{
	if (!CurrentStructType.IsValid())
	{
		return NSLOCTEXT("StructMemberRef", "NoStruct", "No Struct Selected");
	}

	FString CurrentPath;
	if (MemberPathHandle.IsValid())
	{
		MemberPathHandle->GetValue(CurrentPath);
	}

	if (CurrentPath.IsEmpty())
	{
		return FText::Format(
			NSLOCTEXT("StructMemberRef", "StructOnly", "{0} :: (No Member)"),
			CurrentStructType->GetDisplayNameText()
		);
	}

	return FText::Format(
		NSLOCTEXT("StructMemberRef", "Single", "{0} :: {1}"),
		CurrentStructType->GetDisplayNameText(),
		FText::FromString(CurrentPath)
	);
}

//====== Filter-related implementation

void MCPH_THIS_CLASS::LoadFilterFromMeta()
{
	CurrentFilterFunc = nullptr;

	if (!MainPropertyHandle.IsValid())
		return;

	// Read the meta tag "PropertyFilter"
	const FString& FilterString = MainPropertyHandle->GetMetaData(TEXT("PropertyFilter"));

	if (FilterString.IsEmpty())
	{
		// No filter, show all properties
		return;
	}

	// Built-in filter shortcuts
	if (FilterString.Equals(TEXT("ContainerOnly"), ESearchCase::IgnoreCase))
	{
		CurrentFilterFunc = [this](const FProperty* Property) -> bool
			{
				return IsContainerProperty(Property);
			};
		return;
	}

	if (FilterString.Equals(TEXT("SingleOnly"), ESearchCase::IgnoreCase))
	{
		CurrentFilterFunc = [this](const FProperty* Property) -> bool
			{
				return IsSingleProperty(Property);
			};
		return;
	}

	if (FilterString.Equals(TEXT("NumericOnly"), ESearchCase::IgnoreCase))
	{
		CurrentFilterFunc = [this](const FProperty* Property) -> bool
			{
				return IsNumericProperty(Property);
			};
		return;
	}

	// Look up custom filter in the global registry
	FName FilterName(*FilterString);
	if (FPropertyFilterFunc* RegisteredFilter = FStructMemberPropertyFilterRegistry::GetFilter(FilterName))
	{
		CurrentFilterFunc = *RegisteredFilter;
	}
	else
	{
		// Filter not found, log a warning
		UE_LOG(LogTemp, Warning, TEXT("FStructMemberReference: Property filter '%s' not found. Showing all properties."), *FilterString);
	}
}

bool MCPH_THIS_CLASS::ShouldShowProperty(const FProperty* Property) const
{
	if (!Property)
		return false;

	// If no filter, show all properties
	if (!CurrentFilterFunc)
		return true;

	// Apply the filter
	return CurrentFilterFunc(Property);
}

//====== Built-in filter helpers

bool MCPH_THIS_CLASS::IsContainerProperty(const FProperty* Property)
{
	if (!Property)
		return false;

	// Check whether it is a container type
	return Property->IsA<FArrayProperty>() ||
		Property->IsA<FSetProperty>() ||
		Property->IsA<FMapProperty>();
}

bool MCPH_THIS_CLASS::IsSingleProperty(const FProperty* Property)
{
	if (!Property)
		return false;

	// Not a container type means single type
	return !IsContainerProperty(Property);
}

bool MCPH_THIS_CLASS::IsNumericProperty(const FProperty* Property)
{
	if (!Property)
		return false;

	// Check whether it is a numeric type
	return Property->IsA<FIntProperty>() ||
		Property->IsA<FInt64Property>() ||
		Property->IsA<FUInt32Property>() ||
		Property->IsA<FUInt64Property>() ||
		Property->IsA<FFloatProperty>() ||
		Property->IsA<FDoubleProperty>() ||
		Property->IsA<FByteProperty>() ||
		Property->IsA<FInt8Property>() ||
		Property->IsA<FInt16Property>() ||
		Property->IsA<FUInt16Property>();
}

END_MCPH_IMPLEMENT

#undef MCPH_CURRENT_STRUCT

#endif // WITH_EDITOR

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
