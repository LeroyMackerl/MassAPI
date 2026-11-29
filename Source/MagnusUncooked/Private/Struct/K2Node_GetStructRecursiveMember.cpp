// Copyright 2026 Ember. All Rights Reserved.

#if WITH_EDITOR

#include "Struct/K2Node_GetStructRecursiveMember.h"

// Engine
#include "BlueprintActionDatabaseRegistrar.h"
#include "BlueprintNodeSpawner.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/CompilerResultsLog.h"
#include "KismetCompiler.h"
#include "Styling/AppStyle.h"
#include "Struct/K2Node_GetStructMember.h"
#include "NodeCompiler/Magnus_HyperNodeCompilerHandler.h"

#define LOCTEXT_NAMESPACE "K2Node_GetStructRecursiveMember"

//————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Node.Configuration																			========

//———————— Node.Appearance																							————

FText UK2Node_GetStructRecursiveMember::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	if (StructMemberReference.IsValid())
	{
		if (CachedNodeTitle.IsOutOfDate(this))
		{
			UScriptStruct* StructType = StructMemberReference.StructType.Get();
			int32 MemberCount = StructMemberReference.MemberPaths.Num();

			if (::IsValid(StructType))
			{
				if (MemberCount == 1)
				{
					CachedNodeTitle.SetCachedText(
						FText::Format(LOCTEXT("NodeTitleSingleMember", "Get {0}.{1}"),
							StructType->GetDisplayNameText(),
							FText::FromString(StructMemberReference.MemberPaths[0])),
						this
					);
				}
				else
				{
					CachedNodeTitle.SetCachedText(
						FText::Format(LOCTEXT("NodeTitleMultipleMembers", "Get {0} [{1} members]"),
							StructType->GetDisplayNameText(),
							FText::AsNumber(MemberCount)),
						this
					);
				}
			}
			else
			{
				CachedNodeTitle.SetCachedText(
					LOCTEXT("NodeTitleInvalid", "GetStructMember (Invalid)"),
					this
				);
			}
		}
		return CachedNodeTitle;
	}

	return LOCTEXT("NodeTitle", "GetStructMember");
}

FLinearColor UK2Node_GetStructRecursiveMember::GetNodeTitleColor() const
{
	return FLinearColor(0.2f, 0.7f, 1.0f);
}

FText UK2Node_GetStructRecursiveMember::GetTooltipText() const
{
	if (StructMemberReference.IsValid())
	{
		if (CachedTooltip.IsOutOfDate(this))
		{
			UScriptStruct* StructType = StructMemberReference.StructType.Get();
			int32 MemberCount = StructMemberReference.MemberPaths.Num();

			if (::IsValid(StructType))
			{
					CachedTooltip.SetCachedText(
						FText::Format(LOCTEXT("TooltipMembers", "Gets {0} {1} from '{2}' (supports nested paths like 'Transform.Location.X')"),
							FText::AsNumber(MemberCount),
							MemberCount == 1 ? LOCTEXT("TooltipMemberSingular", "member") : LOCTEXT("TooltipMemberPlural", "members"),
							StructType->GetDisplayNameText()),
						this
					);
			}
			else
			{
				CachedTooltip.SetCachedText(
					LOCTEXT("TooltipInvalidStruct", "Gets members from a Struct (Invalid struct type)"),
					this
				);
			}
		}
		return CachedTooltip;
	}

	return LOCTEXT("TooltipDefault", "Gets multiple members from a Struct (supports nested paths)\nSelect members in the Details panel");
}

FText UK2Node_GetStructRecursiveMember::GetMenuCategory() const
{
	return LOCTEXT("MenuCategory", "Utilities|Struct Fields");
}

FSlateIcon UK2Node_GetStructRecursiveMember::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = FLinearColor(0.2f, 0.7f, 1.0f);
	static FSlateIcon Icon("EditorStyle", "GraphEditor.BreakStruct_16x");
	return Icon;
}

//================ Pin.Management																				========

//———————— Pin.Construction																							————

void UK2Node_GetStructRecursiveMember::AllocateDefaultPins()
{
	// Create the input pin: Struct (type comes from MemberReference)
	UEdGraphPin* StructInputPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, UK2Node_GetStructRecursiveMember::StructPinName());
	StructInputPin->PinType.bIsReference = true;

	Super::AllocateDefaultPins();

	// Update pin types from MemberReference
	OnMemberReferenceChanged();
}

//———————— Pin.Modification																							————

