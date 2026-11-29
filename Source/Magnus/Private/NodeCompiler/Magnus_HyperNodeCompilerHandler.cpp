// Copyright 2026 Ember. All Rights Reserved.

#if WITH_EDITOR

#include "NodeCompiler/Magnus_HyperNodeCompilerHandler.h"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Compiler.Utilities																			========

//———————— Compiler.Construction																			        ————

FHyperNodeCompilerHandler::FHyperNodeCompilerHandler(FKismetCompilerContext& InCompilerContext, UEdGraph* InSourceGraph, UEdGraphNode* InNode)
	: CompilerContext(InCompilerContext)
	, SourceGraph(InSourceGraph)
	, HandlingNode(InNode)
{
	Schema = Cast<UEdGraphSchema_K2>(SourceGraph->GetSchema());
}

//———————— Compiler.Access																					        ————

void FHyperNodeCompilerHandler::Execute()
{
	Initialize();
	Compile();

	// Clean up the original node: break all links
	// This ensures the compiler never tries to process the original node
	HandlingNode->BreakAllNodeLinks();
}

void FHyperNodeCompilerHandler::Initialize()
{
	// Initialize pin usage-state tracking
	// No Knot nodes are created any more; the usage state of the original pins is tracked directly
	for (UEdGraphPin* Pin : HandlingNode->Pins)
	{
		if (Pin)
		{
			OriginalPinUsageState.Add(Pin->PinName, EPinUsageState::Unused);
		}
	}
}

//================ Pin.Access																					========

//———————— Pin.Sync																							        ————

