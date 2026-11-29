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

#define LOCTEXT_NAMESPACE "MagnusNode_MapTreeContains"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Node.Configuration		 		 		 		 		 		 		 		 		 		 		 ========

//———————— Node.Appearance		 		 		 		 		 		 		 		 		 		 		 		 ————

FText UMagnusNode_MapTreeContains::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	switch (ContainerType)
	{
		case EMapTreeContainerType::NoContainer:
			return LOCTEXT("NodeTitleMapTreeContains", "MapTreeContains");
		case EMapTreeContainerType::Array:
			return LOCTEXT("NodeTitleContainsItemArray", "ContainsItem-Array");
		case EMapTreeContainerType::Map:
			return LOCTEXT("NodeTitleContainsItemMap", "ContainsItem-Map");
		case EMapTreeContainerType::Set:
			return LOCTEXT("NodeTitleContainsItemSet", "ContainsItem-Set");
		default:
			return LOCTEXT("NodeTitleMapTreeContains", "MapTreeContains");
	}
}

FText UMagnusNode_MapTreeContains::GetCompactNodeTitle() const
{
	if (ContainerType == EMapTreeContainerType::NoContainer)
	{
		return LOCTEXT("CompactNodeTitleMapTree", "MAPTREE");
	}
	return LOCTEXT("CompactNodeTitleContains", "CONTAINS");
}

FText UMagnusNode_MapTreeContains::GetTooltipText() const
{
	switch (ContainerType)
	{
		case EMapTreeContainerType::NoContainer:
			return LOCTEXT("TooltipNoContainer", "Map tree operation node. Select container type in details panel.");
		case EMapTreeContainerType::Array:
			return LOCTEXT("TooltipArray", "Check if array in map struct value contains a item");
		case EMapTreeContainerType::Map:
			return LOCTEXT("TooltipMap", "Check if map in map struct value contains a item");
		case EMapTreeContainerType::Set:
			return LOCTEXT("TooltipSet", "Check if set in map struct value contains a item");
		default:
			return LOCTEXT("TooltipDefault", "Map tree operation");
	}
}

FText UMagnusNode_MapTreeContains::GetMenuCategory() const
{
	return LOCTEXT("MenuCategory", "Utilities|Magnus");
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
	// Pure-function node, no exec pins needed

	// Create the TargetMap pin (present in every mode, including NoContainer)
	UEdGraphNode::FCreatePinParams PinParams;
	UEdGraphPin* MapPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, InputMapPinName(), PinParams);
	MapPin->PinType.ContainerType = EPinContainerType::Map;

	// In UE5.4, set the Map key/value types this way
	FEdGraphTerminalType WildcardType;
	WildcardType.TerminalCategory = UEdGraphSchema_K2::PC_Wildcard;
	MapPin->PinType.PinValueType = WildcardType;
	MapPin->PinType.PinValueType.TerminalCategory = UEdGraphSchema_K2::PC_Wildcard;

	// Set the pin friendly name
	MapPin->PinFriendlyName = FText::FromString(TEXT("Target"));

	// Create the data pins only in non-NoContainer modes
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

		// Create the Value input pin (needed by all container types)
		UEdGraphPin* ValuePin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, InputItemPinName());
		ValuePin->PinType.ContainerType = EPinContainerType::None;
		ValuePin->PinFriendlyName = FText::FromString(TEXT("Value"));
	}

	// Create the return value pin (bool)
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

	// If the Map pin changed
	if (Pin && Pin->PinName == InputMapPinName())
	{
		// If the Map pin has a connection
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
					// Set StructType (triggers the custom details panel update)
					MemberReference.StructType = StructType;

					// If MemberReference already has a MemberPath, validate that it is still valid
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
			// If the Map pin has no connection, break the other pins and reset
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

void UMagnusNode_MapTreeContains::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::NotifyPinConnectionListChanged(Pin);
	PropagatePinType();
}

//———————— Pin.Connection		 		 		 		 		 		 		 		 		 		 		 		 ————

