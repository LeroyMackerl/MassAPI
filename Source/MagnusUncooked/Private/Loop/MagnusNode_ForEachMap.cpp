// Copyright 2026 Ember. All Rights Reserved.

#if WITH_EDITOR

#include "Loop/MagnusNode_ForEachMap.h"

// Engine
#include "BlueprintActionDatabaseRegistrar.h"
#include "BlueprintNodeSpawner.h"
#include "EdGraphSchema_K2.h"
#include "KismetCompiler.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/BlueprintMapLibrary.h"
#include "SPinTypeSelector.h"

// Node classes required by the compiler
#include "K2Node_AssignmentStatement.h"
#include "K2Node_CallFunction.h"
#include "K2Node_ExecutionSequence.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_TemporaryVariable.h"
#include "FuncLib/MagnusFuncLib_Map.h"

#define LOCTEXT_NAMESPACE "MagnusNode_ForEachMap"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Node.Configuration																		========

//———————— Node.Appearance																						————

FText UMagnusNode_ForEachMap::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	if (NodeTitleText.ToString() == TEXT("Default"))
	{
		FText Title;

		// If iterating in reverse, prepend "Reverse"
		if (Reverse)
		{
			Title = LOCTEXT("ReverseNodeTitle", "Reverse For Each Map");
		}
		else
		{
			Title = LOCTEXT("NodeTitle", "For Each Map");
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

FText UMagnusNode_ForEachMap::GetTooltipText() const
{
	return LOCTEXT("Tooltip", "Loops through each key value pair in the map.");
}

FText UMagnusNode_ForEachMap::GetMenuCategory() const
{
	return LOCTEXT("MenuCategory", "Utilities|Magnus");
}

FSlateIcon UMagnusNode_ForEachMap::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = FLinearColor(0.9f,0.3f,0.15f);
	static FSlateIcon Icon("EditorStyle", "GraphEditor.Macro.ForEach_16x");
	return Icon;
}

FLinearColor UMagnusNode_ForEachMap::GetNodeTitleColor() const
{
	return FLinearColor(0.9f,0.3f,0.15f);
}

//================ Node.Properties																			========

void UMagnusNode_ForEachMap::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	ReconstructNode();
	GetGraph()->NotifyGraphChanged();

	Super::PostEditChangeProperty(PropertyChangedEvent);
}

//================ Pin.Management																			========

//———————— Pin.Registry																							————

const FName UMagnusNode_ForEachMap::LoopBodyPinName(TEXT("Loop Body"));
UEdGraphPin* UMagnusNode_ForEachMap::GetLoopBodyPin() const
{
	return FindPin(LoopBodyPinName);
}

const FName UMagnusNode_ForEachMap::BreakPinName(TEXT("Break"));
UEdGraphPin* UMagnusNode_ForEachMap::GetBreakPin() const
{
	return FindPin(BreakPinName);
}

const FName UMagnusNode_ForEachMap::MapPinName(TEXT("Map"));
UEdGraphPin* UMagnusNode_ForEachMap::GetMapPin() const
{
	return FindPin(MapPinName);
}

const FName UMagnusNode_ForEachMap::KeyPinName(TEXT("Key"));
UEdGraphPin* UMagnusNode_ForEachMap::GetKeyPin() const
{
	return FindPin(KeyPinName);
}

const FName UMagnusNode_ForEachMap::ValuePinName(TEXT("Value"));
UEdGraphPin* UMagnusNode_ForEachMap::GetValuePin() const
{
	return FindPin(ValuePinName);
}

const FName UMagnusNode_ForEachMap::IndexPinName(TEXT("Index"));
UEdGraphPin* UMagnusNode_ForEachMap::GetIndexPin() const
{
	return FindPin(IndexPinName);
}

UEdGraphPin* UMagnusNode_ForEachMap::GetCompletedPin() const
{
	return FindPinChecked(UEdGraphSchema_K2::PN_Then, EGPD_Output);
}

//———————— Pin.Construction																						————

