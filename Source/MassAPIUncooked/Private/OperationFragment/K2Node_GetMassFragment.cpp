/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#include "OperationFragment/K2Node_GetMassFragment.h"
#include "MassAPIFuncLib.h"
#include "MassAPIStructs.h"
#include "MassEntityTypes.h"
#include "EdGraphSchema_K2.h"
#include "BlueprintNodeSpawner.h"
#include "BlueprintActionDatabaseRegistrar.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "KismetCompiler.h"
#include "NodeCompiler/Magnus_HyperNodeCompilerHandler.h"

#include "MassAPIWorldContextPin.h"
#include "Struct/K2Node_GetStructRecursiveMember.h"

#define LOCTEXT_NAMESPACE "K2Node_GetMassFragment"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

namespace UK2Node_GetMembersFromFragmentHelper
{
	// Map of DataSource type to title
	static const TMap<EMassFragmentSourceDataType, FText> DataSourceTypeTitles =
	{
		{ EMassFragmentSourceDataType::None,				LOCTEXT("NodeTitle_None", "GetMassFragment") },
		{ EMassFragmentSourceDataType::EntityHandle,		LOCTEXT("NodeTitle_Entity", "GetMassFragment-Entity") },
		{ EMassFragmentSourceDataType::EntityTemplateData,	LOCTEXT("NodeTitle_Template", "GetMassFragment-Template") }
	};

	// 4. Get - Icon Colors
	static const TMap<EMassFragmentSourceDataType, FLinearColor> DataSourceIconColors =
	{
		{ EMassFragmentSourceDataType::None,                FLinearColor(0.0f, 1.0f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityHandle,        FLinearColor(0.0f, 1.0f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityTemplateData,  FLinearColor(0.0f, 1.0f, 0.0f, 1.0f) },
	};

	// 4. Get - Title Colors
	static const TMap<EMassFragmentSourceDataType, FLinearColor> DataSourceTitleColors =
	{
		{ EMassFragmentSourceDataType::None,                FLinearColor(0.0f, 0.0f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityHandle,        FLinearColor(0.0f, 1.0f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityTemplateData,  FLinearColor(0.0f, 1.0f, 0.0f, 1.0f) },
	};
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Node.Configuration																			========

//———————— Node.Appearance																							————

FText UK2Node_GetMassFragment::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return UK2Node_GetMembersFromFragmentHelper::DataSourceTypeTitles.FindRef(CachedDataSourceType);
}

FText UK2Node_GetMassFragment::GetMenuCategory() const
{
	return LOCTEXT("MenuCategory_Composition", "MassAPI|Composition");
}

FText UK2Node_GetMassFragment::GetTooltipText() const
{
	return LOCTEXT("Tooltip", "Get members from a fragment.");
}

FSlateIcon UK2Node_GetMassFragment::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = UK2Node_GetMembersFromFragmentHelper::DataSourceIconColors.FindRef(CachedDataSourceType);

	static FSlateIcon Icon("EditorStyle", "GraphEditor.BreakStruct_16x");
	return Icon;
}

FLinearColor UK2Node_GetMassFragment::GetNodeTitleColor() const
{
	return UK2Node_GetMembersFromFragmentHelper::DataSourceTitleColors.FindRef(CachedDataSourceType);
}

//================ Pin.Management																				========

//———————— Pin.Construction																							————

void UK2Node_GetMassFragment::AllocateDefaultPins()
{
	// Pure node, no exec pin needed

	// Create the DataSource pin (Wildcard, accepts FEntityHandle and FEntityTemplateData, by-reference)
	UEdGraphPin* DataSourcePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, DataSourcePinName());
	DataSourcePin->PinType.bIsReference = true;

	// Create the FragmentType pin (for type selection)
	UEdGraphPin* FragmentTypePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Struct, UScriptStruct::StaticClass(), FragmentTypePinName());
	FragmentTypePin->PinType.PinSubCategory = UEdGraphSchema_K2::PSC_Self;

	// Decide which output pins to create based on bGetMember
	if (bGetMember)
	{
		// Get-member mode: no OutFragment pin here; member output pins are created later by OnMemberReferenceChanged
	}
	else
	{
		// Standard mode: create the OutFragment pin (dynamic type, starts as Wildcard, by-reference)
		UEdGraphPin* OutFragmentPin = CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Wildcard, FragmentOutPinName());
		OutFragmentPin->PinType.bIsReference = true;
	}

