// Copyright 2026 Ember. All Rights Reserved.

#if WITH_EDITOR

#include "Struct/K2Node_GetStructMember.h"

// Engine
#include "BPTerminal.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "EdGraphUtilities.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/CompilerResultsLog.h"
#include "KismetCompiler.h"

#define LOCTEXT_NAMESPACE "K2Node_GetStructMember"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Pin.Management																				========

//———————— Pin.Construction																							————

void UK2Node_GetStructMember::AllocateDefaultPins()
{
	// Create the input pin: Struct (type determined by MemberReference)
	UEdGraphPin* StructInputPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, UK2Node_GetStructMember::StructPinName());
	StructInputPin->PinType.bIsReference = true;

	// Create the output pin: FieldValue (type determined by MemberReference)
	UEdGraphPin* FieldOutputPin = CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Wildcard, UK2Node_GetStructMember::MemberPinName());
	FieldOutputPin->PinType.bIsReference = true;  // output pin must be a reference type

	Super::AllocateDefaultPins();

	// Update pin types according to MemberReference
	OnMemberReferenceChanged();
}

//———————— Pin.Modification																							————

void UK2Node_GetStructMember::ReallocatePinsDuringReconstruction(TArray<UEdGraphPin*>& OldPins)
{
	Super::ReallocatePinsDuringReconstruction(OldPins);
}

void UK2Node_GetStructMember::PostReconstructNode()
{
	Super::PostReconstructNode();

	// Update pin types after reconstruction
	OnMemberReferenceChanged();
}

//———————— Pin.ValueChange																							————

void UK2Node_GetStructMember::PinDefaultValueChanged(UEdGraphPin* Pin)
{
	Super::PinDefaultValueChanged(Pin);
}

void UK2Node_GetStructMember::PinTypeChanged(UEdGraphPin* Pin)
{
	Super::PinTypeChanged(Pin);
}

//———————— Pin.Connection																							————

bool UK2Node_GetStructMember::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	// Disallow connections if it is an output pin and Wildcard
	if (MyPin && MyPin->PinName == MemberPinName() && MyPin->Direction == EGPD_Output)
	{
		if (MyPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			OutReason = LOCTEXT("SelectMemberFirst", "Please select a member in the Details panel first.").ToString();
			return true;
		}
	}

	// Restrict the input pin to connect only to the correct struct type
	if (MyPin && MyPin->PinName == StructPinName())
	{
		// If the input pin already has a type (set from MemberReference), check type match
		if (MyPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Struct)
		{
			if (OtherPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Struct ||
				OtherPin->PinType.PinSubCategoryObject != MyPin->PinType.PinSubCategoryObject)
			{
				UScriptStruct* ExpectedStruct = Cast<UScriptStruct>(MyPin->PinType.PinSubCategoryObject.Get());
				if (::IsValid(ExpectedStruct))
				{
					OutReason = FText::Format(LOCTEXT("InputMustBeOfType", "Input must be of type '{0}'."),
						FText::FromString(ExpectedStruct->GetName())).ToString();
				}
				else
				{
					OutReason = LOCTEXT("StructTypeMismatch", "Struct type mismatch.").ToString();
				}
				return true;
			}
		}
	}

	return Super::IsConnectionDisallowed(MyPin, OtherPin, OutReason);
}