void UMagnusNode_ForEachMap::AllocateDefaultPins()
{
	Super::AllocateDefaultPins();

	// Execute
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Execute);

	// Map
	UEdGraphNode::FCreatePinParams PinParams;
	PinParams.ContainerType = EPinContainerType::Map;
	PinParams.ValueTerminalType.TerminalCategory = UEdGraphSchema_K2::PC_Wildcard;
	PinParams.ValueTerminalType.TerminalSubCategory = NAME_None;
	PinParams.ValueTerminalType.TerminalSubCategoryObject = nullptr;
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, MapPinName, PinParams);

	// Loop body
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, LoopBodyPinName);

	UEdGraphPin* BreakPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, BreakPinName);
	BreakPin->PinFriendlyName = FText::FromName(BreakPinName);
	BreakPin->bHidden = !CouldBreak;

	// Pin creation order depends on the iteration direction
	if (Reverse)
	{
		// Reverse iteration: show the index first, then the value
		CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Int, IndexPinName);
		CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Wildcard, KeyPinName);
		CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Wildcard, ValuePinName);
	}
	else
	{
		// Forward iteration: show the value first, then the index
		CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Wildcard, KeyPinName);
		CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Wildcard, ValuePinName);
		CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Int, IndexPinName);
	}

	// Completed
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Then)->PinFriendlyName = FText::FromName(UEdGraphSchema_K2::PN_Completed);

	RefreshPinType();
}

//———————— Pin.Notify																							————

void UMagnusNode_ForEachMap::PostReconstructNode()
{
	Super::PostReconstructNode();

	RefreshBreakPin();
	RefreshPinType();
}

void UMagnusNode_ForEachMap::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::NotifyPinConnectionListChanged(Pin);

	if (Pin == GetMapPin() || Pin == GetKeyPin() || Pin == GetValuePin())
	{
		RefreshPinType();
	}
}

//———————— Pin.Refresh																							————

void UMagnusNode_ForEachMap::RefreshBreakPin() const
{
	UEdGraphPin* BreakPin = GetBreakPin();
	if (!CouldBreak && BreakPin && BreakPin->LinkedTo.Num() > 0)
	{
		BreakPin->BreakAllPinLinks(true);
	}
}

