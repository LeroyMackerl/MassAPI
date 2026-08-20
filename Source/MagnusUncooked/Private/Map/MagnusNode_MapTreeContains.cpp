// Copyright 2026 Ember. All Rights Reserved.

#if WITH_EDITOR

#include "Map/MagnusNode_MapTreeContains.h"

// Editor
#include "EdGraphSchema_K2.h"

// Blueprint
#include "BlueprintActionDatabaseRegistrar.h"
#include "BlueprintNodeSpawner.h"
#include "SPinTypeSelector.h"
#include "Kismet2/BlueprintEditorUtils.h"

// Project
#include "NodeCompiler/Magnus_HyperNodeCompilerHandler.h"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Node.Configuration		 		 		 		 		 		 		 		 		 		 		 ========

//———————— Node.Appearance		 		 		 		 		 		 		 		 		 		 		 		 ————

FText UMagnusNode_MapTreeContains::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	switch (ContainerType)
	{
		case EMapTreeContainerType::NoContainer:
			return FText::FromString(TEXT("MapTreeContains"));
		case EMapTreeContainerType::Array:
			return FText::FromString(TEXT("ContainsItem-Array"));
		case EMapTreeContainerType::Map:
			return FText::FromString(TEXT("ContainsItem-Map"));
		case EMapTreeContainerType::Set:
			return FText::FromString(TEXT("ContainsItem-Set"));
		default:
			return FText::FromString(TEXT("MapTreeContains"));
	}
}

FText UMagnusNode_MapTreeContains::GetCompactNodeTitle() const
{
	if (ContainerType == EMapTreeContainerType::NoContainer)
	{
		return FText::FromString(TEXT("MAPTREE"));
	}
	return FText::FromString(TEXT("CONTAINS"));
}

FText UMagnusNode_MapTreeContains::GetTooltipText() const
{
	switch (ContainerType)
	{
		case EMapTreeContainerType::NoContainer:
			return FText::FromString(TEXT("Map tree operation node. Select container type in details panel."));
		case EMapTreeContainerType::Array:
			return FText::FromString(TEXT("Check if array in map struct value contains a item"));
		case EMapTreeContainerType::Map:
			return FText::FromString(TEXT("Check if map in map struct value contains a item"));
		case EMapTreeContainerType::Set:
			return FText::FromString(TEXT("Check if set in map struct value contains a item"));
		default:
			return FText::FromString(TEXT("Map tree operation"));
	}
}

FText UMagnusNode_MapTreeContains::GetMenuCategory() const
{
	return FText::FromString(TEXT("Utilities|Magnus"));
}

FSlateIcon UMagnusNode_MapTreeContains::GetIconAndTint(FLinearColor& OutColor) const
{
	static FSlateIcon Icon("EditorStyle", "GraphEditor.MakeMap_16x");
	return Icon;
}

TSharedPtr<SWidget> UMagnusNode_MapTreeContains::CreateNodeImage() const
{
	return SPinTypeSelector::ConstructPinTypeImage(FindPin(InputMapPinName()));
}

//================ Pin.Management		 		 		 		 		 		 		 		 		 		 		 ========

//———————— Pin.Construction		 		 		 		 		 		 		 		 		 		 		 		 ————