void UK2Node_GetStructMember::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::NotifyPinConnectionListChanged(Pin);

	// When the Struct pin connection changes, sync the type and update MemberReference
	if (Pin && Pin->PinName == UK2Node_GetStructMember::StructPinName())
	{
		if (Pin->LinkedTo.Num() > 0)
		{
			// Connected: sync the type
			UEdGraphPin* LinkedPin = Pin->LinkedTo[0];
			if (LinkedPin && LinkedPin->PinType.PinSubCategoryObject.IsValid())
			{
				UScriptStruct* ConnectedStructType = Cast<UScriptStruct>(LinkedPin->PinType.PinSubCategoryObject.Get());
				if (::IsValid(ConnectedStructType))
				{
					// Update the pin type
					Pin->PinType = LinkedPin->PinType;
					Pin->PinType.bIsReference = true;

					// Sync to MemberReference.StructType
					if (StructMemberReference.StructType != ConnectedStructType)
					{
						StructMemberReference.StructType = ConnectedStructType;

						// If the current MemberPath is invalid in the new struct, clear it
						if (!StructMemberReference.MemberPath.IsEmpty())
						{
							FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(ConnectedStructType, StructMemberReference.MemberPath);
							if (!Property)
							{
								StructMemberReference.MemberPath.Empty();
							}
						}

						// Update the output pin
						OnMemberReferenceChanged();
					}

					GetGraph()->NotifyNodeChanged(this);
				}
			}
		}
		else
		{
			// Disconnected: reset to Wildcard and clear StructType
			Pin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			Pin->PinType.PinSubCategoryObject = nullptr;
			Pin->PinType.bIsReference = true;

			// Reset StructMemberReference.StructType
			if (StructMemberReference.StructType.Get())
			{
				StructMemberReference.StructType = nullptr;

				// Clear MemberPath (no struct type anymore)
				StructMemberReference.MemberPath.Empty();

				// Update the output pin to Wildcard
				OnMemberReferenceChanged();
			}

			GetGraph()->NotifyNodeChanged(this);
		}
	}
}

//———————— Pin.Reconstruct																							————

void UK2Node_GetStructMember::ValidateNodeDuringCompilation(class FCompilerResultsLog& MessageLog) const
{
	Super::ValidateNodeDuringCompilation(MessageLog);

	if (!StructMemberReference.IsValid())
	{
		MessageLog.Error(TEXT("No member selected. Please select a member in the Details panel. @@"), this);
		return;
	}

	UScriptStruct* StructType = StructMemberReference.StructType.Get();
	if (!::IsValid(StructType))
	{
		MessageLog.Error(TEXT("Struct type is invalid. @@"), this);
		return;
	}

	FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(StructType, StructMemberReference.MemberPath);
	if (!Property)
	{
		MessageLog.Error(*FString::Printf(TEXT("Member '%s' not found in Struct type '%s' (only first-level members are supported). @@"),
			*StructMemberReference.MemberPath,
			*StructType->GetName()), this);
		return;
	}

	if (!StructMemberHelper::CanCreatePinForProperty(Property))
	{
		MessageLog.Error(*FString::Printf(TEXT("Member '%s' type is not supported in Blueprints. @@"),
			*StructMemberReference.MemberPath), this);
	}
}

//================ Struct.Access																				========

UScriptStruct* UK2Node_GetStructMember::GetStructType() const
{
	// Get the struct type only from MemberReference
	return StructMemberReference.StructType.Get();
}

FProperty* UK2Node_GetStructMember::GetPropertyFromMemberReference() const
{
	if (!StructMemberReference.IsValid())
	{
		return nullptr;
	}

	UScriptStruct* StructType = GetStructType();
	if (!::IsValid(StructType))
	{
		return nullptr;
	}

	// Find the property using MemberPath
	return StructMemberHelper::FindPropertyBySinglePath(StructType, StructMemberReference.MemberPath);
}

void UK2Node_GetStructMember::SetMemberPath(const FString& InMemberPath)
{
	StructMemberReference.MemberPath = InMemberPath;
	OnMemberReferenceChanged();
}