	// Optional WorldContext pass-through pin
	if (bShowWorldContext)
	{
		MassAPIWorldContext::CreateOn(this);
	}

	Super::AllocateDefaultPins();

	// Initialize the DataSource type
	UpdateDataSourceType();

	// In get-member mode, initialize the member pins
	if (bGetMember)
	{
		OnMemberReferenceChanged();
	}
}

//———————— Pin.Modification																							————

void UK2Node_GetMassFragment::ReallocatePinsDuringReconstruction(TArray<UEdGraphPin*>& OldPins)
{
	Super::ReallocatePinsDuringReconstruction(OldPins);

	// Restore the DataSource pin type
	for (const UEdGraphPin* OldPin : OldPins)
	{
		if (OldPin && OldPin->PinName == DataSourcePinName())
		{
			if (UEdGraphPin* NewDataSourcePin = FindPin(DataSourcePinName()))
			{
				NewDataSourcePin->PinType = OldPin->PinType;
				// Explicitly make sure the reference flag is set
				NewDataSourcePin->PinType.bIsReference = true;
			}
			break;
		}
	}

	// Update the cached DataSource type
	UpdateDataSourceType();

	// Restore the Fragment type
	UScriptStruct* OldFragmentStruct = nullptr;
	// Prioritize getting the type from the data pin itself, as this will be correct even if the pin was split.
	for (const UEdGraphPin* OldPin : OldPins)
	{
		if (OldPin && OldPin->PinName == FragmentOutPinName())
		{
			if (OldPin->PinType.PinSubCategoryObject.IsValid())
			{
				OldFragmentStruct = Cast<UScriptStruct>(OldPin->PinType.PinSubCategoryObject.Get());
			}
			break;
		}
	}

	// Fallback to the type selection pin if the data pin didn't have a type
	if (!::IsValid(OldFragmentStruct))
	{
		OldFragmentStruct = GetFragmentStructFromOldPins(OldPins);
	}

	// Apply the found struct to the new FragmentType pin
	if (::IsValid(OldFragmentStruct))
	{
		if (UEdGraphPin* FragmentTypePin = FindPin(FragmentTypePinName()))
		{
			FragmentTypePin->DefaultObject = OldFragmentStruct;
		}
	}
}

void UK2Node_GetMassFragment::PostReconstructNode()
{
	Super::PostReconstructNode();
	UpdateDataSourceType();
	OnFragmentTypeChanged();
}

//———————— Pin.ValueChange																							————

void UK2Node_GetMassFragment::PinDefaultValueChanged(UEdGraphPin* Pin)
{
	Super::PinDefaultValueChanged(Pin);
	if (Pin && Pin->PinName == FragmentTypePinName())
	{
		OnFragmentTypeChanged();
	}
}

//———————— Pin.Connection																							————