void UMagnusNode_MapTreeContains::AllocateDefaultPins()
{
	// Pure-function node, no exec pins needed | 纯函数节点不需要执行引脚

	// Create the TargetMap pin (present in every mode, including NoContainer) | 创建TargetMap引脚（所有模式都有，包括NoContainer）
	UEdGraphNode::FCreatePinParams PinParams;
	UEdGraphPin* MapPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, InputMapPinName(), PinParams);
	MapPin->PinType.ContainerType = EPinContainerType::Map;

	// In UE5.4, set the Map key/value types this way | 在UE5.4中，使用这种方式设置Map的键值类型
	FEdGraphTerminalType WildcardType;
	WildcardType.TerminalCategory = UEdGraphSchema_K2::PC_Wildcard;
	MapPin->PinType.PinValueType = WildcardType;
	MapPin->PinType.PinValueType.TerminalCategory = UEdGraphSchema_K2::PC_Wildcard;

	// Set the pin friendly name | 设置引脚友好名称
	MapPin->PinFriendlyName = FText::FromString(TEXT("Target"));

	// Create the data pins only in non-NoContainer modes | 只有在非NoContainer模式下才创建数据引脚
	if (ContainerType != EMapTreeContainerType::NoContainer)
	{
		// Create the Key input pin | 创建 Key 输入引脚
		UEdGraphPin* KeyPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, InputKeyPinName());
		KeyPin->PinType.ContainerType = EPinContainerType::None;
		KeyPin->PinFriendlyName = FText::FromString(TEXT("Key"));

		// Create the SubKey input pin (Map mode only) | 创建 SubKey 输入引脚（仅Map模式）
		if (ContainerType == EMapTreeContainerType::Map)
		{
			UEdGraphPin* SubKeyPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, InputSubKeyPinName());
			SubKeyPin->PinType.ContainerType = EPinContainerType::None;
			SubKeyPin->PinFriendlyName = FText::FromString(TEXT("SubKey"));
		}

		// Create the Value input pin (needed by all container types) | 创建 Value 输入引脚（所有容器类型都需要）
		UEdGraphPin* ValuePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, InputItemPinName());
		ValuePin->PinType.ContainerType = EPinContainerType::None;
		ValuePin->PinFriendlyName = FText::FromString(TEXT("Value"));
	}

	// Create the return value pin (bool) | 创建返回值引脚（bool类型）
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Boolean, OutputResultPinName());

	Super::AllocateDefaultPins();
}

//———————— Pin.Notify		 		 		 		 		 		 		 		 		 		 		 		 ————

void UMagnusNode_MapTreeContains::PinDefaultValueChanged(UEdGraphPin* Pin)
{
	Super::PinDefaultValueChanged(Pin);
	PropagatePinType();
}

void UMagnusNode_MapTreeContains::ReconstructNode()
{
	Super::ReconstructNode();
	PropagatePinType();
}

void UMagnusNode_MapTreeContains::PostReconstructNode()
{
	Super::PostReconstructNode();
	PropagatePinType();
}

void UMagnusNode_MapTreeContains::PinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::PinConnectionListChanged(Pin);

	// If the Map pin changed | 如果是 Map 引脚被改变
	if (Pin && Pin->PinName == InputMapPinName())
	{
		// If the Map pin has a connection | 如果 Map 引脚有连接
		if (Pin->LinkedTo.Num() > 0)
		{
			// Auto-set MemberReference.StructType | 自动设置 MemberReference.StructType
			const FEdGraphPinType& MapPinType = Pin->LinkedTo[0]->PinType;
			if (MapPinType.ContainerType == EPinContainerType::Map &&
				MapPinType.PinValueType.TerminalCategory == UEdGraphSchema_K2::PC_Struct)
			{
				UScriptStruct* StructType = Cast<UScriptStruct>(MapPinType.PinValueType.TerminalSubCategoryObject.Get());
				if (StructType)
				{
					// Set StructType (triggers the custom details panel update) | 设置 StructType（触发自定义面板更新）
					MemberReference.StructType = StructType;

					// If MemberReference already has a MemberPath, validate that it is still valid | 如果 MemberReference 已经有 MemberPath，验证它是否仍然有效
					if (!MemberReference.MemberPath.IsEmpty())
					{
						FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(
							MemberReference.StructType,
							MemberReference.MemberPath
						);

						// If the member cannot be found, clear MemberPath | 如果找不到该成员，清空 MemberPath
						if (!Property)
						{
							MemberReference.MemberPath.Empty();
							ContainerType = EMapTreeContainerType::NoContainer;
						}
					}
				}
			}
		}
		else
		{
			// If the Map pin has no connection, break the other pins and reset | 如果 Map 引脚没有连接，断开其他引脚并重置
			if (UEdGraphPin* KeyPin = FindPin(InputKeyPinName()))
			{
				KeyPin->BreakAllPinLinks();
			}

			if (UEdGraphPin* SubKeyPin = FindPin(InputSubKeyPinName()))
			{
				SubKeyPin->BreakAllPinLinks();
			}

			if (UEdGraphPin* ValuePin = FindPin(InputItemPinName()))
			{
				ValuePin->BreakAllPinLinks();
			}

			// Reset MemberReference | 重置 MemberReference
			MemberReference.Reset();
			ContainerType = EMapTreeContainerType::NoContainer;
		}
	}

	// Update pin types | 更新引脚类型
	PropagatePinType();
}