void UK2Node_GetStructMember::OnMemberReferenceChanged()
{
	// Update the input pin type
	if (UEdGraphPin* StructInputPin = FindPin(StructPinName()))
	{
		UScriptStruct* StructType = GetStructType();

		// If the pin is not connected, set its type from MemberReference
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
				// No struct type: set to Wildcard
				StructInputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
				StructInputPin->PinType.PinSubCategoryObject = nullptr;
				StructInputPin->PinType.bIsReference = true;
			}
		}
	}

	// Update the output pin type
	UEdGraphPin* FieldOutputPin = FindPin(MemberPinName());
	if (!FieldOutputPin)
	{
		return;
	}

	bool bPinTypeChanged = false;

	// If MemberReference is invalid, set the output to Wildcard
	if (!StructMemberReference.IsValid())
	{
		if (FieldOutputPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard)
		{
			FieldOutputPin->BreakAllPinLinks();
			FieldOutputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			FieldOutputPin->PinType.PinSubCategoryObject = nullptr;
			FieldOutputPin->PinFriendlyName = FText::GetEmpty();
			bPinTypeChanged = true;
		}
	}
	else
	{
		// MemberReference present: update the output pin type
		FProperty* Property = GetPropertyFromMemberReference();
		if (Property && StructMemberHelper::CanCreatePinForProperty(Property))
		{
			const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();
			FEdGraphPinType NewPinType;

			if (Schema->ConvertPropertyToPinType(Property, /*out*/ NewPinType))
			{
				// Check whether the type changed
				if (FieldOutputPin->PinType != NewPinType)
				{
					// Type mismatch: break the connections
					if (FieldOutputPin->LinkedTo.Num() > 0)
					{
						FieldOutputPin->BreakAllPinLinks();
					}

					FieldOutputPin->PinType = NewPinType;
					FieldOutputPin->PinType.bIsReference = true;  // force set to a reference type
					bPinTypeChanged = true;
				}

				// Always update the pin display name (even if the type is unchanged)
				FText NewFriendlyName = FText::FromString(StructMemberReference.MemberPath);

				if (!FieldOutputPin->PinFriendlyName.EqualTo(NewFriendlyName))
				{
					FieldOutputPin->PinFriendlyName = NewFriendlyName;
					bPinTypeChanged = true; // mark refresh needed
				}
			}
		}
		else
		{
			// Property invalid: set to Wildcard
			if (FieldOutputPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard)
			{
				FieldOutputPin->BreakAllPinLinks();
				FieldOutputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
				FieldOutputPin->PinType.PinSubCategoryObject = nullptr;
				FieldOutputPin->PinFriendlyName = FText::GetEmpty();
				bPinTypeChanged = true;
			}
		}
	}

	// Notify node change and blueprint modification immediately
	if (bPinTypeChanged || GetStructType())
	{
		// Force refresh the node display
		GetGraph()->NotifyGraphChanged();

		// Notify the blueprint of structural change
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(GetBlueprint());
	}
}

void UK2Node_GetStructMember::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = (PropertyChangedEvent.Property != nullptr) ? PropertyChangedEvent.Property->GetFName() : NAME_None;
	const FName MemberPropertyName = (PropertyChangedEvent.MemberProperty != nullptr) ? PropertyChangedEvent.MemberProperty->GetFName() : NAME_None;

	// Check whether StructMemberReference or one of its sub-properties changed
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_GetStructMember, StructMemberReference) ||
		MemberPropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_GetStructMember, StructMemberReference))
	{
		// Update the pins immediately
		OnMemberReferenceChanged();
	}
}

//================ Blueprint.Integration																		========

//———————— Blueprint.Compile																						————

class FKCHandler_GetStructMemberField : public FNodeHandlingFunctor
{
public:
	FKCHandler_GetStructMemberField(FKismetCompilerContext& InCompilerContext)
		: FNodeHandlingFunctor(InCompilerContext)
	{
	}

