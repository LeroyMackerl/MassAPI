/*
* MassAPI
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#include "OperationFlag/K2Node_HasMassFlagByName.h"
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

#define LOCTEXT_NAMESPACE "K2Node_HasMassFlagByName"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

namespace UK2Node_HasMassFlagByNameHelper
{
	static const TMap<EMassFragmentSourceDataType, FText> DataSourceTypeTitles =
	{
		{ EMassFragmentSourceDataType::None,				LOCTEXT("NodeTitle_None", "HasMassFlag") },
		{ EMassFragmentSourceDataType::EntityHandle,		LOCTEXT("NodeTitle_Entity", "HasMassFlag-Entity") },
		{ EMassFragmentSourceDataType::EntityTemplateData,	LOCTEXT("NodeTitle_Template", "HasMassFlag-Template") }
	};

	static const TMap<EMassFragmentSourceDataType, FLinearColor> DataSourceIconColors =
	{
		{ EMassFragmentSourceDataType::None,                FLinearColor(1.0f, 0.9f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityHandle,        FLinearColor(1.0f, 0.9f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityTemplateData,  FLinearColor(1.0f, 0.9f, 0.0f, 1.0f) },
	};

	static const TMap<EMassFragmentSourceDataType, FLinearColor> DataSourceTitleColors =
	{
		{ EMassFragmentSourceDataType::None,                FLinearColor(0.0f, 0.0f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityHandle,        FLinearColor(1.0f, 0.9f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityTemplateData,  FLinearColor(1.0f, 0.9f, 0.0f, 1.0f) },
	};
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

FText UK2Node_HasMassFlagByName::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return UK2Node_HasMassFlagByNameHelper::DataSourceTypeTitles.FindRef(CachedDataSourceType);
}

FText UK2Node_HasMassFlagByName::GetMenuCategory() const
{
	return LOCTEXT("MenuCategory_Flag", "MassAPI|Flag");
}

FText UK2Node_HasMassFlagByName::GetTooltipText() const
{
	return LOCTEXT("Tooltip", "Check if an entity or entity template has a named flag (FName).");
}

FSlateIcon UK2Node_HasMassFlagByName::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = UK2Node_HasMassFlagByNameHelper::DataSourceIconColors.FindRef(CachedDataSourceType);
	static FSlateIcon Icon("EditorStyle", "Kismet.AllClasses.FunctionIcon");
	return Icon;
}

FLinearColor UK2Node_HasMassFlagByName::GetNodeTitleColor() const
{
	return UK2Node_HasMassFlagByNameHelper::DataSourceTitleColors.FindRef(CachedDataSourceType);
}

void UK2Node_HasMassFlagByName::AllocateDefaultPins()
{
	// Pure node, no exec pins

	UEdGraphPin* DataSourcePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, DataSourcePinName());
	DataSourcePin->PinType.bIsConst = true;

	// Flag pin — FName type
	UEdGraphPin* FlagPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Name, NAME_None, FlagPinName());

	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Boolean, ReturnValuePinName());

	// Optional WorldContext pass-through pin
	if (bShowWorldContext)
	{
		MassAPIWorldContext::CreateOn(this);
	}

	Super::AllocateDefaultPins();
	UpdateDataSourceType();
}

void UK2Node_HasMassFlagByName::ReallocatePinsDuringReconstruction(TArray<UEdGraphPin*>& OldPins)
{
	Super::ReallocatePinsDuringReconstruction(OldPins);

	for (const UEdGraphPin* OldPin : OldPins)
	{
		if (OldPin && OldPin->PinName == DataSourcePinName())
		{
			if (UEdGraphPin* NewDataSourcePin = FindPin(DataSourcePinName()))
			{
				NewDataSourcePin->PinType = OldPin->PinType;
				NewDataSourcePin->PinType.bIsConst = true;
			}
			break;
		}
	}

	UpdateDataSourceType();
}

void UK2Node_HasMassFlagByName::PostReconstructNode()
{
	Super::PostReconstructNode();
	UpdateDataSourceType();
}

bool UK2Node_HasMassFlagByName::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	if (MyPin && MyPin->PinName == DataSourcePinName())
	{
		if (OtherPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			OutReason = LOCTEXT("DataSourceWildcardDisallowed", "DataSource cannot connect to Wildcard. It must be either FEntityHandle or FEntityTemplateData.").ToString();
			return true;
		}

		if (const UScriptStruct* PinStruct = Cast<UScriptStruct>(OtherPin->PinType.PinSubCategoryObject.Get()))
		{
			if (PinStruct != FEntityHandle::StaticStruct() && PinStruct != FEntityTemplateData::StaticStruct())
			{
				OutReason = LOCTEXT("DataSourceMustBeHandleOrTemplate", "DataSource must be either FEntityHandle or FEntityTemplateData.").ToString();
				return true;
			}
		}
		else
		{
			OutReason = LOCTEXT("DataSourceMustBeHandleOrTemplate", "DataSource must be either FEntityHandle or FEntityTemplateData.").ToString();
			return true;
		}
	}

	return Super::IsConnectionDisallowed(MyPin, OtherPin, OutReason);
}

void UK2Node_HasMassFlagByName::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::NotifyPinConnectionListChanged(Pin);

	if (Pin && Pin->PinName == DataSourcePinName())
	{
		UEdGraphPin* DataSourcePin = FindPin(DataSourcePinName());
		if (DataSourcePin)
		{
			if (DataSourcePin->LinkedTo.Num() > 0)
			{
				UEdGraphPin* LinkedPin = DataSourcePin->LinkedTo[0];
				if (LinkedPin && LinkedPin->PinType.PinSubCategoryObject.IsValid())
				{
					DataSourcePin->PinType = LinkedPin->PinType;
					DataSourcePin->PinType.bIsConst = true;
				}
			}
			else
			{
				DataSourcePin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
				DataSourcePin->PinType.PinSubCategoryObject = nullptr;
				DataSourcePin->PinType.bIsConst = true;
			}

			UpdateDataSourceType();
			GetGraph()->NotifyNodeChanged(this);
		}
	}
}

void UK2Node_HasMassFlagByName::UpdateDataSourceType()
{
	UEdGraphPin* DataSourcePin = FindPin(DataSourcePinName());
	if (!DataSourcePin)
	{
		CachedDataSourceType = EMassFragmentSourceDataType::None;
		return;
	}

	UScriptStruct* DataSourceStruct = Cast<UScriptStruct>(DataSourcePin->PinType.PinSubCategoryObject.Get());

	if (DataSourceStruct == FEntityHandle::StaticStruct())
	{
		CachedDataSourceType = EMassFragmentSourceDataType::EntityHandle;
	}
	else if (DataSourceStruct == FEntityTemplateData::StaticStruct())
	{
		CachedDataSourceType = EMassFragmentSourceDataType::EntityTemplateData;
	}
	else
	{
		CachedDataSourceType = EMassFragmentSourceDataType::None;
	}
}

void UK2Node_HasMassFlagByName::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (PropertyChangedEvent.Property && PropertyChangedEvent.Property->GetFName() == GET_MEMBER_NAME_CHECKED(UK2Node_HasMassFlagByName, bShowWorldContext))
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

void UK2Node_HasMassFlagByName::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
{
	UClass* ActionKey = GetClass();
	if (ActionRegistrar.IsOpenForRegistration(ActionKey))
	{
		UBlueprintNodeSpawner* NodeSpawner = UBlueprintNodeSpawner::Create(GetClass());
		check(NodeSpawner != nullptr);
		ActionRegistrar.AddBlueprintAction(ActionKey, NodeSpawner);
	}
}

HNCH_StartExpandNode(UK2Node_HasMassFlagByName)

virtual void Compile() override
{
	OwnerNode->UpdateDataSourceType();

	if (OwnerNode->CachedDataSourceType == EMassFragmentSourceDataType::None)
	{
		CompilerContext.MessageLog.Error(*LOCTEXT("Compile_DataSourceNotConnected", "DataSource must be connected to either FEntityHandle or FEntityTemplateData. @@").ToString(), OwnerNode);
		return;
	}

	UK2Node_CallFunction* HasFunctionNode = nullptr;
	FString FunctionDataSourcePinName;

	switch (OwnerNode->CachedDataSourceType)
	{
		case EMassFragmentSourceDataType::EntityHandle:
			HasFunctionNode = HNCH_SpawnFunctionNode(UMassAPIFuncLib, HasFlag_EntityByName);
			MASSAPI_LINK_WC(HasFunctionNode);
			FunctionDataSourcePinName = TEXT("EntityHandle");
			break;
		case EMassFragmentSourceDataType::EntityTemplateData:
			HasFunctionNode = HNCH_SpawnFunctionNode(UMassAPIFuncLib, HasFlag_TemplateByName);
			MASSAPI_LINK_WC(HasFunctionNode);
			FunctionDataSourcePinName = TEXT("TemplateData");
			break;
		default:
			return;
	}

	Link(ProxyPin(UK2Node_HasMassFlagByName::DataSourcePinName()), FunctionInputPin(HasFunctionNode, FunctionDataSourcePinName));
	Link(ProxyPin(UK2Node_HasMassFlagByName::FlagPinName()), FunctionInputPin(HasFunctionNode, TEXT("FlagName")));

	UEdGraphPin* FunctionReturnPin = NodePin(HasFunctionNode, UEdGraphSchema_K2::PN_ReturnValue.ToString());
	if (FunctionReturnPin)
	{
		Link(FunctionReturnPin, ProxyPin(UK2Node_HasMassFlagByName::ReturnValuePinName()));
	}
}

HNCH_EndExpandNode(UK2Node_HasMassFlagByName)

#undef LOCTEXT_NAMESPACE

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