void UMagnusNode_MapTreeContains::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::NotifyPinConnectionListChanged(Pin);
	PropagatePinType();
}

//———————— Pin.Connection		 		 		 		 		 		 		 		 		 		 		 		 ————

bool UMagnusNode_MapTreeContains::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	// Validate the arguments first | 先检查参数有效性
	if (!MyPin || !OtherPin)
	{
		return false;
	}

	// If it is the Map pin, run the Map-related checks | 如果是 Map 引脚，执行 Map 相关的检查
	if (MyPin->PinName == InputMapPinName())
	{
		// Map type check | Map 类型检查
		if (OtherPin->PinType.ContainerType != EPinContainerType::Map)
		{
			OutReason = TEXT("Target pin must be a Map type | 目标引脚必须是Map类型");
			return true;
		}

		// Value type check | Value 类型检查
		if (OtherPin->PinType.PinValueType.TerminalCategory != UEdGraphSchema_K2::PC_Struct)
		{
			OutReason = TEXT("Map Value must be a struct type | Map的Value必须是结构体类型");
			return true;
		}

		// Struct member check (only checked in non-NoContainer modes) | 结构体成员检查（仅在非NoContainer模式下检查）
		if (ContainerType != EMapTreeContainerType::NoContainer)
		{
			if (const UScriptStruct* StructType = Cast<UScriptStruct>(OtherPin->PinType.PinValueType.TerminalSubCategoryObject.Get()))
			{
				// New version: check whether the struct has at least one container member of the matching type | 新版本：检查结构体中是否至少有一个匹配类型的容器成员
				bool bHasValidMember = false;

				for (TFieldIterator<FProperty> PropIt(StructType); PropIt; ++PropIt)
				{
					FProperty* Property = *PropIt;
					bool bIsValidType = false;

					switch (ContainerType)
					{
						case EMapTreeContainerType::Array:
							bIsValidType = Property->IsA<FArrayProperty>();
							break;
						case EMapTreeContainerType::Map:
							bIsValidType = Property->IsA<FMapProperty>();
							break;
						case EMapTreeContainerType::Set:
							bIsValidType = Property->IsA<FSetProperty>();
							break;
						case EMapTreeContainerType::NoContainer:
							// NoContainer mode should not reach this branch, but this avoids a compile warning | NoContainer 模式不应该进入这个分支，但为了避免编译警告
							bIsValidType = false;
							break;
					}

					if (bIsValidType)
					{
						bHasValidMember = true;
						break;
					}
				}

				if (!bHasValidMember)
				{
					switch (ContainerType)
					{
						case EMapTreeContainerType::Array:
							OutReason = TEXT("Struct must contain at least one Array member | 结构体中必须包含至少一个Array类型的成员");
							break;
						case EMapTreeContainerType::Map:
							OutReason = TEXT("Struct must contain at least one Map member | 结构体中必须包含至少一个Map类型的成员");
							break;
						case EMapTreeContainerType::Set:
							OutReason = TEXT("Struct must contain at least one Set member | 结构体中必须包含至少一个Set类型的成员");
							break;
						case EMapTreeContainerType::NoContainer:
							// NoContainer mode should not reach this branch | NoContainer 模式不应该进入这个分支
							OutReason = TEXT("No container type selected | 未选择容器类型");
							break;
					}
					return true;
				}
			}
		}
		return false;
	}

	// If it is a Key, SubKey or Value pin, check whether the Map pin is connected | 如果是 Key、SubKey 或 Value 引脚，检查 Map 是否已连接
	if (MyPin->PinName == InputKeyPinName() || MyPin->PinName == InputSubKeyPinName() || MyPin->PinName == InputItemPinName())
	{
		UEdGraphPin* MapPin = FindPin(InputMapPinName());
		// Make sure MapPin exists | 确保 MapPin 存在
		if (!MapPin)
		{
			return true; // If MapPin does not exist, disallow the connection | 如果 MapPin 不存在，禁止连接
		}

		// Check whether the Map pin is connected | 检查 Map 是否已连接
		bool bMapConnected = MapPin->LinkedTo.Num() > 0;

		// If the Map pin is unconnected, disallow connecting Key, SubKey and Value | 如果 Map 未连接，禁止连接 Key、SubKey 和 Value
		if (!bMapConnected)
		{
			OutReason = TEXT("Connect the Map pin first | 必须先连接Map引脚");
			return true;
		}

		// If it is the Key pin | 如果是 Key 引脚
		if (MyPin->PinName == InputKeyPinName())
		{
			// Map connected: check the type match | Map 已连接，检查类型匹配
			FEdGraphPinType KeyType = GetKeyPinType();
			if (KeyType.PinCategory != UEdGraphSchema_K2::PC_Wildcard &&
				KeyType.PinCategory != OtherPin->PinType.PinCategory)
			{
				OutReason = TEXT("Key type mismatch | Key类型不匹配");
				return true;
			}
		}

		// If it is the SubKey pin | 如果是 SubKey 引脚
		if (MyPin->PinName == InputSubKeyPinName())
		{
			// Map connected: check the type match | Map 已连接，检查类型匹配
			FEdGraphPinType SubKeyType = GetSubKeyPinType();
			if (SubKeyType.PinCategory != UEdGraphSchema_K2::PC_Wildcard &&
				SubKeyType.PinCategory != OtherPin->PinType.PinCategory)
			{
				OutReason = TEXT("SubKey type mismatch | SubKey类型不匹配");
				return true;
			}
		}

		// If it is the Value pin | 如果是 Value 引脚
		if (MyPin->PinName == InputItemPinName())
		{
			FEdGraphPinType ValueType = GetItemPinType();
			if (ValueType.PinCategory != UEdGraphSchema_K2::PC_Wildcard &&
				ValueType.PinCategory != OtherPin->PinType.PinCategory)
			{
				OutReason = TEXT("Value type mismatch | Value类型不匹配");
				return true;
			}
		}
	}

	return false;
}

