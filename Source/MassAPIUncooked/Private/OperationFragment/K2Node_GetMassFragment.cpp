/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#include "OperationFragment/K2Node_GetMassFragment.h"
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
#include "Struct/K2Node_GetStructRecursiveMember.h"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

namespace UK2Node_GetMembersFromFragmentHelper
{
	// Map of DataSource type to title | DataSource类型到标题的映射
	static const TMap<EMassFragmentSourceDataType, FString> DataSourceTypeTitles =
	{
		{ EMassFragmentSourceDataType::None,				TEXT("GetMassFragment") },
		{ EMassFragmentSourceDataType::EntityHandle,		TEXT("GetMassFragment-Entity") },
		{ EMassFragmentSourceDataType::EntityTemplateData,	TEXT("GetMassFragment-Template") }
	};

	// 4. Get - Icon Colors
	static const TMap<EMassFragmentSourceDataType, FLinearColor> DataSourceIconColors =
	{
		{ EMassFragmentSourceDataType::None,                FLinearColor(0.0f, 1.0f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityHandle,        FLinearColor(0.0f, 1.0f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityTemplateData,  FLinearColor(0.0f, 1.0f, 0.0f, 1.0f) },
	};

	// 4. Get - Title Colors
	static const TMap<EMassFragmentSourceDataType, FLinearColor> DataSourceTitleColors =
	{
		{ EMassFragmentSourceDataType::None,                FLinearColor(0.0f, 0.0f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityHandle,        FLinearColor(0.0f, 1.0f, 0.0f, 1.0f) },
		{ EMassFragmentSourceDataType::EntityTemplateData,  FLinearColor(0.0f, 1.0f, 0.0f, 1.0f) },
	};
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Node.Configuration																			========

//———————— Node.Appearance																							————

FText UK2Node_GetMassFragment::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return FText::FromString(UK2Node_GetMembersFromFragmentHelper::DataSourceTypeTitles.FindRef(CachedDataSourceType));
}

FText UK2Node_GetMassFragment::GetMenuCategory() const
{
	return FText::FromString(TEXT("MassAPI|Composition"));
}

FText UK2Node_GetMassFragment::GetTooltipText() const
{
	return FText::FromString(TEXT("Get members from a fragment."));
}

FSlateIcon UK2Node_GetMassFragment::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = UK2Node_GetMembersFromFragmentHelper::DataSourceIconColors.FindRef(CachedDataSourceType);

	static FSlateIcon Icon("EditorStyle", "GraphEditor.BreakStruct_16x");
	return Icon;
}

FLinearColor UK2Node_GetMassFragment::GetNodeTitleColor() const
{
	return UK2Node_GetMembersFromFragmentHelper::DataSourceTitleColors.FindRef(CachedDataSourceType);
}

//================ Pin.Management																				========

//———————— Pin.Construction																							————

void UK2Node_GetMassFragment::AllocateDefaultPins()
{
	// Pure node, no exec pin needed | Pure节点，不需要执行引脚

	// Create the DataSource pin (Wildcard, accepts FEntityHandle and FEntityTemplateData, by-reference) | 创建DataSource引脚（Wildcard，支持FEntityHandle和FEntityTemplateData，引用类型）
	UEdGraphPin* DataSourcePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, DataSourcePinName());
	DataSourcePin->PinType.bIsReference = true;

	// Create the FragmentType pin (for type selection) | 创建FragmentType引脚（用于类型选择）
	UEdGraphPin* FragmentTypePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Struct, UScriptStruct::StaticClass(), FragmentTypePinName());
	FragmentTypePin->PinType.PinSubCategory = UEdGraphSchema_K2::PSC_Self;