void UK2Node_GetStructRecursiveMember::ReallocatePinsDuringReconstruction(TArray<UEdGraphPin*>& OldPins)
{
	// Before reconstruction, save the old output pin connections
	// Key: pin name, Value: every pin it is linked to
	TMap<FName, TArray<UEdGraphPin*>> OldPinConnections;
	for (UEdGraphPin* OldPin : OldPins)
	{
		if (OldPin && OldPin->Direction == EGPD_Output && OldPin->LinkedTo.Num() > 0)
		{
			OldPinConnections.Add(OldPin->PinName, OldPin->LinkedTo);
		}
	}

	Super::ReallocatePinsDuringReconstruction(OldPins);

	// After reconstruction, restore output pin connections
	// Restore links by pin-name lookup only, without type validation (links may mis-match after a rename/refactor and need manual checking)
	for (const auto& Pair : OldPinConnections)
	{
		FName PinName = Pair.Key;
		const TArray<UEdGraphPin*>& LinkedPins = Pair.Value;

		// Find the newly created pin with the same name
		UEdGraphPin* NewPin = FindPin(PinName, EGPD_Output);
		if (NewPin && LinkedPins.Num() > 0)
		{
			// Restore the links
			for (UEdGraphPin* LinkedPin : LinkedPins)
			{
				if (LinkedPin)
				{
					NewPin->MakeLinkTo(LinkedPin);
				}
			}
		}
	}
}

void UK2Node_GetStructRecursiveMember::PostReconstructNode()
{
	Super::PostReconstructNode();

	// Update pin types after reconstruction
	OnMemberReferenceChanged();
}

//———————— Pin.ValueChange																							————

void UK2Node_GetStructRecursiveMember::PinDefaultValueChanged(UEdGraphPin* Pin)
{
	Super::PinDefaultValueChanged(Pin);
}

void UK2Node_GetStructRecursiveMember::PinTypeChanged(UEdGraphPin* Pin)
{
	Super::PinTypeChanged(Pin);
}

//———————— Pin.Connection																							————

bool UK2Node_GetStructRecursiveMember::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	// Restrict the input pin to the correct struct type
	if (MyPin && MyPin->PinName == UK2Node_GetStructRecursiveMember::StructPinName())
	{
		// If the input pin already has a type (set from MemberReference), check the match
		if (MyPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Struct)
		{
			if (OtherPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Struct ||
				OtherPin->PinType.PinSubCategoryObject != MyPin->PinType.PinSubCategoryObject)
			{
				UScriptStruct* ExpectedStruct = Cast<UScriptStruct>(MyPin->PinType.PinSubCategoryObject.Get());
				if (::IsValid(ExpectedStruct))
				{
					OutReason = FText::Format(LOCTEXT("InputMustBeOfType", "Input must be of type '{0}'."),
						ExpectedStruct->GetDisplayNameText()).ToString();
				}
				else
				{
					OutReason = LOCTEXT("StructTypeMismatch", "Struct type mismatch.").ToString();
				}
				return true;
			}
		}
	}

	// Check output pins
	if (MyPin && MyPin->Direction == EGPD_Output)
	{
		// If the output pin is a Wildcard, disallow the connection
		if (MyPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			OutReason = LOCTEXT("SelectMembersFirst", "Please select members in the Details panel first.").ToString();
			return true;
		}
	}

	return Super::IsConnectionDisallowed(MyPin, OtherPin, OutReason);
}

void UK2Node_GetStructRecursiveMember::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::NotifyPinConnectionListChanged(Pin);

	// When the Struct pin's connections change, sync the type and update MemberReference
	if (Pin && Pin->PinName == UK2Node_GetStructRecursiveMember::StructPinName())
	{
		if (Pin->LinkedTo.Num() > 0)
		{
			// Linked: sync the type
			UEdGraphPin* LinkedPin = Pin->LinkedTo[0];
			if (LinkedPin && LinkedPin->PinType.PinSubCategoryObject.IsValid())
			{
				UScriptStruct* ConnectedStructType = Cast<UScriptStruct>(LinkedPin->PinType.PinSubCategoryObject.Get());
				if (::IsValid(ConnectedStructType))
				{
					// Update the pin type
					Pin->PinType = LinkedPin->PinType;
					Pin->PinType.bIsReference = true;

					// Sync it into MemberReference.StructType
					if (StructMemberReference.StructType != ConnectedStructType)
					{
						StructMemberReference.StructType = ConnectedStructType;

						// Validate that existing MemberPaths are still valid in the new struct
						TArray<FString> ValidPaths;
						for (const FString& Path : StructMemberReference.MemberPaths)
						{
							FProperty* Property = StructMemberHelper::FindPropertyByRecursivePath(ConnectedStructType, Path);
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

						// Refresh the output pins
						OnMemberReferenceChanged();
					}

					GetGraph()->NotifyNodeChanged(this);
				}
			}
		}
		else
		{
			// Unlinked: reset to Wildcard and clear the StructType
			Pin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			Pin->PinType.PinSubCategoryObject = nullptr;
			Pin->PinType.bIsReference = true;

			// Reset StructMemberReference.StructType
			if (StructMemberReference.StructType.Get())
			{
				StructMemberReference.StructType = nullptr;

				// Empty MemberPaths (no struct type remains)
				StructMemberReference.MemberPaths.Empty();

				// Refresh the output pins
				OnMemberReferenceChanged();
			}

			GetGraph()->NotifyNodeChanged(this);
		}
	}
}

