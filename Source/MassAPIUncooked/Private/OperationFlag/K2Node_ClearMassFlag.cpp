/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#include "OperationFlag/K2Node_ClearMassFlag.h"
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

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
namespace K2Node_ClearMassFlag_Local
{

static void SetDelegatePinType(UEdGraphPin* Pin)
{
	if (!Pin) { return; }
	UFunction* Function = UMassAPIFuncLib::StaticClass()->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UMassAPIFuncLib, SetFragment_Entity_Unified));
	if (Function)
	{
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

} // namespace K2Node_ClearMassFlag_Local

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

namespace UK2Node_ClearMassFlagHelper
{
	// Mapping of DataSource type to title | DataSource类型到标题的映射
	static const TMap<EMassFragmentSourceDataType, FString> DataSourceTypeTitles =
	{
		{ EMassFragmentSourceDataType::None,				TEXT("ClearMassFlag [Deprecated]") },
		{ EMassFragmentSourceDataType::EntityHandle,		TEXT("ClearMassFlag-Entity [Deprecated]") },
		{ EMassFragmentSourceDataType::EntityTemplateData,	TEXT("ClearMassFlag-Template [Deprecated]") }
	};

	// 3. Clear - Icon Colors
	static const TMap<EMassFragmentSourceDataType, FLinearColor> DataSourceIconColors =
	{
		{ EMassFragmentSourceDataType::None,                FLinearColor(1.0f, 0.147f, 0.1f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityHandle,        FLinearColor(1.0f, 0.147f, 0.1f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityTemplateData,  FLinearColor(1.0f, 0.147f, 0.1f, 1.0f) },
	};

	// 3. Clear - Title Colors
	static const TMap<EMassFragmentSourceDataType, FLinearColor> DataSourceTitleColors =
	{
		{ EMassFragmentSourceDataType::None,                FLinearColor(0.0f, 0.0f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityHandle,        FLinearColor(1.0f, 0.147f, 0.1f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityTemplateData,  FLinearColor(1.0f, 0.147f, 0.1f, 1.0f) },
	};
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Node.Configuration			========

//———————— Node.Appearance						————

FText UK2Node_ClearMassFlag::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return FText::FromString(UK2Node_ClearMassFlagHelper::DataSourceTypeTitles.FindRef(CachedDataSourceType));
}

FText UK2Node_ClearMassFlag::GetMenuCategory() const
{
	return FText::FromString(TEXT("MassAPI|Flag"));
}

FText UK2Node_ClearMassFlag::GetTooltipText() const
{
	return FText::FromString(TEXT("Clear a flag from an entity or entity template."));
}

FSlateIcon UK2Node_ClearMassFlag::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = UK2Node_ClearMassFlagHelper::DataSourceIconColors.FindRef(CachedDataSourceType);

	static FSlateIcon Icon("EditorStyle", "Kismet.AllClasses.FunctionIcon");
	return Icon;
}

FLinearColor UK2Node_ClearMassFlag::GetNodeTitleColor() const
{
	return UK2Node_ClearMassFlagHelper::DataSourceTitleColors.FindRef(CachedDataSourceType);
}

//================ Pin.Management				========

//———————— Pin.Construction					————

void UK2Node_ClearMassFlag::AllocateDefaultPins()
{
	// Create the execution pins | 创建执行引脚
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Execute);
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Then);

	// Create the DataSource pin (Wildcard; accepts FEntityHandle and FEntityTemplateData) | 创建DataSource引脚（Wildcard，支持FEntityHandle和FEntityTemplateData）
	UEdGraphPin* DataSourcePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, DataSourcePinName());
	DataSourcePin->PinType.bIsReference = true;

	// Create the Flag pin (EEntityFlags enum) | 创建Flag引脚（EEntityFlags枚举）
	UEdGraphPin* FlagPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Byte, StaticEnum<EEntityFlags>(), FlagPinName());

	// Create the return-value pin (bool; valid in EntityHandle mode only) | 创建返回值引脚（bool类型，仅EntityHandle模式有效）
	// Removed in UpdateDataSourceType under Template mode | Template模式下会在UpdateDataSourceType中移除
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Boolean, ReturnValuePinName());

	// Create Deferred Pin (default false) | 创建延迟标志引脚（默认关闭）
	UEdGraphPin* DeferredPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Boolean, DeferredPinName());
	DeferredPin->DefaultValue = TEXT("false");

	// Optional WorldContext pass-through pin | 可选 WorldContext 透传引脚
	if (bShowWorldContext)
	{
		MassAPIWorldContext::CreateOn(this);
	}

	Super::AllocateDefaultPins();

	// Initialize the DataSource type | 初始化DataSource类型
	UpdateDataSourceType();
}

