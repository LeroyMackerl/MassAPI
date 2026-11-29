/*
* MassAPI
* Created: 2026
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#include "OperationFragment/K2Node_ForEachEntityHandle.h"
#include "MassAPIFuncLib.h"
#include "MassAPIStructs.h"
#include "EdGraphSchema_K2.h"
#include "BlueprintNodeSpawner.h"
#include "BlueprintActionDatabaseRegistrar.h"
#include "KismetCompiler.h"
#include "NodeCompiler/Magnus_HyperNodeCompilerHandler.h"

#include "MassAPIWorldContextPin.h"

#define LOCTEXT_NAMESPACE "K2Node_ForEachEntityHandle"

//================ Node.Configuration ========

FText UK2Node_ForEachEntityHandle::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return LOCTEXT("NodeTitle", "ForEachEntityHandle");
}

FText UK2Node_ForEachEntityHandle::GetMenuCategory() const
{
	return LOCTEXT("MenuCategory_Query", "MassAPI|Query");
}

FText UK2Node_ForEachEntityHandle::GetTooltipText() const
{
	return LOCTEXT("Tooltip", "Cursor-based iteration over a TArray<FEntityHandle>.\nFaster than the engine ForEachLoop — still, prototyping only.\nLoopBody fires per element (Element=FEntityHandle, Index=int32).\nCompleted fires when done or array is empty. Supports nesting.");
}

FSlateIcon UK2Node_ForEachEntityHandle::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = FLinearColor(0.9f, 0.5f, 0.2f);
	static FSlateIcon Icon("EditorStyle", "GraphEditor.Macro.Loop_16x");
	return Icon;
}

FLinearColor UK2Node_ForEachEntityHandle::GetNodeTitleColor() const
{
	return FLinearColor(0.9f, 0.5f, 0.2f);
}

//================ Pin.Management ========

void UK2Node_ForEachEntityHandle::AllocateDefaultPins()
{
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Execute);

	// Array input pin: TArray<FEntityHandle>
	UEdGraphPin* ArrayPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Struct, FEntityHandle::StaticStruct(), ArrayPinName());
	ArrayPin->PinType.ContainerType = EPinContainerType::Array;

	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, LoopBodyPinName());

	UEdGraphPin* ElementPin = CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Struct, FEntityHandle::StaticStruct(), ElementPinName());

	UEdGraphPin* IndexPin = CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Int, IndexPinName());

	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, CompletedPinName());

	// Optional WorldContext pass-through pin
	if (bShowWorldContext)
	{
		MassAPIWorldContext::CreateOn(this);
	}

	Super::AllocateDefaultPins();
}

//================ Blueprint.Integration ========

void UK2Node_ForEachEntityHandle::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
{
	UClass* ActionKey = GetClass();
	if (ActionRegistrar.IsOpenForRegistration(ActionKey))
	{
		UBlueprintNodeSpawner* NodeSpawner = UBlueprintNodeSpawner::Create(GetClass());
		check(NodeSpawner != nullptr);
		ActionRegistrar.AddBlueprintAction(ActionKey, NodeSpawner);
	}
}

//================ Compiler.Handler ========


//———————— Pin.ValueChange																					————

void UK2Node_ForEachEntityHandle::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (PropertyChangedEvent.Property && PropertyChangedEvent.Property->GetFName() == GET_MEMBER_NAME_CHECKED(UK2Node_ForEachEntityHandle, bShowWorldContext))
	{
		// Surgical pin add/remove — mirrors the bDeferred pattern proven in this plugin
		MassAPIWorldContext::SyncPinOn(this, bShowWorldContext);
		if (UEdGraph* Graph = GetGraph())
		{
			Graph->NotifyNodeChanged(this);
		}
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}

HNCH_StartExpandNode(UK2Node_ForEachEntityHandle)

virtual void Compile() override
{
	// Cursor-based exec feedback loop — Begin copies array, Advance steps one element per call

	// 1. Cache array copy + reset index, return cursor ID
	UK2Node_CallFunction* CursorSetup = HNCH_SpawnFunctionNode(UMassAPIFuncLib, BeginEntityHandleArrayForEach);
	MASSAPI_LINK_WC(CursorSetup);
	Link(ProxyExecPin(), ExecPin(CursorSetup));
	Link(ProxyPin(UK2Node_ForEachEntityHandle::ArrayPinName()), FunctionInputPin(CursorSetup, TEXT("Array")));

	// 2. Step cursor → returns bool + fills Element/Index when true
	UK2Node_CallFunction* CursorStep = HNCH_SpawnFunctionNode(UMassAPIFuncLib, AdvanceEntityHandleArrayForEach);
	MASSAPI_LINK_WC(CursorStep);
	Link(ThenPin(CursorSetup), ExecPin(CursorStep));
	Link(FunctionReturnPin(CursorSetup), FunctionInputPin(CursorStep, TEXT("IterId")));

	// 3. Output data: Element + Index → proxy pins
	Link(NodePin(CursorStep, TEXT("OutElement")), ProxyPin(UK2Node_ForEachEntityHandle::ElementPinName()));
	Link(NodePin(CursorStep, TEXT("OutIndex")), ProxyPin(UK2Node_ForEachEntityHandle::IndexPinName()));

	// 4. Gate: has more entities?
	UK2Node_IfThenElse* MoreCheck = SpawnBranchNode();
	Link(ThenPin(CursorStep), ExecPin(MoreCheck));
	Link(FunctionReturnPin(CursorStep), BranchConditionPin(MoreCheck));

	// 5. Loop body dispatch + feedback edge
	UK2Node_ExecutionSequence* BodyThenLoopback = SpawnSequenceNode(2);
	Link(BranchTruePin(MoreCheck), ExecPin(BodyThenLoopback));

	Link(SequenceOutPin(BodyThenLoopback, 0), ProxyPin(UK2Node_ForEachEntityHandle::LoopBodyPinName()));
	Link(SequenceOutPin(BodyThenLoopback, 1), ExecPin(CursorStep));  // feedback edge

	// 6. No more → Completed
	Link(BranchFalsePin(MoreCheck), ProxyPin(UK2Node_ForEachEntityHandle::CompletedPinName()));
}

HNCH_EndExpandNode(UK2Node_ForEachEntityHandle)

#undef LOCTEXT_NAMESPACE