	// Decide which output pins to create based on bGetMember | 根据bGetMember决定创建哪些输出引脚
	if (bGetMember)
	{
		// Get-member mode: no OutFragment pin here; member output pins are created later by OnMemberReferenceChanged | 获取成员模式：不创建OutFragment引脚，稍后由OnMemberReferenceChanged创建成员输出引脚
	}
	else
	{
		// Standard mode: create the OutFragment pin (dynamic type, starts as Wildcard, by-reference) | 标准模式：创建OutFragment引脚（动态类型，初始为Wildcard，引用类型）
		UEdGraphPin* OutFragmentPin = CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Wildcard, FragmentOutPinName());
		OutFragmentPin->PinType.bIsReference = true;
	}

	// Optional WorldContext pass-through pin | 可选 WorldContext 透传引脚
	if (bShowWorldContext)
	{
		MassAPIWorldContext::CreateOn(this);
	}

	Super::AllocateDefaultPins();

	// Initialize the DataSource type | 初始化DataSource类型
	UpdateDataSourceType();

	// In get-member mode, initialize the member pins | 如果是获取成员模式，初始化成员引脚
	if (bGetMember)
	{
		OnMemberReferenceChanged();
	}
}

//———————— Pin.Modification																							————

void UK2Node_GetMassFragment::ReallocatePinsDuringReconstruction(TArray<UEdGraphPin*>& OldPins)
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
				// Explicitly make sure the reference flag is set | 显式确保引用标志被设置
				NewDataSourcePin->PinType.bIsReference = true;
			}
			break;
		}
	}

	// Update the cached DataSource type | 更新缓存的DataSource类型
	UpdateDataSourceType();

	// Restore the Fragment type | 恢复Fragment类型
	UScriptStruct* OldFragmentStruct = nullptr;
	// Prioritize getting the type from the data pin itself, as this will be correct even if the pin was split.
	for (const UEdGraphPin* OldPin : OldPins)
	{
		if (OldPin && OldPin->PinName == FragmentOutPinName())
		{
			if (OldPin->PinType.PinSubCategoryObject.IsValid())
			{
				OldFragmentStruct = Cast<UScriptStruct>(OldPin->PinType.PinSubCategoryObject.Get());
			}
			break;
		}
	}

	// Fallback to the type selection pin if the data pin didn't have a type
	if (!OldFragmentStruct)
	{
		OldFragmentStruct = GetFragmentStructFromOldPins(OldPins);
	}

	// Apply the found struct to the new FragmentType pin
	if (OldFragmentStruct)
	{
		if (UEdGraphPin* FragmentTypePin = FindPin(FragmentTypePinName()))
		{
			FragmentTypePin->DefaultObject = OldFragmentStruct;
		}
	}
}

void UK2Node_GetMassFragment::PostReconstructNode()
{
	Super::PostReconstructNode();
	UpdateDataSourceType();
	OnFragmentTypeChanged();
}

//———————— Pin.ValueChange																							————

void UK2Node_GetMassFragment::PinDefaultValueChanged(UEdGraphPin* Pin)
{
	Super::PinDefaultValueChanged(Pin);
	if (Pin && Pin->PinName == FragmentTypePinName())
	{
		OnFragmentTypeChanged();
	}
}

//———————— Pin.Connection																							————

