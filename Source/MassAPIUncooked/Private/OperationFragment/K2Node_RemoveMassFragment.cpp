/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#include "OperationFragment/K2Node_RemoveMassFragment.h"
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

#define LOCTEXT_NAMESPACE "K2Node_RemoveMassFragment"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

namespace UK2Node_RemoveMassFragmentHelper
{
	// Mapping of DataSource type to title
	static const TMap<EMassFragmentSourceDataType, FText> DataSourceTypeTitles =
	{
		{ EMassFragmentSourceDataType::None,				LOCTEXT("NodeTitle_None", "RemoveMassFragment") },
		{ EMassFragmentSourceDataType::EntityHandle,		LOCTEXT("NodeTitle_Entity", "RemoveMassFragment-Entity") },
		{ EMassFragmentSourceDataType::EntityTemplateData,	LOCTEXT("NodeTitle_Template", "RemoveMassFragment-Template") }
	};

	// 6. Remove - Icon Colors
	static const TMap<EMassFragmentSourceDataType, FLinearColor> DataSourceIconColors =
	{
		{ EMassFragmentSourceDataType::None,                FLinearColor(1.0f, 0.147f, 0.1f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityHandle,        FLinearColor(1.0f, 0.147f, 0.1f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityTemplateData,  FLinearColor(1.0f, 0.147f, 0.1f, 1.0f) },
	};

	// 6. Remove - Title Colors
	static const TMap<EMassFragmentSourceDataType, FLinearColor> DataSourceTitleColors =
	{
		{ EMassFragmentSourceDataType::None,                FLinearColor(0.0f, 0.0f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityHandle,        FLinearColor(1.0f, 0.147f, 0.1f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityTemplateData,  FLinearColor(1.0f, 0.147f, 0.1f, 1.0f) },
	};
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

namespace K2Node_RemoveMassFragment_Local
{

static void SetDelegatePinType(UEdGraphPin* Pin)
{
	if (!Pin) { return; }

	// 1. Find the library function
	// NOTE: RemoveFragment is not a custom thunk but a regular UFunction in the library,
	// but SetFragment IS a custom thunk. The delegate signature is shared.
	// We can look up SetFragment to get the signature property easily.
	UFunction* Function = UMassAPIFuncLib::StaticClass()->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UMassAPIFuncLib, SetFragment_Entity_Unified));

	if (::IsValid(Function))
	{
		// 2. Find the specific property "OnFinished"
		if (FDelegateProperty* DelegateProp = CastField<FDelegateProperty>(Function->FindPropertyByName(TEXT("OnFinished"))))
		{
			// 3. Set the Category (Delegate)
			Pin->PinType.PinCategory = UEdGraphSchema_K2::PC_Delegate;

			// 4. Set the Signature Function (The "Type")
			Pin->PinType.PinSubCategoryObject = DelegateProp->SignatureFunction;

			// 5. [CRITICAL FIX] Set the Member Reference so the compiler knows the exact source
			if (DelegateProp->SignatureFunction)
			{
				FMemberReference::FillSimpleMemberReference(static_cast<UFunction*>(DelegateProp->SignatureFunction.Get()), Pin->PinType.PinSubCategoryMemberReference);
			}
		}
	}
}

} // namespace K2Node_RemoveMassFragment_Local

//================ Node.Configuration				========

//———————— Node.Appearance								————

FText UK2Node_RemoveMassFragment::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return UK2Node_RemoveMassFragmentHelper::DataSourceTypeTitles.FindRef(CachedDataSourceType);
}

FText UK2Node_RemoveMassFragment::GetMenuCategory() const
{
	return LOCTEXT("MenuCategory_Composition", "MassAPI|Composition");
}

FText UK2Node_RemoveMassFragment::GetTooltipText() const
{
	return LOCTEXT("Tooltip", "Remove a fragment from an entity or entity template.");
}

FSlateIcon UK2Node_RemoveMassFragment::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = UK2Node_RemoveMassFragmentHelper::DataSourceIconColors.FindRef(CachedDataSourceType);

	static FSlateIcon Icon("EditorStyle", "Kismet.AllClasses.FunctionIcon");
	return Icon;
}

FLinearColor UK2Node_RemoveMassFragment::GetNodeTitleColor() const
{
	return UK2Node_RemoveMassFragmentHelper::DataSourceTitleColors.FindRef(CachedDataSourceType);
}

//================ Pin.Management						========

//———————— Pin.Construction								————

void UK2Node_RemoveMassFragment::AllocateDefaultPins()
{
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Execute);
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Then);

	UEdGraphPin* DataSourcePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, DataSourcePinName());
	DataSourcePin->PinType.bIsReference = true;

	UEdGraphPin* FragmentTypePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Struct, UScriptStruct::StaticClass(), FragmentTypePinName());
	FragmentTypePin->PinType.PinSubCategory = UEdGraphSchema_K2::PSC_Self;

	// Create Deferred Pin
	UEdGraphPin* DeferredPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Boolean, DeferredPinName());
	DeferredPin->DefaultValue = TEXT("false");

	// Always create return value, visibility handled in Expand
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Boolean, ReturnValuePinName());

	// Optional WorldContext pass-through pin
	if (bShowWorldContext)
	{
		MassAPIWorldContext::CreateOn(this);
	}

	Super::AllocateDefaultPins();
	UpdateDataSourceType();
}

