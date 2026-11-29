// Copyright 2026 Ember. All Rights Reserved.

#if WITH_EDITOR

#include "Struct/K2Node_SetStructRecursiveMember.h"

// Engine
#include "BlueprintActionDatabaseRegistrar.h"
#include "BlueprintNodeSpawner.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/CompilerResultsLog.h"
#include "KismetCompiler.h"
#include "NodeCompiler/Magnus_HyperNodeCompilerHandler.h"
#include "Styling/AppStyle.h"
#include "Struct/K2Node_SetStructMember.h"
#include "Struct/K2Node_GetStructMember.h"
#include "K2Node_CallFunction.h"

// MagnusUtilities - for precision conversion functions
#include "FuncLib/MagnusFuncLib_Convert.h"

#define LOCTEXT_NAMESPACE "K2Node_SetStructRecursiveMember"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// Precision Conversion Helper
//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

namespace K2Node_SetStructRecursiveMember_Local
{
	/**
	 * Convert a float-precision pin type to its double-precision equivalent.
	 * This allows users to input double-precision values (FVector, etc.) which
	 * get converted to float-precision (FVector3f, etc.) at compile time.
	 * Returns true if conversion was made, false if type was unchanged.
	 */
	static bool GetDoublePrecisionPinType(FEdGraphPinType& InOutPinType)
	{
		// Handle float -> double (PC_Real with subcategory)
		if (InOutPinType.PinCategory == UEdGraphSchema_K2::PC_Real)
		{
			if (InOutPinType.PinSubCategory == TEXT("float"))
			{
				// Convert float to double (empty subcategory = double in UE5)
				InOutPinType.PinSubCategory = NAME_None;
				return true;
			}
			return false;
		}

		// Handle struct types
		if (InOutPinType.PinCategory != UEdGraphSchema_K2::PC_Struct)
		{
			return false;
		}

		UScriptStruct* TargetStruct = Cast<UScriptStruct>(InOutPinType.PinSubCategoryObject.Get());
		if (!::IsValid(TargetStruct))
		{
			return false;
		}

		const FName TargetName = TargetStruct->GetFName();

		// FVector3f -> FVector
		if (TargetName == FName(TEXT("Vector3f")))
		{
			InOutPinType.PinSubCategoryObject = TBaseStructure<FVector>::Get();
			return true;
		}

		// FQuat4f -> FQuat
		if (TargetName == FName(TEXT("Quat4f")))
		{
			InOutPinType.PinSubCategoryObject = TBaseStructure<FQuat>::Get();
			return true;
		}

		// FRotator3f -> FRotator
		if (TargetName == FName(TEXT("Rotator3f")))
		{
			InOutPinType.PinSubCategoryObject = TBaseStructure<FRotator>::Get();
			return true;
		}

		// FTransform3f -> FTransform
		if (TargetName == FName(TEXT("Transform3f")))
		{
			InOutPinType.PinSubCategoryObject = TBaseStructure<FTransform>::Get();
			return true;
		}

		// FVector2f -> FVector2D
		if (TargetName == FName(TEXT("Vector2f")))
		{
			InOutPinType.PinSubCategoryObject = TBaseStructure<FVector2D>::Get();
			return true;
		}

		// FVector4f -> FVector4
		if (TargetName == FName(TEXT("Vector4f")))
		{
			InOutPinType.PinSubCategoryObject = TBaseStructure<FVector4>::Get();
			return true;
		}

		return false;
	}

	/**
	 * Check if source type needs precision conversion to target type.
	 * Returns the conversion function if needed, nullptr otherwise.
	 * Supports: double<->float, FVector->FVector3f, FQuat->FQuat4f, FRotator->FRotator3f,
	 *           FTransform->FTransform3f, FVector2D->FVector2f, FVector4->FVector4f,
	 *           FMatrix->FMatrix44f, FPlane->FPlane4f, FBox->FBox3f, FBox2D->FBox2f
	 */
	static UFunction* GetPrecisionConversionFunction(const FEdGraphPinType& SourceType, const FEdGraphPinType& TargetType)
	{
		// Handle scalar precision conversion (PC_Real)
		if (SourceType.PinCategory == UEdGraphSchema_K2::PC_Real &&
			TargetType.PinCategory == UEdGraphSchema_K2::PC_Real)
		{
			// In UE5, double is the default for PC_Real, float has subcategory "float"
			bool bSourceIsDouble = (SourceType.PinSubCategory.IsNone() || SourceType.PinSubCategory == TEXT("double"));
			bool bSourceIsFloat = (SourceType.PinSubCategory == TEXT("float"));
			bool bTargetIsDouble = (TargetType.PinSubCategory.IsNone() || TargetType.PinSubCategory == TEXT("double"));
			bool bTargetIsFloat = (TargetType.PinSubCategory == TEXT("float"));

			// double -> float
			if (bSourceIsDouble && bTargetIsFloat)
			{
				return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
					GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, VariableConvert_DoubleToFloat));
			}

