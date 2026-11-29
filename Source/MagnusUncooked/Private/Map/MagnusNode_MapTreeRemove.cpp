// Copyright 2026 Ember. All Rights Reserved.

#if WITH_EDITOR

#include "Map/MagnusNode_MapTreeRemove.h"

// Editor
#include "EdGraphSchema_K2.h"

// Blueprint
#include "BlueprintActionDatabaseRegistrar.h"
#include "BlueprintNodeSpawner.h"
#include "SPinTypeSelector.h"
#include "Kismet2/BlueprintEditorUtils.h"

// Project
#include "NodeCompiler/Magnus_HyperNodeCompilerHandler.h"

#define LOCTEXT_NAMESPACE "MagnusNode_MapTreeRemove"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Node.Configuration		 		 		 		 		 		 		 		 		 	========

//———————— Node.Appearance		 		 		 		 		 		 		 		 		 		 			————

FText UMagnusNode_MapTreeRemove::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	switch (ContainerType)
	{
		case EMapTreeContainerType::NoContainer:
			return LOCTEXT("NodeTitleMapTreeRemove", "MapTreeRemove");
		case EMapTreeContainerType::Array:
			return LOCTEXT("NodeTitleRemoveItemArray", "RemoveItem-Array");
		case EMapTreeContainerType::Map:
			return LOCTEXT("NodeTitleRemoveItemMap", "RemoveItem-Map");
		case EMapTreeContainerType::Set:
			return LOCTEXT("NodeTitleRemoveItemSet", "RemoveItem-Set");
		default:
			return LOCTEXT("NodeTitleMapTreeRemove", "MapTreeRemove");
	}
}

FText UMagnusNode_MapTreeRemove::GetCompactNodeTitle() const
{
	if (ContainerType == EMapTreeContainerType::NoContainer)
	{
		return LOCTEXT("CompactNodeTitleMapTree", "MAPTREE");
	}
	return LOCTEXT("CompactNodeTitleRemoveItem", "REMOVEITEM");
}

FText UMagnusNode_MapTreeRemove::GetTooltipText() const
{
	switch (ContainerType)
	{
		case EMapTreeContainerType::NoContainer:
			return LOCTEXT("TooltipNoContainer", "Map tree operation node. Select container type in details panel.");
		case EMapTreeContainerType::Array:
			return LOCTEXT("TooltipArray", "Remove a item from array in map struct value");
		case EMapTreeContainerType::Map:
			return LOCTEXT("TooltipMap", "Remove a item from map in map struct value");
		case EMapTreeContainerType::Set:
			return LOCTEXT("TooltipSet", "Remove a item from set in map struct value");
		default:
			return LOCTEXT("TooltipDefault", "Map tree operation");
	}
}

FText UMagnusNode_MapTreeRemove::GetMenuCategory() const
{
	return LOCTEXT("MenuCategory", "Utilities|Magnus");
}

FSlateIcon UMagnusNode_MapTreeRemove::GetIconAndTint(FLinearColor& OutColor) const
{
	static FSlateIcon Icon("EditorStyle", "GraphEditor.MakeMap_16x");
	return Icon;
}

TSharedPtr<SWidget> UMagnusNode_MapTreeRemove::CreateNodeImage() const
{
	return SPinTypeSelector::ConstructPinTypeImage(FindPin(InputMapPinName()));
}

//================ Pin.Management		 		 		 		 		 		 		 		 				========

//———————— Pin.Construction		 		 		 		 		 		 		 		 		 		 			————

void UMagnusNode_MapTreeRemove::AllocateDefaultPins()
{
	// Create the exec pins (present in all modes)
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Execute);
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Then);

	// Create the TargetMap pin (all modes, including NoContainer)
	UEdGraphNode::FCreatePinParams PinParams;
	UEdGraphPin* MapPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, InputMapPinName(), PinParams);
	MapPin->PinType.ContainerType = EPinContainerType::Map;

	// In UE5.4, this is how the Map key/value types are set
	FEdGraphTerminalType WildcardType;
	WildcardType.TerminalCategory = UEdGraphSchema_K2::PC_Wildcard;
	MapPin->PinType.PinValueType = WildcardType;
	MapPin->PinType.PinValueType.TerminalCategory = UEdGraphSchema_K2::PC_Wildcard;

	// Set the pin friendly name
	MapPin->PinFriendlyName = FText::FromString(TEXT("Target"));

	// Data pins are only created in non-NoContainer modes
	if (ContainerType != EMapTreeContainerType::NoContainer)
	{
		// Create the Key input pin
		UEdGraphPin* KeyPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, InputKeyPinName());
		KeyPin->PinType.ContainerType = EPinContainerType::None;
		KeyPin->PinFriendlyName = FText::FromString(TEXT("Key"));

		// Create the SubKey input pin (Map mode only)
		if (ContainerType == EMapTreeContainerType::Map)
		{
			UEdGraphPin* SubKeyPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, InputSubKeyPinName());
			SubKeyPin->PinType.ContainerType = EPinContainerType::None;
			SubKeyPin->PinFriendlyName = FText::FromString(TEXT("SubKey"));
		}

		// Create the Value input pin (needed by Array and Set)
		if (ContainerType == EMapTreeContainerType::Array || ContainerType == EMapTreeContainerType::Set)
		{
			UEdGraphPin* ValuePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, InputItemPinName());
			ValuePin->PinType.ContainerType = EPinContainerType::None;
			ValuePin->PinFriendlyName = FText::FromString(TEXT("Value"));
		}
	}

	Super::AllocateDefaultPins();
}