//———————— Pin.Reconstruct																							————

void UK2Node_GetStructRecursiveMember::ValidateNodeDuringCompilation(class FCompilerResultsLog& MessageLog) const
{
	Super::ValidateNodeDuringCompilation(MessageLog);

	if (!StructMemberReference.IsValid())
	{
		MessageLog.Error(TEXT("No members selected. Please select members in the Details panel. @@"), this);
		return;
	}

	UScriptStruct* StructType = StructMemberReference.StructType.Get();
	if (!::IsValid(StructType))
	{
		MessageLog.Error(TEXT("Struct type is invalid. @@"), this);
		return;
	}

	// Validate all paths
	for (const FString& MemberPath : StructMemberReference.MemberPaths)
	{
		FProperty* Property = StructMemberHelper::FindPropertyByRecursivePath(StructType, MemberPath);
		if (!Property)
		{
			MessageLog.Error(*FString::Printf(TEXT("Member '%s' not found in Struct type '%s'. @@"),
				*MemberPath,
				*StructType->GetDisplayNameText().ToString()), this);
			continue;
		}

		if (!StructMemberHelper::CanCreatePinForProperty(Property))
		{
			MessageLog.Error(*FString::Printf(TEXT("Member '%s' type is not supported in Blueprints. @@"),
				*MemberPath), this);
		}
	}
}

//================ Struct.Access																				========

UScriptStruct* UK2Node_GetStructRecursiveMember::GetStructType() const
{
	// Take the struct type from MemberReference only
	return StructMemberReference.StructType.Get();
}

FProperty* UK2Node_GetStructRecursiveMember::GetPropertyFromPath(const FString& MemberPath) const
{
	UScriptStruct* StructType = GetStructType();
	if (!::IsValid(StructType))
	{
		return nullptr;
	}

	return StructMemberHelper::FindPropertyByRecursivePath(StructType, MemberPath);
}

void UK2Node_GetStructRecursiveMember::SetMemberPaths(const TArray<FString>& InMemberPaths)
{
	StructMemberReference.MemberPaths = InMemberPaths;
	OnMemberReferenceChanged();
}

