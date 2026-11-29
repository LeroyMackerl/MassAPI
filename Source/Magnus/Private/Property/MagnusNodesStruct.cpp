/*
* Magnus Utilities
* Author: Ember, All Rights Reserved.
*/

#include "Property/MagnusNodesStruct.h"
#include "UObject/TextProperty.h"

#define LOCTEXT_NAMESPACE "MagnusNodesStruct"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#if WITH_EDITOR

//================ FStructMemberPropertyFilterRegistry															========

TMap<FName, FPropertyFilterFunc>& FStructMemberPropertyFilterRegistry::GetFilterMap()
{
	// Static local — thread-safe and lazily initialized
	static TMap<FName, FPropertyFilterFunc> FilterMap;
	return FilterMap;
}

void FStructMemberPropertyFilterRegistry::RegisterFilter(FName FilterName, FPropertyFilterFunc FilterFunc)
{
	if (!FilterName.IsNone() && FilterFunc)
	{
		GetFilterMap().Add(FilterName, MoveTemp(FilterFunc));
	}
}

FPropertyFilterFunc* FStructMemberPropertyFilterRegistry::GetFilter(FName FilterName)
{
	return GetFilterMap().Find(FilterName);
}

void FStructMemberPropertyFilterRegistry::UnregisterFilter(FName FilterName)
{
	GetFilterMap().Remove(FilterName);
}

void FStructMemberPropertyFilterRegistry::ClearAllFilters()
{
	GetFilterMap().Empty();
}

#endif // WITH_EDITOR

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ FStructMemberTreeNode																		========

FText FStructMemberTreeNode::GetPropertyTypeText() const
{
	if (!Property)
	{
		return LOCTEXT("UnknownPropertyType", "Unknown");
	}

	return FText::FromString(Property->GetCPPType());
}

bool FStructMemberTreeNode::IsStructType() const
{
	return Children.Num() > 0;
}

void* FStructMemberTreeNode::GetMemberDataPtr(void* StructData) const
{
	if (!StructData || !Property)
	{
		return nullptr;
	}

	// Compute the final data pointer via the offset path
	uint8* DataPtr = static_cast<uint8*>(StructData);

	for (int32 Offset : PropertyOffsets)
	{
		DataPtr += Offset;
	}

	return DataPtr;
}

const void* FStructMemberTreeNode::GetMemberDataPtr(const void* StructData) const
{
	if (!StructData || !Property)
	{
		return nullptr;
	}

	// Compute the final data pointer via the offset path
	const uint8* DataPtr = static_cast<const uint8*>(StructData);

	for (int32 Offset : PropertyOffsets)
	{
		DataPtr += Offset;
	}

	return DataPtr;
}

FString FStructMemberTreeNode::GetMemberValueAsString(const void* StructData) const
{
	if (!StructData || !Property)
	{
		return LOCTEXT("InvalidMemberValue", "Invalid").ToString();
	}

	const void* MemberDataPtr = GetMemberDataPtr(StructData);
	if (!MemberDataPtr)
	{
		return LOCTEXT("InvalidMemberDataPointer", "Invalid Ptr").ToString();
	}

	// Export the property value as a string
	FString ValueString;
	Property->ExportTextItem_Direct(ValueString, MemberDataPtr, nullptr, nullptr, PPF_None);

	return ValueString;
}

FString FStructMemberTreeNode::GetGraphPinClassName() const
{
	if (!Property)
	{
		return TEXT("SGraphPin");
	}

	// Return the matching GraphPin class name by property type
	if (Property->IsA<FBoolProperty>())
	{
		return TEXT("SGraphPinBool");
	}
	else if (Property->IsA<FIntProperty>())
	{
		return TEXT("SGraphPinInteger");
	}
	else if (Property->IsA<FInt64Property>())
	{
		return TEXT("SGraphPinInteger");
	}
	else if (Property->IsA<FFloatProperty>())
	{
		return TEXT("SGraphPinNum");
	}
	else if (Property->IsA<FDoubleProperty>())
	{
		return TEXT("SGraphPinNum");
	}
	else if (Property->IsA<FNameProperty>())
	{
		return TEXT("SGraphPinName");
	}
	else if (Property->IsA<FStrProperty>())
	{
		return TEXT("SGraphPinString");
	}
	else if (Property->IsA<FTextProperty>())
	{
		return TEXT("SGraphPinText");
	}
	else if (FStructProperty* StructProperty = CastField<FStructProperty>(Property))
	{
		if (StructProperty->Struct)
		{
			FName StructName = StructProperty->Struct->GetFName();

			// Common struct types
			if (StructName == NAME_Vector)
			{
				return TEXT("SGraphPinVector");
			}
			else if (StructName == NAME_Vector2D)
			{
				return TEXT("SGraphPinVector2D");
			}
			else if (StructName == NAME_Vector4)
			{
				return TEXT("SGraphPinVector4");
			}
			else if (StructName == NAME_Rotator)
			{
				return TEXT("SGraphPinRotator");
			}
			else if (StructName == NAME_Transform)
			{
				return TEXT("SGraphPinTransform");
			}
			else if (StructName == NAME_Color || StructName == NAME_LinearColor)
			{
				return TEXT("SGraphPinColor");
			}
			else
			{
				return TEXT("SGraphPinStruct");
			}
		}
	}
	else if (Property->IsA<FObjectProperty>())
	{
		return TEXT("SGraphPinObject");
	}
	else if (Property->IsA<FClassProperty>())
	{
		return TEXT("SGraphPinClass");
	}
	else if (Property->IsA<FArrayProperty>())
	{
		return TEXT("SGraphPinArray");
	}

	// Default fallback
	return TEXT("SGraphPin");
}

#undef LOCTEXT_NAMESPACE

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