			// float -> double
			if (bSourceIsFloat && bTargetIsDouble)
			{
				return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
					GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, VariableConvert_FloatToDouble));
			}
		}

		// Only handle struct to struct conversions from here
		if (SourceType.PinCategory != UEdGraphSchema_K2::PC_Struct ||
			TargetType.PinCategory != UEdGraphSchema_K2::PC_Struct)
		{
			return nullptr;
		}

		UScriptStruct* SourceStruct = Cast<UScriptStruct>(SourceType.PinSubCategoryObject.Get());
		UScriptStruct* TargetStruct = Cast<UScriptStruct>(TargetType.PinSubCategoryObject.Get());

		if (!::IsValid(SourceStruct) || !::IsValid(TargetStruct) || SourceStruct == TargetStruct)
		{
			return nullptr;
		}

		// Get struct names for comparison (float types don't have TBaseStructure specializations)
		const FName SourceName = SourceStruct->GetFName();
		const FName TargetName = TargetStruct->GetFName();

		// FVector -> FVector3f
		if (SourceName == NAME_Vector && TargetName == FName(TEXT("Vector3f")))
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_VectorToVector3f));
		}

		// FQuat -> FQuat4f
		if (SourceName == NAME_Quat && TargetName == FName(TEXT("Quat4f")))
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_QuatToQuat4f));
		}

		// FRotator -> FRotator3f
		if (SourceName == NAME_Rotator && TargetName == FName(TEXT("Rotator3f")))
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_RotatorToRotator3f));
		}

		// FTransform -> FTransform3f
		if (SourceName == NAME_Transform && TargetName == FName(TEXT("Transform3f")))
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_TransformToTransform3f));
		}

		// FVector2D -> FVector2f
		if (SourceName == NAME_Vector2D && TargetName == FName(TEXT("Vector2f")))
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_Vector2DToVector2f));
		}

		// FVector4 -> FVector4f
		if (SourceName == NAME_Vector4 && TargetName == FName(TEXT("Vector4f")))
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_Vector4ToVector4f));
		}

		// FMatrix -> FMatrix44f
		if (SourceName == NAME_Matrix && TargetName == FName(TEXT("Matrix44f")))
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_MatrixToMatrix44f));
		}

		// FPlane -> FPlane4f
		if (SourceName == NAME_Plane && TargetName == FName(TEXT("Plane4f")))
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_PlaneToPlane4f));
		}

		// FBox -> FBox3f
		if (SourceName == FName(TEXT("Box")) && TargetName == FName(TEXT("Box3f")))
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_BoxToBox3f));
		}

		// FBox2D -> FBox2f
		if (SourceName == FName(TEXT("Box2D")) && TargetName == FName(TEXT("Box2f")))
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_Box2DToBox2f));
		}

		// Note: FSphere3f and FRay3f are not supported by Blueprint

		return nullptr;
	}

	/**
	 * Get identity function for a struct pin type.
	 * Used for literal value handling where we need a proper function call node.
	 * Returns nullptr for non-supported struct types.
	 */
	static UFunction* GetStructIdentityFunction(const FEdGraphPinType& PinType)
	{
		if (PinType.PinCategory != UEdGraphSchema_K2::PC_Struct)
		{
			return nullptr;
		}

		UScriptStruct* StructType = Cast<UScriptStruct>(PinType.PinSubCategoryObject.Get());
		if (!::IsValid(StructType))
		{
			return nullptr;
		}

		const FName StructName = StructType->GetFName();

		// FVector2D
		if (StructName == NAME_Vector2D)
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityVector2D));
		}

		// FVector
		if (StructName == NAME_Vector)
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityVector));
		}

		// FVector4
		if (StructName == NAME_Vector4)
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityVector4));
		}

		// FRotator
		if (StructName == NAME_Rotator)
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityRotator));
		}

		// FQuat
		if (StructName == NAME_Quat)
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityQuat));
		}

		// FTransform
		if (StructName == NAME_Transform)
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityTransform));
		}

		// FMatrix
		if (StructName == NAME_Matrix)
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityMatrix));
		}

		// FPlane
		if (StructName == NAME_Plane)
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityPlane));
		}

		// FBox
		if (StructName == FName(TEXT("Box")))
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityBox));
		}

		// FBox2D
		if (StructName == FName(TEXT("Box2D")))
		{
			return UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityBox2D));
		}

		// Note: FSphere and FRay are not supported by Blueprint

		return nullptr;
	}
}

//————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Node.Configuration																			========

//———————— Node.Appearance																							————

FText UK2Node_SetStructRecursiveMember::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	if (StructMemberReference.IsValid())
	{
		if (CachedNodeTitle.IsOutOfDate(this))
		{
			UScriptStruct* StructType = StructMemberReference.StructType.Get();
			int32 MemberCount = StructMemberReference.MemberPaths.Num();

			if (::IsValid(StructType))
			{
				if (MemberCount == 1)
				{
					CachedNodeTitle.SetCachedText(
						FText::Format(LOCTEXT("NodeTitleSingleMember", "Set {0}.{1}"),
							StructType->GetDisplayNameText(),
							FText::FromString(StructMemberReference.MemberPaths[0])),
						this
					);
				}
				else
				{
					CachedNodeTitle.SetCachedText(
						FText::Format(LOCTEXT("NodeTitleMultipleMembers", "Set {0} [{1} members]"),
							StructType->GetDisplayNameText(),
							FText::AsNumber(MemberCount)),
						this
					);
				}
			}
			else
			{
				CachedNodeTitle.SetCachedText(
					LOCTEXT("NodeTitleInvalid", "SetStructMember (Invalid)"),
					this
				);
			}
		}
		return CachedNodeTitle;
	}

	return LOCTEXT("NodeTitle", "SetStructMember");
}

FLinearColor UK2Node_SetStructRecursiveMember::GetNodeTitleColor() const
{
	return FLinearColor(1.0f, 0.4f, 0.2f);
}

FText UK2Node_SetStructRecursiveMember::GetTooltipText() const
{
	if (StructMemberReference.IsValid())
	{
		if (CachedTooltip.IsOutOfDate(this))
		{
			UScriptStruct* StructType = StructMemberReference.StructType.Get();
			int32 MemberCount = StructMemberReference.MemberPaths.Num();

			if (::IsValid(StructType))
			{
					CachedTooltip.SetCachedText(
						FText::Format(LOCTEXT("TooltipMembers", "Sets {0} {1} in '{2}' (supports nested paths like 'Transform.Location.X')"),
							FText::AsNumber(MemberCount),
							MemberCount == 1 ? LOCTEXT("TooltipMemberSingular", "member") : LOCTEXT("TooltipMemberPlural", "members"),
							StructType->GetDisplayNameText()),
						this
					);
			}
			else
			{
				CachedTooltip.SetCachedText(
					LOCTEXT("TooltipInvalidStruct", "Sets members in a Struct (Invalid struct type)"),
					this
				);
			}
		}
		return CachedTooltip;
	}

	return LOCTEXT("TooltipDefault", "Sets multiple members in a Struct (supports nested paths)\nSelect members in the Details panel");
}

FText UK2Node_SetStructRecursiveMember::GetMenuCategory() const
{
	return LOCTEXT("MenuCategory", "Utilities|Struct Fields");
}

FSlateIcon UK2Node_SetStructRecursiveMember::GetIconAndTint(FLinearColor& OutColor) const
{
	OutColor = FLinearColor(1.0f, 0.4f, 0.2f);
	static FSlateIcon Icon("EditorStyle", "GraphEditor.MakeStruct_16x");
	return Icon;
}

//================ Pin.Management																				========

//———————— Pin.Construction																							————

void UK2Node_SetStructRecursiveMember::AllocateDefaultPins()
{
	// Create the exec pins
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Execute);
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Then);

	// Create the input pin: Struct (type determined by MemberReference)
	UEdGraphPin* StructInputPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, UK2Node_SetStructRecursiveMember::StructPinName());
	StructInputPin->PinType.bIsReference = true;

	Super::AllocateDefaultPins();

	// Update pin types according to MemberReference
	OnMemberReferenceChanged();
}

//———————— Pin.Modification																							————