bool UK2Node_GetMassFragment::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	// Restrict the DataSource pin to FEntityHandle or FEntityTemplateData connections
	if (MyPin && MyPin->PinName == DataSourcePinName())
	{
		// Disallow connecting to Wildcard
		if (OtherPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			OutReason = LOCTEXT("DataSourceWildcardDisallowed", "DataSource cannot connect to Wildcard. It must be either FEntityHandle or FEntityTemplateData.").ToString();
			return true;
		}

		// Check whether it is a valid struct type
		if (const UScriptStruct* PinStruct = Cast<UScriptStruct>(OtherPin->PinType.PinSubCategoryObject.Get()))
		{
			// Only these two types are allowed
			if (PinStruct != FEntityHandle::StaticStruct() && PinStruct != FEntityTemplateData::StaticStruct())
			{
				OutReason = LOCTEXT("DataSourceMustBeHandleOrTemplate", "DataSource must be either FEntityHandle or FEntityTemplateData.").ToString();
				return true;
			}
		}
		else
		{
			// Not a struct type, reject the connection
			OutReason = LOCTEXT("DataSourceMustBeHandleOrTemplate", "DataSource must be either FEntityHandle or FEntityTemplateData.").ToString();
			return true;
		}
	}

	// Restrict the FragmentType pin to valid Fragment structs
	if (MyPin && MyPin->PinName == FragmentTypePinName())
	{
		if (const UScriptStruct* PinStruct = Cast<UScriptStruct>(OtherPin->PinType.PinSubCategoryObject.Get()))
		{
			if (!IsValidFragmentStruct(PinStruct))
			{
				OutReason = LOCTEXT("FragmentTypeMustBeValidMassStruct", "The provided struct must be a valid Mass struct for this node.").ToString();
				return true;
			}
		}
	}

	// Restrict the FragmentOut pin: when FragmentType is None, only 4 specific Fragment types may connect
	if (MyPin && MyPin->PinName == FragmentOutPinName())
	{
		// Check whether the FragmentType pin is None
		UScriptStruct* CurrentFragmentType = GetFragmentStruct();
		if (!::IsValid(CurrentFragmentType))
		{
			// FragmentType is None, check the connected pin type
			if (OtherPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
			{
				// Disallow connecting to Wildcard
				OutReason = LOCTEXT("OutFragmentWildcardDisallowed", "OutFragment cannot connect to Wildcard when FragmentType is None. Please select a specific Fragment type first.").ToString();
				return true;
			}

			// Check whether it is a struct type
			if (const UScriptStruct* PinStruct = Cast<UScriptStruct>(OtherPin->PinType.PinSubCategoryObject.Get()))
			{
				// Check whether it is a valid Fragment type
				if (!IsValidFragmentStruct(PinStruct))
				{
					OutReason = LOCTEXT("OutFragmentMustBeOneOfMassTypes", "OutFragment must be one of: FMassFragment, FMassChunkFragment, FMassSharedFragment, or FMassConstSharedFragment.").ToString();
					return true;
				}
			}
			else
			{
				// Not a struct type, reject the connection
				OutReason = LOCTEXT("OutFragmentMustBeValidFragment", "OutFragment must be a valid Mass Fragment struct type.").ToString();
				return true;
			}
		}
	}

	return Super::IsConnectionDisallowed(MyPin, OtherPin, OutReason);
}