void FHyperNodeCompilerHandler::AutoSyncPinType(UEdGraphPin* SourcePin, UEdGraphPin* TargetPin)
{
	// Check whether pin-type synchronization is needed
	auto ShouldSyncPinType = [](UEdGraphPin* Pin) -> bool
	{
		if (Pin && Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
			return Cast<UK2Node_CallFunction>(Pin->GetOwningNode()) != nullptr;

		return false;
	};

	auto IsWildcard = [](UEdGraphPin* Pin) -> bool
	{
		return Pin && Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard;
	};

	// Only sync when one side is a CallFunction Wildcard and the other side is non-Wildcard
	if (ShouldSyncPinType(TargetPin) && !IsWildcard(SourcePin))
		TargetPin->PinType = SourcePin->PinType;
	else if (ShouldSyncPinType(SourcePin) && !IsWildcard(TargetPin))
		SourcePin->PinType = TargetPin->PinType;

}

//———————— Pin.Link																							        ————

void FHyperNodeCompilerHandler::Link(UEdGraphPin* SourcePin, UEdGraphPin* TargetPin)
{
	if (!SourcePin || !TargetPin)
		return;

	bool bSourceIsOriginal = (SourcePin->GetOwningNode() == HandlingNode);
	bool bTargetIsOriginal = (TargetPin->GetOwningNode() == HandlingNode);

	if (bSourceIsOriginal && !bTargetIsOriginal)
	{
		// Case 1: the original node → an Intermediate node
		HandleOriginalToIntermediate(SourcePin, TargetPin);
	}
	else if (!bSourceIsOriginal && bTargetIsOriginal)
	{
		// Case 2: an Intermediate node → the original node (reverse direction)
		HandleIntermediateToOriginal(SourcePin, TargetPin);
	}
	else
	{
		// Case 3: one Intermediate node ↔ another Intermediate node
		HandleDirectConnection(SourcePin, TargetPin);
	}
}

//———————— Pin.DefaultValue																					        ————

void FHyperNodeCompilerHandler::PinDefaultValue(UEdGraphPin* Pin, const FString& Value)
{
	if (Pin)
		Pin->DefaultValue = Value;
}

void FHyperNodeCompilerHandler::PinDefaultValueInNode(UK2Node* InNode, const FString PinName, const FString& Value)
{
	// Ensure input arguments are valid
	if (!::IsValid(InNode))
		return;

	// Get the pin with the given name on the function node
	UEdGraphPin* Pin = NodePin(InNode, PinName);

	// Set the pin default value
	PinDefaultValue(Pin, Value);
}

void FHyperNodeCompilerHandler::PinDefaultValueInAssignNode(UK2Node_AssignmentStatement* AssignNode, const FString& DefaultValue)
{
	if (::IsValid(AssignNode) && !DefaultValue.IsEmpty())
		PinDefaultValue(AssignValuePin(AssignNode), DefaultValue);
}

void FHyperNodeCompilerHandler::PinDefaultValueInSelectNode(UK2Node_Select* SelectNode, const int32 OptionIndex, const FString& Value)
{
	// Ensure input arguments are valid
	if (!::IsValid(SelectNode))
		return;

	// Get all option pins
	TArray<UEdGraphPin*> OptionPins;
	SelectNode->GetOptionPins(OptionPins);

	// Check whether the index is valid
	if (!OptionPins.IsValidIndex(OptionIndex))
		return;

	// Set the default value of the specified option pin
	PinDefaultValue(OptionPins[OptionIndex], Value);
}

//================ Node.Spawner																					========

UK2Node_Knot* FHyperNodeCompilerHandler::SpawnKnotNode()
{
	// Create the Knot node
	UK2Node_Knot* KnotNode = SpawnNode<UK2Node_Knot>();

	// Allocate the default pins
	KnotNode->AllocateDefaultPins();

	return KnotNode;
}

UK2Node_TemporaryVariable* FHyperNodeCompilerHandler::SpawnTempVarNode(
	const FName PinCategory,
	const FName PinSubCategory,
	UObject* PinSubCategoryObject,
	const FSimpleMemberReference& PinSubCategoryMemberReference,
	const FEdGraphTerminalType& PinValueType,
	EPinContainerType ContainerType)
{
	// Create the temporary-variable node
	UK2Node_TemporaryVariable* TempVar = SpawnNode<UK2Node_TemporaryVariable>();

	// Set the variable type
	FEdGraphPinType PinType;
	PinType.PinCategory = PinCategory;
	PinType.PinSubCategory = PinSubCategory;
	PinType.PinSubCategoryObject = PinSubCategoryObject;
	PinType.PinSubCategoryMemberReference = PinSubCategoryMemberReference;
	PinType.PinValueType = PinValueType;
	PinType.ContainerType = ContainerType;

	TempVar->VariableType = PinType;

	// Allocate the default pins
	TempVar->AllocateDefaultPins();

	return TempVar;
}

UK2Node_TemporaryVariable* FHyperNodeCompilerHandler::SpawnCopyTempVarNode(const UEdGraphPin* SourcePin)
{
	if (!SourcePin)
		return nullptr;

	UK2Node_TemporaryVariable* TempVar = SpawnNode<UK2Node_TemporaryVariable>();
	TempVar->VariableType = SourcePin->PinType;
	TempVar->AllocateDefaultPins();
	return TempVar;
}

UK2Node_AssignmentStatement* FHyperNodeCompilerHandler::SpawnAssignNode(UEdGraphPin* RefPin, const FString& DefaultValue)
{
	if (!RefPin)
		return nullptr;

	// Create the assignment node
	UK2Node_AssignmentStatement* AssignNode = SpawnNode<UK2Node_AssignmentStatement>();
	AssignNode->AllocateDefaultPins();

	// Link the reference pin to the variable pin
	Link(RefPin, AssignRefPin(AssignNode));

	// Reconstruct the node to refresh its pins
	AssignNode->ReconstructNode();
	PinDefaultValueInAssignNode(AssignNode, DefaultValue);

	return AssignNode;
}

UK2Node_IfThenElse* FHyperNodeCompilerHandler::SpawnBranchNode(const bool bCondition)
{
	// Create the Branch node
	UK2Node_IfThenElse* Branch = SpawnNode<UK2Node_IfThenElse>();
	Branch->AllocateDefaultPins();

	// Set the condition pin default value
	PinDefaultValue(Branch->GetConditionPin(), bCondition ? "true" : "false");

	return Branch;
}

UK2Node_ExecutionSequence* FHyperNodeCompilerHandler::SpawnSequenceNode(int32 ThenPinAmount)
{
	// Validate the pin count
	if(ThenPinAmount < 2) ThenPinAmount = 2;

	// Create the Sequence node
	UK2Node_ExecutionSequence* Sequence = SpawnNode<UK2Node_ExecutionSequence>();
	Sequence->AllocateDefaultPins();

	// Add the extra input pins
	for(int32 i = 0; i < ThenPinAmount - 2; ++i)
		Sequence->AddInputPin();

	return Sequence;
}

UK2Node_SwitchEnum* FHyperNodeCompilerHandler::SpawnSwitchEnumNode(UEnum* SwitchEnum)
{
	UK2Node_SwitchEnum* Switch = SpawnNode<UK2Node_SwitchEnum>();
	Switch->Enum = SwitchEnum;
	Switch->AllocateDefaultPins();
	return Switch;
}

UK2Node_Select* FHyperNodeCompilerHandler::SpawnSelectNode(UEdGraphPin* TargetPin, UEdGraphPin* IndexPin, int32 PinAmount)
{
	// Validate the pin count (minimum of 2)
	PinAmount = FMath::Max(2, PinAmount);

	// Create the node
	UK2Node_Select* SelectNode = SpawnNode<UK2Node_Select>();
	SelectNode->AllocateDefaultPins();

	// Link the index pin
	Link(IndexPin, SelectNode->GetIndexPin());

	// If the target pin exists, link it
	if (TargetPin)
		Link(SelectNode->GetReturnValuePin(), TargetPin);

	// Add the extra input pins
	for(int32 i = 0; i < PinAmount - 2; ++i)
		SelectNode->AddInputPin();

	// Reconstruct the node to refresh its pins
	SelectNode->ReconstructNode();

	return SelectNode;
}

UK2Node_MakeMap* FHyperNodeCompilerHandler::SpawnMakeMapNode(UEdGraphPin* TargetPin, int32 PairCount)
{
	// Validate the pin count (minimum of one key/value pair)
	PairCount = FMath::Max(1, PairCount);

	// Create the MakeMap node
	UK2Node_MakeMap* MakeMapNode = SpawnNode<UK2Node_MakeMap>();
	MakeMapNode->AllocateDefaultPins();

	// If the target pin exists, link it and sync the types
	if (TargetPin)
		Link(MakeMapNode->GetOutputPin(), TargetPin);

	// Add pins for each extra key/value pair
	for(int32 i = 0; i < PairCount - 1; ++i)
		MakeMapNode->AddInputPin();

	// Reconstruct the node to refresh its pins
	MakeMapNode->ReconstructNode();

	return MakeMapNode;
}

UK2Node_MakeArray* FHyperNodeCompilerHandler::SpawnMakeArrayNode(UEdGraphPin* TargetPin, int32 ElementCount)
{
	// Validate the element count (minimum of one element)
	ElementCount = FMath::Max(1, ElementCount);

	// Create the MakeArray node
	UK2Node_MakeArray* MakeArrayNode = SpawnNode<UK2Node_MakeArray>();
	MakeArrayNode->AllocateDefaultPins();

	// If the target pin exists, link it and sync the types
	if (TargetPin)
		Link(MakeArrayNode->GetOutputPin(), TargetPin);

	// Add pins for each extra element
	for(int32 i = 0; i < ElementCount - 1; ++i)
		MakeArrayNode->AddInputPin();

	// Reconstruct the node to refresh its pins
	MakeArrayNode->ReconstructNode();

	return MakeArrayNode;
}

UK2Node_CallFunction* FHyperNodeCompilerHandler::SpawnEqualNameNode()
{
	// Create an Equal (Name) node
	UK2Node_CallFunction* EqualNode = SpawnNode<UK2Node_CallFunction>();
	EqualNode->FunctionReference.SetExternalMember(GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, EqualEqual_NameName), UKismetMathLibrary::StaticClass());
	EqualNode->AllocateDefaultPins();
	return EqualNode;
}

