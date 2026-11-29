/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#include "MassAPIUncooked/Public/OperationTag/K2Node_AddMassTag.h"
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
#include "K2Node_CallFunction.h"
#include "K2Node_TemporaryVariable.h"
#include "K2Node_ExecutionSequence.h"
#include "K2Node_IfThenElse.h"
#include "Kismet/KismetArrayLibrary.h"
#include "Kismet/KismetMathLibrary.h"

#define LOCTEXT_NAMESPACE "K2Node_AddMassTag"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

namespace UK2Node_AddMassTagHelper
{
	// Map of DataSource type to title
	static const TMap<EMassFragmentSourceDataType, FText> DataSourceTypeTitles =
	{
		{ EMassFragmentSourceDataType::None,					LOCTEXT("NodeTitle_None", "AddMassTag") },
		{ EMassFragmentSourceDataType::EntityHandle,			LOCTEXT("NodeTitle_Entity", "AddMassTag-Entity") },
		{ EMassFragmentSourceDataType::EntityTemplateData,		LOCTEXT("NodeTitle_Template", "AddMassTag-Template") },
		{ EMassFragmentSourceDataType::EntityHandleArray,		LOCTEXT("NodeTitle_Entities", "AddMassTag-Entities") },
		{ EMassFragmentSourceDataType::EntityTemplateDataArray,	LOCTEXT("NodeTitle_Templates", "AddMassTag-Templates") }
	};

	// 5. Add - Icon Colors
	static const TMap<EMassFragmentSourceDataType, FLinearColor> DataSourceIconColors =
	{
		{ EMassFragmentSourceDataType::None,                    FLinearColor(0.0f, 0.8f, 1.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityHandle,            FLinearColor(0.0f, 0.8f, 1.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityTemplateData,      FLinearColor(0.0f, 0.8f, 1.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityHandleArray,       FLinearColor(0.0f, 0.8f, 1.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityTemplateDataArray, FLinearColor(0.0f, 0.8f, 1.0f, 1.0f) },
	};

	// 5. Add - Title Colors
	static const TMap<EMassFragmentSourceDataType, FLinearColor> DataSourceTitleColors =
	{
		{ EMassFragmentSourceDataType::None,                    FLinearColor(0.0f, 0.0f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityHandle,            FLinearColor(0.0f, 0.8f, 1.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityTemplateData,      FLinearColor(0.0f, 0.8f, 1.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityHandleArray,       FLinearColor(0.0f, 0.8f, 1.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityTemplateDataArray, FLinearColor(0.0f, 0.8f, 1.0f, 1.0f) },
	};
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

namespace K2Node_AddMassTag_Local
{

static void SetDelegatePinType(UEdGraphPin* Pin)
{
	if (!Pin) { return; }

	// Use SetFragment_Entity_Unified from RemoveFragment logic as the reference signature
	// as it contains the definition for FOnMassDeferredFinished.
	UFunction* Function = UMassAPIFuncLib::StaticClass()->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UMassAPIFuncLib, SetFragment_Entity_Unified));

	if (::IsValid(Function))
	{
		// Find the specific property "OnFinished"
		if (FDelegateProperty* DelegateProp = CastField<FDelegateProperty>(Function->FindPropertyByName(TEXT("OnFinished"))))
		{
			Pin->PinType.PinCategory = UEdGraphSchema_K2::PC_Delegate;
			Pin->PinType.PinSubCategoryObject = DelegateProp->SignatureFunction;

			if (DelegateProp->SignatureFunction)
			{
				FMemberReference::FillSimpleMemberReference(static_cast<UFunction*>(DelegateProp->SignatureFunction.Get()), Pin->PinType.PinSubCategoryMemberReference);
			}
		}
	}
}

} // namespace K2Node_AddMassTag_Local

//================ Node.Configuration				========

//———————— Node.Appearance								————

FText UK2Node_AddMassTag::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return UK2Node_AddMassTagHelper::DataSourceTypeTitles.FindRef(CachedDataSourceType);
}

FText UK2Node_AddMassTag::GetMenuCategory() const
{
	return LOCTEXT("MenuCategory_Tag", "MassAPI|Tag");
}

FText UK2Node_AddMassTag::GetTooltipText() const
{
	FText Tooltip = LOCTEXT("Tooltip_Base", "Add a tag to an entity or entity template.");

	if (CachedDataSourceType == EMassFragmentSourceDataType::EntityHandleArray ||
		CachedDataSourceType == EMassFragmentSourceDataType::EntityTemplateDataArray)
	{
		Tooltip = FText::Format(LOCTEXT("Tooltip_ArrayFormat", "{0} (Array mode: processes each element in a loop. For deferred mode, OnFinished fires once per element.)"), Tooltip);
	}

	return Tooltip;
}

FSlateIcon UK2Node_AddMassTag::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = UK2Node_AddMassTagHelper::DataSourceIconColors.FindRef(CachedDataSourceType);

	static FSlateIcon Icon("EditorStyle", "Kismet.AllClasses.FunctionIcon");
	return Icon;
}

FLinearColor UK2Node_AddMassTag::GetNodeTitleColor() const
{
	return UK2Node_AddMassTagHelper::DataSourceTitleColors.FindRef(CachedDataSourceType);
}

//================ Pin.Management						========

//———————— Pin.Construction								————

void UK2Node_AddMassTag::AllocateDefaultPins()
{
	// Create Exec/Then
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Execute);
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Then);

	// Create DataSource
	UEdGraphPin* DataSourcePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, DataSourcePinName());
	DataSourcePin->PinType.bIsReference = true;

	// Create TagType
	UEdGraphPin* TagTypePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Struct, UScriptStruct::StaticClass(), TagTypePinName());
	TagTypePin->PinType.PinSubCategory = UEdGraphSchema_K2::PSC_Self;

	// Create Deferred Pin (default false)
	UEdGraphPin* DeferredPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Boolean, DeferredPinName());
	DeferredPin->DefaultValue = TEXT("false");

