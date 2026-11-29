// Copyright 2026 Ember. All Rights Reserved.

#if WITH_EDITOR

#include "Struct/K2Node_SetStructMember.h"

// Engine
#include "BPTerminal.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "EdGraphUtilities.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/CompilerResultsLog.h"
#include "KismetCompiler.h"

#define LOCTEXT_NAMESPACE "K2Node_SetStructMember"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Pin.Management																				========

//———————— Pin.Construction																							————

void UK2Node_SetStructMember::AllocateDefaultPins()
{
	// Create the exec pins
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, UK2Node_SetStructMember::ExecPinName());
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, UK2Node_SetStructMember::ThenPinName());

	// Create the input pin: Struct (typed from MemberReference)
	UEdGraphPin* StructInputPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, UK2Node_SetStructMember::StructPinName());
	StructInputPin->PinType.bIsReference = true;

	// Create the input pin: FieldValue (typed from MemberReference)
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, UK2Node_SetStructMember::MemberPinName());

	Super::AllocateDefaultPins();

	// Update pin types from MemberReference
	OnMemberReferenceChanged();
}

//———————— Pin.Modification																							————

void UK2Node_SetStructMember::ReallocatePinsDuringReconstruction(TArray<UEdGraphPin*>& OldPins)
{
	Super::ReallocatePinsDuringReconstruction(OldPins);
}

void UK2Node_SetStructMember::PostReconstructNode()
{
	Super::PostReconstructNode();

	// Update pin types after reconstruction
	OnMemberReferenceChanged();
}

//———————— Pin.ValueChange																							————

void UK2Node_SetStructMember::PinDefaultValueChanged(UEdGraphPin* Pin)
{
	Super::PinDefaultValueChanged(Pin);
}

void UK2Node_SetStructMember::PinTypeChanged(UEdGraphPin* Pin)
{
	Super::PinTypeChanged(Pin);
}

//———————— Pin.Connection																							————

bool UK2Node_SetStructMember::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	// Disallow connections while the input pin is Wildcard
	if (MyPin && MyPin->PinName == UK2Node_SetStructMember::MemberPinName() && MyPin->Direction == EGPD_Input)
	{
		if (MyPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			OutReason = LOCTEXT("SelectMemberFirst", "Please select a member in the Details panel first.").ToString();
			return true;
		}
	}

	// Restrict the input pin to the correct struct type
	if (MyPin && MyPin->PinName == UK2Node_SetStructMember::StructPinName())
	{
		// If the input pin already has a type (from MemberReference), check the match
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

void UK2Node_SetStructMember::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::NotifyPinConnectionListChanged(Pin);

	// When the Struct pin connection changes, sync the type and update MemberReference
	if (Pin && Pin->PinName == UK2Node_SetStructMember::StructPinName())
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

					// Sync into MemberReference.StructType
					if (StructMemberReference.StructType != ConnectedStructType)
					{
						StructMemberReference.StructType = ConnectedStructType;

						// Clear MemberPath if it is invalid in the new struct
						if (!StructMemberReference.MemberPath.IsEmpty())
						{
							FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(ConnectedStructType, StructMemberReference.MemberPath);
							if (!Property)
							{
								StructMemberReference.MemberPath.Empty();
							}
						}

						// Update the input pins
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

				// Clear MemberPath (no struct type remains)
				StructMemberReference.MemberPath.Empty();

				// Update the input pins to Wildcard
				OnMemberReferenceChanged();
			}

			GetGraph()->NotifyNodeChanged(this);
		}
	}
}

//———————— Pin.Reconstruct																							————

void UK2Node_SetStructMember::ValidateNodeDuringCompilation(class FCompilerResultsLog& MessageLog) const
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
		return;
	}

	// Check whether the property is read-only
	if (Property->HasAnyPropertyFlags(CPF_BlueprintReadOnly))
	{
		MessageLog.Error(*FString::Printf(TEXT("Member '%s' is read-only and cannot be set. @@"),
			*StructMemberReference.MemberPath), this);
	}
}