//———————— Pin.Modification					————

void UK2Node_ClearMassFlag::ReallocatePinsDuringReconstruction(TArray<UEdGraphPin*>& OldPins)
{
	Super::ReallocatePinsDuringReconstruction(OldPins);

	// Restore the DataSource pin type | 恢复DataSource引脚的类型
	for (const UEdGraphPin* OldPin : OldPins)
	{
		if (OldPin && OldPin->PinName == DataSourcePinName())
		{
			if (UEdGraphPin* NewDataSourcePin = FindPin(DataSourcePinName()))
			{
				NewDataSourcePin->PinType = OldPin->PinType;
				NewDataSourcePin->PinType.bIsReference = true; // keep the reference flag set | 确保引用标志被保留
			}
			break;
		}
	}

	// Restore Deferred / Delegate Logic | 恢复延迟/委托逻辑
	// [FIX] Check OLD pins for the deferred value. | [修复] 检查旧引脚上的延迟值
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

		K2Node_ClearMassFlag_Local::SetDelegatePinType(DelegatePin);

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

	// Update the cached DataSource type | 更新缓存的DataSource类型
	UpdateDataSourceType();
}

void UK2Node_ClearMassFlag::PostReconstructNode()
{
	Super::PostReconstructNode();
	UpdateDataSourceType();
}

//------------------------ Pin.ValueChange ------------------------ | 引脚值变更 ------------------------

void UK2Node_ClearMassFlag::PinDefaultValueChanged(UEdGraphPin* Pin)
{
	Super::PinDefaultValueChanged(Pin);

	// Handle Deferred Checkbox Toggle | 处理延迟复选框切换
	if (Pin && Pin->PinName == DeferredPinName())
	{
		const bool bIsChecked = (Pin->DefaultValue == TEXT("true"));
		UEdGraphPin* DelegatePin = FindPin(OnFinishedPinName());

		bool bChanged = false;

		if (bIsChecked && !DelegatePin)
		{
			// User checked 'bDeferred': Create the pin | 用户勾选延迟：创建引脚
			DelegatePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Delegate, OnFinishedPinName());
			K2Node_ClearMassFlag_Local::SetDelegatePinType(DelegatePin);
			bChanged = true;
		}
		else if (!bIsChecked && DelegatePin)
		{
			// User unchecked 'bDeferred': Destroy the pin | 用户取消延迟：销毁引脚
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

//———————— Pin.Connection						————

bool UK2Node_ClearMassFlag::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	// Restrict the DataSource pin to FEntityHandle or FEntityTemplateData connections | 限制DataSource引脚只能连接FEntityHandle或FEntityTemplateData
	if (MyPin && MyPin->PinName == DataSourcePinName())
	{
		// Do not allow connecting to Wildcard | 不允许连接到Wildcard
		if (OtherPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			OutReason = TEXT("DataSource cannot connect to Wildcard. It must be either FEntityHandle or FEntityTemplateData.");
			return true;
		}

		// Check whether this is a valid struct type | 检查是否为有效的结构体类型
		if (const UScriptStruct* PinStruct = Cast<UScriptStruct>(OtherPin->PinType.PinSubCategoryObject.Get()))
		{
			// Only these two types are allowed | 只允许这两种类型
			if (PinStruct != FEntityHandle::StaticStruct() && PinStruct != FEntityTemplateData::StaticStruct())
			{
				OutReason = TEXT("DataSource must be either FEntityHandle or FEntityTemplateData.");
				return true;
			}
		}
		else
		{
			// Not a struct type; reject the connection | 不是结构体类型，拒绝连接
			OutReason = TEXT("DataSource must be either FEntityHandle or FEntityTemplateData.");
			return true;
		}
	}

	return Super::IsConnectionDisallowed(MyPin, OtherPin, OutReason);
}

void UK2Node_ClearMassFlag::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::NotifyPinConnectionListChanged(Pin);

	// When the DataSource pin connection changes, update pin type and cache | 当DataSource引脚连接改变时，更新引脚类型和缓存
	if (Pin && Pin->PinName == DataSourcePinName())
	{
		UEdGraphPin* DataSourcePin = FindPin(DataSourcePinName());
		if (DataSourcePin)
		{
			if (DataSourcePin->LinkedTo.Num() > 0)
			{
				// Connected: sync the type | 有连接，同步类型
				UEdGraphPin* LinkedPin = DataSourcePin->LinkedTo[0];
				if (LinkedPin && LinkedPin->PinType.PinSubCategoryObject.IsValid())
				{
					DataSourcePin->PinType = LinkedPin->PinType;
					DataSourcePin->PinType.bIsReference = true; // keep the reference flag set | 确保引用标志被保留
				}
			}
			else
			{
				// Disconnected: restore Wildcard | 断开连接，恢复为Wildcard
				DataSourcePin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
				DataSourcePin->PinType.PinSubCategoryObject = nullptr;
				DataSourcePin->PinType.bIsReference = true; // keep the reference flag set | 确保引用标志被保留
			}

			// Update the cached type | 更新缓存的类型
			UpdateDataSourceType();
			GetGraph()->NotifyNodeChanged(this);
		}
	}
}