UK2Node_CallFunction* FHyperNodeCompilerHandler::SpawnMakeNameNode(const FString& NameValue)
{
	UK2Node_CallFunction* ConvStringToNameNode = SpawnNode<UK2Node_CallFunction>();
	ConvStringToNameNode->FunctionReference.SetExternalMember(GET_FUNCTION_NAME_CHECKED(UKismetStringLibrary, Conv_StringToName), UKismetStringLibrary::StaticClass());
	ConvStringToNameNode->AllocateDefaultPins();

	// Set the default value
	if (UEdGraphPin* InStringPin = ConvStringToNameNode->FindPin(TEXT("InString")))
		InStringPin->DefaultValue = NameValue;

	return ConvStringToNameNode;
}

//================ Node.Delegate																				========

bool FHyperNodeCompilerHandler::CreateAsyncDelegateBinding(UClass* DelegateOwnerClass, const FName& DelegateName,UEdGraphPin* TargetObjectPin, UEdGraphPin*& InOutLastThenPin, UEdGraphPin*& OutEventThenPin)
{
	if (!::IsValid(DelegateOwnerClass) || DelegateName.IsNone() || !TargetObjectPin || !InOutLastThenPin)
		return false;

	// Find the delegate property
	FMulticastDelegateProperty* DelegateProperty = nullptr;
	for (TFieldIterator<FProperty> PropIt(DelegateOwnerClass); PropIt; ++PropIt)
	{
		if (FMulticastDelegateProperty* MCDelegateProp = CastField<FMulticastDelegateProperty>(*PropIt))
		{
			if (PropIt->GetFName() == DelegateName)
			{
				DelegateProperty = MCDelegateProp;
				break;
			}
		}
	}

	if (!DelegateProperty)
		return false;

	bool bIsErrorFree = true;

	// 1. Create the AddDelegate node (via the compiler SpawnIntermediateNode)
	UK2Node_AddDelegate* AddDelegateNode = CompilerContext.SpawnIntermediateNode<UK2Node_AddDelegate>(HandlingNode, SourceGraph);
	AddDelegateNode->SetFromProperty(DelegateProperty, false, DelegateOwnerClass);
	AddDelegateNode->AllocateDefaultPins();

	// 2. Connect the Target pin and the exec flow
	bIsErrorFree &= Schema->TryCreateConnection(AddDelegateNode->FindPinChecked(UEdGraphSchema_K2::PN_Self), TargetObjectPin);
	bIsErrorFree &= Schema->TryCreateConnection(InOutLastThenPin, AddDelegateNode->FindPinChecked(UEdGraphSchema_K2::PN_Execute));
	InOutLastThenPin = AddDelegateNode->FindPinChecked(UEdGraphSchema_K2::PN_Then);

	// 3. Create the CustomEvent node (compiler GUID ensures uniqueness)
	UK2Node_CustomEvent* CustomEventNode = CompilerContext.SpawnIntermediateNode<UK2Node_CustomEvent>(HandlingNode, SourceGraph);
	CustomEventNode->CustomFunctionName = *FString::Printf(TEXT("%s_%s"),
		*DelegateName.ToString(), *CompilerContext.GetGuid(HandlingNode));
	CustomEventNode->AllocateDefaultPins();

	// 4. Wire the delegate connection manually (FBaseAsyncTaskHelper is protected)
	// Create the Self node
	UK2Node_Self* SelfNode = CompilerContext.SpawnIntermediateNode<UK2Node_Self>(HandlingNode, SourceGraph);
	SelfNode->AllocateDefaultPins();

	// Create the CreateDelegate node
	UK2Node_CreateDelegate* CreateDelegateNode = CompilerContext.SpawnIntermediateNode<UK2Node_CreateDelegate>(HandlingNode, SourceGraph);
	CreateDelegateNode->AllocateDefaultPins();

	// Wire the pins: AddDelegate.DelegatePin ← CreateDelegate.DelegateOut
	bIsErrorFree &= Schema->TryCreateConnection(AddDelegateNode->GetDelegatePin(), CreateDelegateNode->GetDelegateOutPin());
	// Wire the pins: CreateDelegate.ObjectIn ← Self.Self
	bIsErrorFree &= Schema->TryCreateConnection(SelfNode->FindPinChecked(UEdGraphSchema_K2::PN_Self), CreateDelegateNode->GetObjectInPin());
	// Point CreateDelegate at the CustomEvent function
	CreateDelegateNode->SetFunction(CustomEventNode->GetFunctionName());

	// 5. Copy the delegate signature to the CustomEvent manually
	UFunction* DelegateSignature = AddDelegateNode->GetDelegateSignature();
	if (::IsValid(DelegateSignature))
	{
		for (TFieldIterator<FProperty> PropIt(DelegateSignature); PropIt && (PropIt->PropertyFlags & CPF_Parm); ++PropIt)
		{
			const FProperty* Param = *PropIt;
			if (!Param->HasAnyPropertyFlags(CPF_OutParm) || Param->HasAnyPropertyFlags(CPF_ReferenceParm))
			{
				FEdGraphPinType PinType;
				if (Schema->ConvertPropertyToPinType(Param, /*out*/ PinType))
					CustomEventNode->CreateUserDefinedPin(Param->GetFName(), PinType, EGPD_Output);
			}
		}
	}

	// 6. Set the output exec pin
	OutEventThenPin = CustomEventNode->FindPinChecked(UEdGraphSchema_K2::PN_Then);

	return bIsErrorFree;
}