bool UMagnusNode_MapTreeContains::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	// Validate the arguments first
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

		// Struct member check (only checked in non-NoContainer modes)
		if (ContainerType != EMapTreeContainerType::NoContainer)
		{
			if (const UScriptStruct* StructType = Cast<UScriptStruct>(OtherPin->PinType.PinValueType.TerminalSubCategoryObject.Get()))
			{
				// New version: check whether the struct has at least one container member of the matching type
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
							// NoContainer mode should not reach this branch, but this avoids a compile warning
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
							// NoContainer mode should not reach this branch
							OutReason = LOCTEXT("NoContainerTypeSelected", "No container type selected").ToString();
							break;
					}
					return true;
				}
			}
		}
		return false;
	}

	// If it is a Key, SubKey or Value pin, check whether the Map pin is connected
	if (MyPin->PinName == InputKeyPinName() || MyPin->PinName == InputSubKeyPinName() || MyPin->PinName == InputItemPinName())
	{
		UEdGraphPin* MapPin = FindPin(InputMapPinName());
		// Make sure MapPin exists
		if (!MapPin)
		{
			return true; // If MapPin does not exist, disallow the connection
		}

		// Check whether the Map pin is connected
		bool bMapConnected = MapPin->LinkedTo.Num() > 0;

		// If the Map pin is unconnected, disallow connecting Key, SubKey and Value
		if (!bMapConnected)
		{
			OutReason = LOCTEXT("ConnectMapPinFirst", "Connect the Map pin first").ToString();
			return true;
		}

		// If it is the Key pin
		if (MyPin->PinName == InputKeyPinName())
		{
			// Map connected: check the type match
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
			// Map connected: check the type match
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

//———————— Pin.Refresh		 		 		 		 		 		 		 		 		 		 		 		 ————

FEdGraphPinType UMagnusNode_MapTreeContains::GetKeyPinType() const
{
	FEdGraphPinType PinType;
	PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;

	// Get the Map pin
	UEdGraphPin* MapPin = FindPin(InputMapPinName());
	if (MapPin && MapPin->LinkedTo.Num() > 0)
	{
		// Take the type info from the connected Map pin
		const FEdGraphPinType& MapPinType = MapPin->LinkedTo[0]->PinType;
		if (MapPinType.ContainerType == EPinContainerType::Map)
		{
			// Set it directly from the Map key type (KeyPinType)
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

	// If MemberReference is valid, use it to find the property
	if (MemberReference.IsValid())
	{
		// Use StructMemberHelper to find the property
		FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(
			MemberReference.StructType,
			MemberReference.MemberPath
		);

		// If found and it is a Map property, take its Key type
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

	// If MemberReference is valid, use it to find the property
	if (MemberReference.IsValid())
	{
		// Use StructMemberHelper to find the property
		FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(
			MemberReference.StructType,
			MemberReference.MemberPath
		);

		if (Property)
		{
			const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();

			// Get the inner element type based on the container type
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

	// If the Map pin has a connection
	if (MapPin && MapPin->LinkedTo.Num() > 0)
	{
		const FEdGraphPinType& MapPinType = MapPin->LinkedTo[0]->PinType;
		if (MapPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			MapPin->PinType = MapPinType;
		}

		// Use GetKeyPinType and GetItemPinType to obtain the types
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
		// Reset to the Wildcard type
		if (MapPin)
		{
			MapPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			MapPin->PinType.ContainerType = EPinContainerType::Map;

			// Important: reset the Map key/value types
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

//================ Container.Type.Management		 		 		 		 		 		 		 		 		 		 ========

//———————— Property.Change		 		 		 		 		 		 		 		 		 		 		 		 ————

void UMagnusNode_MapTreeContains::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.Property)
	{
		FName PropertyName = PropertyChangedEvent.Property->GetFName();

		// Get the top-level property name (used to detect sub-property changes of MemberReference)
		FName MemberPropertyName = NAME_None;
		if (PropertyChangedEvent.MemberProperty)
		{
			MemberPropertyName = PropertyChangedEvent.MemberProperty->GetFName();
		}

		// If the ContainerType property was modified
		if (PropertyName == GET_MEMBER_NAME_CHECKED(UMagnusNode_MapTreeContains, ContainerType))
		{
			// When switching to NoContainer, break the non-Map pins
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

			// Reset MemberReference (the container type changed, the previous member may no longer apply)
			MemberReference.Reset();

			// Rebuild the node
			ReconstructNode();
		}

		// If a sub-property of MemberReference was modified (MemberPath or StructType)
		// or the top-level property is MemberReference
		bool bIsMemberReferenceChanged =
			(MemberPropertyName == GET_MEMBER_NAME_CHECKED(UMagnusNode_MapTreeContains, MemberReference)) ||
			(PropertyName == GET_MEMBER_NAME_CHECKED(FStructMemberReference, MemberPath)) ||
			(PropertyName == GET_MEMBER_NAME_CHECKED(FStructMemberReference, StructType));

		if (bIsMemberReferenceChanged)
		{
			// Auto-detect ContainerType
			if (MemberReference.IsValid())
			{
				// Use StructMemberHelper to find the property
				FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(
					MemberReference.StructType,
					MemberReference.MemberPath
				);

				if (Property)
				{
					// Matching member found: auto-detect its type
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

					// Rebuild the node to apply the new ContainerType
					ReconstructNode();
				}
				else
				{
					// Safety check: if no matching member was found, set NoContainer
					ContainerType = EMapTreeContainerType::NoContainer;
					ReconstructNode();
				}
			}
			else
			{
				// MemberReference invalid: reset to NoContainer
				if (ContainerType != EMapTreeContainerType::NoContainer)
				{
					ContainerType = EMapTreeContainerType::NoContainer;
					ReconstructNode();
				}
			}

			// Refresh the pin types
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
		// Safety check: if MemberReference is invalid, report an error
		if (!OwnerNode->MemberReference.IsValid() || OwnerNode->ContainerType == EMapTreeContainerType::NoContainer)
		{
			CompilerContext.MessageLog.Error(
				*NSLOCTEXT("K2Node", "MapTreeContains_InvalidMember", "MapTreeContains: select a valid struct member first!").ToString(),
				OwnerNode
			);
			// Pure-function node has no execution flow, just return false
			if (UEdGraphPin* ResultPin = ProxyPin(OwnerNode->OutputResultPinName()))
			{
				ResultPin->DefaultValue = TEXT("false");
			}
			return;
		}

		// Run the full compile flow according to the container type
		switch (OwnerNode->ContainerType)
		{

			case EMapTreeContainerType::Array:
			{

				// 1. Create the MapTree_ContainsArrayItem function node
				UK2Node_CallFunction* CallNode = HNCH_SpawnFunctionNode(UMagnusFuncLib_MapTree, MapTree_ContainsArrayItem);

				// 2. Connect the data pins: TargetMap, Key, MemberName, Item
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

				// Array specific: connect the Item parameter
				Link(ProxyPin(OwnerNode->InputItemPinName()), FunctionInputPin(CallNode, "Item"));

				// 3. Connect the return value
				Link(FunctionReturnPin(CallNode), ProxyPin(OwnerNode->OutputResultPinName()));

				break;
			}

			case EMapTreeContainerType::Set:
			{

				// 1. Create the MapTree_ContainsSetItem function node
				UK2Node_CallFunction* CallNode = HNCH_SpawnFunctionNode(UMagnusFuncLib_MapTree, MapTree_ContainsSetItem);

				// 2. Connect the data pins: TargetMap, Key, MemberName, Item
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

				// Set specific: connect the Item parameter
				Link(ProxyPin(OwnerNode->InputItemPinName()), FunctionInputPin(CallNode, "Item"));

				// 3. Connect the return value
				Link(FunctionReturnPin(CallNode), ProxyPin(OwnerNode->OutputResultPinName()));

				break;
			}

			case EMapTreeContainerType::Map:
			{

				// 1. Create the MapTree_ContainsMapItem function node
				UK2Node_CallFunction* CallNode = HNCH_SpawnFunctionNode(UMagnusFuncLib_MapTree, MapTree_ContainsMapItem);

				// 2. Connect the data pins: TargetMap, Key, MemberName, SubKey, Value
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

				// Map specific: connect the SubKey parameter
				Link(ProxyPin(OwnerNode->InputSubKeyPinName()), FunctionInputPin(CallNode, "SubKey"));

				// Map specific: connect the Value parameter
				Link(ProxyPin(OwnerNode->InputItemPinName()), FunctionInputPin(CallNode, "Value"));

				// 3. Connect the return value
				Link(FunctionReturnPin(CallNode), ProxyPin(OwnerNode->OutputResultPinName()));

				break;
			}

			case EMapTreeContainerType::NoContainer:
				// Compile() returns above for NoContainer; reaching here means that early-out was removed.
				checkNoEntry();
				break;
		}
	}

HNCH_EndExpandNode(UMagnusNode_MapTreeContains)

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————


#undef LOCTEXT_NAMESPACE

#endif