	// Optional WorldContext pass-through pin
	if (bShowWorldContext)
	{
		MassAPIWorldContext::CreateOn(this);
	}

	Super::AllocateDefaultPins();

	// Initialize
	UpdateDataSourceType();
}

//———————— Pin.Modification								————

void UK2Node_AddMassTag::ReallocatePinsDuringReconstruction(TArray<UEdGraphPin*>& OldPins)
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
				NewDataSourcePin->PinType.bIsReference = true; // ensure the reference flag is kept
			}
			break;
		}
	}

	// Restore Deferred / Delegate Logic
	// [FIX] Check OLD pins for the deferred value.
	bool bWasDeferred = false;
	for (const UEdGraphPin* OldPin : OldPins)
	{
		if (OldPin && OldPin->PinName == DeferredPinName())
		{
			bWasDeferred = (OldPin->DefaultValue == TEXT("true"));
			break;
		}
	}

	if (bWasDeferred)
	{
		UEdGraphPin* DelegatePin = FindPin(OnFinishedPinName());
		if (!DelegatePin)
		{
			DelegatePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Delegate, OnFinishedPinName());
		}

		K2Node_AddMassTag_Local::SetDelegatePinType(DelegatePin);

		for (UEdGraphPin* OldPin : OldPins)
		{
			if (OldPin && OldPin->PinName == OnFinishedPinName())
			{
				if (OldPin->LinkedTo.Num() > 0)
				{
					for (UEdGraphPin* Linked : OldPin->LinkedTo)
					{
						DelegatePin->MakeLinkTo(Linked);
					}
				}
				break;
			}
		}
	}

	// Update the cached DataSource type
	UpdateDataSourceType();

	// Restore the Tag type
	UScriptStruct* OldTagStruct = GetTagStructFromOldPins(OldPins);
	if (::IsValid(OldTagStruct))
	{
		if (UEdGraphPin* TagTypePin = FindPin(TagTypePinName()))
		{
			TagTypePin->DefaultObject = OldTagStruct;
		}
	}
}

