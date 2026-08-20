/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#include "Slate/MassAPIPinFactory.h"

#if WITH_EDITOR
#include "Slate/SGraphPinMassAPI.h"
#include "OperationFragment/K2Node_SetMassFragment.h"
#include "OperationFragment/K2Node_GetMassFragment.h"
#include "OperationFragment/K2Node_RemoveMassFragment.h"
#include "OperationFragment/K2Node_HasMassFragment.h"
#include "MassAPIUncooked/Public/OperationTag/K2Node_AddMassTag.h"
#include "MassAPIUncooked/Public/OperationTag/K2Node_RemoveMassTag.h"
#include "MassAPIUncooked/Public/OperationTag/K2Node_HasMassTag.h"
#include "OperationFlag/K2Node_SetMassFlagByName.h"
#include "OperationFlag/K2Node_HasMassFlagByName.h"
#include "OperationFlag/K2Node_ClearMassFlagByName.h"
#include "OperationFlag/K2Node_MakeLiteralFlagName.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#if WITH_EDITOR

//================ Factory.Override																				========

TSharedPtr<SGraphPin> FMassAPIPinFactory::CreatePin(UEdGraphPin* InPin) const
{
	// Check for FName Flag pins on _ByName K2Nodes → dropdown selector | FName 旗标引脚 → 下拉选择器
	if (InPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Name)
	{
		if (InPin->PinName == TEXT("Flag"))
		{
			UObject* Outer = InPin->GetOuter();
			if (Outer && (Outer->IsA(UK2Node_SetMassFlagByName::StaticClass()) ||
						  Outer->IsA(UK2Node_HasMassFlagByName::StaticClass()) ||
						  Outer->IsA(UK2Node_ClearMassFlagByName::StaticClass())))
			{
				return SNew(SGraphPinFlagNameList, InPin);
			}
		}
		if (InPin->PinName == TEXT("Value"))
		{
			UObject* Outer = InPin->GetOuter();
			if (Outer && Outer->IsA(UK2Node_MakeLiteralFlagName::StaticClass()))
			{
				return SNew(SGraphPinFlagNameList, InPin);
			}
		}
	}

	// Check whether the pin type is Struct | 检查引脚类型是否为 Struct（结构体）
	if (InPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Struct)
	{
		// Check whether the pin subcategory is Self (the pin type itself is a type selector) | 检查引脚的子类别是否为 Self（即引脚类型本身是一个类型选择器）
		if (InPin->PinType.PinSubCategory == UEdGraphSchema_K2::PSC_Self)
		{
			// Check the pin's owning node | 检查引脚的拥有者节点
			UObject* Outer = InPin->GetOuter();

			// If this is the FragmentType pin of a UK2Node_SetMassFragment node | 如果是 UK2Node_SetMassFragment 节点的 FragmentType 引脚
			if (Outer && Outer->IsA(UK2Node_SetMassFragment::StaticClass()))
			{
				// Check whether the pin name is FragmentType | 检查引脚名称是否为 FragmentType
				if (InPin->PinName == TEXT("FragmentType"))
				{
					// Create and return the custom Fragment selector pin | 创建并返回自定义的 Fragment 选择器 Pin
					return SNew(SGraphPinMassFragmentType, InPin);
				}
			}

			// If this is the FragmentType pin of a UK2Node_GetMassFragment node | 如果是 UK2Node_GetMassFragment 节点的 FragmentType 引脚
			if (Outer && Outer->IsA(UK2Node_GetMassFragment::StaticClass()))
			{
				// Check whether the pin name is FragmentType | 检查引脚名称是否为 FragmentType
				if (InPin->PinName == TEXT("FragmentType"))
				{
					// Create and return the custom Fragment selector pin | 创建并返回自定义的 Fragment 选择器 Pin
					return SNew(SGraphPinMassFragmentType, InPin);
				}
			}

			// If this is the FragmentType pin of a UK2Node_RemoveMassFragment node | 如果是 UK2Node_RemoveMassFragment 节点的 FragmentType 引脚
			if (Outer && Outer->IsA(UK2Node_RemoveMassFragment::StaticClass()))
			{
				// Check whether the pin name is FragmentType | 检查引脚名称是否为 FragmentType
				if (InPin->PinName == TEXT("FragmentType"))
				{
					// Create and return the custom Fragment selector pin | 创建并返回自定义的 Fragment 选择器 Pin
					return SNew(SGraphPinMassFragmentType, InPin);
				}
			}

			// If this is the FragmentType pin of a UK2Node_HasMassFragment node | 如果是 UK2Node_HasMassFragment 节点的 FragmentType 引脚
			if (Outer && Outer->IsA(UK2Node_HasMassFragment::StaticClass()))
			{
				// Check whether the pin name is FragmentType | 检查引脚名称是否为 FragmentType
				if (InPin->PinName == TEXT("FragmentType"))
				{
					// Create and return the custom Fragment selector pin | 创建并返回自定义的 Fragment 选择器 Pin
					return SNew(SGraphPinMassFragmentType, InPin);
				}
			}

			// If this is the TagType pin of a UK2Node_AddMassTag node | 如果是 UK2Node_AddMassTag 节点的 TagType 引脚
			if (Outer && Outer->IsA(UK2Node_AddMassTag::StaticClass()))
			{
				// Check whether the pin name is TagType | 检查引脚名称是否为 TagType
				if (InPin->PinName == TEXT("TagType"))
				{
					// Create and return the custom Tag selector pin | 创建并返回自定义的 Tag 选择器 Pin
					return SNew(SGraphPinMassTagType, InPin);
				}
			}

			// If this is the TagType pin of a UK2Node_RemoveMassTag node | 如果是 UK2Node_RemoveMassTag 节点的 TagType 引脚
			if (Outer && Outer->IsA(UK2Node_RemoveMassTag::StaticClass()))
			{
				// Check whether the pin name is TagType | 检查引脚名称是否为 TagType
				if (InPin->PinName == TEXT("TagType"))
				{
					// Create and return the custom Tag selector pin | 创建并返回自定义的 Tag 选择器 Pin
					return SNew(SGraphPinMassTagType, InPin);
				}
			}

			// If this is the TagType pin of a UK2Node_HasMassTag node | 如果是 UK2Node_HasMassTag 节点的 TagType 引脚
			if (Outer && Outer->IsA(UK2Node_HasMassTag::StaticClass()))
			{
				// Check whether the pin name is TagType | 检查引脚名称是否为 TagType
				if (InPin->PinName == TEXT("TagType"))
				{
					// Create and return the custom Tag selector pin | 创建并返回自定义的 Tag 选择器 Pin
					return SNew(SGraphPinMassTagType, InPin);
				}
			}
		}
	}

	// No match — return nullptr and let other factories handle it | 不符合条件，返回 nullptr 让其他工厂处理
	return nullptr;
}

#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