void UK2Node_GetMassFragment::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::NotifyPinConnectionListChanged(Pin);

	// When the DataSource pin connection changes, update pin type and cache
	if (Pin && Pin->PinName == DataSourcePinName())
	{
		UEdGraphPin* DataSourcePin = FindPin(DataSourcePinName());
		if (DataSourcePin)
		{
			if (DataSourcePin->LinkedTo.Num() > 0)
			{
				// Connected: sync the type (keep the reference flag)
				UEdGraphPin* LinkedPin = DataSourcePin->LinkedTo[0];
				if (LinkedPin && LinkedPin->PinType.PinSubCategoryObject.IsValid())
				{
					DataSourcePin->PinType = LinkedPin->PinType;
					DataSourcePin->PinType.bIsReference = true;
				}
			}
			else
			{
				// Disconnected: restore Wildcard (keep the reference flag)
				DataSourcePin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
				DataSourcePin->PinType.PinSubCategoryObject = nullptr;
				DataSourcePin->PinType.bIsReference = true;
			}

			// Update the cached type
			UpdateDataSourceType();
			GetGraph()->NotifyNodeChanged(this);
		}
	}

	// When the FragmentType pin connection changes, update the Fragment output pin type
	if (Pin && Pin->PinName == FragmentTypePinName())
	{
		if (Pin->LinkedTo.Num() == 0)
		{
			OnFragmentTypeChanged();
		}
	}

	// When the FragmentOut pin connection changes, auto-update FragmentType (if currently None)
	if (Pin && Pin->PinName == FragmentOutPinName())
	{
		UEdGraphPin* FragmentOutPin = FindPin(FragmentOutPinName());
		UEdGraphPin* FragmentTypePin = FindPin(FragmentTypePinName());

		if (FragmentOutPin && FragmentTypePin)
		{
			if (FragmentOutPin->LinkedTo.Num() > 0)
			{
				// Connected: check whether FragmentType is None
				UScriptStruct* CurrentFragmentType = GetFragmentStruct();
				if (!::IsValid(CurrentFragmentType))
				{
					// FragmentType is None: take the type from the connected pin and update
					UEdGraphPin* LinkedPin = FragmentOutPin->LinkedTo[0];
					if (LinkedPin && LinkedPin->PinType.PinSubCategoryObject.IsValid())
					{
						if (UScriptStruct* ConnectedStruct = Cast<UScriptStruct>(LinkedPin->PinType.PinSubCategoryObject.Get()))
						{
							if (IsValidFragmentStruct(ConnectedStruct))
							{
								// Update the FragmentType pin and FragmentOut pin types (keep by-reference)
								FragmentTypePin->DefaultObject = ConnectedStruct;
								FragmentOutPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
								FragmentOutPin->PinType.PinSubCategoryObject = ConnectedStruct;
								FragmentOutPin->PinType.bIsReference = true;

								// Fire the fragment type changed event
								if (FragmentTypePin->GetOwningNode())
								{
									FragmentTypePin->GetOwningNode()->PinDefaultValueChanged(FragmentTypePin);
								}
							}
						}
					}
				}
				else
				{
					// FragmentType is not None: sync the FragmentOut pin type (keep by-reference)
					if (FragmentOutPin->PinType.PinSubCategoryObject != CurrentFragmentType)
					{
						FragmentOutPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
						FragmentOutPin->PinType.PinSubCategoryObject = CurrentFragmentType;
						FragmentOutPin->PinType.bIsReference = true;
					}
				}
			}
			else
			{
				// Disconnected: restore FragmentOut to Wildcard (when FragmentType is None; keep by-reference)
				UScriptStruct* CurrentFragmentType = GetFragmentStruct();
				if (!::IsValid(CurrentFragmentType) && FragmentOutPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard)
				{
					FragmentOutPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
					FragmentOutPin->PinType.PinSubCategoryObject = nullptr;
					FragmentOutPin->PinType.bIsReference = true;
					GetGraph()->NotifyNodeChanged(this);
				}
			}
		}
	}
}

//================ DataSource.Access																			========

void UK2Node_GetMassFragment::UpdateDataSourceType()
{
	UEdGraphPin* DataSourcePin = FindPin(DataSourcePinName());
	if (!DataSourcePin)
	{
		CachedDataSourceType = EMassFragmentSourceDataType::None;
		return;
	}

	UScriptStruct* DataSourceStruct = Cast<UScriptStruct>(DataSourcePin->PinType.PinSubCategoryObject.Get());

	if (DataSourceStruct == FEntityHandle::StaticStruct())
	{
		CachedDataSourceType = EMassFragmentSourceDataType::EntityHandle;
	}
	else if (DataSourceStruct == FEntityTemplateData::StaticStruct())
	{
		CachedDataSourceType = EMassFragmentSourceDataType::EntityTemplateData;
	}
	else
	{
		CachedDataSourceType = EMassFragmentSourceDataType::None;
	}
}

//================ Fragment.Access																				========