void UMagnusNode_ForEachMap::RefreshPinType() const
{
	bool bNotifyGraphChanged = false;
	UEdGraphPin* MapPin = GetMapPin();
	UEdGraphPin* KeyPin = GetKeyPin();
	UEdGraphPin* ValuePin = GetValuePin();

	// Case 1: the Map pin is unconnected
	if (MapPin->LinkedTo.Num() == 0)
	{
		// Initialize the Map pin as Wildcard
		MapPin->PinType.ContainerType = EPinContainerType::Map;
		MapPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
		MapPin->PinType.PinSubCategory = NAME_None;
		MapPin->PinType.PinSubCategoryObject = nullptr;
		MapPin->PinType.PinValueType.TerminalCategory = UEdGraphSchema_K2::PC_Wildcard;
		MapPin->PinType.PinValueType.TerminalSubCategory = NAME_None;
		MapPin->PinType.PinValueType.TerminalSubCategoryObject = nullptr;

		// Handle the Key pin
		if (KeyPin->LinkedTo.Num() > 0)
		{
			const UEdGraphPin* ConnectedKeyPin = KeyPin->LinkedTo[0];
			MapPin->PinType.PinCategory = ConnectedKeyPin->PinType.PinCategory;
			MapPin->PinType.PinSubCategory = ConnectedKeyPin->PinType.PinSubCategory;
			MapPin->PinType.PinSubCategoryObject = ConnectedKeyPin->PinType.PinSubCategoryObject;
			KeyPin->PinType = ConnectedKeyPin->PinType;
		}
		else
		{
			// Reset the unconnected Key pin
			KeyPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			KeyPin->PinType.PinSubCategory = NAME_None;
			KeyPin->PinType.PinSubCategoryObject = nullptr;
		}

		// Handle the Value pin
		if (ValuePin->LinkedTo.Num() > 0)
		{
			const UEdGraphPin* ConnectedValuePin = ValuePin->LinkedTo[0];
			MapPin->PinType.PinValueType.TerminalCategory = ConnectedValuePin->PinType.PinCategory;
			MapPin->PinType.PinValueType.TerminalSubCategory = ConnectedValuePin->PinType.PinSubCategory;
			MapPin->PinType.PinValueType.TerminalSubCategoryObject = ConnectedValuePin->PinType.PinSubCategoryObject;
			ValuePin->PinType = ConnectedValuePin->PinType;
		}
		else
		{
			// Reset the unconnected Value pin
			ValuePin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			ValuePin->PinType.PinSubCategory = NAME_None;
			ValuePin->PinType.PinSubCategoryObject = nullptr;
		}

		bNotifyGraphChanged = true;
	}

	// Case 2: the Map pin is connected and its type needs an update
	else if (MapPin->LinkedTo.Num() > 0)
	{
		const UEdGraphPin* ConnectedPin = MapPin->LinkedTo[0];

		if (ConnectedPin->PinType.ContainerType == EPinContainerType::Map)
		{
			bool bShouldUpdate = false;

			// Update the Map pin container type
			if (MapPin->PinType.ContainerType != EPinContainerType::Map)
			{
				MapPin->PinType.ContainerType = EPinContainerType::Map;
				bShouldUpdate = true;
			}

			// Handle the Key type
			if (KeyPin->LinkedTo.Num() > 0 && KeyPin->LinkedTo[0]->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard)
			{
				// Use the connected Key pin type
				const UEdGraphPin* ConnectedKeyPin = KeyPin->LinkedTo[0];
				MapPin->PinType.PinCategory = ConnectedKeyPin->PinType.PinCategory;
				MapPin->PinType.PinSubCategory = ConnectedKeyPin->PinType.PinSubCategory;
				MapPin->PinType.PinSubCategoryObject = ConnectedKeyPin->PinType.PinSubCategoryObject;
				KeyPin->PinType = ConnectedKeyPin->PinType;
				bShouldUpdate = true;
			}
			else if (ConnectedPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard)
			{
				// Use the outer Map Key type (not the whole Map type)
				MapPin->PinType.PinCategory = ConnectedPin->PinType.PinCategory;
				MapPin->PinType.PinSubCategory = ConnectedPin->PinType.PinSubCategory;
				MapPin->PinType.PinSubCategoryObject = ConnectedPin->PinType.PinSubCategoryObject;

				KeyPin->PinType.PinCategory = ConnectedPin->PinType.PinCategory;
				KeyPin->PinType.PinSubCategory = ConnectedPin->PinType.PinSubCategory;
				KeyPin->PinType.PinSubCategoryObject = ConnectedPin->PinType.PinSubCategoryObject;
				bShouldUpdate = true;
			}

			// Handle the Value type
			if (ValuePin->LinkedTo.Num() > 0 && ValuePin->LinkedTo[0]->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard)
			{
				// Use the connected Value pin type
				const UEdGraphPin* ConnectedValuePin = ValuePin->LinkedTo[0];
				MapPin->PinType.PinValueType.TerminalCategory = ConnectedValuePin->PinType.PinCategory;
				MapPin->PinType.PinValueType.TerminalSubCategory = ConnectedValuePin->PinType.PinSubCategory;
				MapPin->PinType.PinValueType.TerminalSubCategoryObject = ConnectedValuePin->PinType.PinSubCategoryObject;
				ValuePin->PinType = ConnectedValuePin->PinType;
				bShouldUpdate = true;
			}
			else if (ConnectedPin->PinType.PinValueType.TerminalCategory != UEdGraphSchema_K2::PC_Wildcard)
			{
				// Use the outer Map Value type
				const FEdGraphPinType ValuePinType = FEdGraphPinType::GetPinTypeForTerminalType(ConnectedPin->PinType.PinValueType);
				MapPin->PinType.PinValueType = ConnectedPin->PinType.PinValueType;
				ValuePin->PinType = ValuePinType;
				bShouldUpdate = true;
			}

			if (bShouldUpdate)
			{
				bNotifyGraphChanged = true;
			}
		}
	}

	if (bNotifyGraphChanged)
	{
		GetGraph()->NotifyGraphChanged();
	}
}