void UK2Node_SetStructRecursiveMember::ReallocatePinsDuringReconstruction(TArray<UEdGraphPin*>& OldPins)
{
	// Before reconstruction, save the old input pin connections
	// Key: pin name, Value: all pins this pin is linked to
	TMap<FName, TArray<UEdGraphPin*>> OldPinConnections;
	for (UEdGraphPin* OldPin : OldPins)
	{
		if (OldPin && OldPin->Direction == EGPD_Input && OldPin->LinkedTo.Num() > 0 &&
			OldPin->PinName != UEdGraphSchema_K2::PN_Execute && OldPin->PinName != StructPinName())
		{
			OldPinConnections.Add(OldPin->PinName, OldPin->LinkedTo);
		}
	}

	Super::ReallocatePinsDuringReconstruction(OldPins);

	// After reconstruction, restore the input pin connections
	// Restore links by pin-name lookup only, without type validation (links may mis-match after a rename/refactor and need manual checking)
	for (const auto& Pair : OldPinConnections)
	{
		FName PinName = Pair.Key;
		const TArray<UEdGraphPin*>& LinkedPins = Pair.Value;

		// Find the newly created pin with the same name
		UEdGraphPin* NewPin = FindPin(PinName, EGPD_Input);
		if (NewPin && LinkedPins.Num() > 0)
		{
			// Restore the connection
			for (UEdGraphPin* LinkedPin : LinkedPins)
			{
				if (LinkedPin)
				{
					NewPin->MakeLinkTo(LinkedPin);
				}
			}
		}
	}
}

void UK2Node_SetStructRecursiveMember::PostReconstructNode()
{
	Super::PostReconstructNode();

	// Update pin types after reconstruction
	OnMemberReferenceChanged();
}

//———————— Pin.ValueChange																							————

void UK2Node_SetStructRecursiveMember::PinDefaultValueChanged(UEdGraphPin* Pin)
{
	Super::PinDefaultValueChanged(Pin);
}

void UK2Node_SetStructRecursiveMember::PinTypeChanged(UEdGraphPin* Pin)
{
	Super::PinTypeChanged(Pin);
}

//———————— Pin.Connection																							————

bool UK2Node_SetStructRecursiveMember::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	// Restrict the input pin to the correct struct type
	if (MyPin && MyPin->PinName == UK2Node_SetStructRecursiveMember::StructPinName())
	{
		// If the input pin already has a type (set from MemberReference), check the type match
		if (MyPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Struct)
		{
			if (OtherPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Struct ||
				OtherPin->PinType.PinSubCategoryObject != MyPin->PinType.PinSubCategoryObject)
			{
				UScriptStruct* ExpectedStruct = Cast<UScriptStruct>(MyPin->PinType.PinSubCategoryObject.Get());
				if (::IsValid(ExpectedStruct))
				{
					OutReason = FText::Format(LOCTEXT("InputMustBeOfType", "Input must be of type '{0}'."),
						ExpectedStruct->GetDisplayNameText()).ToString();
				}
				else
				{
					OutReason = LOCTEXT("StructTypeMismatch", "Struct type mismatch.").ToString();
				}
				return true;
			}
		}
	}

	// Check the value input pins (Wildcard connections not allowed)
	if (MyPin && MyPin->Direction == EGPD_Input && MyPin->PinName != StructPinName() && MyPin->PinName != UEdGraphSchema_K2::PN_Execute)
	{
		// If a value input pin is Wildcard, disallow the connection
		if (MyPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			OutReason = LOCTEXT("SelectMembersFirst", "Please select members in the Details panel first.").ToString();
			return true;
		}
	}

	return Super::IsConnectionDisallowed(MyPin, OtherPin, OutReason);
}

void UK2Node_SetStructRecursiveMember::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::NotifyPinConnectionListChanged(Pin);

	// When the Struct pin connection changes, sync the type and update MemberReference
	if (Pin && Pin->PinName == UK2Node_SetStructRecursiveMember::StructPinName())
	{
		if (Pin->LinkedTo.Num() > 0)
		{
			// Connected; sync the type
			UEdGraphPin* LinkedPin = Pin->LinkedTo[0];
			if (LinkedPin && LinkedPin->PinType.PinSubCategoryObject.IsValid())
			{
				UScriptStruct* ConnectedStructType = Cast<UScriptStruct>(LinkedPin->PinType.PinSubCategoryObject.Get());
				if (::IsValid(ConnectedStructType))
				{
					// Update the pin type
					Pin->PinType = LinkedPin->PinType;
					Pin->PinType.bIsReference = true;

					// Sync into MemberReference.StructType
					if (StructMemberReference.StructType != ConnectedStructType)
					{
						StructMemberReference.StructType = ConnectedStructType;

						// Verify existing MemberPaths are still valid in the new struct
						TArray<FString> ValidPaths;
						for (const FString& Path : StructMemberReference.MemberPaths)
						{
							FProperty* Property = StructMemberHelper::FindPropertyByRecursivePath(ConnectedStructType, Path);
							if (Property)
							{
								ValidPaths.Add(Path);
							}
						}

						// If any path is invalid, update MemberPaths
						if (ValidPaths.Num() != StructMemberReference.MemberPaths.Num())
						{
							StructMemberReference.MemberPaths = ValidPaths;
						}

						// Update the input pins
						OnMemberReferenceChanged();
					}

					GetGraph()->NotifyNodeChanged(this);
				}
			}
		}
		else
		{
			// Disconnected; reset to Wildcard and clear StructType
			Pin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			Pin->PinType.PinSubCategoryObject = nullptr;
			Pin->PinType.bIsReference = true;

			// Reset StructMemberReference.StructType
			if (StructMemberReference.StructType.Get())
			{
				StructMemberReference.StructType = nullptr;

				// Clear MemberPaths (no struct type anymore)
				StructMemberReference.MemberPaths.Empty();

				// Update the input pins
				OnMemberReferenceChanged();
			}

			GetGraph()->NotifyNodeChanged(this);
		}
	}
}

//———————— Pin.Reconstruct																							————