//———————— Pin.Notify		 		 		 		 		 		 		 		 		 						————

void UMagnusNode_MapTreeRemove::PinDefaultValueChanged(UEdGraphPin* Pin)
{
	Super::PinDefaultValueChanged(Pin);
	PropagatePinType();
}

void UMagnusNode_MapTreeRemove::ReconstructNode()
{
	Super::ReconstructNode();
	PropagatePinType();
}

void UMagnusNode_MapTreeRemove::PostReconstructNode()
{
	Super::PostReconstructNode();
	PropagatePinType();
}

void UMagnusNode_MapTreeRemove::PinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::PinConnectionListChanged(Pin);

	// If the Map pin is the one that changed
	if (Pin && Pin->PinName == InputMapPinName())
	{
		// If the Map pin is connected
		if (Pin->LinkedTo.Num() > 0)
		{
			// Auto-set MemberReference.StructType
			const FEdGraphPinType& MapPinType = Pin->LinkedTo[0]->PinType;
			if (MapPinType.ContainerType == EPinContainerType::Map &&
				MapPinType.PinValueType.TerminalCategory == UEdGraphSchema_K2::PC_Struct)
			{
				UScriptStruct* StructType = Cast<UScriptStruct>(MapPinType.PinValueType.TerminalSubCategoryObject.Get());
				if (::IsValid(StructType))
				{
					// Set StructType (triggers the custom panel update)
					MemberReference.StructType = StructType;

					// If MemberReference already has a MemberPath, verify it is still valid
					if (!MemberReference.MemberPath.IsEmpty())
					{
						FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(
							MemberReference.StructType,
							MemberReference.MemberPath
						);

						// If the member cannot be found, clear MemberPath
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
			// If the Map pin is not connected, break the other pins' links and reset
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

			// Reset MemberReference
			MemberReference.Reset();
			ContainerType = EMapTreeContainerType::NoContainer;
		}
	}

	// Update pin types
	PropagatePinType();
}

void UMagnusNode_MapTreeRemove::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::NotifyPinConnectionListChanged(Pin);
	PropagatePinType();
}

//———————— Pin.Connection		 		 		 		 		 		 		 		 							————

bool UMagnusNode_MapTreeRemove::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	// Validate parameters first
	if (!MyPin || !OtherPin)
	{
		return false;
	}

	// If it is the Map pin, run the Map-related checks
	if (MyPin->PinName == InputMapPinName())
	{
		// Map type check
		if (OtherPin->PinType.ContainerType != EPinContainerType::Map)
		{
			OutReason = LOCTEXT("TargetPinMustBeMap", "Target pin must be a Map type").ToString();
			return true;
		}

		// Value type check
		if (OtherPin->PinType.PinValueType.TerminalCategory != UEdGraphSchema_K2::PC_Struct)
		{
			OutReason = LOCTEXT("MapValueMustBeStruct", "Map Value must be a struct type").ToString();
			return true;
		}

		// Struct member check (only in non-NoContainer modes)
		if (ContainerType != EMapTreeContainerType::NoContainer)
		{
			if (const UScriptStruct* StructType = Cast<UScriptStruct>(OtherPin->PinType.PinValueType.TerminalSubCategoryObject.Get()))
			{
				// New version: check the struct has at least one container member of the matching type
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
							// NoContainer mode should never reach this branch, but this avoids a compiler warning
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
							OutReason = LOCTEXT("StructMustContainArrayMember", "Struct must contain at least one Array member").ToString();
							break;
						case EMapTreeContainerType::Map:
							OutReason = LOCTEXT("StructMustContainMapMember", "Struct must contain at least one Map member").ToString();
							break;
						case EMapTreeContainerType::Set:
							OutReason = LOCTEXT("StructMustContainSetMember", "Struct must contain at least one Set member").ToString();
							break;
						case EMapTreeContainerType::NoContainer:
							// NoContainer mode should never reach this branch
							OutReason = LOCTEXT("NoContainerTypeSelected", "No container type selected").ToString();
							break;
					}
					return true;
				}
			}
		}
		return false;
	}

	// For the Key, SubKey or Value pin, check that Map is connected
	if (MyPin->PinName == InputKeyPinName() || MyPin->PinName == InputSubKeyPinName() || MyPin->PinName == InputItemPinName())
	{
		UEdGraphPin* MapPin = FindPin(InputMapPinName());
		// Ensure MapPin exists
		if (!MapPin)
		{
			return true; // If MapPin is missing, disallow the connection
		}

		// Check whether Map is connected
		bool bMapConnected = MapPin->LinkedTo.Num() > 0;

		// If Map is not connected, disallow connecting Key, SubKey and Value
		if (!bMapConnected)
		{
			OutReason = LOCTEXT("ConnectMapPinFirst", "Connect the Map pin first").ToString();
			return true;
		}

		// If it is the Key pin
		if (MyPin->PinName == InputKeyPinName())
		{
			// Map is connected; check type match
			FEdGraphPinType KeyType = GetKeyPinType();
			if (KeyType.PinCategory != UEdGraphSchema_K2::PC_Wildcard &&
				KeyType.PinCategory != OtherPin->PinType.PinCategory)
			{
				OutReason = LOCTEXT("KeyTypeMismatch", "Key type mismatch").ToString();
				return true;
			}
		}

		// If it is the SubKey pin
		if (MyPin->PinName == InputSubKeyPinName())
		{
			// Map is connected; check type match
			FEdGraphPinType SubKeyType = GetSubKeyPinType();
			if (SubKeyType.PinCategory != UEdGraphSchema_K2::PC_Wildcard &&
				SubKeyType.PinCategory != OtherPin->PinType.PinCategory)
			{
				OutReason = LOCTEXT("SubKeyTypeMismatch", "SubKey type mismatch").ToString();
				return true;
			}
		}

		// If it is the Value pin
		if (MyPin->PinName == InputItemPinName())
		{
			FEdGraphPinType ValueType = GetItemPinType();
			if (ValueType.PinCategory != UEdGraphSchema_K2::PC_Wildcard &&
				ValueType.PinCategory != OtherPin->PinType.PinCategory)
			{
				OutReason = LOCTEXT("ValueTypeMismatch", "Value type mismatch").ToString();
				return true;
			}
		}
	}

	return false;
}