void UK2Node_GetStructRecursiveMember::OnMemberReferenceChanged()
{
	// Update the input pin type
	if (UEdGraphPin* StructInputPin = FindPin(UK2Node_GetStructRecursiveMember::StructPinName()))
	{
		UScriptStruct* StructType = GetStructType();

		// If the pin is unlinked, set its type from MemberReference
		if (StructInputPin->LinkedTo.Num() == 0)
		{
			if (::IsValid(StructType))
			{
				// Set the input pin to the specified struct type
				StructInputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
				StructInputPin->PinType.PinSubCategoryObject = StructType;
				StructInputPin->PinType.bIsReference = true;
			}
			else
			{
				// No struct type: set it to Wildcard
				StructInputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
				StructInputPin->PinType.PinSubCategoryObject = nullptr;
				StructInputPin->PinType.bIsReference = true;
			}
		}
	}

	// Before deleting pins, save every output pin's connections
	TMap<FName, TArray<UEdGraphPin*>> OldPinConnections;
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin && Pin->Direction == EGPD_Output && Pin->LinkedTo.Num() > 0)
		{
			OldPinConnections.Add(Pin->PinName, Pin->LinkedTo);
		}
	}

	// Remove all output pins (they will be recreated in the correct order)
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

	// Sort member paths by offset
	if (StructMemberReference.IsValid())
	{
		UScriptStruct* StructType = GetStructType();
		if (::IsValid(StructType))
		{
			// Build a paired array of paths and offset indices
			TArray<TPair<FString, TArray<int32>>> PathsWithOffsets;

			for (const FString& MemberPath : StructMemberReference.MemberPaths)
			{
				TArray<int32> OffsetIndices = StructMemberHelper::GetMemberOffsetIndices(StructType, MemberPath);
				if (OffsetIndices.Num() > 0)
				{
					PathsWithOffsets.Add(TPair<FString, TArray<int32>>(MemberPath, OffsetIndices));
				}
			}

			// Sort by offset index (depth-first)
			PathsWithOffsets.Sort([](const TPair<FString, TArray<int32>>& A, const TPair<FString, TArray<int32>>& B)
			{
				return StructMemberHelper::CompareOffsetIndices(A.Value, B.Value);
			});

			// Create pins in the sorted order
			const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();

			for (const auto& Pair : PathsWithOffsets)
			{
				const FString& MemberPath = Pair.Key;
				FName PinName = OutputPinName(MemberPath);
				FProperty* Property = GetPropertyFromPath(MemberPath);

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

					// Build the display name: turn every path level into its DisplayName
					FString DisplayPath;
					TArray<FString> PathParts;
					MemberPath.ParseIntoArray(PathParts, TEXT("."), true);
					const UScriptStruct* TempStructType = StructType;

					for (int32 PathIdx = 0; PathIdx < PathParts.Num(); ++PathIdx)
					{
						FProperty* PathProp = FindFProperty<FProperty>(TempStructType, FName(*PathParts[PathIdx]));
						if (PathProp)
						{
							if (!DisplayPath.IsEmpty())
							{
								DisplayPath += TEXT(".");
							}
							DisplayPath += PathProp->GetDisplayNameText().ToString();

							// Advance the struct type for the next level
							if (PathIdx < PathParts.Num() - 1)
							{
								FStructProperty* StructProp = CastField<FStructProperty>(PathProp);
								if (StructProp && StructProp->Struct)
								{
									TempStructType = StructProp->Struct;
								}
							}
						}
					}

					NewPin->PinFriendlyName = FText::FromString(DisplayPath.IsEmpty() ? MemberPath : DisplayPath);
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
	}

	// Notify the node change and blueprint modification immediately
	if (bPinTypeChanged || GetStructType())
	{
		// Force a refresh of the node display
		GetGraph()->NotifyGraphChanged();

		// Notify the blueprint of the structural change
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(GetBlueprint());
	}
}

//================ Pin.Helpers																					========

FName UK2Node_GetStructRecursiveMember::OutputPinName(const FString& MemberPath)
{
	// Replace dots in the path with underscores to avoid pin name clashes
	FString SafeName = MemberPath.Replace(TEXT("."), TEXT("_"));
	return FName(*SafeName);
}

void UK2Node_GetStructRecursiveMember::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = (PropertyChangedEvent.Property != nullptr) ? PropertyChangedEvent.Property->GetFName() : NAME_None;
	const FName MemberPropertyName = (PropertyChangedEvent.MemberProperty != nullptr) ? PropertyChangedEvent.MemberProperty->GetFName() : NAME_None;

	// Check whether StructMemberReference or one of its sub-properties changed
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_GetStructRecursiveMember, StructMemberReference) ||
		MemberPropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_GetStructRecursiveMember, StructMemberReference))
	{
		// Update the pins immediately
		OnMemberReferenceChanged();
	}
}

//================ Blueprint.Integration																		========

//———————— Blueprint.Menu																							————

void UK2Node_GetStructRecursiveMember::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
{
	UClass* ActionKey = GetClass();
	if (ActionRegistrar.IsOpenForRegistration(ActionKey))
	{
		UBlueprintNodeSpawner* NodeSpawner = UBlueprintNodeSpawner::Create(GetClass());
		check(NodeSpawner != nullptr);
		ActionRegistrar.AddBlueprintAction(ActionKey, NodeSpawner);
	}
}

//———————— Blueprint.Compile																				————

HNCH_StartExpandNode(UK2Node_GetStructRecursiveMember)

