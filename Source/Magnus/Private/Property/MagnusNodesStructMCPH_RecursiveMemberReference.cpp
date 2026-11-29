/*
* Magnus Utilities
* Author: Ember, All Rights Reserved.
*/

#include "Property/MagnusNodesStruct.h"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#if WITH_EDITOR

// Define the current struct type for MCPH_THIS_CLASS macro
#define MCPH_CURRENT_STRUCT FStructRecursiveMemberReference

BEGIN_MCPH_IMPLEMENT(FStructRecursiveMemberReference)

MCPH_HEADER_IMPLEMENT
{
	// Get the property handle
	StructTypeHandle = PropertyHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FStructRecursiveMemberReference, StructType));
	MemberPathsHandle = PropertyHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FStructRecursiveMemberReference, MemberPaths));

	// Get the current struct type
	if (StructTypeHandle.IsValid())
	{
		UObject* StructObject = nullptr;
		StructTypeHandle->GetValue(StructObject);
		CurrentStructType = Cast<UScriptStruct>(StructObject);

		// Listen for StructType changes
		StructTypeHandle->SetOnPropertyValueChanged(FSimpleDelegate::CreateSP(this, &MCPH_THIS_CLASS::OnStructTypeChanged));
	}
}

MCPH_CHILDREN_IMPLEMENT
{
	// Build the member tree recursively
	BuildRecursiveMemberRows(ChildBuilder, CurrentStructType.Get(), TArray<FString>());
}

