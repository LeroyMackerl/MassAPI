// Copyright 2026 Ember. All Rights Reserved.

#if WITH_EDITOR

#include "Loop/MagnusNode_ForEachArray.h"

// Engine
#include "BlueprintActionDatabaseRegistrar.h"
#include "BlueprintNodeSpawner.h"
#include "EdGraphSchema_K2.h"
#include "KismetCompiler.h"
#include "Kismet/KismetArrayLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "SPinTypeSelector.h"

// Node classes required by the compiler
#include "K2Node_AssignmentStatement.h"
#include "K2Node_CallFunction.h"
#include "K2Node_ExecutionSequence.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_TemporaryVariable.h"

#define LOCTEXT_NAMESPACE "MagnusNode_ForEachArray"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Node.Configuration																		========

//———————— Node.Appearance																						————

FText UMagnusNode_ForEachArray::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	if (NodeTitleText.ToString() == TEXT("Default"))
	{
		FText Title;

		// If reverse traversal, add "Reverse" at the front
		if (Reverse)
		{
			Title = LOCTEXT("ReverseNodeTitle", "Reverse For Each Array");
		}
		else
		{
			Title = LOCTEXT("NodeTitle", "For Each Array");
		}

		// If break is supported, append "With Break"
		if (CouldBreak)
		{
			Title = FText::Format(LOCTEXT("NodeTitleWithBreak", "{0} With Break"), Title);
		}

		return Title;
	}
	return NodeTitleText;
}

FText UMagnusNode_ForEachArray::GetTooltipText() const
{
	return LOCTEXT("Tooltip", "Loops through each value in the array.");
}

FText UMagnusNode_ForEachArray::GetMenuCategory() const
{
	return LOCTEXT("MenuCategory", "Utilities|Magnus");
}

FSlateIcon UMagnusNode_ForEachArray::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = FLinearColor(0.95f, 0.65f, 0.15f);
	static FSlateIcon Icon("EditorStyle", "GraphEditor.Macro.ForEach_16x");
	return Icon;
}

FLinearColor UMagnusNode_ForEachArray::GetNodeTitleColor() const
{
	return FLinearColor(0.95f, 0.65f, 0.15f);
}

//================ Node.Properties																			========

void UMagnusNode_ForEachArray::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	ReconstructNode();
	GetGraph()->NotifyGraphChanged();

	Super::PostEditChangeProperty(PropertyChangedEvent);
}

//================ Pin.Management																			========

//———————— Pin.Registry																							————

const FName UMagnusNode_ForEachArray::LoopBodyPinName(TEXT("Loop Body"));
UEdGraphPin* UMagnusNode_ForEachArray::GetLoopBodyPin() const
{
	return FindPin(LoopBodyPinName);
}

const FName UMagnusNode_ForEachArray::BreakPinName(TEXT("Break"));
UEdGraphPin* UMagnusNode_ForEachArray::GetBreakPin() const
{
	return FindPin(BreakPinName);
}

const FName UMagnusNode_ForEachArray::ArrayPinName(TEXT("Array"));
UEdGraphPin* UMagnusNode_ForEachArray::GetArrayPin() const
{
	return FindPin(ArrayPinName);
}

const FName UMagnusNode_ForEachArray::ValuePinName(TEXT("Value"));
UEdGraphPin* UMagnusNode_ForEachArray::GetValuePin() const
{
	return FindPin(ValuePinName);
}

const FName UMagnusNode_ForEachArray::IndexPinName(TEXT("Index"));
UEdGraphPin* UMagnusNode_ForEachArray::GetIndexPin() const
{
	return FindPin(IndexPinName);
}

UEdGraphPin* UMagnusNode_ForEachArray::GetCompletedPin() const
{
	return FindPinChecked(UEdGraphSchema_K2::PN_Then, EGPD_Output);
}

//———————— Pin.Construction																						————