//———————— Pin.Connection																						————

bool UMagnusNode_ForEachMap::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	if (Super::IsConnectionDisallowed(MyPin, OtherPin, OutReason))
	{
		return true;
	}

	// Only check Map pin connections
	if (MyPin == GetMapPin() || (OtherPin->PinType.ContainerType == EPinContainerType::Map && OtherPin->Direction != MyPin->Direction))
	{
		const UEdGraphPin* MapPin = (MyPin == GetMapPin()) ? MyPin : OtherPin;
		const UEdGraphPin* OtherMapPin = (MyPin == GetMapPin()) ? OtherPin : MyPin;

		// Ensure the other pin is also a Map type
		if (OtherMapPin->PinType.ContainerType != EPinContainerType::Map)
		{
			OutReason = LOCTEXT("TargetPinMustBeMap", "Target pin must be a Map type").ToString();
			return true;
		}

		// Check that Key types match (unless Wildcard)
		if (MapPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard &&
			OtherMapPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard &&
			(MapPin->PinType.PinCategory != OtherMapPin->PinType.PinCategory ||
			 MapPin->PinType.PinSubCategory != OtherMapPin->PinType.PinSubCategory ||
			 MapPin->PinType.PinSubCategoryObject != OtherMapPin->PinType.PinSubCategoryObject))
		{
			OutReason = LOCTEXT("MapKeyTypeMismatch", "Map Key type mismatch").ToString();
			return true;
		}

		// Check that Value types match (unless Wildcard)
		if (MapPin->PinType.PinValueType.TerminalCategory != UEdGraphSchema_K2::PC_Wildcard &&
			OtherMapPin->PinType.PinValueType.TerminalCategory != UEdGraphSchema_K2::PC_Wildcard &&
			(MapPin->PinType.PinValueType.TerminalCategory != OtherMapPin->PinType.PinValueType.TerminalCategory ||
			 MapPin->PinType.PinValueType.TerminalSubCategory != OtherMapPin->PinType.PinValueType.TerminalSubCategory ||
			 MapPin->PinType.PinValueType.TerminalSubCategoryObject != OtherMapPin->PinType.PinValueType.TerminalSubCategoryObject))
		{
			OutReason = LOCTEXT("MapValueTypeMismatch", "Map Value type mismatch").ToString();
			return true;
		}
	}

	return false;
}

//================ Blueprint.Integration																		========

//———————— Blueprint.Menu																							————

void UMagnusNode_ForEachMap::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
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