bool FHyperNodeCompilerHandler::CreateAsyncSingleDelegateBinding(UClass* DelegateOwnerClass, const FName& DelegateName, UEdGraphPin* TargetObjectPin, UEdGraphPin*& InOutLastThenPin, UEdGraphPin*& OutEventThenPin)
{
	if (!::IsValid(DelegateOwnerClass) || DelegateName.IsNone() || !TargetObjectPin || !InOutLastThenPin)
		return false;

	// Find the unicast delegate property (FDelegateProperty)
	FDelegateProperty* DelegateProperty = nullptr;
	for (TFieldIterator<FProperty> PropIt(DelegateOwnerClass); PropIt; ++PropIt)
	{
		if (FDelegateProperty* DelegateProp = CastField<FDelegateProperty>(*PropIt))
		{
			if (PropIt->GetFName() == DelegateName)
			{
				DelegateProperty = DelegateProp;
				break;
			}
		}
	}

	if (!DelegateProperty)
		return false;

	bool bIsErrorFree = true;

	// 1. Create the CustomEvent node (compiler GUID ensures uniqueness)
	UK2Node_CustomEvent* CustomEventNode = CompilerContext.SpawnIntermediateNode<UK2Node_CustomEvent>(HandlingNode, SourceGraph);
	CustomEventNode->CustomFunctionName = *FString::Printf(TEXT("%s_%s"),
		*DelegateName.ToString(), *CompilerContext.GetGuid(HandlingNode));

	// 2. Copy the delegate signature to the CustomEvent manually (before AllocateDefaultPins)
	UFunction* DelegateSignature = DelegateProperty->SignatureFunction;
	if (::IsValid(DelegateSignature))
	{
		for (TFieldIterator<FProperty> PropIt(DelegateSignature); PropIt && (PropIt->PropertyFlags & CPF_Parm); ++PropIt)
		{
			const FProperty* Param = *PropIt;

			// Skip the return value (ReturnValue), but keep all input and reference parameters
			if (Param->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				continue;
			}

			// Skip pure output parameters (OutParm but no ReferenceParm)
			const bool bIsOutParam = Param->HasAnyPropertyFlags(CPF_OutParm);
			const bool bIsReferenceParam = Param->HasAnyPropertyFlags(CPF_ReferenceParm);

			// Only pure output parameters (OutParm but not ReferenceParm) are skipped
			if (bIsOutParam && !bIsReferenceParam)
			{
				continue;
			}

			// Create the pin
			FEdGraphPinType PinType;
			if (Schema->ConvertPropertyToPinType(Param, /*out*/ PinType))
			{
				// Reference parameters must set the bIsReference flag
				if (bIsReferenceParam)
				{
					PinType.bIsReference = true;
				}

				CustomEventNode->CreateUserDefinedPin(Param->GetFName(), PinType, EGPD_Output);
			}
			else
			{
				// If the conversion fails, log an error
				CompilerContext.MessageLog.Warning(
					*FString::Printf(TEXT("Failed to convert parameter '%s' of type '%s' for delegate '%s'. @@"),
						*Param->GetName(),
						*Param->GetCPPType(),
						*DelegateName.ToString()),
					HandlingNode
				);
			}
		}
	}

	// 3. Allocate the CustomEvent pins
	CustomEventNode->AllocateDefaultPins();

	// 4. Re-check and fix reference-parameter pin flags (AllocateDefaultPins may reset some flags)
	if (::IsValid(DelegateSignature))
	{
		for (TFieldIterator<FProperty> PropIt(DelegateSignature); PropIt && (PropIt->PropertyFlags & CPF_Parm); ++PropIt)
		{
			const FProperty* Param = *PropIt;

			// Skip return values and pure output parameters
			if (Param->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				continue;
			}

			const bool bIsOutParam = Param->HasAnyPropertyFlags(CPF_OutParm);
			const bool bIsReferenceParam = Param->HasAnyPropertyFlags(CPF_ReferenceParm);

			if (bIsOutParam && !bIsReferenceParam)
			{
				continue;
			}

			// For reference parameters, make sure the matching pin has the bIsReference flag set
			if (bIsReferenceParam)
			{
				UEdGraphPin* Pin = CustomEventNode->FindPin(Param->GetFName(), EGPD_Output);
				if (Pin)
				{
					Pin->PinType.bIsReference = true;
				}
			}
		}
	}

	// 5. Create the Self node
	UK2Node_Self* SelfNode = CompilerContext.SpawnIntermediateNode<UK2Node_Self>(HandlingNode, SourceGraph);
	SelfNode->AllocateDefaultPins();

	// 6. Create the CreateDelegate node and set its function name (before AllocateDefaultPins)
	UK2Node_CreateDelegate* CreateDelegateNode = CompilerContext.SpawnIntermediateNode<UK2Node_CreateDelegate>(HandlingNode, SourceGraph);
	CreateDelegateNode->SetFunction(CustomEventNode->CustomFunctionName);
	CreateDelegateNode->AllocateDefaultPins();

	// Verify that SetFunction succeeded
	if (CreateDelegateNode->GetFunctionName().IsNone())
	{
		CompilerContext.MessageLog.Error(
			*FString::Printf(TEXT("Failed to set function '%s' for CreateDelegate node. The CustomEvent signature may not match the delegate signature. Delegate: '%s' @@"),
				*CustomEventNode->CustomFunctionName.ToString(),
				*DelegateName.ToString()),
			HandlingNode
		);
		return false;
	}

	// 7. Wire the pins: CreateDelegate.ObjectIn ← Self.Self
	bIsErrorFree &= Schema->TryCreateConnection(SelfNode->FindPinChecked(UEdGraphSchema_K2::PN_Self), CreateDelegateNode->GetObjectInPin());

	// 8. Create a VariableSet node to set the delegate property
	UK2Node_VariableSet* SetDelegateNode = CompilerContext.SpawnIntermediateNode<UK2Node_VariableSet>(HandlingNode, SourceGraph);
	SetDelegateNode->VariableReference.SetFromField<FProperty>(DelegateProperty, false);
	SetDelegateNode->AllocateDefaultPins();

	// 9. Wire the exec flow: InOutLastThenPin → SetDelegate.Execute
	bIsErrorFree &= Schema->TryCreateConnection(InOutLastThenPin, SetDelegateNode->FindPinChecked(UEdGraphSchema_K2::PN_Execute));
	InOutLastThenPin = SetDelegateNode->FindPinChecked(UEdGraphSchema_K2::PN_Then);

	// 10. Wire the pins: SetDelegate.Self ← TargetObject
	UEdGraphPin* SetDelegateSelfPin = SetDelegateNode->FindPinChecked(UEdGraphSchema_K2::PN_Self);
	bIsErrorFree &= Schema->TryCreateConnection(TargetObjectPin, SetDelegateSelfPin);

	// 11. Wire the pins: SetDelegate.Value ← CreateDelegate.DelegateOut
	UEdGraphPin* SetDelegateValuePin = nullptr;
	for (UEdGraphPin* Pin : SetDelegateNode->Pins)
	{
		if (Pin->Direction == EGPD_Input && Pin->PinName == DelegateName)
		{
			SetDelegateValuePin = Pin;
			break;
		}
	}

	if (SetDelegateValuePin)
	{
		bIsErrorFree &= Schema->TryCreateConnection(CreateDelegateNode->GetDelegateOutPin(), SetDelegateValuePin);
	}

	// 12. Set the output exec pin
	OutEventThenPin = CustomEventNode->FindPinChecked(UEdGraphSchema_K2::PN_Then);

	return bIsErrorFree;
}