//———————— Pin.Refresh		 		 		 		 		 		 		 		 		 		 		 		 ————

FEdGraphPinType UMagnusNode_MapTreeContains::GetKeyPinType() const
{
	FEdGraphPinType PinType;
	PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;

	// Get the Map pin | 获取Map引脚
	UEdGraphPin* MapPin = FindPin(InputMapPinName());
	if (MapPin && MapPin->LinkedTo.Num() > 0)
	{
		// Take the type info from the connected Map pin | 从连接的Map引脚获取类型信息
		const FEdGraphPinType& MapPinType = MapPin->LinkedTo[0]->PinType;
		if (MapPinType.ContainerType == EPinContainerType::Map)
		{
			// Set it directly from the Map key type (KeyPinType) | 直接使用Map的键类型（KeyPinType）来设置
			PinType.PinCategory = MapPinType.PinCategory;
			PinType.PinSubCategory = MapPinType.PinSubCategory;
			PinType.PinSubCategoryObject = MapPinType.PinSubCategoryObject;
			PinType.ContainerType = EPinContainerType::None;
		}
	}

	return PinType;
}

FEdGraphPinType UMagnusNode_MapTreeContains::GetSubKeyPinType() const
{
	FEdGraphPinType PinType;
	PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;

	// If MemberReference is valid, use it to find the property | 如果 MemberReference 有效，使用它来查找属性
	if (MemberReference.IsValid())
	{
		// Use StructMemberHelper to find the property | 使用 StructMemberHelper 查找属性
		FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(
			MemberReference.StructType,
			MemberReference.MemberPath
		);

		// If found and it is a Map property, take its Key type | 如果找到了且是Map属性，获取其Key类型
		if (Property && Property->IsA<FMapProperty>())
		{
			if (FMapProperty* MapProperty = CastField<FMapProperty>(Property))
			{
				const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();
				Schema->ConvertPropertyToPinType(MapProperty->KeyProp, PinType);
			}
		}
	}

	return PinType;
}

