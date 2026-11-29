/*
* Magnus Utilities
* Author: Ember, All Rights Reserved.
*/

#pragma once

#include "CoreMinimal.h"
#include "UObject/Script.h"
#include "UObject/ObjectMacros.h"
#include "UObject/UnrealType.h"
#include "UObject/ScriptMacros.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "MagnusFuncLib_Convert.generated.h"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

UCLASS()
class MAGNUS_API UMagnusFuncLib_Convert : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	//================ Scalar Precision Conversion ========

	/**
	 * Auto-cast converter from Double to Float (possible precision loss).
	 * @param Value  The double value to convert
	 * @return  The value as a float
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "To Float (Double)", CompactNodeTitle = "->", BlueprintAutocast))
	static float VariableConvert_DoubleToFloat(double Value);

	/**
	 * Auto-cast converter from Float to Double (lossless widening).
	 * @param Value  The float value to convert
	 * @return  The value as a double
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "To Double (Float)", CompactNodeTitle = "->", BlueprintAutocast))
	static double VariableConvert_FloatToDouble(float Value);

	//================ Scalar Identity (for literal value handling) ========

	/**
	 * Identity pass-through for double, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same value unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Double)", BlueprintInternalUseOnly = "true"))
	static double Conv_IdentityDouble(double Value);

	/**
	 * Identity pass-through for float, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same value unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Float)", BlueprintInternalUseOnly = "true"))
	static float Conv_IdentityFloat(float Value);

	/**
	 * Identity pass-through for bool, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same value unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Bool)", BlueprintInternalUseOnly = "true"))
	static bool Conv_IdentityBool(bool Value);

	/**
	 * Identity pass-through for int32, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same value unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Int)", BlueprintInternalUseOnly = "true"))
	static int32 Conv_IdentityInt(int32 Value);

	/**
	 * Identity pass-through for int64, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same value unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Int64)", BlueprintInternalUseOnly = "true"))
	static int64 Conv_IdentityInt64(int64 Value);

	/**
	 * Identity pass-through for uint8 (byte), used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same value unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Byte)", BlueprintInternalUseOnly = "true"))
	static uint8 Conv_IdentityByte(uint8 Value);

	/**
	 * Identity pass-through for FName, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same value unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Name)", BlueprintInternalUseOnly = "true"))
	static FName Conv_IdentityName(FName Value);

	/**
	 * Identity pass-through for FString, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same string unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (String)", BlueprintInternalUseOnly = "true"))
	static FString Conv_IdentityString(const FString& Value);

	/**
	 * Identity pass-through for FText, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same text unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Text)", BlueprintInternalUseOnly = "true"))
	static FText Conv_IdentityText(const FText& Value);

	//================ Struct Identity (for literal value handling) ========

	/**
	 * Identity pass-through for FVector2D, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same value unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Vector2D)", BlueprintInternalUseOnly = "true"))
	static FVector2D Conv_IdentityVector2D(FVector2D Value);

	/**
	 * Identity pass-through for FVector, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same value unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Vector)", BlueprintInternalUseOnly = "true"))
	static FVector Conv_IdentityVector(FVector Value);

	/**
	 * Identity pass-through for FVector4, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same value unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Vector4)", BlueprintInternalUseOnly = "true"))
	static FVector4 Conv_IdentityVector4(FVector4 Value);

	/**
	 * Identity pass-through for FRotator, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same value unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Rotator)", BlueprintInternalUseOnly = "true"))
	static FRotator Conv_IdentityRotator(FRotator Value);

	/**
	 * Identity pass-through for FQuat, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same value unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Quat)", BlueprintInternalUseOnly = "true"))
	static FQuat Conv_IdentityQuat(FQuat Value);

	/**
	 * Identity pass-through for FTransform, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same value unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Transform)", BlueprintInternalUseOnly = "true"))
	static FTransform Conv_IdentityTransform(FTransform Value);

	/**
	 * Identity pass-through for FMatrix, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same matrix unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Matrix)", BlueprintInternalUseOnly = "true"))
	static FMatrix Conv_IdentityMatrix(FMatrix Value);

	/**
	 * Identity pass-through for FPlane, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same plane unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Plane)", BlueprintInternalUseOnly = "true"))
	static FPlane Conv_IdentityPlane(FPlane Value);

	/**
	 * Identity pass-through for FBox, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same box unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Box)", BlueprintInternalUseOnly = "true"))
	static FBox Conv_IdentityBox(FBox Value);

	/**
	 * Identity pass-through for FBox2D, used internally for literal value handling.
	 * @param Value  The value to pass through
	 * @return  The same box unchanged
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "Identity (Box2D)", BlueprintInternalUseOnly = "true"))
	static FBox2D Conv_IdentityBox2D(FBox2D Value);

	// Note: FSphere and FRay are not supported by Blueprint, so no identity functions for them

	//================ Vector/Struct Precision Conversion (Double -> Float) ========

	/**
	 * Auto-cast converter from FVector (double precision) to FVector3f (float precision).
	 * @param InVector  The vector to convert
	 * @return  The single-precision vector
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "To Vector3f (Vector)", CompactNodeTitle = "->", BlueprintAutocast))
	static FVector3f Conv_VectorToVector3f(FVector InVector);

	/**
	 * Auto-cast converter from FQuat (double precision) to FQuat4f (float precision).
	 * @param InQuat  The quaternion to convert
	 * @return  The single-precision quaternion
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "To Quat4f (Quat)", CompactNodeTitle = "->", BlueprintAutocast))
	static FQuat4f Conv_QuatToQuat4f(FQuat InQuat);

	/**
	 * Auto-cast converter from FRotator (double precision) to FRotator3f (float precision).
	 * @param InRotator  The rotator to convert
	 * @return  The single-precision rotator
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "To Rotator3f (Rotator)", CompactNodeTitle = "->", BlueprintAutocast))
	static FRotator3f Conv_RotatorToRotator3f(FRotator InRotator);

	/**
	 * Auto-cast converter from FTransform (double precision) to FTransform3f (float precision).
	 * @param InTransform  The transform to convert
	 * @return  The single-precision transform
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "To Transform3f (Transform)", CompactNodeTitle = "->", BlueprintAutocast))
	static FTransform3f Conv_TransformToTransform3f(FTransform InTransform);

	/**
	 * Auto-cast converter from FVector2D (double precision) to FVector2f (float precision).
	 * @param InVector2D  The 2D vector to convert
	 * @return  The single-precision 2D vector
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "To Vector2f (Vector2D)", CompactNodeTitle = "->", BlueprintAutocast))
	static FVector2f Conv_Vector2DToVector2f(FVector2D InVector2D);

	/**
	 * Auto-cast converter from FVector4 (double precision) to FVector4f (float precision).
	 * @param InVector4  The 4D vector to convert
	 * @return  The single-precision 4D vector
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "To Vector4f (Vector4)", CompactNodeTitle = "->", BlueprintAutocast))
	static FVector4f Conv_Vector4ToVector4f(FVector4 InVector4);

	/**
	 * Auto-cast converter from FMatrix (double precision) to FMatrix44f (float precision).
	 * @param InMatrix  The matrix to convert
	 * @return  The single-precision matrix
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "To Matrix44f (Matrix)", CompactNodeTitle = "->", BlueprintAutocast))
	static FMatrix44f Conv_MatrixToMatrix44f(FMatrix InMatrix);

	/**
	 * Auto-cast converter from FPlane (double precision) to FPlane4f (float precision).
	 * @param InPlane  The plane to convert
	 * @return  The single-precision plane
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "To Plane4f (Plane)", CompactNodeTitle = "->", BlueprintAutocast))
	static FPlane4f Conv_PlaneToPlane4f(FPlane InPlane);

	/**
	 * Auto-cast converter from FBox (double precision) to FBox3f (float precision).
	 * @param InBox  The box to convert
	 * @return  The single-precision box
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "To Box3f (Box)", CompactNodeTitle = "->", BlueprintAutocast))
	static FBox3f Conv_BoxToBox3f(FBox InBox);

	/**
	 * Auto-cast converter from FBox2D (double precision) to FBox2f (float precision).
	 * @param InBox2D  The 2D box to convert
	 * @return  The single-precision 2D box
	 */
	UFUNCTION(BlueprintPure, Category = "Magnus|Convert", meta = (DisplayName = "To Box2f (Box2D)", CompactNodeTitle = "->", BlueprintAutocast))
	static FBox2f Conv_Box2DToBox2f(FBox2D InBox2D);

	// Note: FSphere3f and FRay3f are not supported by Blueprint, so no conversion functions for them

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