void FHyperNodeCompilerHandler::CreateEventFilter(UEdGraphPin* EventThenPin, const FString& TargetName, UEdGraphPin* OutputPin)
{
	if (!EventThenPin || TargetName.IsEmpty() || !OutputPin)
		return;

	// 1. Create a MakeName node to convert TargetName into an FName
	UK2Node_CallFunction* MakeNameNode = SpawnMakeNameNode(TargetName);

	// 2. Create an Equal node to compare PropertyName
	UK2Node_CallFunction* EqualNode = SpawnEqualNameNode();

	// 3. Create a Branch node for conditional execution
	UK2Node_IfThenElse* BranchNode = SpawnBranchNode();

	// 4. Wire up the logic:
	// EventThenPin's node carries one PropertyName output parameter; we need to find it
	UEdGraphPin* PropertyNamePin = nullptr;
	if (EventThenPin->GetOwningNode())
	{
		// Find the PropertyName output pin on the CustomEvent node
		for (UEdGraphPin* Pin : EventThenPin->GetOwningNode()->Pins)
		{
			if (Pin && Pin->Direction == EGPD_Output && Pin->PinName == TEXT("PropertyName"))
			{
				PropertyNamePin = Pin;
				break;
			}
		}
	}

	if (PropertyNamePin)
	{
		// PropertyName → Equal.A
		Link(PropertyNamePin, FunctionInputPin(EqualNode, "A"));
		// MakeName.ReturnValue → Equal.B
		Link(FunctionReturnPin(MakeNameNode), FunctionInputPin(EqualNode, "B"));
		// Equal.ReturnValue → Branch.Condition
		Link(FunctionReturnPin(EqualNode), BranchConditionPin(BranchNode));
		// EventThenPin → Branch.Execute (fix: the event exec flow must go through the Branch)
		Link(EventThenPin, ExecPin(BranchNode));
		// Branch.True → OutputPin (fix: fire the output when the condition holds)
		Link(BranchTruePin(BranchNode), OutputPin);
		// Branch.False stays unconnected, so the event gets filtered out
	}
	else
	{
		// If the PropertyName pin cannot be found, connect directly (fallback path)
		Link(EventThenPin, OutputPin);
	}
}