void MCPH_THIS_CLASS::BuildRecursiveMemberRows(
	IDetailChildrenBuilder& ChildBuilder,
	const UScriptStruct* StructType,
	const TArray<FString>& ParentPath)
{
	if (!::IsValid(StructType))
		return;

	// Iterate all members
	for (TFieldIterator<FProperty> It(StructType); It; ++It)
	{
		FProperty* Property = *It;
		if (!Property)
			continue;

		FString PropertyName = Property->GetName();
		FString PropertyType = Property->GetCPPType();
		FText PropertyDisplayName = Property->GetDisplayNameText();

		// Build the full path
		TArray<FString> CurrentPath = ParentPath;
		CurrentPath.Add(PropertyName);
		FString FullPath = FString::Join(CurrentPath, TEXT("."));

		// Check whether it is a struct type
		FStructProperty* StructProperty = CastField<FStructProperty>(Property);
		bool bIsStruct = (StructProperty != nullptr && StructProperty->Struct != nullptr);

		if (bIsStruct)
		{
			// If it is a struct, create a Group
			IDetailGroup& Group = ChildBuilder.AddGroup(FName(*FullPath), PropertyDisplayName);
			Group.ToggleExpansion(true); // expanded by default

			// Add a CheckBox row
			Group.HeaderRow()
				.NameContent()
				[
					SNew(SHorizontalBox)
						// CheckBox
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						[
							SNew(SCheckBox)
								.IsChecked_Lambda([this, FullPath]()
									{
										return IsPathSelected(FullPath) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
									})
								.OnCheckStateChanged_Lambda([this, FullPath](ECheckBoxState NewState)
									{
										TogglePathSelection(FullPath);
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
					// Type info
					SNew(STextBlock)
						.Text(FText::FromString(PropertyType))
						.Font(IDetailLayoutBuilder::GetDetailFont())
						.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
				];

			// Recursively build child members
			BuildRecursiveMemberRowsForGroup(Group, StructProperty->Struct, CurrentPath);
		}
		else
		{
			// If not a struct, create a CheckBox row directly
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
								.IsChecked_Lambda([this, FullPath]()
									{
										return IsPathSelected(FullPath) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
									})
								.OnCheckStateChanged_Lambda([this, FullPath](ECheckBoxState NewState)
									{
										TogglePathSelection(FullPath);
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
					// Type info
					SNew(STextBlock)
						.Text(FText::FromString(PropertyType))
						.Font(IDetailLayoutBuilder::GetDetailFont())
						.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
				];
		}
	}
}

void MCPH_THIS_CLASS::BuildRecursiveMemberRowsForGroup(
	IDetailGroup& Group,
	const UScriptStruct* StructType,
	const TArray<FString>& ParentPath)
{
	if (!::IsValid(StructType))
		return;

	// Iterate all child members
	for (TFieldIterator<FProperty> It(StructType); It; ++It)
	{
		FProperty* Property = *It;
		if (!Property)
			continue;

		FString PropertyName = Property->GetName();
		FString PropertyType = Property->GetCPPType();
		FText PropertyDisplayName = Property->GetDisplayNameText();

		// Build the full path
		TArray<FString> CurrentPath = ParentPath;
		CurrentPath.Add(PropertyName);
		FString FullPath = FString::Join(CurrentPath, TEXT("."));

		// Check whether it is a struct type
		FStructProperty* StructProperty = CastField<FStructProperty>(Property);
		bool bIsStruct = (StructProperty != nullptr && StructProperty->Struct != nullptr);

		if (bIsStruct)
		{
			// If it is a struct, create a nested Group
			IDetailGroup& NestedGroup = Group.AddGroup(FName(*FullPath), PropertyDisplayName);
			NestedGroup.ToggleExpansion(true); // expanded by default

			// Add a CheckBox row
			NestedGroup.HeaderRow()
				.NameContent()
				[
					SNew(SHorizontalBox)
						// CheckBox
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						[
							SNew(SCheckBox)
								.IsChecked_Lambda([this, FullPath]()
									{
										return IsPathSelected(FullPath) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
									})
								.OnCheckStateChanged_Lambda([this, FullPath](ECheckBoxState NewState)
									{
										TogglePathSelection(FullPath);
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
					// Type info
					SNew(STextBlock)
						.Text(FText::FromString(PropertyType))
						.Font(IDetailLayoutBuilder::GetDetailFont())
						.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
				];

			// Recursively build child members
			BuildRecursiveMemberRowsForGroup(NestedGroup, StructProperty->Struct, CurrentPath);
		}
		else
		{
			// If not a struct, add a CheckBox row directly in the Group
			Group.AddWidgetRow()
				.NameContent()
				[
					SNew(SHorizontalBox)
						// CheckBox
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						[
							SNew(SCheckBox)
								.IsChecked_Lambda([this, FullPath]()
									{
										return IsPathSelected(FullPath) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
									})
								.OnCheckStateChanged_Lambda([this, FullPath](ECheckBoxState NewState)
									{
										TogglePathSelection(FullPath);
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
					// Type info
					SNew(STextBlock)
						.Text(FText::FromString(PropertyType))
						.Font(IDetailLayoutBuilder::GetDetailFont())
						.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
				];
		}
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

	// Clear member paths
	if (MemberPathsHandle.IsValid())
	{
		TArray<void*> RawData;
		MemberPathsHandle->AccessRawData(RawData);

		for (void* Data : RawData)
		{
			if (Data)
			{
				TArray<FString>* PathsArray = static_cast<TArray<FString>*>(Data);
				PathsArray->Empty();
			}
		}

		MemberPathsHandle->NotifyPostChange(EPropertyChangeType::ValueSet);
	}
}

bool MCPH_THIS_CLASS::IsPathSelected(const FString& Path) const
{
	if (!MemberPathsHandle.IsValid())
		return false;

	TArray<void*> RawData;
	MemberPathsHandle->AccessRawData(RawData);

	for (void* Data : RawData)
	{
		if (Data)
		{
			TArray<FString>* PathsArray = static_cast<TArray<FString>*>(Data);
			if (PathsArray->Contains(Path))
				return true;
		}
	}

	return false;
}

bool MCPH_THIS_CLASS::IsParentOf(const FString& ParentPath, const FString& ChildPath) const
{
	// Check whether ChildPath starts with "ParentPath."
	return ChildPath.StartsWith(ParentPath + TEXT("."));
}

bool MCPH_THIS_CLASS::IsChildOf(const FString& ChildPath, const FString& ParentPath) const
{
	return IsParentOf(ParentPath, ChildPath);
}

void MCPH_THIS_CLASS::RemoveConflictingPaths(const FString& Path, TArray<FString>& Paths) const
{
	// Remove all paths that are a parent or child of Path
	Paths.RemoveAll([this, &Path](const FString& ExistingPath)
		{
			// Remove ExistingPath if it is a parent or child of Path
			return IsParentOf(ExistingPath, Path) || IsChildOf(ExistingPath, Path);
		});
}

void MCPH_THIS_CLASS::TogglePathSelection(const FString& Path)
{
	if (!MemberPathsHandle.IsValid())
		return;

	TArray<void*> RawData;
	MemberPathsHandle->AccessRawData(RawData);

	for (void* Data : RawData)
	{
		if (Data)
		{
			TArray<FString>* PathsArray = static_cast<TArray<FString>*>(Data);

			// Check whether Path is already selected
			bool bWasSelected = PathsArray->Contains(Path);

			if (bWasSelected)
			{
				// Deselect: remove directly
				PathsArray->Remove(Path);
			}
			else
			{
				// Select: first remove all conflicting paths, then add
				RemoveConflictingPaths(Path, *PathsArray);
				PathsArray->Add(Path);
			}
		}
	}

	// Notify that the property changed
	MemberPathsHandle->NotifyPostChange(EPropertyChangeType::ValueSet);
}

FText MCPH_THIS_CLASS::GetCurrentValueText() const
{
	if (!CurrentStructType.IsValid())
	{
		return NSLOCTEXT("StructRecursiveMemberRef", "NoStruct", "No Struct Selected");
	}

	if (!MemberPathsHandle.IsValid())
	{
		return FText::Format(
			NSLOCTEXT("StructRecursiveMemberRef", "StructOnly", "{0} :: (No Member)"),
			CurrentStructType->GetDisplayNameText()
		);
	}

	// Get the number of currently selected paths
	TArray<void*> RawData;
	MemberPathsHandle->AccessRawData(RawData);

	int32 TotalCount = 0;
	for (void* Data : RawData)
	{
		if (Data)
		{
			TArray<FString>* PathsArray = static_cast<TArray<FString>*>(Data);
			TotalCount += PathsArray->Num();
		}
	}

	if (TotalCount == 0)
	{
		return FText::Format(
			NSLOCTEXT("StructRecursiveMemberRef", "StructOnly", "{0} :: (No Member)"),
			CurrentStructType->GetDisplayNameText()
		);
	}

	if (TotalCount == 1)
	{
		// Show a single path
		for (void* Data : RawData)
		{
			if (Data)
			{
				TArray<FString>* PathsArray = static_cast<TArray<FString>*>(Data);
				if (PathsArray->Num() > 0)
				{
					return FText::Format(
						NSLOCTEXT("StructRecursiveMemberRef", "Single", "{0} :: {1}"),
						CurrentStructType->GetDisplayNameText(),
						FText::FromString((*PathsArray)[0])
					);
				}
			}
		}
	}

	// Show multiple paths
	return FText::Format(
		NSLOCTEXT("StructRecursiveMemberRef", "Multiple", "{0} :: [{1} members]"),
		CurrentStructType->GetDisplayNameText(),
		FText::AsNumber(TotalCount)
	);
}

FReply MCPH_THIS_CLASS::OnClearClicked()
{
	// Clear all values
	if (StructTypeHandle.IsValid())
	{
		StructTypeHandle->SetValue((UObject*)nullptr);
	}

	if (MemberPathsHandle.IsValid())
	{
		TArray<void*> RawData;
		MemberPathsHandle->AccessRawData(RawData);

		for (void* Data : RawData)
		{
			if (Data)
			{
				TArray<FString>* PathsArray = static_cast<TArray<FString>*>(Data);
				PathsArray->Empty();
			}
		}

		MemberPathsHandle->NotifyPostChange(EPropertyChangeType::ValueSet);
	}

	CurrentStructType = nullptr;

	return FReply::Handled();
}

END_MCPH_IMPLEMENT

#undef MCPH_CURRENT_STRUCT

#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