void UK2Node_AddMassTag::PostReconstructNode()
{
	Super::PostReconstructNode();
	UpdateDataSourceType();
	OnTagTypeChanged();
}

//———————— Pin.ValueChange								————

void UK2Node_AddMassTag::PinDefaultValueChanged(UEdGraphPin* Pin)
{
	Super::PinDefaultValueChanged(Pin);
	if (Pin && Pin->PinName == TagTypePinName())
	{
		OnTagTypeChanged();
	}

	// Handle Deferred Checkbox Toggle
	if (Pin && Pin->PinName == DeferredPinName())
	{
		const bool bIsChecked = (Pin->DefaultValue == TEXT("true"));
		UEdGraphPin* DelegatePin = FindPin(OnFinishedPinName());

		bool bChanged = false;

		if (bIsChecked && !DelegatePin)
		{
			// User checked 'bDeferred': Create the pin
			DelegatePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Delegate, OnFinishedPinName());
			K2Node_AddMassTag_Local::SetDelegatePinType(DelegatePin);
			bChanged = true;
		}
		else if (!bIsChecked && DelegatePin)
		{
			// User unchecked 'bDeferred': Destroy the pin
			DelegatePin->BreakAllPinLinks();
			RemovePin(DelegatePin);
			bChanged = true;
		}

		if (bChanged)
		{
			GetGraph()->NotifyNodeChanged(this);
		}
	}
}

//———————— Pin.Connection								————

bool UK2Node_AddMassTag::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	// Restrict the DataSource pin to FEntityHandle or FEntityTemplateData
	if (MyPin && MyPin->PinName == DataSourcePinName())
	{
		// Connecting to Wildcard is not allowed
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
			// Not a struct type — reject the connection
			OutReason = LOCTEXT("DataSourceMustBeHandleOrTemplate", "DataSource must be either FEntityHandle or FEntityTemplateData.").ToString();
			return true;
		}
	}

	// Restrict the TagType pin to valid Tag structs
	if (MyPin && MyPin->PinName == TagTypePinName())
	{
		if (const UScriptStruct* PinStruct = Cast<UScriptStruct>(OtherPin->PinType.PinSubCategoryObject.Get()))
		{
			if (!IsValidTagStruct(PinStruct))
			{
				OutReason = LOCTEXT("TagTypeMustBeValidTag", "The provided struct must be a valid Mass Tag type.").ToString();
				return true;
			}
		}
	}

	return Super::IsConnectionDisallowed(MyPin, OtherPin, OutReason);
}

void UK2Node_AddMassTag::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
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
				// Connected — sync the type
				UEdGraphPin* LinkedPin = DataSourcePin->LinkedTo[0];
				if (LinkedPin && LinkedPin->PinType.PinSubCategoryObject.IsValid())
				{
					DataSourcePin->PinType = LinkedPin->PinType;
					DataSourcePin->PinType.bIsReference = true; // ensure the reference flag is kept
				}
			}
			else
			{
				// Disconnected — restore Wildcard
				DataSourcePin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
				DataSourcePin->PinType.PinSubCategoryObject = nullptr;
				DataSourcePin->PinType.bIsReference = true; // ensure the reference flag is kept
			}

			// Update the cached type
			UpdateDataSourceType();
			GetGraph()->NotifyNodeChanged(this);
		}
	}

	// When the TagType pin connection changes, update the Tag type
	if (Pin && Pin->PinName == TagTypePinName())
	{
		if (Pin->LinkedTo.Num() == 0)
		{
			OnTagTypeChanged();
		}
	}
}

//================ DataSource.Access					========