//================ Node.Access																					========

//———————— Node.Common																						        ————

UEdGraphPin* FHyperNodeCompilerHandler::ProxyPin(const FName& PinName) const
{
	// Return the original pin directly, no more Knot proxy
	return HandlingNode->FindPin(PinName);
}

UEdGraphPin* FHyperNodeCompilerHandler::ProxyExecPin() const
{
	// Return the handled node's original exec input pin directly (the Knot proxy has been removed)
	return ProxyPin(UEdGraphSchema_K2::PN_Execute);
}

UEdGraphPin* FHyperNodeCompilerHandler::ProxyThenPin() const
{
	// Return the handled node's original exec output pin directly (the Knot proxy has been removed)
	return ProxyPin(UEdGraphSchema_K2::PN_Then);
}

UEdGraphPin* FHyperNodeCompilerHandler::NodePin(UEdGraphNode* Node, const FString& PinName)
{
	return Node->FindPinChecked(*PinName);
}

UEdGraphPin* FHyperNodeCompilerHandler::ExecPin(UEdGraphNode* Node)
{
	// Ensure input arguments are valid
	if (!::IsValid(Node))
		return nullptr;

	// Get and return the node's exec input pin
	return Node->FindPinChecked(UEdGraphSchema_K2::PN_Execute);
}

UEdGraphPin* FHyperNodeCompilerHandler::ThenPin(UEdGraphNode* Node)
{
	// Ensure input arguments are valid
	if (!::IsValid(Node))
		return nullptr;

	// Get and return the node's exec output pin
	return Node->FindPinChecked(UEdGraphSchema_K2::PN_Then);
}

//———————— Node.Variable																					        ————

UEdGraphPin* FHyperNodeCompilerHandler::TempValuePin(UK2Node_TemporaryVariable* TempVar)
{
	// Ensure input arguments are valid
	if (!::IsValid(TempVar))
		return nullptr;

	// Get and return the temporary-variable node's variable pin
	return TempVar->GetVariablePin();
}

//———————— Node.Assignment																					        ————

UEdGraphPin* FHyperNodeCompilerHandler::AssignRefPin(UK2Node_AssignmentStatement* AssignNode)
{
	// Ensure input arguments are valid
	if (!::IsValid(AssignNode))
		return nullptr;

	// Get and return the assignment node's reference pin
	return AssignNode->GetVariablePin();
}

UEdGraphPin* FHyperNodeCompilerHandler::AssignValuePin(UK2Node_AssignmentStatement* AssignNode)
{
	// Ensure input arguments are valid
	if (!::IsValid(AssignNode))
		return nullptr;

	// Get and return the assignment node's value pin
	return AssignNode->GetValuePin();
}

//———————— Node.Branch																						        ————

UEdGraphPin* FHyperNodeCompilerHandler::BranchConditionPin(UK2Node_IfThenElse* BranchNode)
{
	// Ensure input arguments are valid
	if (!::IsValid(BranchNode))
		return nullptr;

	// Get and return the Branch node's condition pin
	return BranchNode->GetConditionPin();
}

UEdGraphPin* FHyperNodeCompilerHandler::BranchTruePin(UK2Node_IfThenElse* BranchNode)
{
	// Ensure input arguments are valid
	if (!::IsValid(BranchNode))
		return nullptr;

	// Get and return the Branch node's True pin
	return BranchNode->GetThenPin();
}

UEdGraphPin* FHyperNodeCompilerHandler::BranchFalsePin(UK2Node_IfThenElse* BranchNode)
{
	// Ensure input arguments are valid
	if (!::IsValid(BranchNode))
		return nullptr;

	// Get and return the Branch node's False pin
	return BranchNode->GetElsePin();
}

//———————— Node.Sequence																					        ————

UEdGraphPin* FHyperNodeCompilerHandler::SequenceOutPin(UK2Node_ExecutionSequence* SequenceNode, const int32 Index)
{
	// Ensure input arguments are valid
	if (!::IsValid(SequenceNode))
		return nullptr;

	// Get the node's current maximum output index
	const int32 CurrentMaxIndex = SequenceNode->Pins.Num() - 2;

	// If the requested index exceeds the current maximum, expand the node
	if (Index > CurrentMaxIndex)
	{
		// Compute how many pins must be added
		const int32 PinsToAdd = Index - CurrentMaxIndex;

		// Add the required pins in a loop
		for (int32 i = 0; i < PinsToAdd; ++i)
			SequenceNode->AddInputPin();
	}

	// Return the output pin at the requested index
	return SequenceNode->GetThenPinGivenIndex(Index);
}