bool UK2Node_GetMassFragment::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	// Restrict the DataSource pin to FEntityHandle or FEntityTemplateData connections | 限制DataSource引脚只能连接FEntityHandle或FEntityTemplateData
	if (MyPin && MyPin->PinName == DataSourcePinName())
	{
		// Disallow connecting to Wildcard | 不允许连接到Wildcard
		if (OtherPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			OutReason = TEXT("DataSource cannot connect to Wildcard. It must be either FEntityHandle or FEntityTemplateData.");
			return true;
		}

		// Check whether it is a valid struct type | 检查是否为有效的结构体类型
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
			// Not a struct type, reject the connection | 不是结构体类型，拒绝连接
			OutReason = TEXT("DataSource must be either FEntityHandle or FEntityTemplateData.");
			return true;
		}
	}

	// Restrict the FragmentType pin to valid Fragment structs | 限制FragmentType引脚只能连接有效的Fragment结构体
	if (MyPin && MyPin->PinName == FragmentTypePinName())
	{
		if (const UScriptStruct* PinStruct = Cast<UScriptStruct>(OtherPin->PinType.PinSubCategoryObject.Get()))
		{
			if (!IsValidFragmentStruct(PinStruct))
			{
				OutReason = TEXT("The provided struct must be a valid Mass struct for this node.");
				return true;
			}
		}
	}

	// Restrict the FragmentOut pin: when FragmentType is None, only 4 specific Fragment types may connect | 限制FragmentOut引脚：当FragmentType为None时，只能连接4种特定的Fragment类型
	if (MyPin && MyPin->PinName == FragmentOutPinName())
	{
		// Check whether the FragmentType pin is None | 检查FragmentType引脚是否为None
		UScriptStruct* CurrentFragmentType = GetFragmentStruct();
		if (!CurrentFragmentType)
		{
			// FragmentType is None, check the connected pin type | FragmentType为None，检查连接的引脚类型
			if (OtherPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
			{
				// Disallow connecting to Wildcard | 不允许连接到Wildcard
				OutReason = TEXT("OutFragment cannot connect to Wildcard when FragmentType is None. Please select a specific Fragment type first.");
				return true;
			}

			// Check whether it is a struct type | 检查是否为结构体类型
			if (const UScriptStruct* PinStruct = Cast<UScriptStruct>(OtherPin->PinType.PinSubCategoryObject.Get()))
			{
				// Check whether it is a valid Fragment type | 检查是否是有效的Fragment类型
				if (!IsValidFragmentStruct(PinStruct))
				{
					OutReason = TEXT("OutFragment must be one of: FMassFragment, FMassChunkFragment, FMassSharedFragment, or FMassConstSharedFragment.");
					return true;
				}
			}
			else
			{
				// Not a struct type, reject the connection | 不是结构体类型，拒绝连接
				OutReason = TEXT("OutFragment must be a valid Mass Fragment struct type.");
				return true;
			}
		}
	}

	return Super::IsConnectionDisallowed(MyPin, OtherPin, OutReason);
}

void UK2Node_GetMassFragment::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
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
				// Connected: sync the type (keep the reference flag) | 有连接，同步类型（保持引用标志）
				UEdGraphPin* LinkedPin = DataSourcePin->LinkedTo[0];
				if (LinkedPin && LinkedPin->PinType.PinSubCategoryObject.IsValid())
				{
					DataSourcePin->PinType = LinkedPin->PinType;
					DataSourcePin->PinType.bIsReference = true;
				}
			}
			else
			{
				// Disconnected: restore Wildcard (keep the reference flag) | 断开连接，恢复为Wildcard（保持引用标志）
				DataSourcePin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
				DataSourcePin->PinType.PinSubCategoryObject = nullptr;
				DataSourcePin->PinType.bIsReference = true;
			}

			// Update the cached type | 更新缓存的类型
			UpdateDataSourceType();
			GetGraph()->NotifyNodeChanged(this);
		}
	}

	// When the FragmentType pin connection changes, update the Fragment output pin type | 当FragmentType引脚连接改变时，更新Fragment输出引脚类型
	if (Pin && Pin->PinName == FragmentTypePinName())
	{
		if (Pin->LinkedTo.Num() == 0)
		{
			OnFragmentTypeChanged();
		}
	}

	// When the FragmentOut pin connection changes, auto-update FragmentType (if currently None) | 当FragmentOut引脚连接改变时，自动更新FragmentType（如果当前为None）
	if (Pin && Pin->PinName == FragmentOutPinName())
	{
		UEdGraphPin* FragmentOutPin = FindPin(FragmentOutPinName());
		UEdGraphPin* FragmentTypePin = FindPin(FragmentTypePinName());

		if (FragmentOutPin && FragmentTypePin)
		{
			if (FragmentOutPin->LinkedTo.Num() > 0)
			{
				// Connected: check whether FragmentType is None | 有连接，检查FragmentType是否为None
				UScriptStruct* CurrentFragmentType = GetFragmentStruct();
				if (!CurrentFragmentType)
				{
					// FragmentType is None: take the type from the connected pin and update | FragmentType为None，从连接的引脚获取类型并更新
					UEdGraphPin* LinkedPin = FragmentOutPin->LinkedTo[0];
					if (LinkedPin && LinkedPin->PinType.PinSubCategoryObject.IsValid())
					{
						if (UScriptStruct* ConnectedStruct = Cast<UScriptStruct>(LinkedPin->PinType.PinSubCategoryObject.Get()))
						{
							if (IsValidFragmentStruct(ConnectedStruct))
							{
								// Update the FragmentType pin and FragmentOut pin types (keep by-reference) | 更新FragmentType引脚和FragmentOut引脚的类型（保持引用类型）
								FragmentTypePin->DefaultObject = ConnectedStruct;
								FragmentOutPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
								FragmentOutPin->PinType.PinSubCategoryObject = ConnectedStruct;
								FragmentOutPin->PinType.bIsReference = true;

								// Fire the fragment type changed event | 触发Fragment类型改变事件
								if (FragmentTypePin->GetOwningNode())
								{
									FragmentTypePin->GetOwningNode()->PinDefaultValueChanged(FragmentTypePin);
								}
							}
						}
					}
				}
				else
				{
					// FragmentType is not None: sync the FragmentOut pin type (keep by-reference) | FragmentType不为None，同步FragmentOut引脚类型（保持引用类型）
					if (FragmentOutPin->PinType.PinSubCategoryObject != CurrentFragmentType)
					{
						FragmentOutPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
						FragmentOutPin->PinType.PinSubCategoryObject = CurrentFragmentType;
						FragmentOutPin->PinType.bIsReference = true;
					}
				}
			}
			else
			{
				// Disconnected: restore FragmentOut to Wildcard (when FragmentType is None; keep by-reference) | 断开连接，FragmentOut恢复为Wildcard（如果FragmentType为None，保持引用类型）
				UScriptStruct* CurrentFragmentType = GetFragmentStruct();
				if (!CurrentFragmentType && FragmentOutPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard)
				{
					FragmentOutPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
					FragmentOutPin->PinType.PinSubCategoryObject = nullptr;
					FragmentOutPin->PinType.bIsReference = true;
					GetGraph()->NotifyNodeChanged(this);
				}
			}
		}
	}
}