FEdGraphPinType UMagnusNode_MapTreeContains::GetItemPinType() const
{
	FEdGraphPinType PinType;
	PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;

	// If MemberReference is valid, use it to find the property | 如果 MemberReference 有效，使用它来查找属性
	if (MemberReference.IsValid())
	{
		// Use StructMemberHelper to find the property | 使用 StructMemberHelper 查找属性
		FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(
			MemberReference.StructType,
			MemberReference.MemberPath
		);

		if (Property)
		{
			const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();

			// Get the inner element type based on the container type | 根据容器类型获取内部元素类型
			if (ContainerType == EMapTreeContainerType::Array && Property->IsA<FArrayProperty>())
			{
				if (FArrayProperty* ArrayProperty = CastField<FArrayProperty>(Property))
				{
					Schema->ConvertPropertyToPinType(ArrayProperty->Inner, PinType);
				}
			}
			else if (ContainerType == EMapTreeContainerType::Map && Property->IsA<FMapProperty>())
			{
				if (FMapProperty* MapProperty = CastField<FMapProperty>(Property))
				{
					Schema->ConvertPropertyToPinType(MapProperty->ValueProp, PinType);
				}
			}
			else if (ContainerType == EMapTreeContainerType::Set && Property->IsA<FSetProperty>())
			{
				if (FSetProperty* SetProperty = CastField<FSetProperty>(Property))
				{
					Schema->ConvertPropertyToPinType(SetProperty->ElementProp, PinType);
				}
			}
		}
	}

	return PinType;
}

void UMagnusNode_MapTreeContains::PropagatePinType()
{
	UEdGraphPin* MapPin = FindPin(InputMapPinName());
	UEdGraphPin* KeyPin = FindPin(InputKeyPinName());
	UEdGraphPin* SubKeyPin = FindPin(InputSubKeyPinName());
	UEdGraphPin* ValuePin = FindPin(InputItemPinName());

	// If the Map pin has a connection | 如果 Map 引脚有连接
	if (MapPin && MapPin->LinkedTo.Num() > 0)
	{
		const FEdGraphPinType& MapPinType = MapPin->LinkedTo[0]->PinType;
		if (MapPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			MapPin->PinType = MapPinType;
		}

		// Use GetKeyPinType and GetItemPinType to obtain the types | 使用GetKeyPinType和GetItemPinType获取类型
		if (KeyPin && KeyPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			KeyPin->PinType = GetKeyPinType();
		}

		if (SubKeyPin && SubKeyPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			SubKeyPin->PinType = GetSubKeyPinType();
		}

		if (ValuePin && ValuePin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			ValuePin->PinType = GetItemPinType();
		}
	}
	else
	{
		// Reset to the Wildcard type | 重置为Wildcard类型
		if (MapPin)
		{
			MapPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			MapPin->PinType.ContainerType = EPinContainerType::Map;

			// Important: reset the Map key/value types | 重要：重置Map的键值类型
			FEdGraphTerminalType WildcardTerminal;
			WildcardTerminal.TerminalCategory = UEdGraphSchema_K2::PC_Wildcard;
			MapPin->PinType.PinValueType = WildcardTerminal;

			// Clear any leftover type info | 清除可能残留的类型信息
			MapPin->PinType.PinSubCategoryObject = nullptr;
			MapPin->PinType.PinSubCategory = NAME_None;
		}

		if (KeyPin)
		{
			KeyPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			KeyPin->PinType.ContainerType = EPinContainerType::None;
			KeyPin->PinType.PinSubCategoryObject = nullptr;
			KeyPin->PinType.PinSubCategory = NAME_None;
		}

		if (SubKeyPin)
		{
			SubKeyPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			SubKeyPin->PinType.ContainerType = EPinContainerType::None;
			SubKeyPin->PinType.PinSubCategoryObject = nullptr;
			SubKeyPin->PinType.PinSubCategory = NAME_None;
		}

		if (ValuePin)
		{
			ValuePin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			ValuePin->PinType.ContainerType = EPinContainerType::None;
			ValuePin->PinType.PinSubCategoryObject = nullptr;
			ValuePin->PinType.PinSubCategory = NAME_None;
		}
	}

	GetGraph()->NotifyGraphChanged();
}