void UK2Node_AddMassTag::UpdateDataSourceType()
{
	UEdGraphPin* DataSourcePin = FindPin(DataSourcePinName());
	if (!DataSourcePin)
	{
		CachedDataSourceType = EMassFragmentSourceDataType::None;
		return;
	}

	// Extract struct and container types
	UScriptStruct* DataSourceStruct = Cast<UScriptStruct>(DataSourcePin->PinType.PinSubCategoryObject.Get());
	const bool bIsArray = (DataSourcePin->PinType.ContainerType == EPinContainerType::Array);

	// Decision table
	if (DataSourceStruct == FEntityHandle::StaticStruct())
	{
		CachedDataSourceType = bIsArray ?
			EMassFragmentSourceDataType::EntityHandleArray :
			EMassFragmentSourceDataType::EntityHandle;
	}
	else if (DataSourceStruct == FEntityTemplateData::StaticStruct())
	{
		CachedDataSourceType = bIsArray ?
			EMassFragmentSourceDataType::EntityTemplateDataArray :
			EMassFragmentSourceDataType::EntityTemplateData;
	}
	else
	{
		CachedDataSourceType = EMassFragmentSourceDataType::None;
	}

	// Toggle bDeferred visibility based on source type
	// Now support deferred mode for both single and array entity modes
	UEdGraphPin* DeferredPin = FindPin(DeferredPinName());
	if (DeferredPin)
	{
		// Only Entities (single or array) can handle deferred commands
		const bool bShow = (CachedDataSourceType == EMassFragmentSourceDataType::EntityHandle ||
							CachedDataSourceType == EMassFragmentSourceDataType::EntityHandleArray);

		if (DeferredPin->bHidden == bShow)
		{
			DeferredPin->bHidden = !bShow;
			if (!bShow)
			{
				DeferredPin->BreakAllPinLinks();
			}
		}

		// Also handle OnFinished visibility if we are hiding Deferred (e.g. switching to TemplateData mode)
		UEdGraphPin* DelegatePin = FindPin(OnFinishedPinName());
		if (DelegatePin && !bShow)
		{
			DelegatePin->BreakAllPinLinks();
			RemovePin(DelegatePin);
		}
	}
}

//================ Tag.Access							========

void UK2Node_AddMassTag::OnTagTypeChanged()
{
	// AddMassTag needs no special handling — it has no extra pins
	// Notifying the graph of the change is enough
	GetGraph()->NotifyNodeChanged(this);
}

bool UK2Node_AddMassTag::IsValidTagStruct(const UScriptStruct* Struct) const
{
	if (!::IsValid(Struct))
	{
		return false;
	}

	// Check whether it is an FMassTag-derived type
	return Struct->IsChildOf(FMassTag::StaticStruct());
}

UScriptStruct* UK2Node_AddMassTag::GetTagStruct() const
{
	UEdGraphPin* TagTypePin = FindPin(TagTypePinName());
	if (TagTypePin && TagTypePin->DefaultObject != nullptr && TagTypePin->LinkedTo.Num() == 0)
	{
		return Cast<UScriptStruct>(TagTypePin->DefaultObject);
	}
	return nullptr;
}

UScriptStruct* UK2Node_AddMassTag::GetTagStructFromOldPins(const TArray<UEdGraphPin*>& OldPins) const
{
	const UEdGraphPin* TagTypePin = nullptr;
	for (const UEdGraphPin* OldPin : OldPins)
	{
		if (OldPin->PinName == TagTypePinName())
		{
			TagTypePin = OldPin;
			break;
		}
	}

	if (TagTypePin && TagTypePin->DefaultObject != nullptr && TagTypePin->LinkedTo.Num() == 0)
	{
		return Cast<UScriptStruct>(TagTypePin->DefaultObject);
	}
	return nullptr;
}

//================ Editor.PropertyChange				========