//================ DataSource.Access																			========

void UK2Node_GetMassFragment::UpdateDataSourceType()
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

//================ Fragment.Access																				========

void UK2Node_GetMassFragment::OnFragmentTypeChanged()
{
	UEdGraphPin* FragmentOutPin = FindPin(FragmentOutPinName());
	UScriptStruct* SelectedStruct = GetFragmentStruct();

	bool bPinTypeChanged = false;

	// In get-member mode, update StructMemberReference and call OnMemberReferenceChanged | 如果是获取成员模式，更新StructMemberReference并调用OnMemberReferenceChanged
	if (bGetMember)
	{
		// Sync StructType into StructMemberReference | 同步StructType到StructMemberReference
		if (StructMemberReference.StructType != SelectedStruct)
		{
			StructMemberReference.StructType = SelectedStruct;

			// Validate that existing MemberPaths are still valid in the new struct | 验证现有的MemberPaths是否在新结构体中有效
			if (SelectedStruct)
			{
				TArray<FString> ValidPaths;
				for (const FString& Path : StructMemberReference.MemberPaths)
				{
					FProperty* Property = StructMemberHelper::FindPropertyByRecursivePath(SelectedStruct, Path);
					if (Property)
					{
						ValidPaths.Add(Path);
					}
				}

				// If any path is invalid, update MemberPaths | 如果有路径无效，更新MemberPaths
				if (ValidPaths.Num() != StructMemberReference.MemberPaths.Num())
				{
					StructMemberReference.MemberPaths = ValidPaths;
				}
			}
			else
			{
				// SelectedStruct is None: clear MemberPaths | SelectedStruct为None，清空MemberPaths
				StructMemberReference.MemberPaths.Empty();
			}

			// Update the member output pins | 更新成员输出引脚
			OnMemberReferenceChanged();
			bPinTypeChanged = true;
		}

		// Standard mode should not have a FragmentOut pin; make sure it is hidden | 标准模式下不应该有FragmentOut引脚，确保隐藏
		if (FragmentOutPin)
		{
			if (!FragmentOutPin->bHidden)
			{
				FragmentOutPin->bHidden = true;
				FragmentOutPin->BreakAllPinLinks();
				bPinTypeChanged = true;
			}
		}
	}
	else
	{
		// Standard mode: handle the FragmentOut pin | 标准模式：处理FragmentOut引脚

		// When FragmentType is None, break links and hide the FragmentOut pin | 当FragmentType为None时，断开并隐藏FragmentOut引脚
		if (!SelectedStruct)
		{
			if (FragmentOutPin)
			{
				// Break all links | 断开所有连接
				if (FragmentOutPin->LinkedTo.Num() > 0)
				{
					FragmentOutPin->BreakAllPinLinks();
					bPinTypeChanged = true;
				}

				// Hide the pin | 隐藏引脚
				if (!FragmentOutPin->bHidden)
				{
					FragmentOutPin->bHidden = true;
					bPinTypeChanged = true;
				}

				// Restore to Wildcard (keep by-reference) | 恢复为Wildcard（保持引用类型）
				if (FragmentOutPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard)
				{
					FragmentOutPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
					FragmentOutPin->PinType.PinSubCategoryObject = nullptr;
					FragmentOutPin->PinType.bIsReference = true;
					bPinTypeChanged = true;
				}
			}
		}
		else if (FragmentOutPin && IsValidFragmentStruct(SelectedStruct))
		{
			// FragmentType is not None: unhide and update the FragmentOut pin type | FragmentType不为None，显示并更新FragmentOut引脚类型

			// [FIX] CHECK SPLIT STATUS
			// Only unhide if it's currently hidden AND it is NOT split (SubPins is empty).
			// If SubPins > 0, the pin was split by user and should remain hidden.
			if (FragmentOutPin->bHidden && FragmentOutPin->SubPins.Num() == 0)
			{
				FragmentOutPin->bHidden = false;
				bPinTypeChanged = true;
			}

			// Update the pin type (keep by-reference) | 更新引脚类型（保持引用类型）
			if (FragmentOutPin->PinType.PinSubCategoryObject != SelectedStruct)
			{
				// Check for a link and whether it is legal (structs must match) | 检查是否有连接，以及连接是否合法（结构体一致）
				bool bShouldBreakLinks = false;
				if (FragmentOutPin->LinkedTo.Num() > 0)
				{
					// Check whether the connected pin type matches the new SelectedStruct | 检查连接的引脚类型是否与新的SelectedStruct一致
					UEdGraphPin* LinkedPin = FragmentOutPin->LinkedTo[0];
					if (LinkedPin && LinkedPin->PinType.PinSubCategoryObject.IsValid())
					{
						UScriptStruct* LinkedStruct = Cast<UScriptStruct>(LinkedPin->PinType.PinSubCategoryObject.Get());
						// Break the link only if the connected struct differs from the new one | 如果连接的结构体与新的结构体不一致，才断开连接
						if (LinkedStruct != SelectedStruct)
						{
							bShouldBreakLinks = true;
						}
					}
					else
					{
						// Connected pin type invalid, break the link | 连接的引脚类型无效，断开连接
						bShouldBreakLinks = true;
					}
				}

				// Break links only when needed | 只有在需要时才断开连接
				if (bShouldBreakLinks)
				{
					FragmentOutPin->BreakAllPinLinks();
					bPinTypeChanged = true;
				}

				FragmentOutPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
				FragmentOutPin->PinType.PinSubCategoryObject = SelectedStruct;
				FragmentOutPin->PinType.bIsReference = true;
				bPinTypeChanged = true;
			}
		}
	}

	if (bPinTypeChanged)
	{
		GetGraph()->NotifyNodeChanged(this);
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(GetBlueprint());
	}
}