//———————— Pin.Modification								————

void UK2Node_RemoveMassFragment::ReallocatePinsDuringReconstruction(TArray<UEdGraphPin*>& OldPins)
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
				NewDataSourcePin->PinType.bIsReference = true; // keep the reference flag set
			}
			break;
		}
	}

	// [FIX] Check OLD pins for the deferred value.
	// The new pin (FindPin) will typically have the default "false" value at this stage,
	// so we must look at what the user had before reconstruction.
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

		// If it doesn't exist yet, create it
		if (!DelegatePin)
		{
			DelegatePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Delegate, OnFinishedPinName());
		}

		// Apply the exact signature
		K2Node_RemoveMassFragment_Local::SetDelegatePinType(DelegatePin);

		// Restore Connections manually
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

	// Restore the Fragment type
	UScriptStruct* OldFragmentStruct = GetFragmentStructFromOldPins(OldPins);
	if (::IsValid(OldFragmentStruct))
	{
		if (UEdGraphPin* FragmentTypePin = FindPin(FragmentTypePinName()))
		{
			FragmentTypePin->DefaultObject = OldFragmentStruct;
		}
	}
}

void UK2Node_RemoveMassFragment::PostReconstructNode()
{
	Super::PostReconstructNode();
	UpdateDataSourceType();
	OnFragmentTypeChanged();
}

//———————— Pin.ValueChange								————

void UK2Node_RemoveMassFragment::PinDefaultValueChanged(UEdGraphPin* Pin)
{
	Super::PinDefaultValueChanged(Pin);

	if (Pin && Pin->PinName == FragmentTypePinName())
	{
		OnFragmentTypeChanged();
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

			// Apply exact signature immediately
			K2Node_RemoveMassFragment_Local::SetDelegatePinType(DelegatePin);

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

bool UK2Node_RemoveMassFragment::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	// Restrict the DataSource pin to FEntityHandle or FEntityTemplateData connections
	if (MyPin && MyPin->PinName == DataSourcePinName())
	{
		// Do not allow connecting to Wildcard
		if (OtherPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			OutReason = LOCTEXT("DataSourceWildcardDisallowed", "DataSource cannot connect to Wildcard. It must be either FEntityHandle or FEntityTemplateData.").ToString();
			return true;
		}

		// Check whether this is a valid struct type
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
			// Not a struct type; reject the connection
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

	return Super::IsConnectionDisallowed(MyPin, OtherPin, OutReason);
}

void UK2Node_RemoveMassFragment::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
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
				// Connected: sync the type
				UEdGraphPin* LinkedPin = DataSourcePin->LinkedTo[0];
				if (LinkedPin && LinkedPin->PinType.PinSubCategoryObject.IsValid())
				{
					DataSourcePin->PinType = LinkedPin->PinType;
					DataSourcePin->PinType.bIsReference = true; // keep the reference flag set
				}
			}
			else
			{
				// Disconnected: restore Wildcard
				DataSourcePin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
				DataSourcePin->PinType.PinSubCategoryObject = nullptr;
				DataSourcePin->PinType.bIsReference = true; // keep the reference flag set
			}

			// Update the cached type
			UpdateDataSourceType();
			GetGraph()->NotifyNodeChanged(this);
		}
	}

	// When the FragmentType pin connection changes, update the Fragment type
	if (Pin && Pin->PinName == FragmentTypePinName())
	{
		if (Pin->LinkedTo.Num() == 0)
		{
			OnFragmentTypeChanged();
		}
	}
}

//================ DataSource.Access					========

void UK2Node_RemoveMassFragment::UpdateDataSourceType()
{
	// Detection Logic
	UEdGraphPin* DataSourcePin = FindPin(DataSourcePinName());
	if (!DataSourcePin) { CachedDataSourceType = EMassFragmentSourceDataType::None; return; }

	UScriptStruct* DataSourceStruct = Cast<UScriptStruct>(DataSourcePin->PinType.PinSubCategoryObject.Get());
	if (DataSourceStruct == FEntityHandle::StaticStruct()) CachedDataSourceType = EMassFragmentSourceDataType::EntityHandle;
	else if (DataSourceStruct == FEntityTemplateData::StaticStruct()) CachedDataSourceType = EMassFragmentSourceDataType::EntityTemplateData;
	else CachedDataSourceType = EMassFragmentSourceDataType::None;

	// Visibility Logic
	UEdGraphPin* DeferredPin = FindPin(DeferredPinName());
	if (DeferredPin)
	{
		const bool bShow = (CachedDataSourceType == EMassFragmentSourceDataType::EntityHandle);
		if (DeferredPin->bHidden == bShow)
		{
			DeferredPin->bHidden = !bShow;
			if (!bShow) DeferredPin->BreakAllPinLinks();
		}

		// Also handle OnFinished visibility if we are hiding Deferred
		UEdGraphPin* DelegatePin = FindPin(OnFinishedPinName());
		if (DelegatePin && !bShow)
		{
			DelegatePin->BreakAllPinLinks();
			RemovePin(DelegatePin);
		}
	}
}