void UK2Node_SetStructRecursiveMember::ValidateNodeDuringCompilation(class FCompilerResultsLog& MessageLog) const
{
	Super::ValidateNodeDuringCompilation(MessageLog);

	if (!StructMemberReference.IsValid())
	{
		MessageLog.Error(TEXT("No members selected. Please select members in the Details panel. @@"), this);
		return;
	}

	UScriptStruct* StructType = StructMemberReference.StructType.Get();
	if (!::IsValid(StructType))
	{
		MessageLog.Error(TEXT("Struct type is invalid. @@"), this);
		return;
	}

	// Validate all paths
	for (const FString& MemberPath : StructMemberReference.MemberPaths)
	{
		FProperty* Property = StructMemberHelper::FindPropertyByRecursivePath(StructType, MemberPath);
		if (!Property)
		{
			MessageLog.Error(*FString::Printf(TEXT("Member '%s' not found in Struct type '%s'. @@"),
				*MemberPath,
				*StructType->GetDisplayNameText().ToString()), this);
			continue;
		}

		if (!StructMemberHelper::CanCreatePinForProperty(Property))
		{
			MessageLog.Error(*FString::Printf(TEXT("Member '%s' type is not supported in Blueprints. @@"),
				*MemberPath), this);
		}
	}
}

//================ Struct.Access																				========

UScriptStruct* UK2Node_SetStructRecursiveMember::GetStructType() const
{
	// Get the struct type from MemberReference only
	return StructMemberReference.StructType.Get();
}

FProperty* UK2Node_SetStructRecursiveMember::GetPropertyFromPath(const FString& MemberPath) const
{
	UScriptStruct* StructType = GetStructType();
	if (!::IsValid(StructType))
	{
		return nullptr;
	}

	return StructMemberHelper::FindPropertyByRecursivePath(StructType, MemberPath);
}

void UK2Node_SetStructRecursiveMember::SetMemberPaths(const TArray<FString>& InMemberPaths)
{
	StructMemberReference.MemberPaths = InMemberPaths;
	OnMemberReferenceChanged();
}

void UK2Node_SetStructRecursiveMember::OnMemberReferenceChanged()
{
	// Update the Struct input pin type
	if (UEdGraphPin* StructInputPin = FindPin(UK2Node_SetStructRecursiveMember::StructPinName()))
	{
		UScriptStruct* StructType = GetStructType();

		// If the pin is not connected, set its type from MemberReference
		if (StructInputPin->LinkedTo.Num() == 0)
		{
			if (::IsValid(StructType))
			{
				// Set the input pin to the specified struct type
				StructInputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
				StructInputPin->PinType.PinSubCategoryObject = StructType;
				StructInputPin->PinType.bIsReference = true;
			}
			else
			{
				// No struct type; set Wildcard
				StructInputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
				StructInputPin->PinType.PinSubCategoryObject = nullptr;
				StructInputPin->PinType.bIsReference = true;
			}
		}
	}

	// Before deleting pins, save all value input pin connections
	TMap<FName, TArray<UEdGraphPin*>> OldPinConnections;
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin && Pin->Direction == EGPD_Input && Pin->LinkedTo.Num() > 0 &&
			Pin->PinName != UEdGraphSchema_K2::PN_Execute && Pin->PinName != StructPinName())
		{
			OldPinConnections.Add(Pin->PinName, Pin->LinkedTo);
		}
	}

	// Remove all value input pins (they are recreated in the correct order)
	TArray<UEdGraphPin*> InputPinsToRemove;
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin && Pin->Direction == EGPD_Input && Pin->PinName != UEdGraphSchema_K2::PN_Execute && Pin->PinName != StructPinName())
		{
			InputPinsToRemove.Add(Pin);
		}
	}

	for (UEdGraphPin* Pin : InputPinsToRemove)
	{
		Pin->BreakAllPinLinks();
		Pins.Remove(Pin);
	}

	bool bPinTypeChanged = (InputPinsToRemove.Num() > 0);

	// Sort member paths by offset
	if (StructMemberReference.IsValid())
	{
		UScriptStruct* StructType = GetStructType();
		if (::IsValid(StructType))
		{
			// Build a paired array of paths and offset indices
			TArray<TPair<FString, TArray<int32>>> PathsWithOffsets;

			for (const FString& MemberPath : StructMemberReference.MemberPaths)
			{
				TArray<int32> OffsetIndices = StructMemberHelper::GetMemberOffsetIndices(StructType, MemberPath);
				if (OffsetIndices.Num() > 0)
				{
					PathsWithOffsets.Add(TPair<FString, TArray<int32>>(MemberPath, OffsetIndices));
				}
			}

			// Sort by offset indices (depth-first)
			PathsWithOffsets.Sort([](const TPair<FString, TArray<int32>>& A, const TPair<FString, TArray<int32>>& B)
			{
				return StructMemberHelper::CompareOffsetIndices(A.Value, B.Value);
			});

			// Create pins in sorted order
			const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();

			for (const auto& Pair : PathsWithOffsets)
			{
				const FString& MemberPath = Pair.Key;
				FName PinName = InputPinName(MemberPath);
				FProperty* Property = GetPropertyFromPath(MemberPath);

				if (!Property || !StructMemberHelper::CanCreatePinForProperty(Property))
				{
					continue;
				}

				FEdGraphPinType NewPinType;
				if (Schema->ConvertPropertyToPinType(Property, /*out*/ NewPinType))
				{
					// Convert float-precision types to double-precision for user input
					// This allows users to enter FVector values which get converted to FVector3f at compile time
					K2Node_SetStructRecursiveMember_Local::GetDoublePrecisionPinType(NewPinType);

					// Create the new pin
					UEdGraphPin* NewPin = CreatePin(EGPD_Input, NewPinType.PinCategory, PinName);
					NewPin->PinType = NewPinType;
					NewPin->PinType.bIsReference = false;  // Pass by value to allow literal inputs

					// Build the display name: convert every level of the path to a DisplayName
					FString DisplayPath;
					TArray<FString> PathParts;
					MemberPath.ParseIntoArray(PathParts, TEXT("."), true);
					const UScriptStruct* TempStructType = StructType;

					for (int32 PathIdx = 0; PathIdx < PathParts.Num(); ++PathIdx)
					{
						FProperty* PathProp = FindFProperty<FProperty>(TempStructType, FName(*PathParts[PathIdx]));
						if (PathProp)
						{
							if (!DisplayPath.IsEmpty())
							{
								DisplayPath += TEXT(".");
							}
							DisplayPath += PathProp->GetDisplayNameText().ToString();

							// Advance the struct type for the next level
							if (PathIdx < PathParts.Num() - 1)
							{
								FStructProperty* StructProp = CastField<FStructProperty>(PathProp);
								if (StructProp && StructProp->Struct)
								{
									TempStructType = StructProp->Struct;
								}
							}
						}
					}

					NewPin->PinFriendlyName = FText::FromString(DisplayPath.IsEmpty() ? MemberPath : DisplayPath);
					bPinTypeChanged = true;

					// Restore this pin's connections (if the old pin had any)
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
	}

	// Immediately notify the node change and blueprint modification
	if (bPinTypeChanged || GetStructType())
	{
		// Force a refresh of the node display
		GetGraph()->NotifyGraphChanged();

		// Notify the blueprint of the structural change
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(GetBlueprint());
	}
}

//================ Pin.Helpers																					========

FName UK2Node_SetStructRecursiveMember::InputPinName(const FString& MemberPath)
{
	// Replace dots in the path with underscores to avoid pin name conflicts
	FString SafeName = MemberPath.Replace(TEXT("."), TEXT("_"));
	return FName(*SafeName);
}

void UK2Node_SetStructRecursiveMember::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = (PropertyChangedEvent.Property != nullptr) ? PropertyChangedEvent.Property->GetFName() : NAME_None;
	const FName MemberPropertyName = (PropertyChangedEvent.MemberProperty != nullptr) ? PropertyChangedEvent.MemberProperty->GetFName() : NAME_None;

	// Check whether StructMemberReference or one of its sub-properties changed
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_SetStructRecursiveMember, StructMemberReference) ||
		MemberPropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_SetStructRecursiveMember, StructMemberReference))
	{
		// Update the pins immediately
		OnMemberReferenceChanged();
	}
}