bool UK2Node_GetMassFragment::IsValidFragmentStruct(const UScriptStruct* Struct) const
{
	if (!Struct)
	{
		return false;
	}

	// Check whether it is one of the 4 allowed Mass Fragment types | 检查是否是 4 种允许的 Mass Fragment 类型之一
	const bool bIsMassFragment = Struct->IsChildOf(FMassFragment::StaticStruct());
	const bool bIsChunkFragment = Struct->IsChildOf(FMassChunkFragment::StaticStruct());
	const bool bIsSharedFragment = Struct->IsChildOf(FMassSharedFragment::StaticStruct());
	const bool bIsConstSharedFragment = Struct->IsChildOf(FMassConstSharedFragment::StaticStruct());

	return bIsMassFragment || bIsChunkFragment || bIsSharedFragment || bIsConstSharedFragment;
}

UScriptStruct* UK2Node_GetMassFragment::GetFragmentStruct() const
{
	UEdGraphPin* FragmentTypePin = FindPin(FragmentTypePinName());
	if (FragmentTypePin && FragmentTypePin->DefaultObject != nullptr && FragmentTypePin->LinkedTo.Num() == 0)
	{
		return Cast<UScriptStruct>(FragmentTypePin->DefaultObject);
	}
	return nullptr;
}