void UMagnusNode_ForEachMap::ExpandNode(FKismetCompilerContext& CompilerContext, UEdGraph* SourceGraph)
{
	Super::ExpandNode(CompilerContext, SourceGraph);

	// Verify the Map pin is connected and its types are valid
	UEdGraphPin* MapPin = GetMapPin();
	if (MapPin->LinkedTo.Num() == 0)
	{
		CompilerContext.MessageLog.Error(TEXT("Please connect the Map pin @@"), this);
		return;
	}

	// Verify the Map Key and Value types are valid
	if (MapPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard ||
		MapPin->PinType.PinValueType.TerminalCategory == UEdGraphSchema_K2::PC_Wildcard)
	{
		CompilerContext.MessageLog.Error(TEXT("Map Key and Value types must be resolved @@"), this);
		return;
	}

	// Cache frequently used class references
	static UClass* MathLibClass = nullptr;
	static UClass* MapLibClass = nullptr;
	static UClass* ExtNodeFuncsClass = nullptr;

	if (!::IsValid(MathLibClass)) MathLibClass = UKismetMathLibrary::StaticClass();
	if (!::IsValid(MapLibClass)) MapLibClass = UBlueprintMapLibrary::StaticClass();
	if (!::IsValid(ExtNodeFuncsClass)) ExtNodeFuncsClass = UMagnusNodesFuncLib_MapHelper::StaticClass();

	const UEdGraphSchema_K2* Schema = CompilerContext.GetSchema();

	// Pre-create all intermediate nodes up front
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
		UK2Node_CallFunction* GetPair;
		// Extra node only needed for reverse iteration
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
	Nodes.GetPair = CompilerContext.SpawnIntermediateNode<UK2Node_CallFunction>(this, SourceGraph);

	// Loop counter
	Nodes.LoopCounterNode->VariableType.PinCategory = UEdGraphSchema_K2::PC_Int;
	Nodes.LoopCounterNode->AllocateDefaultPins();
	UEdGraphPin* LoopCounterPin = Nodes.LoopCounterNode->GetVariablePin();

	// Get the map length
	Nodes.Length->SetFromFunction(UBlueprintMapLibrary::StaticClass()->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UBlueprintMapLibrary, Map_Length)));
	Nodes.Length->AllocateDefaultPins();
	UEdGraphPin* LengthTargetMapPin = Nodes.Length->FindPinChecked(TEXT("TargetMap"), EGPD_Input);
	LengthTargetMapPin->PinType = MapPin->PinType;
	LengthTargetMapPin->PinType.PinValueType = FEdGraphTerminalType(MapPin->PinType.PinValueType);

	bool bResult = true;

	// Configure different loop logic depending on Reverse
	if (Reverse)
	{
		// Initialize the loop counter to the map length minus one (Map_Length)
		Nodes.LengthMinus1 = CompilerContext.SpawnIntermediateNode<UK2Node_CallFunction>(this, SourceGraph);
		Nodes.LengthMinus1->SetFromFunction(MathLibClass->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, Subtract_IntInt)));
		Nodes.LengthMinus1->AllocateDefaultPins();
		bResult &= Schema->TryCreateConnection(Nodes.LengthMinus1->FindPinChecked(TEXT("A")), Nodes.Length->GetReturnValuePin());
		Nodes.LengthMinus1->FindPinChecked(TEXT("B"))->DefaultValue = TEXT("1");

		// Set the initial value
		Nodes.LoopCounterInitialise->AllocateDefaultPins();
		bResult &= Schema->TryCreateConnection(Nodes.LoopCounterInitialise->GetValuePin(), Nodes.LengthMinus1->GetReturnValuePin());

		// Loop condition: test whether the index is greater than or equal to zero
		Nodes.Condition->SetFromFunction(MathLibClass->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, GreaterEqual_IntInt)));
		Nodes.Condition->AllocateDefaultPins();
		Nodes.Condition->FindPinChecked(TEXT("B"))->DefaultValue = TEXT("0");

		// Set up the decrement logic
		Nodes.Increment->SetFromFunction(MathLibClass->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, Subtract_IntInt)));
		Nodes.Increment->AllocateDefaultPins();
		Nodes.Increment->FindPinChecked(TEXT("B"))->DefaultValue = TEXT("1");

		// Break: set the counter to -1
		Nodes.LoopCounterBreak->AllocateDefaultPins();
		Nodes.LoopCounterBreak->GetValuePin()->DefaultValue = TEXT("-1");
	}
	else
	{
		// Normal loop: start from zero
		Nodes.LoopCounterInitialise->AllocateDefaultPins();
		Nodes.LoopCounterInitialise->GetValuePin()->DefaultValue = TEXT("0");

		// Loop condition: test whether the index is less than the map length
		Nodes.Condition->SetFromFunction(MathLibClass->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, Less_IntInt)));
		Nodes.Condition->AllocateDefaultPins();
		bResult &= Schema->TryCreateConnection(Nodes.Condition->FindPinChecked(TEXT("B")), Nodes.Length->GetReturnValuePin());

		// Set up the increment logic
		Nodes.Increment->SetFromFunction(MathLibClass->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UKismetMathLibrary, Add_IntInt)));
		Nodes.Increment->AllocateDefaultPins();
		Nodes.Increment->FindPinChecked(TEXT("B"))->DefaultValue = TEXT("1");

		// Break: set the counter to the map length
		Nodes.LoopCounterBreak->AllocateDefaultPins();
		bResult &= Schema->TryCreateConnection(Nodes.LoopCounterBreak->GetValuePin(), Nodes.Length->GetReturnValuePin());
	}

	UEdGraphPin* LoopCounterInitialiseExecPin = Nodes.LoopCounterInitialise->GetExecPin();

	// Connect the loop counter
	bResult &= Schema->TryCreateConnection(LoopCounterPin, Nodes.LoopCounterInitialise->GetVariablePin());
	if (!bResult) CompilerContext.MessageLog.Error(TEXT("Failed to connect the loop counter init node @@"), this);

	// Branch node
	Nodes.Branch->AllocateDefaultPins();
	bResult &= Schema->TryCreateConnection(Nodes.LoopCounterInitialise->GetThenPin(), Nodes.Branch->GetExecPin());
	UEdGraphPin* BranchElsePin = Nodes.Branch->GetElsePin();

	if (!bResult) CompilerContext.MessageLog.Error(TEXT("Failed to connect the Branch node @@"), this);

	// Condition connection
	bResult &= Schema->TryCreateConnection(Nodes.Condition->GetReturnValuePin(), Nodes.Branch->GetConditionPin());
	bResult &= Schema->TryCreateConnection(Nodes.Condition->FindPinChecked(TEXT("A")), LoopCounterPin);

	if (!bResult) CompilerContext.MessageLog.Error(TEXT("Failed to connect the loop condition node @@"), this);

	// Break connection
	bResult &= Schema->TryCreateConnection(Nodes.LoopCounterBreak->GetVariablePin(), LoopCounterPin);
	UEdGraphPin* LoopCounterBreakExecPin = Nodes.LoopCounterBreak->GetExecPin();

	if (!bResult) CompilerContext.MessageLog.Error(TEXT("Failed to connect the Break node @@"), this);

	// Sequence node
	Nodes.Sequence->AllocateDefaultPins();
	bResult &= Schema->TryCreateConnection(Nodes.Sequence->GetExecPin(), Nodes.Branch->GetThenPin());
	UEdGraphPin* SequenceThen0Pin = Nodes.Sequence->GetThenPinGivenIndex(0);
	UEdGraphPin* SequenceThen1Pin = Nodes.Sequence->GetThenPinGivenIndex(1);

	if (!bResult) CompilerContext.MessageLog.Error(TEXT("Failed to connect the Sequence node @@"), this);

	// Increment/decrement handling
	bResult &= Schema->TryCreateConnection(Nodes.Increment->FindPinChecked(TEXT("A")), LoopCounterPin);

	if (!bResult) CompilerContext.MessageLog.Error(TEXT("Failed to connect the loop counter increment/decrement node @@"), this);

	// Loop counter assignment
	Nodes.LoopCounterAssign->AllocateDefaultPins();
	bResult &= Schema->TryCreateConnection(Nodes.LoopCounterAssign->GetExecPin(), SequenceThen1Pin);
	bResult &= Schema->TryCreateConnection(Nodes.LoopCounterAssign->GetVariablePin(), LoopCounterPin);
	bResult &= Schema->TryCreateConnection(Nodes.LoopCounterAssign->GetValuePin(), Nodes.Increment->GetReturnValuePin());
	bResult &= Schema->TryCreateConnection(Nodes.LoopCounterAssign->GetThenPin(), Nodes.Branch->GetExecPin());

	if (!bResult) CompilerContext.MessageLog.Error(TEXT("Failed to connect the loop counter assignment node @@"), this);

	// Get the map key-value pair
	Nodes.GetPair->SetFromFunction(ExtNodeFuncsClass->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UMagnusNodesFuncLib_MapHelper, MagnusLoop_Map_GetPair)));
	Nodes.GetPair->AllocateDefaultPins();

	// Set the correct GetPair function parameter types
	UEdGraphPin* GetPairMapPin = Nodes.GetPair->FindPinChecked(TEXT("TargetMap"), EGPD_Input);
	GetPairMapPin->PinType.ResetToDefaults();
	GetPairMapPin->PinType.PinCategory = MapPin->PinType.PinCategory;
	GetPairMapPin->PinType.PinSubCategory = MapPin->PinType.PinSubCategory;
	GetPairMapPin->PinType.PinSubCategoryObject = MapPin->PinType.PinSubCategoryObject;
	GetPairMapPin->PinType.ContainerType = MapPin->PinType.ContainerType;
	GetPairMapPin->PinType.PinValueType.TerminalCategory = MapPin->PinType.PinValueType.TerminalCategory;
	GetPairMapPin->PinType.PinValueType.TerminalSubCategory = MapPin->PinType.PinValueType.TerminalSubCategory;
	GetPairMapPin->PinType.PinValueType.TerminalSubCategoryObject = MapPin->PinType.PinValueType.TerminalSubCategoryObject;

	// Also update the Key and Value pin types
	UEdGraphPin* KeyPin = Nodes.GetPair->FindPinChecked(TEXT("Key"));
	KeyPin->PinType.ResetToDefaults();
	KeyPin->PinType.PinCategory = MapPin->PinType.PinCategory;
	KeyPin->PinType.PinSubCategory = MapPin->PinType.PinSubCategory;
	KeyPin->PinType.PinSubCategoryObject = MapPin->PinType.PinSubCategoryObject;

	UEdGraphPin* ValuePin = Nodes.GetPair->FindPinChecked(TEXT("Value"));
	ValuePin->PinType.ResetToDefaults();
	ValuePin->PinType.PinCategory = MapPin->PinType.PinValueType.TerminalCategory;
	ValuePin->PinType.PinSubCategory = MapPin->PinType.PinValueType.TerminalSubCategory;
	ValuePin->PinType.PinSubCategoryObject = MapPin->PinType.PinValueType.TerminalSubCategoryObject;

	// Connect the Index pin to the loop counter
	UEdGraphPin* GetPairIndexPin = Nodes.GetPair->FindPinChecked(TEXT("Index"), EGPD_Input);
	bResult &= Schema->TryCreateConnection(GetPairIndexPin, LoopCounterPin);

	if (!bResult) CompilerContext.MessageLog.Error(TEXT("Failed to connect the GetPair Index pin @@"), this);

	// Connect the GetPair exec pin
	UEdGraphPin* GetPairExecPin = Nodes.GetPair->GetExecPin();
	UEdGraphPin* GetPairThenPin = Nodes.GetPair->GetThenPin();
	bResult &= Schema->TryCreateConnection(GetPairExecPin, SequenceThen0Pin);

	if (!bResult) CompilerContext.MessageLog.Error(TEXT("Failed to connect the GetPair (map key-value) node @@"), this);

	// Batch-connect the pins in one go
	CompilerContext.CopyPinLinksToIntermediate(*MapPin, *LengthTargetMapPin);
	CompilerContext.CopyPinLinksToIntermediate(*MapPin, *GetPairMapPin);

	CompilerContext.MovePinLinksToIntermediate(*GetExecPin(), *LoopCounterInitialiseExecPin);
	CompilerContext.MovePinLinksToIntermediate(*GetLoopBodyPin(), *GetPairThenPin);
	CompilerContext.MovePinLinksToIntermediate(*GetCompletedPin(), *BranchElsePin);
	CompilerContext.MovePinLinksToIntermediate(*GetBreakPin(), *LoopCounterBreakExecPin);
	CompilerContext.MovePinLinksToIntermediate(*GetKeyPin(), *KeyPin);
	CompilerContext.MovePinLinksToIntermediate(*GetValuePin(), *ValuePin);
	CompilerContext.MovePinLinksToIntermediate(*GetIndexPin(), *LoopCounterPin);

	// Nodes that need reconstruction
	TArray<UK2Node_CallFunction*> NodesToReconstruct = { Nodes.Length, Nodes.GetPair };
	if (Reverse) NodesToReconstruct.Add(Nodes.LengthMinus1);
	for (UK2Node_CallFunction* Node : NodesToReconstruct)
	{
		Node->PostReconstructNode();
	}

	BreakAllNodeLinks();
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————


#undef LOCTEXT_NAMESPACE

#endif