void UK2Node_GetMassFragment::OnFragmentTypeChanged()
{
	UEdGraphPin* FragmentOutPin = FindPin(FragmentOutPinName());
	UScriptStruct* SelectedStruct = GetFragmentStruct();

	bool bPinTypeChanged = false;

	// In get-member mode, update StructMemberReference and call OnMemberReferenceChanged
	if (bGetMember)
	{
		// Sync StructType into StructMemberReference
		if (StructMemberReference.StructType != SelectedStruct)
		{
			StructMemberReference.StructType = SelectedStruct;

			// Validate that existing MemberPaths are still valid in the new struct
			if (::IsValid(SelectedStruct))
			{
				TArray<FString> ValidPaths;
				for (const FString& Path : StructMemberReference.MemberPaths)
				{
					FProperty* Property = StructMemberHelper::FindPropertyByRecursivePath(SelectedStruct, Path);
					if (Property)
					{
						ValidPaths.Add(Path);
					}
				}

				// If any path is invalid, update MemberPaths
				if (ValidPaths.Num() != StructMemberReference.MemberPaths.Num())
				{
					StructMemberReference.MemberPaths = ValidPaths;
				}
			}
			else
			{
				// SelectedStruct is None: clear MemberPaths
				StructMemberReference.MemberPaths.Empty();
			}

			// Update the member output pins
			OnMemberReferenceChanged();
			bPinTypeChanged = true;
		}

		// Get-member mode should not have a FragmentOut pin; make sure it is hidden (standard mode maintains and shows it)
		if (FragmentOutPin)
		{
			if (!FragmentOutPin->bHidden)
			{
				FragmentOutPin->bHidden = true;
				FragmentOutPin->BreakAllPinLinks();
				bPinTypeChanged = true;
			}
		}
	}
	else
	{
		// Standard mode: handle the FragmentOut pin

		// When FragmentType is None, break links and hide the FragmentOut pin
		if (!::IsValid(SelectedStruct))
		{
			if (FragmentOutPin)
			{
				// Break all links
				if (FragmentOutPin->LinkedTo.Num() > 0)
				{
					FragmentOutPin->BreakAllPinLinks();
					bPinTypeChanged = true;
				}

				// Hide the pin
				if (!FragmentOutPin->bHidden)
				{
					FragmentOutPin->bHidden = true;
					bPinTypeChanged = true;
				}

				// Restore to Wildcard (keep by-reference)
				if (FragmentOutPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard)
				{
					FragmentOutPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
					FragmentOutPin->PinType.PinSubCategoryObject = nullptr;
					FragmentOutPin->PinType.bIsReference = true;
					bPinTypeChanged = true;
				}
			}
		}
		else if (FragmentOutPin && IsValidFragmentStruct(SelectedStruct))
		{
			// FragmentType is not None: unhide and update the FragmentOut pin type

			// [FIX] CHECK SPLIT STATUS
			// Only unhide if it's currently hidden AND it is NOT split (SubPins is empty).
			// If SubPins > 0, the pin was split by user and should remain hidden.
			if (FragmentOutPin->bHidden && FragmentOutPin->SubPins.Num() == 0)
			{
				FragmentOutPin->bHidden = false;
				bPinTypeChanged = true;
			}

			// Update the pin type (keep by-reference)
			if (FragmentOutPin->PinType.PinSubCategoryObject != SelectedStruct)
			{
				// Check for a link and whether it is legal (structs must match)
				bool bShouldBreakLinks = false;
				if (FragmentOutPin->LinkedTo.Num() > 0)
				{
					// Check whether the connected pin type matches the new SelectedStruct
					UEdGraphPin* LinkedPin = FragmentOutPin->LinkedTo[0];
					if (LinkedPin && LinkedPin->PinType.PinSubCategoryObject.IsValid())
					{
						UScriptStruct* LinkedStruct = Cast<UScriptStruct>(LinkedPin->PinType.PinSubCategoryObject.Get());
						// Break the link only if the connected struct differs from the new one
						if (LinkedStruct != SelectedStruct)
						{
							bShouldBreakLinks = true;
						}
					}
					else
					{
						// Connected pin type invalid, break the link
						bShouldBreakLinks = true;
					}
				}

				// Break links only when needed
				if (bShouldBreakLinks)
				{
					FragmentOutPin->BreakAllPinLinks();
					bPinTypeChanged = true;
				}

				FragmentOutPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
				FragmentOutPin->PinType.PinSubCategoryObject = SelectedStruct;
				FragmentOutPin->PinType.bIsReference = true;
				bPinTypeChanged = true;
			}
		}
	}

	if (bPinTypeChanged)
	{
		GetGraph()->NotifyNodeChanged(this);
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(GetBlueprint());
	}
}