UScriptStruct* UK2Node_GetMassFragment::GetFragmentStructFromOldPins(const TArray<UEdGraphPin*>& OldPins) const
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

//================ Member.Access																				========

void UK2Node_GetMassFragment::OnMemberReferenceChanged()
{
	if (!bGetMember)
	{
		return;  // Not in get-member mode, nothing to do | 非获取成员模式，不处理
	}

	UScriptStruct* FragmentStruct = GetFragmentStruct();

	// Sync the StructType of StructMemberReference | 同步StructMemberReference的StructType
	if (StructMemberReference.StructType != FragmentStruct)
	{
		StructMemberReference.StructType = FragmentStruct;
	}

	// Save all output pin connections before deleting the pins | 在删除引脚之前，保存所有输出引脚的连接信息
	TMap<FName, TArray<UEdGraphPin*>> OldPinConnections;
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin && Pin->Direction == EGPD_Output && Pin->LinkedTo.Num() > 0)
		{
			OldPinConnections.Add(Pin->PinName, Pin->LinkedTo);
		}
	}

	// Remove all output pins (they are recreated in the correct order) | 移除所有输出引脚（我们会按正确顺序重新创建）
	TArray<UEdGraphPin*> OutputPinsToRemove;
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin && Pin->Direction == EGPD_Output)
		{
			OutputPinsToRemove.Add(Pin);
		}
	}

	for (UEdGraphPin* Pin : OutputPinsToRemove)
	{
		Pin->BreakAllPinLinks();
		Pins.Remove(Pin);
	}

	bool bPinTypeChanged = (OutputPinsToRemove.Num() > 0);

	// Sort member paths by offset and create the pins | 按偏移量排序成员路径并创建引脚
	if (StructMemberReference.IsValid() && FragmentStruct)
	{
		// Build an array of path and offset-index pairs | 创建路径和偏移索引的配对数组
		TArray<TPair<FString, TArray<int32>>> PathsWithOffsets;

		for (const FString& MemberPath : StructMemberReference.MemberPaths)
		{
			TArray<int32> OffsetIndices = StructMemberHelper::GetMemberOffsetIndices(FragmentStruct, MemberPath);
			if (OffsetIndices.Num() > 0)
			{
				PathsWithOffsets.Add(TPair<FString, TArray<int32>>(MemberPath, OffsetIndices));
			}
		}

		// Sort by offset indices (depth-first) | 按偏移索引排序（深度优先）
		PathsWithOffsets.Sort([](const TPair<FString, TArray<int32>>& A, const TPair<FString, TArray<int32>>& B)
			{
				return StructMemberHelper::CompareOffsetIndices(A.Value, B.Value);
			});

		// Create the pins in sorted order | 按排序后的顺序创建引脚
		const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();

		for (const auto& Pair : PathsWithOffsets)
		{
			const FString& MemberPath = Pair.Key;
			FName PinName = OutputPinName(MemberPath);
			FProperty* Property = StructMemberHelper::FindPropertyByRecursivePath(FragmentStruct, MemberPath);

			if (!Property || !StructMemberHelper::CanCreatePinForProperty(Property))
			{
				continue;
			}

			FEdGraphPinType NewPinType;
			if (Schema->ConvertPropertyToPinType(Property, /*out*/ NewPinType))
			{
				// Create the new pin | 创建新引脚
				UEdGraphPin* NewPin = CreatePin(EGPD_Output, NewPinType.PinCategory, PinName);
				NewPin->PinType = NewPinType;
				NewPin->PinFriendlyName = FText::FromString(MemberPath);
				bPinTypeChanged = true;

				// Restore this pin's links (if the old pin had any) | 恢复该引脚的连接（如果旧引脚存在连接）
				if (TArray<UEdGraphPin*>* LinkedPins = OldPinConnections.Find(PinName))
				{
					for (UEdGraphPin* LinkedPin : *LinkedPins)
					{
						if (LinkedPin)
						{
							NewPin->MakeLinkTo(LinkedPin);
						}
					}
				}
			}
		}
	}

	// Notify node change and blueprint modification immediately | 立即通知节点变化和蓝图修改
	if (bPinTypeChanged || FragmentStruct)
	{
		// Force a refresh of the node display | 强制刷新节点显示
		GetGraph()->NotifyGraphChanged();

		// Notify the blueprint of a structural change | 通知蓝图结构变化
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(GetBlueprint());
	}
}

