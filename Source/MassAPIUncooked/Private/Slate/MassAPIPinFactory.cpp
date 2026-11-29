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
	// Check for FName Flag pins on _ByName K2Nodes → dropdown selector
	if (InPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Name)
	{
		if (InPin->PinName == TEXT("Flag"))
		{
			UObject* Outer = InPin->GetOuter();
			if (::IsValid(Outer) && (Outer->IsA(UK2Node_SetMassFlagByName::StaticClass()) ||
						  Outer->IsA(UK2Node_HasMassFlagByName::StaticClass()) ||
						  Outer->IsA(UK2Node_ClearMassFlagByName::StaticClass())))
			{
				return SNew(SGraphPinFlagNameList, InPin);
			}
		}
		if (InPin->PinName == TEXT("Value"))
		{
			UObject* Outer = InPin->GetOuter();
			if (::IsValid(Outer) && Outer->IsA(UK2Node_MakeLiteralFlagName::StaticClass()))
			{
				return SNew(SGraphPinFlagNameList, InPin);
			}
		}
	}

	// Check whether the pin type is Struct
	if (InPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Struct)
	{
		// Check whether the pin subcategory is Self (the pin type itself is a type selector)
		if (InPin->PinType.PinSubCategory == UEdGraphSchema_K2::PSC_Self)
		{
			// Check the pin's owning node
			UObject* Outer = InPin->GetOuter();

			// If this is the FragmentType pin of a UK2Node_SetMassFragment node
			if (::IsValid(Outer) && Outer->IsA(UK2Node_SetMassFragment::StaticClass()))
			{
				// Check whether the pin name is FragmentType
				if (InPin->PinName == TEXT("FragmentType"))
				{
					// Create and return the custom Fragment selector pin
					return SNew(SGraphPinMassFragmentType, InPin);
				}
			}

			// If this is the FragmentType pin of a UK2Node_GetMassFragment node
			if (::IsValid(Outer) && Outer->IsA(UK2Node_GetMassFragment::StaticClass()))
			{
				// Check whether the pin name is FragmentType
				if (InPin->PinName == TEXT("FragmentType"))
				{
					// Create and return the custom Fragment selector pin
					return SNew(SGraphPinMassFragmentType, InPin);
				}
			}

			// If this is the FragmentType pin of a UK2Node_RemoveMassFragment node
			if (::IsValid(Outer) && Outer->IsA(UK2Node_RemoveMassFragment::StaticClass()))
			{
				// Check whether the pin name is FragmentType
				if (InPin->PinName == TEXT("FragmentType"))
				{
					// Create and return the custom Fragment selector pin
					return SNew(SGraphPinMassFragmentType, InPin);
				}
			}

			// If this is the FragmentType pin of a UK2Node_HasMassFragment node
			if (::IsValid(Outer) && Outer->IsA(UK2Node_HasMassFragment::StaticClass()))
			{
				// Check whether the pin name is FragmentType
				if (InPin->PinName == TEXT("FragmentType"))
				{
					// Create and return the custom Fragment selector pin
					return SNew(SGraphPinMassFragmentType, InPin);
				}
			}

			// If this is the TagType pin of a UK2Node_AddMassTag node
			if (::IsValid(Outer) && Outer->IsA(UK2Node_AddMassTag::StaticClass()))
			{
				// Check whether the pin name is TagType
				if (InPin->PinName == TEXT("TagType"))
				{
					// Create and return the custom Tag selector pin
					return SNew(SGraphPinMassTagType, InPin);
				}
			}

			// If this is the TagType pin of a UK2Node_RemoveMassTag node
			if (::IsValid(Outer) && Outer->IsA(UK2Node_RemoveMassTag::StaticClass()))
			{
				// Check whether the pin name is TagType
				if (InPin->PinName == TEXT("TagType"))
				{
					// Create and return the custom Tag selector pin
					return SNew(SGraphPinMassTagType, InPin);
				}
			}

			// If this is the TagType pin of a UK2Node_HasMassTag node
			if (::IsValid(Outer) && Outer->IsA(UK2Node_HasMassTag::StaticClass()))
			{
				// Check whether the pin name is TagType
				if (InPin->PinName == TEXT("TagType"))
				{
					// Create and return the custom Tag selector pin
					return SNew(SGraphPinMassTagType, InPin);
				}
			}
		}
	}

	// No match — return nullptr and let other factories handle it
	return nullptr;
}

#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