void Compile() override
{
	// Validate the node configuration
	if (!OwnerNode->StructMemberReference.IsValid())
	{
		CompilerContext.MessageLog.Error(TEXT("No members selected @@"), OwnerNode);
		return;
	}

	UScriptStruct* StructType = OwnerNode->GetStructType();
	if (!::IsValid(StructType))
	{
		CompilerContext.MessageLog.Error(TEXT("Invalid struct type @@"), OwnerNode);
		return;
	}

	// Get the input pin
	UEdGraphPin* OriginalStructPin = ProxyPin(UK2Node_GetStructRecursiveMember::StructPinName());
	if (!OriginalStructPin || OriginalStructPin->LinkedTo.Num() == 0)
	{
		CompilerContext.MessageLog.Error(TEXT("Struct input must be connected @@"), OwnerNode);
		return;
	}

	// Cache intermediate nodes to avoid recreating them
	// Key: path prefix (e.g. "Translation", "Translation.X")
	// Value: the output pin of that path's node
	TMap<FString, UEdGraphPin*> PathPrefixToOutputPin;

	// Create a node chain for each path
	for (const FString& MemberPath : OwnerNode->StructMemberReference.MemberPaths)
	{
		// Split the path
		TArray<FString> PathParts;
		MemberPath.ParseIntoArray(PathParts, TEXT("."), true);

		if (PathParts.Num() == 0)
		{
			continue;
		}

		// Build the node chain
		UEdGraphPin* CurrentInputPin = OriginalStructPin->LinkedTo[0];  // source pin of the original link
		UScriptStruct* CurrentStructType = StructType;
		FString CurrentPathPrefix;  // accumulated path prefix

		for (int32 i = 0; i < PathParts.Num(); ++i)
		{
			const FString& PartName = PathParts[i];

			// Build the current path prefix
			if (CurrentPathPrefix.IsEmpty())
			{
				CurrentPathPrefix = PartName;
			}
			else
			{
				CurrentPathPrefix = CurrentPathPrefix + TEXT(".") + PartName;
			}

			// Check whether a node for this path was already created
			UEdGraphPin** CachedOutputPin = PathPrefixToOutputPin.Find(CurrentPathPrefix);
			UEdGraphPin* MemberOutputPin = nullptr;

			if (CachedOutputPin && *CachedOutputPin)
			{
				// Use the cached node output
				MemberOutputPin = *CachedOutputPin;

				// Advance the current struct type (for the next level)
				if (i < PathParts.Num() - 1)
				{
					FProperty* Prop = FindFProperty<FProperty>(CurrentStructType, FName(*PartName));
					if (Prop)
					{
						FStructProperty* StructProp = CastField<FStructProperty>(Prop);
						if (StructProp && StructProp->Struct)
						{
							CurrentStructType = StructProp->Struct;
						}
					}
				}
			}
			else
			{
				// Create a new GetStructMemberField node
				UK2Node_GetStructMember* GetMemberNode = SpawnNode<UK2Node_GetStructMember>();
				GetMemberNode->StructMemberReference.StructType = CurrentStructType;
				GetMemberNode->StructMemberReference.MemberPath = PartName;
				GetMemberNode->AllocateDefaultPins();

				// Connect the input
				UEdGraphPin* MemberStructPin = GetMemberNode->FindPin(TEXT("Struct"));
				if (MemberStructPin)
				{
					Link(CurrentInputPin, MemberStructPin);
				}

				// Get the output
				MemberOutputPin = GetMemberNode->FindPin(TEXT("FieldValue"));
				if (!MemberOutputPin)
				{
					CompilerContext.MessageLog.Error(*FString::Printf(TEXT("Missing output for '%s' @@"), *PartName), OwnerNode);
					break;
				}

				// Cache this node's output pin
				PathPrefixToOutputPin.Add(CurrentPathPrefix, MemberOutputPin);

				// Advance the current struct type
				FProperty* Prop = FindFProperty<FProperty>(CurrentStructType, FName(*PartName));
				if (Prop)
				{
					FStructProperty* StructProp = CastField<FStructProperty>(Prop);
					if (StructProp && StructProp->Struct)
					{
						CurrentStructType = StructProp->Struct;
					}
				}
			}

			// On the last level, link it to the original output pin
			if (i == PathParts.Num() - 1)
			{
				FName OutputPinNameForPath = UK2Node_GetStructRecursiveMember::OutputPinName(MemberPath);
				UEdGraphPin* OriginalOutputPin = ProxyPin(OutputPinNameForPath);
				if (OriginalOutputPin && MemberOutputPin)
				{
					Link(MemberOutputPin, OriginalOutputPin);
				}
			}
			else
			{
				// Intermediate level: prepare the next level's input
				CurrentInputPin = MemberOutputPin;
			}
		}
	}
}

HNCH_EndExpandNode(UK2Node_GetStructRecursiveMember)

//————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————


#undef LOCTEXT_NAMESPACE

#endif