//================ DataSource.Access			========

void UK2Node_ClearMassFlag::UpdateDataSourceType()
{
	UEdGraphPin* DataSourcePin = FindPin(DataSourcePinName());
	if (!DataSourcePin)
	{
		CachedDataSourceType = EMassFragmentSourceDataType::None;
		return;
	}

	UScriptStruct* DataSourceStruct = Cast<UScriptStruct>(DataSourcePin->PinType.PinSubCategoryObject.Get());

	EMassFragmentSourceDataType OldType = CachedDataSourceType;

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

	// Manage the return-value pin based on DataSource type | 根据DataSource类型管理返回值引脚
	// EntityHandle mode: has a return value | EntityHandle模式：有返回值
	// Template mode: no return value | Template模式：无返回值
	UEdGraphPin* ReturnPin = FindPin(ReturnValuePinName());

	if (CachedDataSourceType == EMassFragmentSourceDataType::EntityTemplateData)
	{
		// Template mode: remove the return-value pin | Template模式：移除返回值引脚
		if (ReturnPin)
		{
			ReturnPin->BreakAllPinLinks();
			Pins.Remove(ReturnPin);
		}
	}
	else if (CachedDataSourceType == EMassFragmentSourceDataType::EntityHandle)
	{
		// EntityHandle mode: ensure the return-value pin exists | EntityHandle模式：确保有返回值引脚
		if (!ReturnPin)
		{
			CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Boolean, ReturnValuePinName());
		}
	}
	else if (CachedDataSourceType == EMassFragmentSourceDataType::None)
	{
		// None mode: ensure the return-value pin exists (default state) | None模式：确保有返回值引脚（默认状态）
		if (!ReturnPin)
		{
			CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Boolean, ReturnValuePinName());
		}
	}

	// Toggle bDeferred visibility based on source type | 根据源类型切换延迟引脚可见性
	UEdGraphPin* DeferredPin = FindPin(DeferredPinName());
	if (DeferredPin)
	{
		// Only EntityHandle can handle deferred commands | 只有 EntityHandle 可以处理延迟命令
		const bool bShow = (CachedDataSourceType == EMassFragmentSourceDataType::EntityHandle);

		if (DeferredPin->bHidden == bShow)
		{
			DeferredPin->bHidden = !bShow;
			if (!bShow)
			{
				DeferredPin->BreakAllPinLinks();
			}
		}

		// Also handle OnFinished visibility if we are hiding Deferred | 隐藏延迟时也处理 OnFinished
		UEdGraphPin* DelegatePin = FindPin(OnFinishedPinName());
		if (DelegatePin && !bShow)
		{
			DelegatePin->BreakAllPinLinks();
			RemovePin(DelegatePin);
		}
	}
}

//================ Editor.PropertyChange		========