void UMagnusNode_ForEachArray::AllocateDefaultPins()
{
	Super::AllocateDefaultPins();

	// Execute
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Execute);
	// Array
	UEdGraphNode::FCreatePinParams PinParams;
	PinParams.ContainerType = EPinContainerType::Array;
	PinParams.ValueTerminalType.TerminalCategory = UEdGraphSchema_K2::PC_Wildcard;
	PinParams.ValueTerminalType.TerminalSubCategory = NAME_None;
	PinParams.ValueTerminalType.TerminalSubCategoryObject = nullptr;
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, ArrayPinName, PinParams);

	// Break
	UEdGraphPin* BreakPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, BreakPinName);
	BreakPin->PinFriendlyName = FText::FromName(BreakPinName);
	BreakPin->bHidden = !CouldBreak;

	// Loop body
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, LoopBodyPinName);

	// Pin creation order depends on traversal direction
	if (Reverse)
	{
		// Reverse traversal: show Index first, then Value
		CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Int, IndexPinName);
		CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Wildcard, ValuePinName);
	}
	else
	{
		// Forward traversal: show Value first, then Index
		CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Wildcard, ValuePinName);
		CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Int, IndexPinName);
	}

	// Completed
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Then)->PinFriendlyName = FText::FromName(UEdGraphSchema_K2::PN_Completed);

	RefreshPinType();
}

//———————— Pin.Notify																							————

void UMagnusNode_ForEachArray::PostReconstructNode()
{
	Super::PostReconstructNode();

	RefreshBreakPin();
	RefreshPinType();
}

void UMagnusNode_ForEachArray::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::NotifyPinConnectionListChanged(Pin);

	if (Pin == GetArrayPin() || Pin == GetValuePin())
	{
		RefreshPinType();
	}
}

//———————— Pin.Refresh																							————

void UMagnusNode_ForEachArray::RefreshBreakPin() const
{
	UEdGraphPin* BreakPin = GetBreakPin();
	if (!CouldBreak && BreakPin && BreakPin->LinkedTo.Num() > 0)
	{
		BreakPin->BreakAllPinLinks(true);
	}
}