//———————— Node.Switch																						        ————

UEdGraphPin* FHyperNodeCompilerHandler::SwitchEnumSelectionPin(UK2Node_SwitchEnum* SwitchNode) const
{
	// Ensure input arguments are valid
	if (!::IsValid(SwitchNode))
		return nullptr;

	// Get and return the Switch node's selection input pin
	return SwitchNode->GetSelectionPin();
}

UEdGraphPin* FHyperNodeCompilerHandler::SwitchEnumOutPin(UK2Node_SwitchEnum* SwitchNode, const FString& EnumValue)
{
	// Ensure input arguments are valid
	if (!::IsValid(SwitchNode))
		return nullptr;

	// Get and return the Switch node's output pin for the given enum value
	return SwitchNode->FindPinChecked(*EnumValue);
}

//———————— Node.Select																						        ————

UEdGraphPin* FHyperNodeCompilerHandler::SelectOptionPin(UK2Node_Select* SelectNode, int32 OptionIndex)
{
	// Ensure input arguments are valid
	if (!::IsValid(SelectNode))
		return nullptr;

	// Get all option pins
	TArray<UEdGraphPin*> OptionPins;
	SelectNode->GetOptionPins(OptionPins);

	// Check that the index is valid and return the matching pin
	return OptionPins.IsValidIndex(OptionIndex) ? OptionPins[OptionIndex] : nullptr;
}

UEdGraphPin* FHyperNodeCompilerHandler::SelectResultPin(UK2Node_Select* SelectNode)
{
	// Ensure input arguments are valid
	if (!::IsValid(SelectNode))
		return nullptr;

	// Get and return the Select node's result pin
	return SelectNode->GetReturnValuePin();
}

//———————— Node.Map																							        ————

UEdGraphPin* FHyperNodeCompilerHandler::MakeMapKeyPin(UK2Node_MakeMap* MakeMapNode, int32 Index)
{
	// Ensure input arguments are valid
	if (!::IsValid(MakeMapNode))
		return nullptr;

	// Get all key and value pins
	TArray<UEdGraphPin*> KeyPins;
	TArray<UEdGraphPin*> ValuePins;
	MakeMapNode->GetKeyAndValuePins(KeyPins, ValuePins);

	// Check whether the index is valid
	if (!KeyPins.IsValidIndex(Index))
		return nullptr;

	return KeyPins[Index];
}

UEdGraphPin* FHyperNodeCompilerHandler::MakeMapValuePin(UK2Node_MakeMap* MakeMapNode, int32 Index)
{
	// Ensure input arguments are valid
	if (!::IsValid(MakeMapNode))
		return nullptr;

	// Get all key and value pins
	TArray<UEdGraphPin*> KeyPins;
	TArray<UEdGraphPin*> ValuePins;
	MakeMapNode->GetKeyAndValuePins(KeyPins, ValuePins);

	// Check whether the index is valid
	if (!ValuePins.IsValidIndex(Index))
		return nullptr;

	return ValuePins[Index];
}

UEdGraphPin* FHyperNodeCompilerHandler::MakeMapResultPin(UK2Node_MakeMap* MakeMapNode)
{
	// Ensure input arguments are valid
	if (!::IsValid(MakeMapNode))
		return nullptr;

	// Get and return the Map output pin
	return MakeMapNode->GetOutputPin();
}

//———————— Node.Array																						        ————

UEdGraphPin* FHyperNodeCompilerHandler::MakeArrayElementPin(UK2Node_MakeArray* MakeArrayNode, int32 Index)
{
	// Ensure input arguments are valid
	if (!::IsValid(MakeArrayNode))
		return nullptr;

	// Get all input pins (for arrays every input is a KeyPin; ValuePins stays empty)
	TArray<UEdGraphPin*> KeyPins;
	TArray<UEdGraphPin*> ValuePins;
	MakeArrayNode->GetKeyAndValuePins(KeyPins, ValuePins);

	// Check whether the index is valid
	if (!KeyPins.IsValidIndex(Index))
		return nullptr;

	return KeyPins[Index];
}

UEdGraphPin* FHyperNodeCompilerHandler::MakeArrayReturnPin(UK2Node_MakeArray* MakeArrayNode)
{
	// Ensure input arguments are valid
	if (!::IsValid(MakeArrayNode))
		return nullptr;

	// Get and return the Array output pin
	return MakeArrayNode->GetOutputPin();
}

//———————— Node.CallFunction																				        ————

UEdGraphPin* FHyperNodeCompilerHandler::FunctionTargetPin(UK2Node_CallFunction* FunctionNode)
{
	// Ensure input arguments are valid
	if (!::IsValid(FunctionNode))
		return nullptr;

	// Get and return the function node's Target pin (named "Self")
	return NodePin(FunctionNode, TEXT("Self"));
}

UEdGraphPin* FHyperNodeCompilerHandler::FunctionInputPin(UK2Node_CallFunction* FunctionNode, const FString& PinName)
{
	// Ensure input arguments are valid
	if (!::IsValid(FunctionNode))
		return nullptr;

	// If PinName is empty, get the first non-exec input pin
	if (PinName.IsEmpty())
	{
		for (UEdGraphPin* Pin : FunctionNode->Pins)
		{
			if (Pin->Direction == EGPD_Input &&Pin->PinType.PinCategory != UEdGraphSchema_K2::PC_Exec)
				return Pin;
		}
		return nullptr;
	}

	// Get and return the function node's specified input pin
	return NodePin(FunctionNode, PinName);
}