//———————— Pin.Refresh		 		 		 		 		 		 		 		 								————

FEdGraphPinType UMagnusNode_MapTreeRemove::GetKeyPinType() const
{
	FEdGraphPinType PinType;
	PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;

	// Get the Map pin
	UEdGraphPin* MapPin = FindPin(InputMapPinName());
	if (MapPin && MapPin->LinkedTo.Num() > 0)
	{
		// Get type info from the connected Map pin
		const FEdGraphPinType& MapPinType = MapPin->LinkedTo[0]->PinType;
		if (MapPinType.ContainerType == EPinContainerType::Map)
		{
			// Set it directly from the Map's key type (KeyPinType)
			PinType.PinCategory = MapPinType.PinCategory;
			PinType.PinSubCategory = MapPinType.PinSubCategory;
			PinType.PinSubCategoryObject = MapPinType.PinSubCategoryObject;
			PinType.ContainerType = EPinContainerType::None;
		}
	}

	return PinType;
}

FEdGraphPinType UMagnusNode_MapTreeRemove::GetSubKeyPinType() const
{
	FEdGraphPinType PinType;
	PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;

	// If MemberReference is valid, use it to find the property
	if (MemberReference.IsValid())
	{
		// Find the property via StructMemberHelper
		FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(
			MemberReference.StructType,
			MemberReference.MemberPath
		);

		// If found and it is a Map property, get its Key type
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

FEdGraphPinType UMagnusNode_MapTreeRemove::GetItemPinType() const
{
	FEdGraphPinType PinType;
	PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;

	// If MemberReference is valid, use it to find the property
	if (MemberReference.IsValid())
	{
		// Find the property via StructMemberHelper
		FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(
			MemberReference.StructType,
			MemberReference.MemberPath
		);

		if (Property)
		{
			const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();

			// Get the inner element type according to the container type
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

void UMagnusNode_MapTreeRemove::PropagatePinType()
{
	UEdGraphPin* MapPin = FindPin(InputMapPinName());
	UEdGraphPin* KeyPin = FindPin(InputKeyPinName());
	UEdGraphPin* SubKeyPin = FindPin(InputSubKeyPinName());
	UEdGraphPin* ValuePin = FindPin(InputItemPinName());

	// If the Map pin is connected
	if (MapPin && MapPin->LinkedTo.Num() > 0)
	{
		const FEdGraphPinType& MapPinType = MapPin->LinkedTo[0]->PinType;
		if (MapPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			MapPin->PinType = MapPinType;
		}

		// Resolve types via GetKeyPinType and GetItemPinType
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
		// Reset to Wildcard type
		if (MapPin)
		{
			MapPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			MapPin->PinType.ContainerType = EPinContainerType::Map;

			// Important: also reset the Map key/value types
			FEdGraphTerminalType WildcardTerminal;
			WildcardTerminal.TerminalCategory = UEdGraphSchema_K2::PC_Wildcard;
			MapPin->PinType.PinValueType = WildcardTerminal;

			// Clear any leftover type info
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

//================ Container.Type.Management		 		 		 		 		 		 		 		 	========

//———————— Property.Change		 		 		 		 		 		 		 		 		 		 			————

void UMagnusNode_MapTreeRemove::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.Property)
	{
		FName PropertyName = PropertyChangedEvent.Property->GetFName();

		// Get the top-level property name (to detect MemberReference sub-property changes)
		FName MemberPropertyName = NAME_None;
		if (PropertyChangedEvent.MemberProperty)
		{
			MemberPropertyName = PropertyChangedEvent.MemberProperty->GetFName();
		}

		// If the ContainerType property was changed
		if (PropertyName == GET_MEMBER_NAME_CHECKED(UMagnusNode_MapTreeRemove, ContainerType))
		{
			// When switching to NoContainer, the non-Map pins must be disconnected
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

			// Reset MemberReference (container type changed; the previous member may no longer apply)
			MemberReference.Reset();

			// Reconstruct the node
			ReconstructNode();
		}

		// If a MemberReference sub-property changed (MemberPath or StructType)
		// or the top-level property is MemberReference
		bool bIsMemberReferenceChanged =
			(MemberPropertyName == GET_MEMBER_NAME_CHECKED(UMagnusNode_MapTreeRemove, MemberReference)) ||
			(PropertyName == GET_MEMBER_NAME_CHECKED(FStructMemberReference, MemberPath)) ||
			(PropertyName == GET_MEMBER_NAME_CHECKED(FStructMemberReference, StructType));

		if (bIsMemberReferenceChanged)
		{
			// Auto-detect ContainerType
			if (MemberReference.IsValid())
			{
				// Find the property via StructMemberHelper
				FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(
					MemberReference.StructType,
					MemberReference.MemberPath
				);

				if (Property)
				{
					// Matching member found; auto-detect its type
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

					// Reconstruct the node to apply the new ContainerType
					ReconstructNode();
				}
				else
				{
					// Safety check: if no matching member is found, fall back to NoContainer
					ContainerType = EMapTreeContainerType::NoContainer;
					ReconstructNode();
				}
			}
			else
			{
				// MemberReference invalid; reset to NoContainer
				if (ContainerType != EMapTreeContainerType::NoContainer)
				{
					ContainerType = EMapTreeContainerType::NoContainer;
					ReconstructNode();
				}
			}

			// Refresh pin types
			PropagatePinType();
			GetGraph()->NotifyGraphChanged();
		}
	}
}

//================ Blueprint.Integration		 		 		 		 		 		 		 			 	========

//———————— Blueprint.Menu		 		 		 		 		 		 		 		 		 		 			————

void UMagnusNode_MapTreeRemove::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
{
	UClass* ActionKey = GetClass();
	if (ActionRegistrar.IsOpenForRegistration(ActionKey))
	{
		UBlueprintNodeSpawner* NodeSpawner = UBlueprintNodeSpawner::Create(GetClass());
		check(NodeSpawner != nullptr);

		ActionRegistrar.AddBlueprintAction(ActionKey, NodeSpawner);
	}
}

//———————— Blueprint.Compile		 		 		 		 		 		 		 		 		 		 		————

HNCH_StartExpandNode(UMagnusNode_MapTreeRemove)

	virtual void Compile() override
	{
		// Safety check: report an error if MemberReference is invalid
		if (!OwnerNode->MemberReference.IsValid() || OwnerNode->ContainerType == EMapTreeContainerType::NoContainer)
		{
			CompilerContext.MessageLog.Error(
				*NSLOCTEXT("K2Node", "MapTreeRemove_InvalidMember", "MapTreeRemove: select a valid struct member first!").ToString(),
				OwnerNode
			);
			// Still link the exec flow so Blueprint compilation does not fail
			Link(ProxyExecPin(), ProxyThenPin());
			return;
		}

		// Run the full compile flow according to the container type
		switch (OwnerNode->ContainerType)
		{

			case EMapTreeContainerType::Array:
			{

				// 1. Create the MapTree_RemoveArrayItem function node
				UK2Node_CallFunction* CallNode = HNCH_SpawnFunctionNode(UMagnusFuncLib_MapTree, MapTree_RemoveArrayItem);

				// 2. Connect the exec pins
				Link(ProxyExecPin(), ExecPin(CallNode));
				Link(ThenPin(CallNode), ProxyThenPin());

				// 3. Connect the data pins: TargetMap, Key, MemberName, Item
				Link(ProxyPin(OwnerNode->InputMapPinName()), FunctionInputPin(CallNode, "TargetMap"));
				Link(ProxyPin(OwnerNode->InputKeyPinName()), FunctionInputPin(CallNode, "Key"));

				// Set the MemberName default value
				FString MemberNameValue = OwnerNode->MemberReference.MemberPath;
				if (!MemberNameValue.IsEmpty())
				{
					if (UEdGraphPin* MemberNamePin = FunctionInputPin(CallNode, "MemberName"))
					{
						MemberNamePin->DefaultValue = MemberNameValue;
					}
				}

				// Array-specific: connect the Item argument
				Link(ProxyPin(OwnerNode->InputItemPinName()), FunctionInputPin(CallNode, "Item"));

				break;
			}

			case EMapTreeContainerType::Set:
			{

				// 1. Create the MapTree_RemoveSetItem function node
				UK2Node_CallFunction* CallNode = HNCH_SpawnFunctionNode(UMagnusFuncLib_MapTree, MapTree_RemoveSetItem);

				// 2. Connect the exec pins
				Link(ProxyExecPin(), ExecPin(CallNode));
				Link(ThenPin(CallNode), ProxyThenPin());

				// 3. Connect the data pins: TargetMap, Key, MemberName, Item
				Link(ProxyPin(OwnerNode->InputMapPinName()), FunctionInputPin(CallNode, "TargetMap"));
				Link(ProxyPin(OwnerNode->InputKeyPinName()), FunctionInputPin(CallNode, "Key"));

				// Set the MemberName default value
				FString MemberNameValue = OwnerNode->MemberReference.MemberPath;
				if (!MemberNameValue.IsEmpty())
				{
					if (UEdGraphPin* MemberNamePin = FunctionInputPin(CallNode, "MemberName"))
					{
						MemberNamePin->DefaultValue = MemberNameValue;
					}
				}

				// Set-specific: connect the Item argument
				Link(ProxyPin(OwnerNode->InputItemPinName()), FunctionInputPin(CallNode, "Item"));

				break;
			}

			case EMapTreeContainerType::Map:
			{

				// 1. Create the MapTree_RemoveMapItem function node
				UK2Node_CallFunction* CallNode = HNCH_SpawnFunctionNode(UMagnusFuncLib_MapTree, MapTree_RemoveMapItem);

				// 2. Connect the exec pins
				Link(ProxyExecPin(), ExecPin(CallNode));
				Link(ThenPin(CallNode), ProxyThenPin());

				// 3. Connect the data pins: TargetMap, Key, MemberName, SubKey
				Link(ProxyPin(OwnerNode->InputMapPinName()), FunctionInputPin(CallNode, "TargetMap"));
				Link(ProxyPin(OwnerNode->InputKeyPinName()), FunctionInputPin(CallNode, "Key"));

				// Set the MemberName default value
				FString MemberNameValue = OwnerNode->MemberReference.MemberPath;
				if (!MemberNameValue.IsEmpty())
				{
					if (UEdGraphPin* MemberNamePin = FunctionInputPin(CallNode, "MemberName"))
					{
						MemberNamePin->DefaultValue = MemberNameValue;
					}
				}

				// Map-specific: connect the SubKey argument (note: Remove does not need Value)
				Link(ProxyPin(OwnerNode->InputSubKeyPinName()), FunctionInputPin(CallNode, "SubKey"));

				break;
			}

			case EMapTreeContainerType::NoContainer:
				// Compile() returns above for NoContainer; reaching here means that early-out was removed.
				checkNoEntry();
				break;
		}
	}

HNCH_EndExpandNode(UMagnusNode_MapTreeRemove)

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————


#undef LOCTEXT_NAMESPACE

#endif