//================ Blueprint.Integration																		========

//———————— Blueprint.Menu																							————

void UK2Node_SetStructRecursiveMember::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
{
	UClass* ActionKey = GetClass();
	if (ActionRegistrar.IsOpenForRegistration(ActionKey))
	{
		UBlueprintNodeSpawner* NodeSpawner = UBlueprintNodeSpawner::Create(GetClass());
		check(NodeSpawner != nullptr);
		ActionRegistrar.AddBlueprintAction(ActionKey, NodeSpawner);
	}
}

//———————— Blueprint.Compile																				————

HNCH_StartExpandNode(UK2Node_SetStructRecursiveMember)

void Compile() override
{
	// Validate the node configuration
	if (!OwnerNode->StructMemberReference.IsValid())
	{
		CompilerContext.MessageLog.Error(TEXT("No members selected @@"), OwnerNode);
		return;
	}

	UScriptStruct* StructType = OwnerNode->GetStructType();
	if (!::IsValid(StructType))
	{
		CompilerContext.MessageLog.Error(TEXT("Invalid struct type @@"), OwnerNode);
		return;
	}

	// Get the input pin
	UEdGraphPin* OriginalStructPin = ProxyPin(UK2Node_SetStructRecursiveMember::StructPinName());
	if (!OriginalStructPin || OriginalStructPin->LinkedTo.Num() == 0)
	{
		CompilerContext.MessageLog.Error(TEXT("Struct input must be connected @@"), OwnerNode);
		return;
	}

	// Get the exec pins
	UEdGraphPin* ExecPin = ProxyExecPin();
	UEdGraphPin* ThenPin = ProxyThenPin();

	// Cache intermediate nodes to avoid recreating Get nodes
	// Key: path prefix (e.g. "Translation", "Translation.Location")
	// Value: that path's Get node output pin
	TMap<FString, UEdGraphPin*> PathPrefixToOutputPin;

	// The previous node's Then pin, used to chain the exec flow
	UEdGraphPin* LastThenPin = ExecPin;

	// Create a node chain for each path
	for (const FString& MemberPath : OwnerNode->StructMemberReference.MemberPaths)
	{
		// Get the value input pin
		FName ValuePinName = UK2Node_SetStructRecursiveMember::InputPinName(MemberPath);
		UEdGraphPin* OriginalValuePin = ProxyPin(ValuePinName);
		if (!OriginalValuePin)
		{
			CompilerContext.MessageLog.Error(*FString::Printf(TEXT("Value pin for '%s' not found @@"), *MemberPath), OwnerNode);
			continue;
		}

		// Split the path
		TArray<FString> PathParts;
		MemberPath.ParseIntoArray(PathParts, TEXT("."), true);

		if (PathParts.Num() == 0)
		{
			continue;
		}

		// Handle nested paths: create Get nodes for the leading parts, a Set node for the last level
		UEdGraphPin* CurrentInputPin = OriginalStructPin->LinkedTo[0];  // Source pin of the original connection
		UScriptStruct* CurrentStructType = StructType;
		FString CurrentPathPrefix;  // Accumulated path prefix

		// Iterate every level of the path
		for (int32 i = 0; i < PathParts.Num(); ++i)
		{
			const FString& PartName = PathParts[i];
			bool bIsLastPart = (i == PathParts.Num() - 1);

			// Build the current path prefix
			if (CurrentPathPrefix.IsEmpty())
			{
				CurrentPathPrefix = PartName;
			}
			else
			{
				CurrentPathPrefix = CurrentPathPrefix + TEXT(".") + PartName;
			}

			if (bIsLastPart)
			{
				// Last level: create the SetStructMemberField node
				UK2Node_SetStructMember* SetMemberNode = SpawnNode<UK2Node_SetStructMember>();
				SetMemberNode->StructMemberReference.StructType = CurrentStructType;
				SetMemberNode->StructMemberReference.MemberPath = PartName;  // Single-level name only
				SetMemberNode->AllocateDefaultPins();

				// Get execution pins (but don't connect yet - we may need to insert assignment first)
				UEdGraphPin* SetExecPin = SetMemberNode->FindPin(UEdGraphSchema_K2::PN_Execute);
				UEdGraphPin* SetThenPin = SetMemberNode->FindPin(UEdGraphSchema_K2::PN_Then);

				// Connect the Struct input
				UEdGraphPin* SetStructPin = SetMemberNode->FindPin(TEXT("Struct"));
				if (SetStructPin && CurrentInputPin)
				{
					Link(CurrentInputPin, SetStructPin);
				}

				// Connect the value input
				UEdGraphPin* SetValuePin = SetMemberNode->FindPin(TEXT("FieldValue"));
				if (SetValuePin)
				{
					if (OriginalValuePin->LinkedTo.Num() > 0)
					{
						// Connected value pin - connect execution flow directly
						if (SetExecPin && LastThenPin)
						{
							Link(LastThenPin, SetExecPin);
						}
						if (SetThenPin)
						{
							LastThenPin = SetThenPin;
						}

						UEdGraphPin* SourcePin = OriginalValuePin->LinkedTo[0];

						// Check if precision conversion is needed (e.g., FVector -> FVector3f)
						UFunction* ConversionFunc = K2Node_SetStructRecursiveMember_Local::GetPrecisionConversionFunction(
							SourcePin->PinType, SetValuePin->PinType);

						if (::IsValid(ConversionFunc))
						{
							// Create conversion function call node
							UK2Node_CallFunction* ConversionNode = SpawnNode<UK2Node_CallFunction>();
							ConversionNode->SetFromFunction(ConversionFunc);
							ConversionNode->AllocateDefaultPins();

							// Find input and output pins of conversion function
							UEdGraphPin* ConvInputPin = nullptr;
							UEdGraphPin* ConvOutputPin = ConversionNode->GetReturnValuePin();

							for (UEdGraphPin* Pin : ConversionNode->Pins)
							{
								if (Pin->Direction == EGPD_Input &&
									Pin->PinName != UEdGraphSchema_K2::PN_Self &&
									Pin->PinName != UEdGraphSchema_K2::PN_Execute)
								{
									ConvInputPin = Pin;
									break;
								}
							}

							if (ConvInputPin && ConvOutputPin)
							{
								// Connect: Source -> Conversion -> SetValue
								Link(SourcePin, ConvInputPin);
								Link(ConvOutputPin, SetValuePin);
							}
							else
							{
								// Fallback: direct connection if conversion node setup failed
								Link(SourcePin, SetValuePin);
							}
						}
						else
						{
							// No conversion needed, direct connection
							Link(SourcePin, SetValuePin);
						}
					}
					else if (!OriginalValuePin->DefaultValue.IsEmpty())
					{
						// Handle literal values using function call nodes
						// This creates a real pin connection which works reliably
						// (direct DefaultValue copy fails for reference pins in the compile handler)

						// Connect execution flow directly (no assignment node needed for pure functions)
						if (SetExecPin && LastThenPin)
						{
							Link(LastThenPin, SetExecPin);
						}
						if (SetThenPin)
						{
							LastThenPin = SetThenPin;
						}

						// Check if precision conversion is needed
						UFunction* ConversionFunc = K2Node_SetStructRecursiveMember_Local::GetPrecisionConversionFunction(
							OriginalValuePin->PinType, SetValuePin->PinType);

						// For scalar types (PC_Real, PC_Boolean, PC_Int, PC_Int64, PC_Byte), always use a function node
						// to establish proper connection, since reference pins cannot accept literal values directly.
						// If conversion needed: use conversion function (e.g., VariableConvert_DoubleToFloat)
						// If no conversion needed: use identity function (e.g., Conv_IdentityDouble, Conv_IdentityBool)
						if (OriginalValuePin->PinType.PinCategory == UEdGraphSchema_K2::PC_Real)
						{
							UFunction* FuncToUse = ConversionFunc;
							if (!::IsValid(FuncToUse))
							{
								// No conversion needed - use identity function for double
								FuncToUse = UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
									GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityDouble));
							}

							if (::IsValid(FuncToUse))
							{
								UK2Node_CallFunction* FuncNode = SpawnNode<UK2Node_CallFunction>();
								FuncNode->SetFromFunction(FuncToUse);
								FuncNode->AllocateDefaultPins();

								// Find input pin (first non-exec, non-self input)
								UEdGraphPin* FuncInputPin = nullptr;
								UEdGraphPin* FuncOutputPin = FuncNode->GetReturnValuePin();

								for (UEdGraphPin* Pin : FuncNode->Pins)
								{
									if (Pin->Direction == EGPD_Input &&
										Pin->PinName != UEdGraphSchema_K2::PN_Self &&
										Pin->PinName != UEdGraphSchema_K2::PN_Execute)
									{
										FuncInputPin = Pin;
										break;
									}
								}

								if (FuncInputPin && FuncOutputPin)
								{
									// Set literal value on function's input pin
									FuncInputPin->DefaultValue = OriginalValuePin->DefaultValue;
									FuncInputPin->bDefaultValueIsIgnored = false;

									// Connect function output to target
									Link(FuncOutputPin, SetValuePin);
								}
							}
						}
						// Handle bool literal values
						else if (OriginalValuePin->PinType.PinCategory == UEdGraphSchema_K2::PC_Boolean)
						{
							UFunction* FuncToUse = UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
								GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityBool));

							if (::IsValid(FuncToUse))
							{
								UK2Node_CallFunction* FuncNode = SpawnNode<UK2Node_CallFunction>();
								FuncNode->SetFromFunction(FuncToUse);
								FuncNode->AllocateDefaultPins();

								UEdGraphPin* FuncInputPin = nullptr;
								UEdGraphPin* FuncOutputPin = FuncNode->GetReturnValuePin();

								for (UEdGraphPin* Pin : FuncNode->Pins)
								{
									if (Pin->Direction == EGPD_Input &&
										Pin->PinName != UEdGraphSchema_K2::PN_Self &&
										Pin->PinName != UEdGraphSchema_K2::PN_Execute)
									{
										FuncInputPin = Pin;
										break;
									}
								}

								if (FuncInputPin && FuncOutputPin)
								{
									FuncInputPin->DefaultValue = OriginalValuePin->DefaultValue;
									FuncInputPin->bDefaultValueIsIgnored = false;
									Link(FuncOutputPin, SetValuePin);
								}
							}
						}
						// Handle int32 literal values
						else if (OriginalValuePin->PinType.PinCategory == UEdGraphSchema_K2::PC_Int)
						{
							UFunction* FuncToUse = UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
								GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityInt));

							if (::IsValid(FuncToUse))
							{
								UK2Node_CallFunction* FuncNode = SpawnNode<UK2Node_CallFunction>();
								FuncNode->SetFromFunction(FuncToUse);
								FuncNode->AllocateDefaultPins();

								UEdGraphPin* FuncInputPin = nullptr;
								UEdGraphPin* FuncOutputPin = FuncNode->GetReturnValuePin();

								for (UEdGraphPin* Pin : FuncNode->Pins)
								{
									if (Pin->Direction == EGPD_Input &&
										Pin->PinName != UEdGraphSchema_K2::PN_Self &&
										Pin->PinName != UEdGraphSchema_K2::PN_Execute)
									{
										FuncInputPin = Pin;
										break;
									}
								}

								if (FuncInputPin && FuncOutputPin)
								{
									FuncInputPin->DefaultValue = OriginalValuePin->DefaultValue;
									FuncInputPin->bDefaultValueIsIgnored = false;
									Link(FuncOutputPin, SetValuePin);
								}
							}
						}
						// Handle int64 literal values
						else if (OriginalValuePin->PinType.PinCategory == UEdGraphSchema_K2::PC_Int64)
						{
							UFunction* FuncToUse = UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
								GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityInt64));

							if (::IsValid(FuncToUse))
							{
								UK2Node_CallFunction* FuncNode = SpawnNode<UK2Node_CallFunction>();
								FuncNode->SetFromFunction(FuncToUse);
								FuncNode->AllocateDefaultPins();

								UEdGraphPin* FuncInputPin = nullptr;
								UEdGraphPin* FuncOutputPin = FuncNode->GetReturnValuePin();

								for (UEdGraphPin* Pin : FuncNode->Pins)
								{
									if (Pin->Direction == EGPD_Input &&
										Pin->PinName != UEdGraphSchema_K2::PN_Self &&
										Pin->PinName != UEdGraphSchema_K2::PN_Execute)
									{
										FuncInputPin = Pin;
										break;
									}
								}

								if (FuncInputPin && FuncOutputPin)
								{
									FuncInputPin->DefaultValue = OriginalValuePin->DefaultValue;
									FuncInputPin->bDefaultValueIsIgnored = false;
									Link(FuncOutputPin, SetValuePin);
								}
							}
						}
						// Handle byte (uint8) and enum literal values
						else if (OriginalValuePin->PinType.PinCategory == UEdGraphSchema_K2::PC_Byte)
						{
							// Use Conv_IdentityByte for both regular bytes and enums
							// For enums, we need to set the full pin type (including PinSubCategoryObject)
							// on the function's input pin so it can accept the enum literal value
							UFunction* FuncToUse = UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
								GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityByte));

							if (::IsValid(FuncToUse))
							{
								UK2Node_CallFunction* FuncNode = SpawnNode<UK2Node_CallFunction>();
								FuncNode->SetFromFunction(FuncToUse);
								FuncNode->AllocateDefaultPins();

								UEdGraphPin* FuncInputPin = nullptr;
								UEdGraphPin* FuncOutputPin = FuncNode->GetReturnValuePin();

								for (UEdGraphPin* Pin : FuncNode->Pins)
								{
									if (Pin->Direction == EGPD_Input &&
										Pin->PinName != UEdGraphSchema_K2::PN_Self &&
										Pin->PinName != UEdGraphSchema_K2::PN_Execute)
									{
										FuncInputPin = Pin;
										break;
									}
								}

								if (FuncInputPin && FuncOutputPin)
								{
									// For enum types, copy the full pin type to preserve PinSubCategoryObject (UEnum*)
									// This allows the pin to accept enum literal values like "TargetIsPlayer"
									if (OriginalValuePin->PinType.PinSubCategoryObject.IsValid())
									{
										FuncInputPin->PinType = OriginalValuePin->PinType;
										FuncOutputPin->PinType = OriginalValuePin->PinType;
									}

									FuncInputPin->DefaultValue = OriginalValuePin->DefaultValue;
									FuncInputPin->bDefaultValueIsIgnored = false;
									Link(FuncOutputPin, SetValuePin);
								}
							}
						}
						// Handle FName literal values
						else if (OriginalValuePin->PinType.PinCategory == UEdGraphSchema_K2::PC_Name)
						{
							UFunction* FuncToUse = UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
								GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityName));

							if (::IsValid(FuncToUse))
							{
								UK2Node_CallFunction* FuncNode = SpawnNode<UK2Node_CallFunction>();
								FuncNode->SetFromFunction(FuncToUse);
								FuncNode->AllocateDefaultPins();

								UEdGraphPin* FuncInputPin = nullptr;
								UEdGraphPin* FuncOutputPin = FuncNode->GetReturnValuePin();

								for (UEdGraphPin* Pin : FuncNode->Pins)
								{
									if (Pin->Direction == EGPD_Input &&
										Pin->PinName != UEdGraphSchema_K2::PN_Self &&
										Pin->PinName != UEdGraphSchema_K2::PN_Execute)
									{
										FuncInputPin = Pin;
										break;
									}
								}

								if (FuncInputPin && FuncOutputPin)
								{
									FuncInputPin->DefaultValue = OriginalValuePin->DefaultValue;
									FuncInputPin->bDefaultValueIsIgnored = false;
									Link(FuncOutputPin, SetValuePin);
								}
							}
						}
						// Handle FString literal values
						else if (OriginalValuePin->PinType.PinCategory == UEdGraphSchema_K2::PC_String)
						{
							UFunction* FuncToUse = UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
								GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityString));

							if (::IsValid(FuncToUse))
							{
								UK2Node_CallFunction* FuncNode = SpawnNode<UK2Node_CallFunction>();
								FuncNode->SetFromFunction(FuncToUse);
								FuncNode->AllocateDefaultPins();

								UEdGraphPin* FuncInputPin = nullptr;
								UEdGraphPin* FuncOutputPin = FuncNode->GetReturnValuePin();

								for (UEdGraphPin* Pin : FuncNode->Pins)
								{
									if (Pin->Direction == EGPD_Input &&
										Pin->PinName != UEdGraphSchema_K2::PN_Self &&
										Pin->PinName != UEdGraphSchema_K2::PN_Execute)
									{
										FuncInputPin = Pin;
										break;
									}
								}

								if (FuncInputPin && FuncOutputPin)
								{
									FuncInputPin->DefaultValue = OriginalValuePin->DefaultValue;
									FuncInputPin->bDefaultValueIsIgnored = false;
									Link(FuncOutputPin, SetValuePin);
								}
							}
						}
						// Handle FText literal values
						else if (OriginalValuePin->PinType.PinCategory == UEdGraphSchema_K2::PC_Text)
						{
							UFunction* FuncToUse = UMagnusFuncLib_Convert::StaticClass()->FindFunctionByName(
								GET_FUNCTION_NAME_CHECKED(UMagnusFuncLib_Convert, Conv_IdentityText));

							if (::IsValid(FuncToUse))
							{
								UK2Node_CallFunction* FuncNode = SpawnNode<UK2Node_CallFunction>();
								FuncNode->SetFromFunction(FuncToUse);
								FuncNode->AllocateDefaultPins();

								UEdGraphPin* FuncInputPin = nullptr;
								UEdGraphPin* FuncOutputPin = FuncNode->GetReturnValuePin();

								for (UEdGraphPin* Pin : FuncNode->Pins)
								{
									if (Pin->Direction == EGPD_Input &&
										Pin->PinName != UEdGraphSchema_K2::PN_Self &&
										Pin->PinName != UEdGraphSchema_K2::PN_Execute)
									{
										FuncInputPin = Pin;
										break;
									}
								}

								if (FuncInputPin && FuncOutputPin)
								{
									FuncInputPin->DefaultValue = OriginalValuePin->DefaultValue;
									FuncInputPin->bDefaultValueIsIgnored = false;
									Link(FuncOutputPin, SetValuePin);
								}
							}
						}
						else if (::IsValid(ConversionFunc))
						{
							// Struct type with conversion needed (e.g., FVector -> FVector3f)
							UK2Node_CallFunction* ConversionNode = SpawnNode<UK2Node_CallFunction>();
							ConversionNode->SetFromFunction(ConversionFunc);
							ConversionNode->AllocateDefaultPins();

							UEdGraphPin* ConvInputPin = nullptr;
							UEdGraphPin* ConvOutputPin = ConversionNode->GetReturnValuePin();

							for (UEdGraphPin* Pin : ConversionNode->Pins)
							{
								if (Pin->Direction == EGPD_Input &&
									Pin->PinName != UEdGraphSchema_K2::PN_Self &&
									Pin->PinName != UEdGraphSchema_K2::PN_Execute)
								{
									ConvInputPin = Pin;
									break;
								}
							}

							if (ConvInputPin && ConvOutputPin)
							{
								ConvInputPin->DefaultValue = OriginalValuePin->DefaultValue;
								ConvInputPin->bDefaultValueIsIgnored = false;
								Link(ConvOutputPin, SetValuePin);
							}
						}
						else
						{
							// Struct type without conversion - use identity function for literal values
							// Direct DefaultValue copy doesn't work because SetValuePin has bIsReference=true
							UFunction* IdentityFunc = K2Node_SetStructRecursiveMember_Local::GetStructIdentityFunction(OriginalValuePin->PinType);

							if (::IsValid(IdentityFunc))
							{
								// Create identity function node to wrap the literal value
								UK2Node_CallFunction* IdentityNode = SpawnNode<UK2Node_CallFunction>();
								IdentityNode->SetFromFunction(IdentityFunc);
								IdentityNode->AllocateDefaultPins();

								// Find input pin (first non-exec, non-self input)
								UEdGraphPin* IdentityInputPin = nullptr;
								UEdGraphPin* IdentityOutputPin = IdentityNode->GetReturnValuePin();

								for (UEdGraphPin* Pin : IdentityNode->Pins)
								{
									if (Pin->Direction == EGPD_Input &&
										Pin->PinName != UEdGraphSchema_K2::PN_Self &&
										Pin->PinName != UEdGraphSchema_K2::PN_Execute)
									{
										IdentityInputPin = Pin;
										break;
									}
								}

								if (IdentityInputPin && IdentityOutputPin)
								{
									// Set literal value on identity function's input pin
									IdentityInputPin->DefaultValue = OriginalValuePin->DefaultValue;
									IdentityInputPin->bDefaultValueIsIgnored = false;

									// Connect identity function output to target
									Link(IdentityOutputPin, SetValuePin);
								}
								else
								{
									// Fallback: direct copy if identity node setup failed
									SetValuePin->PinType = OriginalValuePin->PinType;
									SetValuePin->DefaultValue = OriginalValuePin->DefaultValue;
									SetValuePin->bDefaultValueIsIgnored = false;
									SetValuePin->bDefaultValueIsReadOnly = OriginalValuePin->bDefaultValueIsReadOnly;
								}
							}
							else
							{
								// Unsupported struct type - fall back to direct copy
								SetValuePin->PinType = OriginalValuePin->PinType;
								SetValuePin->DefaultValue = OriginalValuePin->DefaultValue;
								SetValuePin->bDefaultValueIsIgnored = false;
								SetValuePin->bDefaultValueIsReadOnly = OriginalValuePin->bDefaultValueIsReadOnly;
							}
						}
					}
					else
					{
						// No value provided - just connect execution flow
						if (SetExecPin && LastThenPin)
						{
							Link(LastThenPin, SetExecPin);
						}
						if (SetThenPin)
						{
							LastThenPin = SetThenPin;
						}
					}
				}
				else
				{
					// No SetValuePin found - just connect execution flow
					if (SetExecPin && LastThenPin)
					{
						Link(LastThenPin, SetExecPin);
					}
					if (SetThenPin)
					{
						LastThenPin = SetThenPin;
					}
				}
			}
			else
			{
				// Intermediate level: create or reuse a cached GetStructMemberField node
				UEdGraphPin** CachedOutputPin = PathPrefixToOutputPin.Find(CurrentPathPrefix);
				UEdGraphPin* MemberOutputPin = nullptr;

				if (CachedOutputPin && *CachedOutputPin)
				{
					// Reuse the cached node's output
					MemberOutputPin = *CachedOutputPin;

					// Advance the current struct type (for the next level)
					FProperty* Prop = FindFProperty<FProperty>(CurrentStructType, FName(*PartName));
					if (Prop)
					{
						FStructProperty* StructProp = CastField<FStructProperty>(Prop);
						if (StructProp && StructProp->Struct)
						{
							CurrentStructType = StructProp->Struct;
						}
					}
				}
				else
				{
					// Create a new GetStructMemberField node
					UK2Node_GetStructMember* GetMemberNode = SpawnNode<UK2Node_GetStructMember>();
					GetMemberNode->StructMemberReference.StructType = CurrentStructType;
					GetMemberNode->StructMemberReference.MemberPath = PartName;  // Single-level name only
					GetMemberNode->AllocateDefaultPins();

					// Connect the input
					UEdGraphPin* MemberStructPin = GetMemberNode->FindPin(TEXT("Struct"));
					if (MemberStructPin && CurrentInputPin)
					{
						Link(CurrentInputPin, MemberStructPin);
					}

					// Get the output
					MemberOutputPin = GetMemberNode->FindPin(TEXT("FieldValue"));
					if (!MemberOutputPin)
					{
						CompilerContext.MessageLog.Error(*FString::Printf(TEXT("Missing output for '%s' @@"), *PartName), OwnerNode);
						break;
					}

					// Cache this node's output pin
					PathPrefixToOutputPin.Add(CurrentPathPrefix, MemberOutputPin);

					// Advance the current struct type
					FProperty* Prop = FindFProperty<FProperty>(CurrentStructType, FName(*PartName));
					if (Prop)
					{
						FStructProperty* StructProp = CastField<FStructProperty>(Prop);
						if (StructProp && StructProp->Struct)
						{
							CurrentStructType = StructProp->Struct;
						}
					}
				}

				// Prepare the input for the next level
				CurrentInputPin = MemberOutputPin;
			}
		}
	}

	// Link the final Then pin to the output
	if (LastThenPin && ThenPin)
	{
		Link(LastThenPin, ThenPin);
	}
}

HNCH_EndExpandNode(UK2Node_SetStructRecursiveMember)

//————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————


#undef LOCTEXT_NAMESPACE

#endif