//================ Struct.Access																				========

UScriptStruct* UK2Node_SetStructMember::GetStructType() const
{
	// Get the struct type only from MemberReference
	return StructMemberReference.StructType.Get();
}

FProperty* UK2Node_SetStructMember::GetPropertyFromMemberReference() const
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

	// Find the property via MemberPath
	return StructMemberHelper::FindPropertyBySinglePath(StructType, StructMemberReference.MemberPath);
}

void UK2Node_SetStructMember::SetMemberPath(const FString& InMemberPath)
{
	StructMemberReference.MemberPath = InMemberPath;
	OnMemberReferenceChanged();
}

void UK2Node_SetStructMember::OnMemberReferenceChanged()
{
	// Update the input pin types
	if (UEdGraphPin* StructInputPin = FindPin(UK2Node_SetStructMember::StructPinName()))
	{
		UScriptStruct* StructType = GetStructType();

		// If the pin is unconnected, set its type from MemberReference
		if (StructInputPin->LinkedTo.Num() == 0)
		{
			if (::IsValid(StructType))
			{
				// Set the input pin to the given struct type
				StructInputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
				StructInputPin->PinType.PinSubCategoryObject = StructType;
				StructInputPin->PinType.bIsReference = true;
			}
			else
			{
				// No struct type: fall back to Wildcard
				StructInputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
				StructInputPin->PinType.PinSubCategoryObject = nullptr;
				StructInputPin->PinType.bIsReference = true;
			}
		}
	}

	// Update the FieldValue input pin type
	UEdGraphPin* FieldInputPin = FindPin(UK2Node_SetStructMember::MemberPinName());
	if (!FieldInputPin)
	{
		return;
	}

	bool bPinTypeChanged = false;

	// If MemberReference is invalid, set the input to Wildcard
	if (!StructMemberReference.IsValid())
	{
		if (FieldInputPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard)
		{
			FieldInputPin->BreakAllPinLinks();
			FieldInputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			FieldInputPin->PinType.PinSubCategoryObject = nullptr;
			FieldInputPin->PinFriendlyName = FText::GetEmpty();
			bPinTypeChanged = true;
		}
	}
	else
	{
		// Have MemberReference: update the input pin types
		FProperty* Property = GetPropertyFromMemberReference();
		if (Property && StructMemberHelper::CanCreatePinForProperty(Property))
		{
			const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();
			FEdGraphPinType NewPinType;

			if (Schema->ConvertPropertyToPinType(Property, /*out*/ NewPinType))
			{
				// Check whether the type changed
				if (FieldInputPin->PinType != NewPinType)
				{
					// Type mismatch: break the connections
					if (FieldInputPin->LinkedTo.Num() > 0)
					{
						FieldInputPin->BreakAllPinLinks();
					}

					FieldInputPin->PinType = NewPinType;
					FieldInputPin->PinType.bIsReference = true;  // Pass by reference to avoid a copy
					bPinTypeChanged = true;
				}

				// Always update the pin display name (even if the type is unchanged)
				FText NewFriendlyName = FText::FromString(StructMemberReference.MemberPath);

				if (!FieldInputPin->PinFriendlyName.EqualTo(NewFriendlyName))
				{
					FieldInputPin->PinFriendlyName = NewFriendlyName;
					bPinTypeChanged = true; // Flag a refresh as needed
				}
			}
		}
		else
		{
			// Property invalid: set Wildcard
			if (FieldInputPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard)
			{
				FieldInputPin->BreakAllPinLinks();
				FieldInputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
				FieldInputPin->PinType.PinSubCategoryObject = nullptr;
				FieldInputPin->PinFriendlyName = FText::GetEmpty();
				bPinTypeChanged = true;
			}
		}
	}

	// Notify node and blueprint changes immediately
	if (bPinTypeChanged || GetStructType())
	{
		// Force a node display refresh
		GetGraph()->NotifyGraphChanged();

		// Notify the blueprint structural change
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(GetBlueprint());
	}
}