bool UK2Node_GetMassFragment::IsValidFragmentStruct(const UScriptStruct* Struct) const
{
	if (!::IsValid(Struct))
	{
		return false;
	}

	// Check whether it is one of the 4 allowed Mass Fragment types
	const bool bIsMassFragment = Struct->IsChildOf(FMassFragment::StaticStruct());
	const bool bIsChunkFragment = Struct->IsChildOf(FMassChunkFragment::StaticStruct());
	const bool bIsSharedFragment = Struct->IsChildOf(FMassSharedFragment::StaticStruct());
	const bool bIsConstSharedFragment = Struct->IsChildOf(FMassConstSharedFragment::StaticStruct());

	return bIsMassFragment || bIsChunkFragment || bIsSharedFragment || bIsConstSharedFragment;
}

UScriptStruct* UK2Node_GetMassFragment::GetFragmentStruct() const
{
	UEdGraphPin* FragmentTypePin = FindPin(FragmentTypePinName());
	if (FragmentTypePin && FragmentTypePin->DefaultObject != nullptr && FragmentTypePin->LinkedTo.Num() == 0)
	{
		return Cast<UScriptStruct>(FragmentTypePin->DefaultObject);
	}
	return nullptr;
}

UScriptStruct* UK2Node_GetMassFragment::GetFragmentStructFromOldPins(const TArray<UEdGraphPin*>& OldPins) const
{
	const UEdGraphPin* FragmentTypePin = nullptr;
	for (const UEdGraphPin* OldPin : OldPins)
	{
		if (OldPin->PinName == FragmentTypePinName())
		{
			FragmentTypePin = OldPin;
			break;
		}
	}

	if (FragmentTypePin && FragmentTypePin->DefaultObject != nullptr && FragmentTypePin->LinkedTo.Num() == 0)
	{
		return Cast<UScriptStruct>(FragmentTypePin->DefaultObject);
	}
	return nullptr;
}

//================ Member.Access																				========

void UK2Node_GetMassFragment::OnMemberReferenceChanged()
{
	if (!bGetMember)
	{
		return;  // Not in get-member mode, nothing to do
	}

	UScriptStruct* FragmentStruct = GetFragmentStruct();

	// Sync the StructType of StructMemberReference
	if (StructMemberReference.StructType != FragmentStruct)
	{
		StructMemberReference.StructType = FragmentStruct;
	}

	// Save all output pin connections before deleting the pins
	TMap<FName, TArray<UEdGraphPin*>> OldPinConnections;
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin && Pin->Direction == EGPD_Output && Pin->LinkedTo.Num() > 0)
		{
			OldPinConnections.Add(Pin->PinName, Pin->LinkedTo);
		}
	}

	// Remove all output pins (they are recreated in the correct order)
	TArray<UEdGraphPin*> OutputPinsToRemove;
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin && Pin->Direction == EGPD_Output)
		{
			OutputPinsToRemove.Add(Pin);
		}
	}

	for (UEdGraphPin* Pin : OutputPinsToRemove)
	{
		Pin->BreakAllPinLinks();
		Pins.Remove(Pin);
	}

	bool bPinTypeChanged = (OutputPinsToRemove.Num() > 0);

	// Sort member paths by offset and create the pins
	if (StructMemberReference.IsValid() && FragmentStruct)
	{
		// Build an array of path and offset-index pairs
		TArray<TPair<FString, TArray<int32>>> PathsWithOffsets;

		for (const FString& MemberPath : StructMemberReference.MemberPaths)
		{
			TArray<int32> OffsetIndices = StructMemberHelper::GetMemberOffsetIndices(FragmentStruct, MemberPath);
			if (OffsetIndices.Num() > 0)
			{
				PathsWithOffsets.Add(TPair<FString, TArray<int32>>(MemberPath, OffsetIndices));
			}
		}

		// Sort by offset indices (depth-first)
		PathsWithOffsets.Sort([](const TPair<FString, TArray<int32>>& A, const TPair<FString, TArray<int32>>& B)
			{
				return StructMemberHelper::CompareOffsetIndices(A.Value, B.Value);
			});

		// Create the pins in sorted order
		const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();

		for (const auto& Pair : PathsWithOffsets)
		{
			const FString& MemberPath = Pair.Key;
			FName PinName = OutputPinName(MemberPath);
			FProperty* Property = StructMemberHelper::FindPropertyByRecursivePath(FragmentStruct, MemberPath);

			if (!Property || !StructMemberHelper::CanCreatePinForProperty(Property))
			{
				continue;
			}

			FEdGraphPinType NewPinType;
			if (Schema->ConvertPropertyToPinType(Property, /*out*/ NewPinType))
			{
				// Create the new pin
				UEdGraphPin* NewPin = CreatePin(EGPD_Output, NewPinType.PinCategory, PinName);
				NewPin->PinType = NewPinType;
				NewPin->PinFriendlyName = FText::FromString(MemberPath);
				bPinTypeChanged = true;

				// Restore this pin's links (if the old pin had any)
				if (TArray<UEdGraphPin*>* LinkedPins = OldPinConnections.Find(PinName))
				{
					for (UEdGraphPin* LinkedPin : *LinkedPins)
					{
						if (LinkedPin)
						{
							NewPin->MakeLinkTo(LinkedPin);
						}
					}
				}
			}
		}
	}

	// Notify node change and blueprint modification immediately
	if (bPinTypeChanged || ::IsValid(FragmentStruct))
	{
		// Force a refresh of the node display
		GetGraph()->NotifyGraphChanged();

		// Notify the blueprint of a structural change
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(GetBlueprint());
	}
}