//================ Container.Type.Management		 		 		 		 		 		 		 		 		 		 ========

//———————— Property.Change		 		 		 		 		 		 		 		 		 		 		 		 ————

void UMagnusNode_MapTreeContains::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.Property)
	{
		FName PropertyName = PropertyChangedEvent.Property->GetFName();

		// Get the top-level property name (used to detect sub-property changes of MemberReference) | 获取顶层属性名（用于检测 MemberReference 的子属性变化）
		FName MemberPropertyName = NAME_None;
		if (PropertyChangedEvent.MemberProperty)
		{
			MemberPropertyName = PropertyChangedEvent.MemberProperty->GetFName();
		}

		// If the ContainerType property was modified | 如果修改的是ContainerType属性
		if (PropertyName == GET_MEMBER_NAME_CHECKED(UMagnusNode_MapTreeContains, ContainerType))
		{
			// When switching to NoContainer, break the non-Map pins | 如果切换到NoContainer，需要断开非Map引脚
			if (ContainerType == EMapTreeContainerType::NoContainer)
			{
				if (UEdGraphPin* KeyPin = FindPin(InputKeyPinName()))
				{
					KeyPin->BreakAllPinLinks();
				}
				if (UEdGraphPin* SubKeyPin = FindPin(InputSubKeyPinName()))
				{
					SubKeyPin->BreakAllPinLinks();
				}
				if (UEdGraphPin* ValuePin = FindPin(InputItemPinName()))
				{
					ValuePin->BreakAllPinLinks();
				}
			}

			// Reset MemberReference (the container type changed, the previous member may no longer apply) | 重置MemberReference（容器类型变了，之前的成员可能不适用）
			MemberReference.Reset();

			// Rebuild the node | 重建节点
			ReconstructNode();
		}

		// If a sub-property of MemberReference was modified (MemberPath or StructType) | 如果修改的是MemberReference的子属性（MemberPath 或 StructType）
		// or the top-level property is MemberReference | 或者顶层属性是 MemberReference
		bool bIsMemberReferenceChanged =
			(MemberPropertyName == GET_MEMBER_NAME_CHECKED(UMagnusNode_MapTreeContains, MemberReference)) ||
			(PropertyName == GET_MEMBER_NAME_CHECKED(FStructMemberReference, MemberPath)) ||
			(PropertyName == GET_MEMBER_NAME_CHECKED(FStructMemberReference, StructType));

		if (bIsMemberReferenceChanged)
		{
			// Auto-detect ContainerType | 自动检测 ContainerType
			if (MemberReference.IsValid())
			{
				// Use StructMemberHelper to find the property | 使用 StructMemberHelper 查找属性
				FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(
					MemberReference.StructType,
					MemberReference.MemberPath
				);

				if (Property)
				{
					// Matching member found: auto-detect its type | 找到匹配的成员，自动检测其类型
					if (Property->IsA<FArrayProperty>())
					{
						ContainerType = EMapTreeContainerType::Array;
					}
					else if (Property->IsA<FMapProperty>())
					{
						ContainerType = EMapTreeContainerType::Map;
					}
					else if (Property->IsA<FSetProperty>())
					{
						ContainerType = EMapTreeContainerType::Set;
					}
					else
					{
						ContainerType = EMapTreeContainerType::NoContainer;
					}

					// Rebuild the node to apply the new ContainerType | 重建节点以应用新的ContainerType
					ReconstructNode();
				}
				else
				{
					// Safety check: if no matching member was found, set NoContainer | 安全检查：如果没有找到匹配的成员，设置为NoContainer
					ContainerType = EMapTreeContainerType::NoContainer;
					ReconstructNode();
				}
			}
			else
			{
				// MemberReference invalid: reset to NoContainer | MemberReference无效，重置为NoContainer
				if (ContainerType != EMapTreeContainerType::NoContainer)
				{
					ContainerType = EMapTreeContainerType::NoContainer;
					ReconstructNode();
				}
			}

			// Refresh the pin types | 刷新引脚类型
			PropagatePinType();
			GetGraph()->NotifyGraphChanged();
		}
	}
}