UEdGraphPin* FHyperNodeCompilerHandler::FunctionReturnPin(UK2Node_CallFunction* FunctionNode, const FString& PinName)
{
	// Ensure input arguments are valid
	if (!::IsValid(FunctionNode))
		return nullptr;

	// If PinName is empty, get the return-value pin
	if (PinName.IsEmpty())
		return FunctionNode->GetReturnValuePin();

	// Get and return the function node's specified pin
	return NodePin(FunctionNode, PinName);
}

//================ Link.Helpers																					========

void FHyperNodeCompilerHandler::HandleOriginalToIntermediate(UEdGraphPin* OriginalPin, UEdGraphPin* IntermediatePin)
{
	// Sync the types (important for dynamic-type pins)
	SyncPinTypeIfNeeded(OriginalPin, IntermediatePin);

	EPinUsageState* State = OriginalPinUsageState.Find(OriginalPin->PinName);
	if (!State)
		return;

	if (*State == EPinUsageState::Unused)
	{
		// First use: move the links
		CompilerContext.MovePinLinksToIntermediate(*OriginalPin, *IntermediatePin);
		*State = EPinUsageState::Moved;
	}
	else
	{
		// Already used: copy the links
		CompilerContext.CopyPinLinksToIntermediate(*OriginalPin, *IntermediatePin);
	}
}

void FHyperNodeCompilerHandler::HandleIntermediateToOriginal(UEdGraphPin* IntermediatePin, UEdGraphPin* OriginalPin)
{
	// The reverse link case: Intermediate → Original (output direction)
	// Sync the types: copy from OriginalPin (concrete type) to IntermediatePin (may be a Wildcard)
	SyncPinTypeIfNeeded(OriginalPin, IntermediatePin);

	EPinUsageState* State = OriginalPinUsageState.Find(OriginalPin->PinName);
	if (!State)
		return;

	if (*State == EPinUsageState::Unused)
	{
		CompilerContext.MovePinLinksToIntermediate(*OriginalPin, *IntermediatePin);
		*State = EPinUsageState::Moved;
	}
	else
	{
		CompilerContext.CopyPinLinksToIntermediate(*OriginalPin, *IntermediatePin);
	}
}

void FHyperNodeCompilerHandler::HandleDirectConnection(UEdGraphPin* SourcePin, UEdGraphPin* TargetPin)
{
	// A direct connection between Intermediate pins
	AutoSyncPinType(SourcePin, TargetPin);

	// Use the Schema for type checking and connection validation
	if (::IsValid(Schema))
	{
		Schema->TryCreateConnection(SourcePin, TargetPin);
	}
	else
	{
		// Fallback: if the Schema is unavailable, use the low-level API
		SourcePin->MakeLinkTo(TargetPin);
	}
}

void FHyperNodeCompilerHandler::SyncPinTypeIfNeeded(UEdGraphPin* SourcePin, UEdGraphPin* TargetPin)
{
	// Check whether the types need syncing
	bool bShouldSync = false;

	// Case 1: the target pin is a Wildcard
	if (TargetPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
	{
		bShouldSync = true;
	}
	// Case 2: the target pin is a Struct but SubCategoryObject differs (dynamic-type pin)
	else if (TargetPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Struct)
	{
		// If the source and target struct types differ, syncing is needed
		if (SourcePin->PinType.PinSubCategoryObject != TargetPin->PinType.PinSubCategoryObject)
		{
			bShouldSync = true;
		}
		// If the reference flags differ, syncing is also needed
		else if (SourcePin->PinType.bIsReference != TargetPin->PinType.bIsReference)
		{
			bShouldSync = true;
		}
	}
	// Case 3: container types (Map/Array/Set) - the element and value types must be checked too
	else if (TargetPin->PinType.ContainerType != EPinContainerType::None)
	{
		// Check whether the container types match
		if (TargetPin->PinType.ContainerType != SourcePin->PinType.ContainerType)
		{
			bShouldSync = true;
		}
		// For Map types the Value type (stored in PinValueType) needs an extra check
		else if (TargetPin->PinType.ContainerType == EPinContainerType::Map)
		{
			// Check whether the Map's Value type is a Wildcard
			if (TargetPin->PinType.PinValueType.TerminalCategory == UEdGraphSchema_K2::PC_Wildcard)
			{
				bShouldSync = true;
			}
			// Check whether the Value types mismatch
			else if (TargetPin->PinType.PinValueType.TerminalCategory != SourcePin->PinType.PinValueType.TerminalCategory ||
					 TargetPin->PinType.PinValueType.TerminalSubCategory != SourcePin->PinType.PinValueType.TerminalSubCategory ||
					 TargetPin->PinType.PinValueType.TerminalSubCategoryObject != SourcePin->PinType.PinValueType.TerminalSubCategoryObject)
			{
				bShouldSync = true;
			}
		}
	}

	if (bShouldSync)
	{
		TargetPin->PinType = SourcePin->PinType;
	}
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————



#endif