void UK2Node_SetStructMember::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = (PropertyChangedEvent.Property != nullptr) ? PropertyChangedEvent.Property->GetFName() : NAME_None;
	const FName MemberPropertyName = (PropertyChangedEvent.MemberProperty != nullptr) ? PropertyChangedEvent.MemberProperty->GetFName() : NAME_None;

	// Check whether StructMemberReference or one of its sub-properties changed
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_SetStructMember, StructMemberReference) ||
		MemberPropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_SetStructMember, StructMemberReference))
	{
		// Update the pins immediately
		OnMemberReferenceChanged();
	}
}

//================ Blueprint.Integration																		========

//———————— Blueprint.Compile																						————

class FKCHandler_SetStructMemberField : public FNodeHandlingFunctor
{
public:
	FKCHandler_SetStructMemberField(FKismetCompilerContext& InCompilerContext)
		: FNodeHandlingFunctor(InCompilerContext)
	{
	}

	FBPTerminal* RegisterInputTerm(FKismetFunctionContext& Context, UK2Node_SetStructMember* Node)
	{
		check(Node);

		UScriptStruct* StructType = Node->GetStructType();
		if (!::IsValid(StructType))
		{
			CompilerContext.MessageLog.Error(TEXT("Unknown Struct type @@"), Node);
			return nullptr;
		}

		// Find the input pin
		UEdGraphPin* InputPin = Node->FindPin(UK2Node_SetStructMember::StructPinName());
		if (!InputPin)
		{
			CompilerContext.MessageLog.Error(TEXT("Missing input pin @@"), Node);
			return nullptr;
		}

		// Get the input pin net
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

		// Verify the types match
		UStruct* StructInTerm = Cast<UStruct>(Term->Type.PinSubCategoryObject.Get());
		if (!::IsValid(StructInTerm) || !StructInTerm->IsChildOf(StructType))
		{
			CompilerContext.MessageLog.Error(TEXT("Struct types don't match @@"), Node);
		}

		return Term;
	}

	FBPTerminal* RegisterValueTerm(FKismetFunctionContext& Context, UK2Node_SetStructMember* Node, UScriptStruct* StructType)
	{
		if (!Node->StructMemberReference.IsValid())
		{
			CompilerContext.MessageLog.Error(TEXT("No member selected @@"), Node);
			return nullptr;
		}

		// Check for a nested path (unsupported)
		if (Node->StructMemberReference.MemberPath.Contains(TEXT(".")))
		{
			CompilerContext.MessageLog.Error(TEXT("Nested member paths are not supported. Only first-level members are allowed. @@"), Node);
			return nullptr;
		}

		FProperty* BoundProperty = StructMemberHelper::FindPropertyBySinglePath(StructType, Node->StructMemberReference.MemberPath);
		if (!BoundProperty)
		{
			CompilerContext.MessageLog.Error(*FString::Printf(TEXT("Member '%s' not found in Struct @@"),
				*Node->StructMemberReference.MemberPath), Node);
			return nullptr;
		}

		// Check whether the property is read-only
		if (BoundProperty->HasAnyPropertyFlags(CPF_BlueprintReadOnly))
		{
			CompilerContext.MessageLog.Error(*FString::Printf(TEXT("Member '%s' is read-only and cannot be set. @@"),
				*Node->StructMemberReference.MemberPath), Node);
			return nullptr;
		}

		if (BoundProperty->HasAnyPropertyFlags(CPF_Deprecated))
		{
			FString Message = FString::Printf(TEXT("@@ : Member '%s' of Struct '%s' is deprecated."),
				*BoundProperty->GetDisplayNameText().ToString(),
				*StructType->GetDisplayNameText().ToString());
			CompilerContext.MessageLog.Warning(*Message, Node);
		}

		// Get the value input pin
		UEdGraphPin* ValueInputPin = Node->FindPin(UK2Node_SetStructMember::MemberPinName());
		if (!ValueInputPin)
		{
			CompilerContext.MessageLog.Error(TEXT("Missing value input pin @@"), Node);
			return nullptr;
		}

		// Register the value terminal
		UEdGraphPin* ValueNet = FEdGraphUtilities::GetNetFromPin(ValueInputPin);
		check(ValueNet);

		FBPTerminal** FoundValueTerm = Context.NetMap.Find(ValueNet);
		FBPTerminal* ValueTerm = FoundValueTerm ? *FoundValueTerm : nullptr;

		if (!ValueTerm)
		{
			ValueTerm = Context.CreateLocalTerminalFromPinAutoChooseScope(ValueNet, Context.NetNameMap->MakeValidName(ValueNet));
			Context.NetMap.Add(ValueNet, ValueTerm);
		}

		return ValueTerm;
	}