FName UK2Node_GetMassFragment::OutputPinName(const FString& MemberPath)
{
	// Replace dots in the path with underscores to avoid pin name conflicts
	FString SafeName = MemberPath.Replace(TEXT("."), TEXT("_"));
	return FName(*SafeName);
}

//================ Editor.PropertyChange																	========

void UK2Node_GetMassFragment::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = (PropertyChangedEvent.Property != nullptr) ? PropertyChangedEvent.Property->GetFName() : NAME_None;
	const FName MemberPropertyName = (PropertyChangedEvent.MemberProperty != nullptr) ? PropertyChangedEvent.MemberProperty->GetFName() : NAME_None;

	// Optional WorldContext pin toggled
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_GetMassFragment, bShowWorldContext))
	{
		// Surgical pin add/remove — mirrors the bDeferred pattern proven in this plugin
		MassAPIWorldContext::SyncPinOn(this, bShowWorldContext);
		if (UEdGraph* Graph = GetGraph())
		{
			Graph->NotifyNodeChanged(this);
		}
	}

	// Check whether bGetMember changed
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_GetMassFragment, bGetMember))
	{
		// Rebuild the node pins
		ReconstructNode();
	}
	// Check whether StructMemberReference or one of its sub-properties changed
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_GetMassFragment, StructMemberReference) ||
		MemberPropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_GetMassFragment, StructMemberReference))
	{
		// Update the pins immediately
		OnMemberReferenceChanged();
	}
}

//================ Blueprint.Integration																		========

void UK2Node_GetMassFragment::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
{
	UClass* ActionKey = GetClass();
	if (ActionRegistrar.IsOpenForRegistration(ActionKey))
	{
		UBlueprintNodeSpawner* NodeSpawner = UBlueprintNodeSpawner::Create(GetClass());
		check(NodeSpawner != nullptr);
		ActionRegistrar.AddBlueprintAction(ActionKey, NodeSpawner);
	}
}

//================ Compiler.Handler																				========

HNCH_StartExpandNode(UK2Node_GetMassFragment)