void UK2Node_AddMassTag::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = (PropertyChangedEvent.Property != nullptr) ? PropertyChangedEvent.Property->GetFName() : NAME_None;

	// Optional WorldContext pin toggled
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_AddMassTag, bShowWorldContext))
	{
		// Surgical pin add/remove — mirrors the bDeferred pattern proven in this plugin
		MassAPIWorldContext::SyncPinOn(this, bShowWorldContext);
		if (UEdGraph* Graph = GetGraph())
		{
			Graph->NotifyNodeChanged(this);
		}
	}

	// bShowWorldContext needs pin syncing (see the PostEditChangeProperty handling above); other properties need no special handling
}

//================ Blueprint.Integration				========

void UK2Node_AddMassTag::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
{
	UClass* ActionKey = GetClass();
	if (ActionRegistrar.IsOpenForRegistration(ActionKey))
	{
		UBlueprintNodeSpawner* NodeSpawner = UBlueprintNodeSpawner::Create(GetClass());
		check(NodeSpawner != nullptr);
		ActionRegistrar.AddBlueprintAction(ActionKey, NodeSpawner);
	}
}

//================ Compiler.Integration					========

HNCH_StartExpandNode(UK2Node_AddMassTag)

virtual void Compile() override
{
	// Refresh DataSourceType once more before compiling to ensure correctness
	OwnerNode->UpdateDataSourceType();

	if (OwnerNode->CachedDataSourceType == EMassFragmentSourceDataType::None)
	{
		CompilerContext.MessageLog.Error(*LOCTEXT("Compile_DataSourceNotConnected", "DataSource must be connected to either FEntityHandle or FEntityTemplateData. @@").ToString(), OwnerNode);
		return;
	}

	// Check whether TagType is None
	UScriptStruct* TagStruct = OwnerNode->GetTagStruct();
	if (!::IsValid(TagStruct))
	{
		CompilerContext.MessageLog.Error(*LOCTEXT("Compile_TagTypeNotSpecified", "TagType must be specified. Please select a valid Mass Tag type. @@").ToString(), OwnerNode);
		return;
	}

	// Validate array mode
	bool bIsArray = (OwnerNode->CachedDataSourceType == EMassFragmentSourceDataType::EntityHandleArray ||
					 OwnerNode->CachedDataSourceType == EMassFragmentSourceDataType::EntityTemplateDataArray);

	if (bIsArray)
	{
		UEdGraphPin* DataSourcePin = ProxyPin(UK2Node_AddMassTag::DataSourcePinName());
		if (!DataSourcePin || DataSourcePin->LinkedTo.Num() == 0)
		{
			CompilerContext.MessageLog.Error(*LOCTEXT("Compile_ArrayNotConnected", "DataSource array must be connected. @@").ToString(), OwnerNode);
			return;
		}

		if (DataSourcePin->PinType.ContainerType != EPinContainerType::Array)
		{
			CompilerContext.MessageLog.Error(TEXT("Internal error: DataSource type mismatch (expected array). @@"), OwnerNode);
			return;
		}
	}

	// Array mode handling
	if (bIsArray)
	{
		// ARRAY PATH: Generate ForEach loop
		bool bIsEntityMode = (OwnerNode->CachedDataSourceType == EMassFragmentSourceDataType::EntityHandleArray);

		// 1. Create loop counter
		UK2Node_TemporaryVariable* LoopCounterNode = SpawnNode<UK2Node_TemporaryVariable>();
		LoopCounterNode->VariableType.PinCategory = UEdGraphSchema_K2::PC_Int;
		LoopCounterNode->AllocateDefaultPins();
		UEdGraphPin* LoopCounterPin = LoopCounterNode->GetVariablePin();

		// 2. Array Length
		UK2Node_CallFunction* ArrayLengthNode = HNCH_SpawnFunctionNode(UKismetArrayLibrary, Array_Length);
		UEdGraphPin* LengthArrayPin = ArrayLengthNode->FindPinChecked(TEXT("TargetArray"), EGPD_Input);
		LengthArrayPin->PinType = ProxyPin(UK2Node_AddMassTag::DataSourcePinName())->PinType;
		CompilerContext.CopyPinLinksToIntermediate(*ProxyPin(UK2Node_AddMassTag::DataSourcePinName()), *LengthArrayPin);

		// 3. Counter initialization
		UK2Node_AssignmentStatement* CounterInitNode = SpawnNode<UK2Node_AssignmentStatement>();
		CounterInitNode->AllocateDefaultPins();
		Link(LoopCounterPin, CounterInitNode->GetVariablePin());
		CounterInitNode->GetValuePin()->DefaultValue = TEXT("0");

		// 4. Branch node
		UK2Node_IfThenElse* BranchNode = SpawnNode<UK2Node_IfThenElse>();
		BranchNode->AllocateDefaultPins();

		// 5. Loop condition (counter < length)
		UK2Node_CallFunction* ConditionNode = HNCH_SpawnFunctionNode(UKismetMathLibrary, Less_IntInt);
		Link(LoopCounterPin, ConditionNode->FindPinChecked(TEXT("A")));
		Link(ArrayLengthNode->GetReturnValuePin(), ConditionNode->FindPinChecked(TEXT("B")));
		Link(ConditionNode->GetReturnValuePin(), BranchNode->GetConditionPin());

		// 6. Execution sequence
		UK2Node_ExecutionSequence* SequenceNode = SpawnNode<UK2Node_ExecutionSequence>();
		SequenceNode->AllocateDefaultPins();

		// 7. Array Get (extract element)
		UK2Node_CallFunction* ArrayGetNode = HNCH_SpawnFunctionNode(UKismetArrayLibrary, Array_Get);
		UEdGraphPin* GetArrayPin = ArrayGetNode->FindPinChecked(TEXT("TargetArray"), EGPD_Input);
		GetArrayPin->PinType = ProxyPin(UK2Node_AddMassTag::DataSourcePinName())->PinType;
		CompilerContext.CopyPinLinksToIntermediate(*ProxyPin(UK2Node_AddMassTag::DataSourcePinName()), *GetArrayPin);
		Link(LoopCounterPin, ArrayGetNode->FindPinChecked(TEXT("Index")));

		// Set array element output pin type (copy from array but change container to None)
		UEdGraphPin* ArrayItemPin = ArrayGetNode->FindPinChecked(TEXT("Item"));
		ArrayItemPin->PinType = ProxyPin(UK2Node_AddMassTag::DataSourcePinName())->PinType;
		ArrayItemPin->PinType.ContainerType = EPinContainerType::None;

		// 8. Create AddTag function call for each element
		UK2Node_CallFunction* AddFunctionNode;

		if (bIsEntityMode)
		{
			AddFunctionNode = HNCH_SpawnFunctionNode(UMassAPIFuncLib, AddTag_Entity);
			MASSAPI_LINK_WC(AddFunctionNode);
			Link(ArrayItemPin, FunctionInputPin(AddFunctionNode, TEXT("EntityHandle")));
			Link(ProxyPin(UK2Node_AddMassTag::DeferredPinName()), FunctionInputPin(AddFunctionNode, TEXT("bDeferred")));
			if (UEdGraphPin* DelegatePin = ProxyPin(UK2Node_AddMassTag::OnFinishedPinName()))
			{
				Link(DelegatePin, FunctionInputPin(AddFunctionNode, TEXT("OnFinished")));
			}
		}
		else
		{
			AddFunctionNode = HNCH_SpawnFunctionNode(UMassAPIFuncLib, AddTag_Template);
			MASSAPI_LINK_WC(AddFunctionNode);
			Link(ArrayItemPin, FunctionInputPin(AddFunctionNode, TEXT("TemplateData")));
		}

		Link(ProxyPin(UK2Node_AddMassTag::TagTypePinName()), FunctionInputPin(AddFunctionNode, TEXT("TagType")));

		// Connect execution flow
		Link(SequenceNode->GetThenPinGivenIndex(0), ExecPin(AddFunctionNode));
		Link(ThenPin(AddFunctionNode), SequenceNode->GetThenPinGivenIndex(1));

		// 9. Increment counter
		UK2Node_CallFunction* IncrementNode = HNCH_SpawnFunctionNode(UKismetMathLibrary, Add_IntInt);
		Link(LoopCounterPin, IncrementNode->FindPinChecked(TEXT("A")));
		IncrementNode->FindPinChecked(TEXT("B"))->DefaultValue = TEXT("1");

		UK2Node_AssignmentStatement* CounterAssignNode = SpawnNode<UK2Node_AssignmentStatement>();
		CounterAssignNode->AllocateDefaultPins();
		Link(LoopCounterPin, CounterAssignNode->GetVariablePin());
		Link(IncrementNode->GetReturnValuePin(), CounterAssignNode->GetValuePin());

		// 10. Connect execution flow
		Link(ProxyExecPin(), ExecPin(CounterInitNode));
		Link(ThenPin(CounterInitNode), ExecPin(BranchNode));
		Link(BranchNode->GetThenPin(), ExecPin(SequenceNode));
		Link(SequenceNode->GetThenPinGivenIndex(1), ExecPin(CounterAssignNode));
		Link(ThenPin(CounterAssignNode), ExecPin(BranchNode));  // Loop back
		Link(BranchNode->GetElsePin(), ProxyThenPin());

		// 11. Reconstruct array function nodes to finalize pin types
		ArrayLengthNode->PostReconstructNode();
		ArrayGetNode->PostReconstructNode();
	}
	else
	{
		// SINGLE-ENTITY/TEMPLATE PATH: Direct function call
		UK2Node_CallFunction* AddFunctionNode = nullptr;
		FString FunctionDataSourcePinName;

		switch (OwnerNode->CachedDataSourceType)
		{
		case EMassFragmentSourceDataType::EntityHandle:
			AddFunctionNode = HNCH_SpawnFunctionNode(UMassAPIFuncLib, AddTag_Entity);
			MASSAPI_LINK_WC(AddFunctionNode);
			FunctionDataSourcePinName = TEXT("EntityHandle");

			// Link bDeferred
			Link(ProxyPin(UK2Node_AddMassTag::DeferredPinName()), FunctionInputPin(AddFunctionNode, TEXT("bDeferred")));

			// Connect OnFinished Delegate
			if (UEdGraphPin* DelegatePin = ProxyPin(UK2Node_AddMassTag::OnFinishedPinName()))
			{
				Link(DelegatePin, FunctionInputPin(AddFunctionNode, TEXT("OnFinished")));
			}
			break;

		case EMassFragmentSourceDataType::EntityTemplateData:
			AddFunctionNode = HNCH_SpawnFunctionNode(UMassAPIFuncLib, AddTag_Template);
			MASSAPI_LINK_WC(AddFunctionNode);
			FunctionDataSourcePinName = TEXT("TemplateData");
			break;
		default:
			return;
		}

		// Link the execution flow
		Link(ProxyExecPin(), ExecPin(AddFunctionNode));
		Link(ThenPin(AddFunctionNode), ProxyThenPin());

		// Link the parameter pins
		Link(ProxyPin(UK2Node_AddMassTag::DataSourcePinName()), FunctionInputPin(AddFunctionNode, FunctionDataSourcePinName));
		Link(ProxyPin(UK2Node_AddMassTag::TagTypePinName()), FunctionInputPin(AddFunctionNode, TEXT("TagType")));
	}
}

HNCH_EndExpandNode(UK2Node_AddMassTag)

#undef LOCTEXT_NAMESPACE

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————