void UMagnusNode_ForEachArray::RefreshPinType() const
{
	bool bNotifyGraphChanged = false;
	UEdGraphPin* ArrayPin = GetArrayPin();
	UEdGraphPin* ValuePin = GetValuePin();

	// When the Array pin is connected, update its type from the connected pin
	if (ArrayPin->LinkedTo.Num() > 0)
	{
		const UEdGraphPin* ConnectedPin = ArrayPin->LinkedTo[0];
		if (ConnectedPin && ConnectedPin->PinType.ContainerType == EPinContainerType::Array)
		{
			// Update Array pin type from the connected pin
			ArrayPin->PinType.PinCategory = ConnectedPin->PinType.PinCategory;
			ArrayPin->PinType.PinSubCategory = ConnectedPin->PinType.PinSubCategory;
			ArrayPin->PinType.PinSubCategoryObject = ConnectedPin->PinType.PinSubCategoryObject;
			ArrayPin->PinType.ContainerType = EPinContainerType::Array;

			// Update the Value pin
			ValuePin->PinType.PinCategory = ConnectedPin->PinType.PinCategory;
			ValuePin->PinType.PinSubCategory = ConnectedPin->PinType.PinSubCategory;
			ValuePin->PinType.PinSubCategoryObject = ConnectedPin->PinType.PinSubCategoryObject;

			return;
		}
	}

	// No connections: reset to Wildcard and break links
	if (ArrayPin->LinkedTo.Num() == 0 && ValuePin->LinkedTo.Num() == 0)
	{
		// Reset the Array pin
		ArrayPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
		ArrayPin->PinType.PinSubCategory = NAME_None;
		ArrayPin->PinType.PinSubCategoryObject = nullptr;
		ArrayPin->PinType.PinValueType.TerminalCategory = UEdGraphSchema_K2::PC_Wildcard;
		ArrayPin->PinType.PinValueType.TerminalSubCategory = NAME_None;
		ArrayPin->PinType.PinValueType.TerminalSubCategoryObject = nullptr;
		ArrayPin->BreakAllPinLinks(true);

		// Reset the Value pin
		ValuePin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
		ValuePin->PinType.PinSubCategory = NAME_None;
		ValuePin->PinType.PinSubCategoryObject = nullptr;
		ValuePin->BreakAllPinLinks(true);

		bNotifyGraphChanged = true;
	}

	// Only the Array pin connected: update both Array and Value pins
	else if (ArrayPin->LinkedTo.Num() > 0 && ValuePin->LinkedTo.Num() == 0)
	{
		if (ArrayPin->LinkedTo[0]->PinType.ContainerType == EPinContainerType::Array)
		{
			// Update Array pin type from the connected pin
			ArrayPin->PinType.PinCategory = ArrayPin->LinkedTo[0]->PinType.PinCategory;
			ArrayPin->PinType.PinSubCategory = ArrayPin->LinkedTo[0]->PinType.PinSubCategory;
			ArrayPin->PinType.PinSubCategoryObject = ArrayPin->LinkedTo[0]->PinType.PinSubCategoryObject;
			ArrayPin->PinType.ContainerType = EPinContainerType::Array;

			// Update the Value pin
			ValuePin->PinType.PinCategory = ArrayPin->LinkedTo[0]->PinType.PinCategory;
			ValuePin->PinType.PinSubCategory = ArrayPin->LinkedTo[0]->PinType.PinSubCategory;
			ValuePin->PinType.PinSubCategoryObject = ArrayPin->LinkedTo[0]->PinType.PinSubCategoryObject;

			bNotifyGraphChanged = true;
		}
	}

	// Only the Value pin connected: update both Array and Value pins
	else if (ArrayPin->LinkedTo.Num() == 0 && ValuePin->LinkedTo.Num() > 0)
	{
		// Update Array pin type from the connected pin
		ArrayPin->PinType.PinCategory = ValuePin->LinkedTo[0]->PinType.PinCategory;
		ArrayPin->PinType.PinSubCategory = ValuePin->LinkedTo[0]->PinType.PinSubCategory;
		ArrayPin->PinType.PinSubCategoryObject = ValuePin->LinkedTo[0]->PinType.PinSubCategoryObject;
		ArrayPin->PinType.ContainerType = EPinContainerType::Array;

		// Update the Value pin
		ValuePin->PinType.PinCategory = ValuePin->LinkedTo[0]->PinType.PinCategory;
		ValuePin->PinType.PinSubCategory = ValuePin->LinkedTo[0]->PinType.PinSubCategory;
		ValuePin->PinType.PinSubCategoryObject = ValuePin->LinkedTo[0]->PinType.PinSubCategoryObject;

		bNotifyGraphChanged = true;
	}

	// Single-pin connection or none: notify graph refresh
	if (bNotifyGraphChanged)
	{
		GetGraph()->NotifyGraphChanged();
	}
}

//———————— Pin.Connection																						————

bool UMagnusNode_ForEachArray::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	return Super::IsConnectionDisallowed(MyPin, OtherPin, OutReason);
}

//================ Blueprint.Integration																		========

//———————— Blueprint.Menu																							————

void UMagnusNode_ForEachArray::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
{
	const UClass* Action = GetClass();

	if (ActionRegistrar.IsOpenForRegistration(Action))
	{
		UBlueprintNodeSpawner* Spawner = UBlueprintNodeSpawner::Create(GetClass());
		check(Spawner != nullptr);

		ActionRegistrar.AddBlueprintAction(Action, Spawner);
	}
}

//———————— Blueprint.Compile																						————