void UK2Node_ClearMassFlag::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = (PropertyChangedEvent.Property != nullptr) ? PropertyChangedEvent.Property->GetFName() : NAME_None;

	// Optional WorldContext pin toggled | 可选 WorldContext 引脚开关变化
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_ClearMassFlag, bShowWorldContext))
	{
		// Surgical pin add/remove — mirrors the bDeferred pattern proven in this plugin | 外科手术式增删引脚 —— 复刻插件内已验证的 bDeferred 模式
		MassAPIWorldContext::SyncPinOn(this, bShowWorldContext);
		if (UEdGraph* Graph = GetGraph())
		{
			Graph->NotifyNodeChanged(this);
		}
	}

	// Currently ClearMassFlag has no properties needing special handling | 目前 ClearMassFlag 没有需要特殊处理的属性
}

//================ Blueprint.Integration		========

void UK2Node_ClearMassFlag::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
{
	// Deprecated — use FName-based version instead | 已弃用 — 使用 FName 版本
}

//================ Compiler.Integration			========

HNCH_StartExpandNode(UK2Node_ClearMassFlag)

virtual void Compile() override
{
	// Update DataSourceType once more before compiling so the type is correct | 在编译前再次更新DataSourceType，确保类型正确
	OwnerNode->UpdateDataSourceType();

	if (OwnerNode->CachedDataSourceType == EMassFragmentSourceDataType::None)
	{
		CompilerContext.MessageLog.Error(TEXT("DataSource must be connected to either FEntityHandle or FEntityTemplateData. @@"), OwnerNode);
		return;
	}

	// Pick the matching function based on DataSourceType | 根据DataSourceType选择对应的函数
	UK2Node_CallFunction* ClearFunctionNode = nullptr;
	FString FunctionDataSourcePinName;

	switch (OwnerNode->CachedDataSourceType)
	{
		case EMassFragmentSourceDataType::EntityHandle:
			ClearFunctionNode = HNCH_SpawnFunctionNode(UMassAPIFuncLib, ClearFlag_Entity);
			MASSAPI_LINK_WC(ClearFunctionNode);
			FunctionDataSourcePinName = TEXT("EntityHandle");
			break;
		case EMassFragmentSourceDataType::EntityTemplateData:
			ClearFunctionNode = HNCH_SpawnFunctionNode(UMassAPIFuncLib, ClearFlag_Template);
			MASSAPI_LINK_WC(ClearFunctionNode);
			FunctionDataSourcePinName = TEXT("TemplateData");
			break;
		default:
			return;
	}

	// Connect the execution flow | 连接执行流
	Link(ProxyExecPin(), ExecPin(ClearFunctionNode));
	Link(ThenPin(ClearFunctionNode), ProxyThenPin());

	// Connect the parameter pins | 连接参数引脚
	Link(ProxyPin(UK2Node_ClearMassFlag::DataSourcePinName()), FunctionInputPin(ClearFunctionNode, FunctionDataSourcePinName));
	Link(ProxyPin(UK2Node_ClearMassFlag::FlagPinName()), FunctionInputPin(ClearFunctionNode, TEXT("FlagToClear")));

	// Link bDeferred and OnFinished for entity mode | 实体模式下链接延迟引脚
	if (OwnerNode->CachedDataSourceType == EMassFragmentSourceDataType::EntityHandle)
	{
		Link(ProxyPin(UK2Node_ClearMassFlag::DeferredPinName()), FunctionInputPin(ClearFunctionNode, TEXT("bDeferred")));
		if (UEdGraphPin* DelegatePin = ProxyPin(UK2Node_ClearMassFlag::OnFinishedPinName()))
		{
			Link(DelegatePin, FunctionInputPin(ClearFunctionNode, TEXT("OnFinished")));
		}
	}

	// Connect the return-value pin (EntityHandle mode only) | 连接返回值引脚（仅EntityHandle模式）
	if (OwnerNode->CachedDataSourceType == EMassFragmentSourceDataType::EntityHandle)
	{
		UEdGraphPin* FunctionReturnPin = NodePin(ClearFunctionNode, UEdGraphSchema_K2::PN_ReturnValue.ToString());
		if (FunctionReturnPin)
		{
			Link(FunctionReturnPin, ProxyPin(UK2Node_ClearMassFlag::ReturnValuePinName()));
		}
	}
}

HNCH_EndExpandNode(UK2Node_ClearMassFlag)

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