//================ Fragment.Access						========

void UK2Node_RemoveMassFragment::OnFragmentTypeChanged()
{
	// RemoveMassFragment needs no special handling: it has no InFragment pin
	// Notifying the graph of the change is enough
	GetGraph()->NotifyNodeChanged(this);
}

bool UK2Node_RemoveMassFragment::IsValidFragmentStruct(const UScriptStruct* Struct) const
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

UScriptStruct* UK2Node_RemoveMassFragment::GetFragmentStruct() const
{
	UEdGraphPin* FragmentTypePin = FindPin(FragmentTypePinName());
	if (FragmentTypePin && FragmentTypePin->DefaultObject != nullptr && FragmentTypePin->LinkedTo.Num() == 0)
	{
		return Cast<UScriptStruct>(FragmentTypePin->DefaultObject);
	}
	return nullptr;
}

UScriptStruct* UK2Node_RemoveMassFragment::GetFragmentStructFromOldPins(const TArray<UEdGraphPin*>& OldPins) const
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

//================ Editor.PropertyChange				========

void UK2Node_RemoveMassFragment::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = (PropertyChangedEvent.Property != nullptr) ? PropertyChangedEvent.Property->GetFName() : NAME_None;

	// Optional WorldContext pin toggled
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_RemoveMassFragment, bShowWorldContext))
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

void UK2Node_RemoveMassFragment::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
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

HNCH_StartExpandNode(UK2Node_RemoveMassFragment)

virtual void Compile() override
{
	// Update DataSourceType once more before compiling so the type is correct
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

	// Pick the matching function based on DataSourceType
	UK2Node_CallFunction* RemoveFunctionNode = nullptr;
	FString FunctionDataSourcePinName;

	switch (OwnerNode->CachedDataSourceType)
	{
	case EMassFragmentSourceDataType::EntityHandle:
		RemoveFunctionNode = HNCH_SpawnFunctionNode(UMassAPIFuncLib, RemoveFragment_Entity_Unified);
		MASSAPI_LINK_WC(RemoveFunctionNode);
		FunctionDataSourcePinName = TEXT("EntityHandle");

		// Link bDeferred
		Link(ProxyPin(UK2Node_RemoveMassFragment::DeferredPinName()), FunctionInputPin(RemoveFunctionNode, TEXT("bDeferred")));

		// Connect OnFinished Delegate
		if (UEdGraphPin* DelegatePin = ProxyPin(UK2Node_RemoveMassFragment::OnFinishedPinName()))
		{
			Link(DelegatePin, FunctionInputPin(RemoveFunctionNode, TEXT("OnFinished")));
		}
		break;

	case EMassFragmentSourceDataType::EntityTemplateData:
		RemoveFunctionNode = HNCH_SpawnFunctionNode(UMassAPIFuncLib, RemoveFragment_Template_Unified);
		MASSAPI_LINK_WC(RemoveFunctionNode);
		FunctionDataSourcePinName = TEXT("TemplateData");
		break;
	default:
		return;
	}

	// Connect the execution flow
	Link(ProxyExecPin(), ExecPin(RemoveFunctionNode));
	Link(ThenPin(RemoveFunctionNode), ProxyThenPin());

	// Connect the parameter pins
	Link(ProxyPin(UK2Node_RemoveMassFragment::DataSourcePinName()), FunctionInputPin(RemoveFunctionNode, FunctionDataSourcePinName));
	Link(ProxyPin(UK2Node_RemoveMassFragment::FragmentTypePinName()), FunctionInputPin(RemoveFunctionNode, TEXT("FragmentType")));

	// Connect the return-value pin
	// Note: RemoveFragment_Template returns void, so only the EntityHandle version links the return value
	if (OwnerNode->CachedDataSourceType == EMassFragmentSourceDataType::EntityHandle)
	{
		UEdGraphPin* FunctionReturnPin = NodePin(RemoveFunctionNode, UEdGraphSchema_K2::PN_ReturnValue.ToString());
		if (FunctionReturnPin)
		{
			Link(FunctionReturnPin, ProxyPin(UK2Node_RemoveMassFragment::ReturnValuePinName()));
		}
	}
	else
	{
		// The Template version has no return value: break the ReturnValue pin links (after expansion the original node pin is discarded by the compiler, no hiding needed)
		if (UEdGraphPin* ReturnValuePin = ProxyPin(UK2Node_RemoveMassFragment::ReturnValuePinName()))
		{
			ReturnValuePin->BreakAllPinLinks();
		}
	}
}

HNCH_EndExpandNode(UK2Node_RemoveMassFragment)

#undef LOCTEXT_NAMESPACE

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————