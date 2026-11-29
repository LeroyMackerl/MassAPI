/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#include "OperationFragment/K2Node_ForEachMatchingEntities.h"
#include "MassAPIFuncLib.h"
#include "MassAPIStructs.h"
#include "EdGraphSchema_K2.h"
#include "BlueprintNodeSpawner.h"
#include "BlueprintActionDatabaseRegistrar.h"
#include "KismetCompiler.h"
#include "NodeCompiler/Magnus_HyperNodeCompilerHandler.h"

#include "MassAPIWorldContextPin.h"

#define LOCTEXT_NAMESPACE "K2Node_ForEachMatchingEntities"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

namespace UK2Node_ForEachMatchingEntitiesHelper
{
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Node.Configuration																			========

//———————— Node.Appearance																							————

FText UK2Node_ForEachMatchingEntities::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return LOCTEXT("NodeTitle", "ForEachMatchingEntities");
}

FText UK2Node_ForEachMatchingEntities::GetMenuCategory() const
{
	return LOCTEXT("MenuCategory_Query", "MassAPI|Query");
}

FText UK2Node_ForEachMatchingEntities::GetTooltipText() const
{
	return LOCTEXT("Tooltip", "Cursor-based iteration over all entities matching an FEntityQuery.\nFaster than the engine ForEachLoop — still, prototyping only.\nLoopBody fires per entity (Element=FEntityHandle, Index=int32).\nCompleted fires when done or query is empty.");
}

FSlateIcon UK2Node_ForEachMatchingEntities::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = FLinearColor(0.9f, 0.5f, 0.2f);
	static FSlateIcon Icon("EditorStyle", "GraphEditor.Macro.Loop_16x");
	return Icon;
}

FLinearColor UK2Node_ForEachMatchingEntities::GetNodeTitleColor() const
{
	return FLinearColor(0.9f, 0.5f, 0.2f);
}

//================ Pin.Management																				========

//———————— Pin.Construction																							————

void UK2Node_ForEachMatchingEntities::AllocateDefaultPins()
{
	// Create the input exec pin
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Execute);

	// Create the Query pin (reference type)
	UEdGraphPin* QueryPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Struct, FEntityQuery::StaticStruct(), QueryPinName());
	QueryPin->PinType.bIsReference = true;

	// Create the output exec pin
	// LoopBody - executed each iteration
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, LoopBodyPinName());

	// Create the output data pin
	// Element - current entity
	UEdGraphPin* ElementPin = CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Struct, FEntityHandle::StaticStruct(), ElementPinName());

	// Index - current index
	UEdGraphPin* IndexPin = CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Int, IndexPinName());

	// Completed - executed after the loop finishes
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, CompletedPinName());

	// Optional WorldContext pass-through pin
	if (bShowWorldContext)
	{
		MassAPIWorldContext::CreateOn(this);
	}

	Super::AllocateDefaultPins();
}

//================ Blueprint.Integration																		========

void UK2Node_ForEachMatchingEntities::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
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


//———————— Pin.ValueChange																					————

void UK2Node_ForEachMatchingEntities::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (PropertyChangedEvent.Property && PropertyChangedEvent.Property->GetFName() == GET_MEMBER_NAME_CHECKED(UK2Node_ForEachMatchingEntities, bShowWorldContext))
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

HNCH_StartExpandNode(UK2Node_ForEachMatchingEntities)

virtual void Compile() override
{
	// Cursor-based exec feedback loop — Begin stores result set, Advance steps one element per call

	// 1. Run query + store entity list, return cursor ID
	UK2Node_CallFunction* CursorSetup = HNCH_SpawnFunctionNode(UMassAPIFuncLib, BeginEntityForEach);
	MASSAPI_LINK_WC(CursorSetup);
	Link(ProxyExecPin(), ExecPin(CursorSetup));
	Link(ProxyPin(UK2Node_ForEachMatchingEntities::QueryPinName()), FunctionInputPin(CursorSetup, TEXT("Query")));

	// 2. Step cursor → returns bool + fills Element/Index when true
	UK2Node_CallFunction* CursorStep = HNCH_SpawnFunctionNode(UMassAPIFuncLib, AdvanceEntityForEach);
	MASSAPI_LINK_WC(CursorStep);
	Link(ThenPin(CursorSetup), ExecPin(CursorStep));
	Link(FunctionReturnPin(CursorSetup), FunctionInputPin(CursorStep, TEXT("IterId")));

	// 3. Output data: Element + Index → proxy pins — valid only when CursorStep returns true
	Link(NodePin(CursorStep, TEXT("OutElement")), ProxyPin(UK2Node_ForEachMatchingEntities::ElementPinName()));
	Link(NodePin(CursorStep, TEXT("OutIndex")), ProxyPin(UK2Node_ForEachMatchingEntities::IndexPinName()));

	// 4. Gate: has more entities?
	UK2Node_IfThenElse* MoreCheck = SpawnBranchNode();
	Link(ThenPin(CursorStep), ExecPin(MoreCheck));
	Link(FunctionReturnPin(CursorStep), BranchConditionPin(MoreCheck));

	// 5. Loop body dispatch + feedback edge
	UK2Node_ExecutionSequence* BodyThenLoopback = SpawnSequenceNode(2);
	Link(BranchTruePin(MoreCheck), ExecPin(BodyThenLoopback));

	Link(SequenceOutPin(BodyThenLoopback, 0), ProxyPin(UK2Node_ForEachMatchingEntities::LoopBodyPinName()));
	Link(SequenceOutPin(BodyThenLoopback, 1), ExecPin(CursorStep));  // feedback edge — re-enters CursorStep

	// 6. No more → Completed
	Link(BranchFalsePin(MoreCheck), ProxyPin(UK2Node_ForEachMatchingEntities::CompletedPinName()));
}

HNCH_EndExpandNode(UK2Node_ForEachMatchingEntities)

#undef LOCTEXT_NAMESPACE

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