void UMagnusNode_ForEachArray::ExpandNode(FKismetCompilerContext& CompilerContext, UEdGraph* SourceGraph)
{
	Super::ExpandNode(CompilerContext, SourceGraph);

	// Check whether the Array pin is connected
	UEdGraphPin* ArrayPin = GetArrayPin();
	if (ArrayPin->LinkedTo.Num() == 0)
	{
		CompilerContext.MessageLog.Error(TEXT("Please Connect Array Pin @@"), this);
		return;
	}

	// Cache commonly used class references
	static UClass* MathLibClass = nullptr;
	static UClass* ArrayLibClass = nullptr;
	if (!::IsValid(MathLibClass)) MathLibClass = UKismetMathLibrary::StaticClass();
	if (!::IsValid(ArrayLibClass)) ArrayLibClass = UKismetArrayLibrary::StaticClass();

	const UEdGraphSchema_K2* Schema = CompilerContext.GetSchema();

	// Pre-create all intermediate nodes at once
	struct FNodesCollection {
		UK2Node_TemporaryVariable* LoopCounterNode;
		UK2Node_AssignmentStatement* LoopCounterInitialise;
		UK2Node_IfThenElse* Branch;
		UK2Node_CallFunction* Condition;
		UK2Node_CallFunction* Length;
		UK2Node_AssignmentStatement* LoopCounterBreak;
		UK2Node_ExecutionSequence* Sequence;
		UK2Node_CallFunction* Increment;
		UK2Node_AssignmentStatement* LoopCounterAssign;
		UK2Node_CallFunction* GetValue;
		// Extra node possibly needed for reverse traversal
		UK2Node_CallFunction* LengthMinus1;
	} Nodes;

	// Create all intermediate nodes
	Nodes.LoopCounterNode = CompilerContext.SpawnIntermediateNode<UK2Node_TemporaryVariable>(this, SourceGraph);
	Nodes.LoopCounterInitialise = CompilerContext.SpawnIntermediateNode<UK2Node_AssignmentStatement>(this, SourceGraph);
	Nodes.Branch = CompilerContext.SpawnIntermediateNode<UK2Node_IfThenElse>(this, SourceGraph);
	Nodes.Condition = CompilerContext.SpawnIntermediateNode<UK2Node_CallFunction>(this, SourceGraph);
	Nodes.Length = CompilerContext.SpawnIntermediateNode<UK2Node_CallFunction>(this, SourceGraph);
	Nodes.LoopCounterBreak = CompilerContext.SpawnIntermediateNode<UK2Node_AssignmentStatement>(this, SourceGraph);
	Nodes.Sequence = CompilerContext.SpawnIntermediateNode<UK2Node_ExecutionSequence>(this, SourceGraph);
	Nodes.Increment = CompilerContext.SpawnIntermediateNode<UK2Node_CallFunction>(this, SourceGraph);
	Nodes.LoopCounterAssign = CompilerContext.SpawnIntermediateNode<UK2Node_AssignmentStatement>(this, SourceGraph);
	Nodes.GetValue = CompilerContext.SpawnIntermediateNode<UK2Node_CallFunction>(this, SourceGraph);

	// Loop counter
	Nodes.LoopCounterNode->VariableType.PinCategory = UEdGraphSchema_K2::PC_Int;
	Nodes.LoopCounterNode->AllocateDefaultPins();
	UEdGraphPin* LoopCounterPin = Nodes.LoopCounterNode->GetVariablePin();

	// Array length
	Nodes.Length->SetFromFunction(ArrayLibClass->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UKismetArrayLibrary, Array_Length)));
	Nodes.Length->AllocateDefaultPins();
	UEdGraphPin* LengthTargetArrayPin = Nodes.Length->FindPinChecked(TEXT("TargetArray"), EGPD_Input);

	// Set the pin type
	FEdGraphPinType ArrayPinType = ArrayPin->PinType;
	LengthTargetArrayPin->PinType = ArrayPinType;
	LengthTargetArrayPin->PinType.PinValueType = FEdGraphTerminalType(ArrayPinType.PinValueType);

	// Configure different loop logic depending on Reverse
	if (Reverse)
	{
		// Initialize the loop counter to array length - 1
		Nodes.LengthMinus1 = CompilerContext.SpawnIntermediateNode<UK2Node_CallFunction>(this, SourceGraph);
		Nodes.LengthMinus1->SetFromFunction(MathLibClass->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, Subtract_IntInt)));
		Nodes.LengthMinus1->AllocateDefaultPins();
		Nodes.LengthMinus1->FindPinChecked(TEXT("A"))->MakeLinkTo(Nodes.Length->GetReturnValuePin());
		Nodes.LengthMinus1->FindPinChecked(TEXT("B"))->DefaultValue = TEXT("1");

		// Set the initial value
		Nodes.LoopCounterInitialise->AllocateDefaultPins();
		Nodes.LoopCounterInitialise->GetValuePin()->MakeLinkTo(Nodes.LengthMinus1->GetReturnValuePin());

		// Loop condition: check whether index >= 0
		Nodes.Condition->SetFromFunction(MathLibClass->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, GreaterEqual_IntInt)));
		Nodes.Condition->AllocateDefaultPins();
		Nodes.Condition->FindPinChecked(TEXT("B"))->DefaultValue = TEXT("0");

		// Set up the decrement logic
		Nodes.Increment->SetFromFunction(MathLibClass->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, Subtract_IntInt)));
		Nodes.Increment->AllocateDefaultPins();
		Nodes.Increment->FindPinChecked(TEXT("B"))->DefaultValue = TEXT("1");

		// Break: set to -1
		Nodes.LoopCounterBreak->AllocateDefaultPins();
		Nodes.LoopCounterBreak->GetValuePin()->DefaultValue = TEXT("-1");
	}
	else
	{
		// Normal loop: start from 0
		Nodes.LoopCounterInitialise->AllocateDefaultPins();
		Nodes.LoopCounterInitialise->GetValuePin()->DefaultValue = TEXT("0");

		// Loop condition: check whether index < array length
		Nodes.Condition->SetFromFunction(MathLibClass->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, Less_IntInt)));
		Nodes.Condition->AllocateDefaultPins();

		// Set up the increment logic
		Nodes.Increment->SetFromFunction(MathLibClass->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, Add_IntInt)));
		Nodes.Increment->AllocateDefaultPins();
		Nodes.Increment->FindPinChecked(TEXT("B"))->DefaultValue = TEXT("1");

		// Break: set to array length
		Nodes.LoopCounterBreak->AllocateDefaultPins();
		Nodes.LoopCounterBreak->GetValuePin()->MakeLinkTo(Nodes.Length->GetReturnValuePin());
	}

	UEdGraphPin* LoopCounterInitialiseExecPin = Nodes.LoopCounterInitialise->GetExecPin();

	// Branch node
	Nodes.Branch->AllocateDefaultPins();
	UEdGraphPin* BranchElsePin = Nodes.Branch->GetElsePin();

	UEdGraphPin* LoopConditionBPin = Reverse ?
		Nodes.Condition->FindPinChecked(TEXT("B")) :
		Nodes.Condition->FindPinChecked(TEXT("B"));

	if (!Reverse)
	{
		LoopConditionBPin->MakeLinkTo(Nodes.Length->GetReturnValuePin());
	}

	UEdGraphPin* LoopCounterBreakExecPin = Nodes.LoopCounterBreak->GetExecPin();

	// Sequence node
	Nodes.Sequence->AllocateDefaultPins();
	UEdGraphPin* SequenceThen0Pin = Nodes.Sequence->GetThenPinGivenIndex(0);
	UEdGraphPin* SequenceThen1Pin = Nodes.Sequence->GetThenPinGivenIndex(1);

	// Loop counter assignment
	Nodes.LoopCounterAssign->AllocateDefaultPins();

	// Get the value
	Nodes.GetValue->SetFromFunction(ArrayLibClass->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UKismetArrayLibrary, Array_Get)));
	Nodes.GetValue->AllocateDefaultPins();
	UEdGraphPin* GetValueTargetArrayPin = Nodes.GetValue->FindPinChecked(TEXT("TargetArray"), EGPD_Input);
	GetValueTargetArrayPin->PinType = ArrayPinType;
	GetValueTargetArrayPin->PinType.PinValueType = FEdGraphTerminalType(ArrayPinType.PinValueType);
	UEdGraphPin* ValuePin = Nodes.GetValue->FindPinChecked(TEXT("Item"));
	ValuePin->PinType = GetValuePin()->PinType;

	// Collect all pin pairs that need connecting
	struct FPinPair { UEdGraphPin* Source; UEdGraphPin* Target; };
	TArray<FPinPair> PinsToConnect;

	// Add the basic connections
	PinsToConnect.Add({ LoopCounterPin, Nodes.LoopCounterInitialise->GetVariablePin() });
	PinsToConnect.Add({ Nodes.LoopCounterInitialise->GetThenPin(), Nodes.Branch->GetExecPin() });
	PinsToConnect.Add({ Nodes.Condition->GetReturnValuePin(), Nodes.Branch->GetConditionPin() });
	PinsToConnect.Add({ Nodes.Condition->FindPinChecked(TEXT("A")), LoopCounterPin });
	PinsToConnect.Add({ Nodes.LoopCounterBreak->GetVariablePin(), LoopCounterPin });
	PinsToConnect.Add({ Nodes.Sequence->GetExecPin(), Nodes.Branch->GetThenPin() });
	PinsToConnect.Add({ Nodes.Increment->FindPinChecked(TEXT("A")), LoopCounterPin });
	PinsToConnect.Add({ Nodes.LoopCounterAssign->GetExecPin(), SequenceThen1Pin });
	PinsToConnect.Add({ Nodes.LoopCounterAssign->GetVariablePin(), LoopCounterPin });
	PinsToConnect.Add({ Nodes.LoopCounterAssign->GetValuePin(), Nodes.Increment->GetReturnValuePin() });
	PinsToConnect.Add({ Nodes.LoopCounterAssign->GetThenPin(), Nodes.Branch->GetExecPin() });
	PinsToConnect.Add({ Nodes.GetValue->FindPinChecked(TEXT("Index")), LoopCounterPin });

	// Process connections in batch
	bool bResult = true;
	TArray<FString> ErrorMessages;

	for (const FPinPair& Pair : PinsToConnect)
	{
		if (!Schema->TryCreateConnection(Pair.Source, Pair.Target))
		{
			bResult = false;
			ErrorMessages.Add(TEXT("Cannot Create Pin Connection"));
		}
	}

	// Copy pin links
	CompilerContext.CopyPinLinksToIntermediate(*ArrayPin, *LengthTargetArrayPin);
	CompilerContext.CopyPinLinksToIntermediate(*ArrayPin, *GetValueTargetArrayPin);

	// Move pin links
	CompilerContext.MovePinLinksToIntermediate(*GetExecPin(), *LoopCounterInitialiseExecPin);
	CompilerContext.MovePinLinksToIntermediate(*GetLoopBodyPin(), *SequenceThen0Pin);
	CompilerContext.MovePinLinksToIntermediate(*GetCompletedPin(), *BranchElsePin);
	CompilerContext.MovePinLinksToIntermediate(*GetBreakPin(), *LoopCounterBreakExecPin);
	CompilerContext.MovePinLinksToIntermediate(*GetValuePin(), *ValuePin);
	CompilerContext.MovePinLinksToIntermediate(*GetIndexPin(), *LoopCounterPin);

	// Reconstruct needed nodes at once
	TArray<UK2Node_CallFunction*> NodesToReconstruct = { Nodes.Length, Nodes.GetValue };
	if (Reverse) NodesToReconstruct.Add(Nodes.LengthMinus1);
	for (UK2Node_CallFunction* Node : NodesToReconstruct)
	{
		Node->PostReconstructNode();
	}

	// Check and report errors at once
	if (!bResult)
	{
		for (const FString& Error : ErrorMessages)
		{
			CompilerContext.MessageLog.Error(*Error, this);
		}
	}

	BreakAllNodeLinks();
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————


#undef LOCTEXT_NAMESPACE

#endif