FName UK2Node_GetMassFragment::OutputPinName(const FString& MemberPath)
{
	// Replace dots in the path with underscores to avoid pin name conflicts | 将路径中的点号替换为下划线，避免引脚名称冲突
	FString SafeName = MemberPath.Replace(TEXT("."), TEXT("_"));
	return FName(*SafeName);
}

//================ Editor.PropertyChange																	========

void UK2Node_GetMassFragment::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = (PropertyChangedEvent.Property != nullptr) ? PropertyChangedEvent.Property->GetFName() : NAME_None;
	const FName MemberPropertyName = (PropertyChangedEvent.MemberProperty != nullptr) ? PropertyChangedEvent.MemberProperty->GetFName() : NAME_None;

	// Optional WorldContext pin toggled | 可选 WorldContext 引脚开关变化
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_GetMassFragment, bShowWorldContext))
	{
		// Surgical pin add/remove — mirrors the bDeferred pattern proven in this plugin | 外科手术式增删引脚 —— 复刻插件内已验证的 bDeferred 模式
		MassAPIWorldContext::SyncPinOn(this, bShowWorldContext);
		if (UEdGraph* Graph = GetGraph())
		{
			Graph->NotifyNodeChanged(this);
		}
	}

	// Check whether bGetMember changed | 检查是否是bGetMember发生了变化
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_GetMassFragment, bGetMember))
	{
		// Rebuild the node pins | 重建节点引脚
		ReconstructNode();
	}
	// Check whether StructMemberReference or one of its sub-properties changed | 检查是否是StructMemberReference或其子属性发生了变化
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_GetMassFragment, StructMemberReference) ||
		MemberPropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_GetMassFragment, StructMemberReference))
	{
		// Update the pins immediately | 立即更新引脚
		OnMemberReferenceChanged();
	}
}

//================ Blueprint.Integration																		========

void UK2Node_GetMassFragment::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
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

HNCH_StartExpandNode(UK2Node_GetMassFragment)