	virtual void RegisterNets(FKismetFunctionContext& Context, UEdGraphNode* InNode) override
	{
		UK2Node_SetStructMember* Node = Cast<UK2Node_SetStructMember>(InNode);
		check(Node);

		UScriptStruct* StructType = Node->GetStructType();
		if (!::IsValid(StructType))
		{
			return;
		}

		// Register the input pin
		RegisterInputTerm(Context, Node);

		// Register the value pin
		RegisterValueTerm(Context, Node, StructType);
	}

	virtual void Compile(FKismetFunctionContext& Context, UEdGraphNode* InNode) override
	{
		UK2Node_SetStructMember* Node = Cast<UK2Node_SetStructMember>(InNode);
		check(Node);

		UScriptStruct* StructType = Node->GetStructType();
		if (!::IsValid(StructType))
		{
			return;
		}

		if (!Node->StructMemberReference.IsValid())
		{
			return;
		}

		FProperty* BoundProperty = StructMemberHelper::FindPropertyBySinglePath(StructType, Node->StructMemberReference.MemberPath);
		if (!BoundProperty)
		{
			return;
		}

		// Get the struct terminal
		UEdGraphPin* StructInputPin = Node->FindPin(UK2Node_SetStructMember::StructPinName());
		UEdGraphPin* StructNet = FEdGraphUtilities::GetNetFromPin(StructInputPin);
		FBPTerminal** FoundStructTerm = Context.NetMap.Find(StructNet);
		if (!FoundStructTerm || !*FoundStructTerm)
		{
			return;
		}
		FBPTerminal* StructContextTerm = *FoundStructTerm;

		// Get the value terminal
		UEdGraphPin* ValueInputPin = Node->FindPin(UK2Node_SetStructMember::MemberPinName());
		UEdGraphPin* ValueNet = FEdGraphUtilities::GetNetFromPin(ValueInputPin);
		FBPTerminal** FoundValueTerm = Context.NetMap.Find(ValueNet);
		if (!FoundValueTerm || !*FoundValueTerm)
		{
			return;
		}
		FBPTerminal* ValueTerm = *FoundValueTerm;

		// Create the destination member terminal
		const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();
		FEdGraphPinType TargetPinType;
		Schema->ConvertPropertyToPinType(BoundProperty, TargetPinType);

		FBPTerminal* DestinationTerm = new FBPTerminal();
		DestinationTerm->Type = TargetPinType;
		DestinationTerm->bPassedByReference = true;
		DestinationTerm->AssociatedVarProperty = BoundProperty;
		DestinationTerm->Context = StructContextTerm;

		// Emit the assignment statement
		FBlueprintCompiledStatement& Statement = Context.AppendStatementForNode(Node);
		Statement.Type = KCST_Assignment;
		Statement.LHS = DestinationTerm;
		Statement.RHS.Add(ValueTerm);

		// Emit the goto
		GenerateSimpleThenGoto(Context, *Node);
	}
};

FNodeHandlingFunctor* UK2Node_SetStructMember::CreateNodeHandler(class FKismetCompilerContext& CompilerContext) const
{
	return new FKCHandler_SetStructMemberField(CompilerContext);
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————


#undef LOCTEXT_NAMESPACE

#endif