	FBPTerminal* RegisterInputTerm(FKismetFunctionContext& Context, UK2Node_GetStructMember* Node)
	{
		check(Node);

		UScriptStruct* StructType = Node->GetStructType();
		if (!::IsValid(StructType))
		{
			CompilerContext.MessageLog.Error(TEXT("Unknown Struct type @@"), Node);
			return nullptr;
		}

		// Find the input pin
		UEdGraphPin* InputPin = Node->FindPin(UK2Node_GetStructMember::StructPinName());
		if (!InputPin)
		{
			CompilerContext.MessageLog.Error(TEXT("Missing input pin @@"), Node);
			return nullptr;
		}

		// Get the input pin Net
		UEdGraphPin* Net = FEdGraphUtilities::GetNetFromPin(InputPin);
		check(Net);

		FBPTerminal** FoundTerm = Context.NetMap.Find(Net);
		FBPTerminal* Term = FoundTerm ? *FoundTerm : nullptr;

		if (!Term)
		{
			// Literals are not allowed
			if ((Net->Direction == EGPD_Input) && (Net->LinkedTo.Num() == 0))
			{
				CompilerContext.MessageLog.Error(TEXT("No input Struct connected @@"), Net);
				return nullptr;
			}
			// Standard net registration
			else
			{
				Term = Context.CreateLocalTerminalFromPinAutoChooseScope(Net, Context.NetNameMap->MakeValidName(Net));
			}
			Context.NetMap.Add(Net, Term);
		}

		// Verify the type match
		UStruct* StructInTerm = Cast<UStruct>(Term->Type.PinSubCategoryObject.Get());
		if (!::IsValid(StructInTerm) || !StructInTerm->IsChildOf(StructType))
		{
			CompilerContext.MessageLog.Error(TEXT("Struct types don't match @@"), Node);
		}

		return Term;
	}

	void RegisterOutputTerm(FKismetFunctionContext& Context, UK2Node_GetStructMember* Node, UScriptStruct* StructType, UEdGraphPin* OutputPin, FBPTerminal* ContextTerm)
	{
		if (!Node->StructMemberReference.IsValid())
		{
			CompilerContext.MessageLog.Error(TEXT("No member selected @@"), Node);
			return;
		}

		// Check whether it is a nested path (not supported)
		if (Node->StructMemberReference.MemberPath.Contains(TEXT(".")))
		{
			CompilerContext.MessageLog.Error(TEXT("Nested member paths are not supported. Only first-level members are allowed. @@"), Node);
			return;
		}

		FProperty* BoundProperty = StructMemberHelper::FindPropertyBySinglePath(StructType, Node->StructMemberReference.MemberPath);
		if (!BoundProperty)
		{
			CompilerContext.MessageLog.Error(*FString::Printf(TEXT("Member '%s' not found in Struct @@"),
				*Node->StructMemberReference.MemberPath), Node);
			return;
		}

		if (BoundProperty->HasAnyPropertyFlags(CPF_Deprecated) && OutputPin->LinkedTo.Num())
		{
			FString Message = FString::Printf(TEXT("@@ : Member '%s' of Struct '%s' is deprecated."),
				*BoundProperty->GetDisplayNameText().ToString(),
				*StructType->GetDisplayNameText().ToString());
			CompilerContext.MessageLog.Warning(*Message, OutputPin->GetOuter());
		}

		// Simple access: direct first-level member access
		FBPTerminal* Term = Context.CreateLocalTerminalFromPinAutoChooseScope(OutputPin, OutputPin->PinName.ToString());
		Term->bPassedByReference = ContextTerm->bPassedByReference;  // inherit the input terminal's by-reference property
		Term->AssociatedVarProperty = BoundProperty;
		Context.NetMap.Add(OutputPin, Term);
		Term->Context = ContextTerm;

		if (BoundProperty->HasAnyPropertyFlags(CPF_BlueprintReadOnly))
		{
			Term->bIsConst = true;
		}
	}

	virtual void RegisterNets(FKismetFunctionContext& Context, UEdGraphNode* InNode) override
	{
		UK2Node_GetStructMember* Node = Cast<UK2Node_GetStructMember>(InNode);
		check(Node);

		UScriptStruct* StructType = Node->GetStructType();
		if (!::IsValid(StructType))
		{
			return;
		}

		if (FBPTerminal* StructContextTerm = RegisterInputTerm(Context, Node))
		{
			UEdGraphPin* OutputPin = Node->FindPin(UK2Node_GetStructMember::MemberPinName());
			if (OutputPin)
			{
				RegisterOutputTerm(Context, Node, StructType, OutputPin, StructContextTerm);
			}
		}
	}
};

FNodeHandlingFunctor* UK2Node_GetStructMember::CreateNodeHandler(FKismetCompilerContext& CompilerContext) const
{
	return new FKCHandler_GetStructMemberField(CompilerContext);
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————


#undef LOCTEXT_NAMESPACE

#endif