virtual void Compile() override
{
	// Update DataSourceType again before compiling to ensure the type is correct | 在编译前再次更新DataSourceType，确保类型正确
	OwnerNode->UpdateDataSourceType();

	if (OwnerNode->CachedDataSourceType == EMassFragmentSourceDataType::None)
	{
		CompilerContext.MessageLog.Error(TEXT("DataSource must be connected to either FEntityHandle or FEntityTemplateData. @@"), OwnerNode);
		return;
	}

	// Check whether FragmentType is None | 检查FragmentType是否为None
	UScriptStruct* FragmentStruct = OwnerNode->GetFragmentStruct();
	if (!FragmentStruct)
	{
		CompilerContext.MessageLog.Error(TEXT("FragmentType must be specified. Please select a valid Mass Fragment type. @@"), OwnerNode);
		return;
	}

	// Create the GetFragment function call node | 创建GetFragment函数调用节点
	UK2Node_CallFunction* GetterFunctionNode;
	FString GetterFunctionDataSourcePinName;

	switch (OwnerNode->CachedDataSourceType)
	{
	case EMassFragmentSourceDataType::EntityHandle:
		GetterFunctionNode = HNCH_SpawnFunctionNode(UMassAPIFuncLib, GetFragment_Entity_Unified);
		MASSAPI_LINK_WC(GetterFunctionNode);
		GetterFunctionDataSourcePinName = TEXT("EntityHandle");
		break;
	case EMassFragmentSourceDataType::EntityTemplateData:
		GetterFunctionNode = HNCH_SpawnFunctionNode(UMassAPIFuncLib, GetFragment_Template_Unified);
		MASSAPI_LINK_WC(GetterFunctionNode);
		GetterFunctionDataSourcePinName = TEXT("TemplateData");
		break;
	default:
		return;
	}

	// Connect the DataSource and FragmentType parameter pins | 连接DataSource和FragmentType参数引脚
	Link(ProxyPin(UK2Node_GetMassFragment::DataSourcePinName()), FunctionInputPin(GetterFunctionNode, GetterFunctionDataSourcePinName));
	Link(ProxyPin(UK2Node_GetMassFragment::FragmentTypePinName()), FunctionInputPin(GetterFunctionNode, TEXT("FragmentType")));

	// Let bGetMember decide the output handling | 根据bGetMember决定输出处理
	if (OwnerNode->bGetMember)
	{
		// Get-member mode: create a UK2Node_GetStructRecursiveMemberField node | 获取成员模式：创建UK2Node_GetStructRecursiveMemberField节点

		// Validate that MemberPaths are valid | 验证MemberPaths是否有效
		if (!OwnerNode->StructMemberReference.IsValid())
		{
			CompilerContext.MessageLog.Error(TEXT("No members selected. Please select members in the Details panel. @@"), OwnerNode);
			return;
		}

		// Create the UK2Node_GetStructRecursiveMemberField node | 创建UK2Node_GetStructRecursiveMemberField节点
		UK2Node_GetStructRecursiveMember* MemberNode = SpawnNode<UK2Node_GetStructRecursiveMember>();
		MemberNode->StructMemberReference.StructType = FragmentStruct;
		MemberNode->StructMemberReference.MemberPaths = OwnerNode->StructMemberReference.MemberPaths;
		MemberNode->AllocateDefaultPins();
		MemberNode->OnMemberReferenceChanged();  // Create output pins | 创建输出引脚

		// Link: GetFragment.OutFragment → MemberNode.Struct | 连接：GetFragment.OutFragment → MemberNode.Struct
		Link(NodePin(GetterFunctionNode, TEXT("OutFragment")), NodePin(MemberNode, TEXT("Struct")));

		// Move the original node's member output pin links onto MemberNode | 移动原始节点的成员输出引脚连接到MemberNode
		for (const FString& MemberPath : OwnerNode->StructMemberReference.MemberPaths)
		{
			FName PinName = UK2Node_GetMassFragment::OutputPinName(MemberPath);
			UEdGraphPin* OriginalOutputPin = ProxyPin(PinName);
			UEdGraphPin* MemberOutputPin = NodePin(MemberNode, PinName.ToString());

			if (OriginalOutputPin && MemberOutputPin)
			{
				Link(MemberOutputPin, OriginalOutputPin);
			}
		}
	}
	else
	{
		// Standard mode: output the Fragment reference directly | 标准模式：直接输出Fragment引用
		Link(NodePin(GetterFunctionNode, TEXT("OutFragment")), ProxyPin(UK2Node_GetMassFragment::FragmentOutPinName()));
	}
}

HNCH_EndExpandNode(UK2Node_GetMassFragment)

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————