//================ Blueprint.Integration		 		 		 		 		 		 		 		 		 		 		 ========

//———————— Blueprint.Menu		 		 		 		 		 		 		 		 		 		 		 		 ————

void UMagnusNode_MapTreeContains::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
{
	UClass* ActionKey = GetClass();
	if (ActionRegistrar.IsOpenForRegistration(ActionKey))
	{
		UBlueprintNodeSpawner* NodeSpawner = UBlueprintNodeSpawner::Create(GetClass());
		check(NodeSpawner != nullptr);

		ActionRegistrar.AddBlueprintAction(ActionKey, NodeSpawner);
	}
}

//———————— Blueprint.Compile		 		 		 		 		 		 		 		 		 		 		 		 ————

HNCH_StartExpandNode(UMagnusNode_MapTreeContains)

	virtual void Compile() override
	{
		// Safety check: if MemberReference is invalid, report an error | 安全检查：如果 MemberReference 无效，报错
		if (!OwnerNode->MemberReference.IsValid() || OwnerNode->ContainerType == EMapTreeContainerType::NoContainer)
		{
			CompilerContext.MessageLog.Error(
				*NSLOCTEXT("K2Node", "MapTreeContains_InvalidMember", "MapTreeContains: select a valid struct member first! | MapTreeContains: 请先选择一个有效的结构体成员！").ToString(),
				OwnerNode
			);
			// Pure-function node has no execution flow, just return false | 纯函数节点没有执行流，直接返回false
			if (UEdGraphPin* ResultPin = ProxyPin(OwnerNode->OutputResultPinName()))
			{
				ResultPin->DefaultValue = TEXT("false");
			}
			return;
		}

		// Run the full compile flow according to the container type | 根据容器类型执行完整的编译流程
		switch (OwnerNode->ContainerType)
		{

			case EMapTreeContainerType::Array:
			{
				// ========== Array 完整处理流程 ==========

				// 1. Create the MapTree_ContainsArrayItem function node | 1. 创建 MapTree_ContainsArrayItem 函数节点
				UK2Node_CallFunction* CallNode = HNCH_SpawnFunctionNode(UMagnusFuncLib_MapTree, MapTree_ContainsArrayItem);

				// 2. Connect the data pins: TargetMap, Key, MemberName, Item | 2. 连接数据引脚：TargetMap, Key, MemberName, Item
				Link(ProxyPin(OwnerNode->InputMapPinName()), FunctionInputPin(CallNode, "TargetMap"));
				Link(ProxyPin(OwnerNode->InputKeyPinName()), FunctionInputPin(CallNode, "Key"));

				// Set the MemberName default value | 设置 MemberName 默认值
				FString MemberNameValue = OwnerNode->MemberReference.MemberPath;
				if (!MemberNameValue.IsEmpty())
				{
					if (UEdGraphPin* MemberNamePin = FunctionInputPin(CallNode, "MemberName"))
					{
						MemberNamePin->DefaultValue = MemberNameValue;
					}
				}

				// Array specific: connect the Item parameter | Array 特定：连接 Item 参数
				Link(ProxyPin(OwnerNode->InputItemPinName()), FunctionInputPin(CallNode, "Item"));

				// 3. Connect the return value | 3. 连接返回值
				Link(FunctionReturnPin(CallNode), ProxyPin(OwnerNode->OutputResultPinName()));

				break;
			}

			case EMapTreeContainerType::Set:
			{
				// ========== Set 完整处理流程 ==========

				// 1. Create the MapTree_ContainsSetItem function node | 1. 创建 MapTree_ContainsSetItem 函数节点
				UK2Node_CallFunction* CallNode = HNCH_SpawnFunctionNode(UMagnusFuncLib_MapTree, MapTree_ContainsSetItem);

				// 2. Connect the data pins: TargetMap, Key, MemberName, Item | 2. 连接数据引脚：TargetMap, Key, MemberName, Item
				Link(ProxyPin(OwnerNode->InputMapPinName()), FunctionInputPin(CallNode, "TargetMap"));
				Link(ProxyPin(OwnerNode->InputKeyPinName()), FunctionInputPin(CallNode, "Key"));

				// Set the MemberName default value | 设置 MemberName 默认值
				FString MemberNameValue = OwnerNode->MemberReference.MemberPath;
				if (!MemberNameValue.IsEmpty())
				{
					if (UEdGraphPin* MemberNamePin = FunctionInputPin(CallNode, "MemberName"))
					{
						MemberNamePin->DefaultValue = MemberNameValue;
					}
				}

				// Set specific: connect the Item parameter | Set 特定：连接 Item 参数
				Link(ProxyPin(OwnerNode->InputItemPinName()), FunctionInputPin(CallNode, "Item"));

				// 3. Connect the return value | 3. 连接返回值
				Link(FunctionReturnPin(CallNode), ProxyPin(OwnerNode->OutputResultPinName()));

				break;
			}

			case EMapTreeContainerType::Map:
			{
				// ========== Map 完整处理流程 ==========

				// 1. Create the MapTree_ContainsMapItem function node | 1. 创建 MapTree_ContainsMapItem 函数节点
				UK2Node_CallFunction* CallNode = HNCH_SpawnFunctionNode(UMagnusFuncLib_MapTree, MapTree_ContainsMapItem);

				// 2. Connect the data pins: TargetMap, Key, MemberName, SubKey, Value | 2. 连接数据引脚：TargetMap, Key, MemberName, SubKey, Value
				Link(ProxyPin(OwnerNode->InputMapPinName()), FunctionInputPin(CallNode, "TargetMap"));
				Link(ProxyPin(OwnerNode->InputKeyPinName()), FunctionInputPin(CallNode, "Key"));

				// Set the MemberName default value | 设置 MemberName 默认值
				FString MemberNameValue = OwnerNode->MemberReference.MemberPath;
				if (!MemberNameValue.IsEmpty())
				{
					if (UEdGraphPin* MemberNamePin = FunctionInputPin(CallNode, "MemberName"))
					{
						MemberNamePin->DefaultValue = MemberNameValue;
					}
				}

				// Map specific: connect the SubKey parameter | Map 特定：连接 SubKey 参数
				Link(ProxyPin(OwnerNode->InputSubKeyPinName()), FunctionInputPin(CallNode, "SubKey"));

				// Map specific: connect the Value parameter | Map 特定：连接 Value 参数
				Link(ProxyPin(OwnerNode->InputItemPinName()), FunctionInputPin(CallNode, "Value"));

				// 3. Connect the return value | 3. 连接返回值
				Link(FunctionReturnPin(CallNode), ProxyPin(OwnerNode->OutputResultPinName()));

				break;
			}

			case EMapTreeContainerType::NoContainer:
			default:
			{
				// Should not reach here, it was already checked above | 不应该到达这里，因为前面已经检查过了
				// Pure-function node, just set the return value to false | 纯函数节点，直接设置返回值为false
				if (UEdGraphPin* ResultPin = ProxyPin(OwnerNode->OutputResultPinName()))
				{
					ResultPin->DefaultValue = TEXT("false");
				}
				break;
			}
		}
	}

HNCH_EndExpandNode(UMagnusNode_MapTreeContains)

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————


#endif