virtual void Compile() override
{
	// Update DataSourceType again before compiling to ensure the type is correct
	OwnerNode->UpdateDataSourceType();

	if (OwnerNode->CachedDataSourceType == EMassFragmentSourceDataType::None)
	{
		CompilerContext.MessageLog.Error(*LOCTEXT("Compile_DataSourceNotConnected", "DataSource must be connected to either FEntityHandle or FEntityTemplateData. @@").ToString(), OwnerNode);
		return;
	}

	// Check whether FragmentType is None
	UScriptStruct* FragmentStruct = OwnerNode->GetFragmentStruct();
	if (!::IsValid(FragmentStruct))
	{
		CompilerContext.MessageLog.Error(*LOCTEXT("Compile_FragmentTypeNotSpecified", "FragmentType must be specified. Please select a valid Mass Fragment type. @@").ToString(), OwnerNode);
		return;
	}

	// Create the GetFragment function call node
	UK2Node_CallFunction* GetterFunctionNode;
	FString GetterFunctionDataSourcePinName;

	switch (OwnerNode->CachedDataSourceType)
	{
	case EMassFragmentSourceDataType::EntityHandle:
		GetterFunctionNode = HNCH_SpawnFunctionNode(UMassAPIFuncLib, GetFragment_Entity_Unified);
		MASSAPI_LINK_WC(GetterFunctionNode);
		GetterFunctionDataSourcePinName = TEXT("EntityHandle");
		break;
	case EMassFragmentSourceDataType::EntityTemplateData:
		GetterFunctionNode = HNCH_SpawnFunctionNode(UMassAPIFuncLib, GetFragment_Template_Unified);
		MASSAPI_LINK_WC(GetterFunctionNode);
		GetterFunctionDataSourcePinName = TEXT("TemplateData");
		break;
	default:
		// Compile() already errors out on None; an unknown source type must not silently expand
		// to an empty node.
		CompilerContext.MessageLog.Error(TEXT("GetMassFragment: unsupported data source type. @@"), OwnerNode);
		return;
	}

	// Connect the DataSource and FragmentType parameter pins
	Link(ProxyPin(UK2Node_GetMassFragment::DataSourcePinName()), FunctionInputPin(GetterFunctionNode, GetterFunctionDataSourcePinName));
	Link(ProxyPin(UK2Node_GetMassFragment::FragmentTypePinName()), FunctionInputPin(GetterFunctionNode, TEXT("FragmentType")));

	// Let bGetMember decide the output handling
	if (OwnerNode->bGetMember)
	{
		// Get-member mode: create a UK2Node_GetStructRecursiveMemberField node

		// Validate that MemberPaths are valid
		if (!OwnerNode->StructMemberReference.IsValid())
		{
			CompilerContext.MessageLog.Error(*LOCTEXT("Compile_NoMembersSelected", "No members selected. Please select members in the Details panel. @@").ToString(), OwnerNode);
			return;
		}

		// Create the UK2Node_GetStructRecursiveMemberField node
		UK2Node_GetStructRecursiveMember* MemberNode = SpawnNode<UK2Node_GetStructRecursiveMember>();
		MemberNode->StructMemberReference.StructType = FragmentStruct;
		MemberNode->StructMemberReference.MemberPaths = OwnerNode->StructMemberReference.MemberPaths;
		MemberNode->AllocateDefaultPins();
		MemberNode->OnMemberReferenceChanged();  // Create output pins

		// Link: GetFragment.OutFragment → MemberNode.Struct
		Link(NodePin(GetterFunctionNode, TEXT("OutFragment")), NodePin(MemberNode, TEXT("Struct")));

		// Move the original node's member output pin links onto MemberNode
		for (const FString& MemberPath : OwnerNode->StructMemberReference.MemberPaths)
		{
			FName PinName = UK2Node_GetMassFragment::OutputPinName(MemberPath);
			UEdGraphPin* OriginalOutputPin = ProxyPin(PinName);
			UEdGraphPin* MemberOutputPin = NodePin(MemberNode, PinName.ToString());

			if (OriginalOutputPin && MemberOutputPin)
			{
				Link(MemberOutputPin, OriginalOutputPin);
			}
		}
	}
	else
	{
		// Standard mode: output the Fragment reference directly
		Link(NodePin(GetterFunctionNode, TEXT("OutFragment")), ProxyPin(UK2Node_GetMassFragment::FragmentOutPinName()));
	}
}

HNCH_EndExpandNode(UK2Node_GetMassFragment)

#undef LOCTEXT_NAMESPACE

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————