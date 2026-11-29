/*
* Magnus Utilities
* Author: Ember, All Rights Reserved.
*/

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR
#include "CustomProperty/Magnus_CustomPropertyHelper.h"
#endif

#include "MagnusNodesStruct.generated.h"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#if WITH_EDITOR
// Property filter function signature
using FPropertyFilterFunc = TFunction<bool(const FProperty*)>;

// Property filter registry
class MAGNUS_API FStructMemberPropertyFilterRegistry
{
public:
	// Register a named filter
	static void RegisterFilter(FName FilterName, FPropertyFilterFunc FilterFunc);

	// Get a registered filter (returns nullptr if absent)
	static FPropertyFilterFunc* GetFilter(FName FilterName);

	// Unregister a filter
	static void UnregisterFilter(FName FilterName);

	// Clear all filters
	static void ClearAllFilters();

private:
	// Get the filter registry singleton
	static TMap<FName, FPropertyFilterFunc>& GetFilterMap();
};
#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Struct member tree node
USTRUCT(BlueprintType)
struct MAGNUS_API FStructMemberTreeNode
{
	GENERATED_BODY()

	// Member name
	UPROPERTY(BlueprintReadOnly, Category = "MassAPI|StructMember")
	FString MemberName;

	// Member display name (for UI display)
	UPROPERTY(BlueprintReadOnly, Category = "MassAPI|StructMember")
	FText DisplayName;

	// Property path (full path from the root struct to this member)
	// For example: ["TransformData", "Location", "X"]
	UPROPERTY(BlueprintReadOnly, Category = "MassAPI|StructMember")
	TArray<FString> PropertyPath;

	// Property offset path (offset at each level)
	UPROPERTY(BlueprintReadOnly, Category = "MassAPI|StructMember")
	TArray<int32> PropertyOffsets;

	// Nesting depth (0 = root-level member)
	UPROPERTY(BlueprintReadOnly, Category = "MassAPI|StructMember")
	int32 Depth = 0;

	// Default constructor
	FStructMemberTreeNode() = default;

	// Get the full property path string (dot-separated)
	// For example: "TransformData.Location.X"
	FString GetPropertyPathString() const
	{
		return FString::Join(PropertyPath, TEXT("."));
	}

	// Get the property type display text (requires runtime reflection)
	FText GetPropertyTypeText() const;

	// Check whether this is a struct type (has child members)
	bool IsStructType() const;

	//================ Utility.Functions																		========

	// Get this member's data pointer from a struct instance
	// @param StructData - pointer to the struct instance
	// @return pointer to the member data, nullptr if the path is invalid
	void* GetMemberDataPtr(void* StructData) const;

	// Get this member's data pointer from a struct instance (const version)
	const void* GetMemberDataPtr(const void* StructData) const;

	// Get this member's value (as a string)
	// @param StructData - pointer to the struct instance
	// @return string representation of the member value
	FString GetMemberValueAsString(const void* StructData) const;

	// Create the SGraphPin class name matching this member's type info
	// @return the GraphPin class name (e.g. "SGraphPinVector", "SGraphPinNum")
	FString GetGraphPinClassName() const;

	// The following fields are editor-only and not serialized
	// Property pointer (invalid at runtime)
	FProperty* Property = nullptr;

	// Owning struct type (for nested struct members)
	// Weak pointer to avoid garbage collection issues
	TWeakObjectPtr<const UScriptStruct> OwnerStruct = nullptr;

	// Child nodes (if the member is a struct, contains its members)
	TArray<TSharedPtr<FStructMemberTreeNode>> Children;

	// Parent node
	TWeakPtr<FStructMemberTreeNode> Parent;
};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Struct member reference
USTRUCT(BlueprintType)
struct MAGNUS_API FStructMemberReference
{
	GENERATED_BODY()

	/**
	 * Target struct type
	 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|StructMember")
	TObjectPtr<UScriptStruct> StructType = nullptr;

	/**
	 * Member path (e.g. "Transform")
	 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|StructMember")
	FString MemberPath;

	// Default constructor
	FStructMemberReference() = default;

	// Parameterized constructor
	FStructMemberReference(UScriptStruct* InStructType, const FString& InMemberPath)
		: StructType(InStructType)
		, MemberPath(InMemberPath)
	{
	}

	/** Check whether the reference is valid */
	bool IsValid() const
	{
		return StructType != nullptr && !MemberPath.IsEmpty();
	}

	/** Clear the reference */
	void Reset()
	{
		StructType = nullptr;
		MemberPath.Empty();
	}

	/** Get the full path description */
	FString GetFullDescription() const
	{
		if (!IsValid())
		{
			return NSLOCTEXT("MagnusNodesStruct", "InvalidStructMemberReference", "Invalid").ToString();
		}
		return FString::Printf(TEXT("%s::%s"), *StructType->GetName(), *MemberPath);
	}

	// Comparison operators
	bool operator==(const FStructMemberReference& Other) const
	{
		return StructType == Other.StructType && MemberPath == Other.MemberPath;
	}

	bool operator!=(const FStructMemberReference& Other) const
	{
		return !(*this == Other);
	}
};

#if WITH_EDITOR
BEGIN_MCPH_DEFINE(FStructMemberReference)

	MCPH_HEADER_CUSTOM
	MCPH_CHILDREN_CUSTOM

	// Property handles
	TSharedPtr<IPropertyHandle> MainPropertyHandle;
	TSharedPtr<IPropertyHandle> StructTypeHandle;
	TSharedPtr<IPropertyHandle> MemberPathHandle;

	// Currently selected struct type
	TWeakObjectPtr<const UScriptStruct> CurrentStructType = nullptr;

	// Filter function currently in use
	FPropertyFilterFunc CurrentFilterFunc = nullptr;

	// Callbacks
	void OnStructTypeChanged();

	// Get the currently displayed text
	FText GetCurrentValueText() const;

	// Build the first-level member list
	void BuildFirstLevelMemberRows(IDetailChildrenBuilder& ChildBuilder);

	// Check whether a path is selected
	bool IsPathSelected(const FString& Path) const;

	// Set the selected path (single selection)
	void SetSelectedPath(const FString& Path);

	// ====== Filtering

	// Load the filter from Meta
	void LoadFilterFromMeta();

	// Check whether a property should be shown (per the filter)
	bool ShouldShowProperty(const FProperty* Property) const;

	// ====== Built-in filters

	// Check whether it is a container type
	static bool IsContainerProperty(const FProperty* Property);

	// Check whether it is a single (non-container) type
	static bool IsSingleProperty(const FProperty* Property);

	// Check whether it is a numeric type
	static bool IsNumericProperty(const FProperty* Property);

END_MCPH_DEFINE
#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Recursive struct member reference
USTRUCT(BlueprintType)
struct MAGNUS_API FStructRecursiveMemberReference
{
	GENERATED_BODY()

	/**
	 * Target struct type
	 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|StructMember")
	TObjectPtr<UScriptStruct> StructType = nullptr;

	/**
	 * Member path list (multi-select, e.g. ["Transform.Location.X", "Transform.Rotation.Y"])
	 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "MassAPI|StructMember")
	TArray<FString> MemberPaths;

	// Default constructor
	FStructRecursiveMemberReference() = default;

	// Parameterized constructor
	FStructRecursiveMemberReference(UScriptStruct* InStructType, const TArray<FString>& InMemberPaths)
		: StructType(InStructType)
		, MemberPaths(InMemberPaths)
	{
	}

	/** Check whether the reference is valid */
	bool IsValid() const
	{
		return StructType != nullptr && MemberPaths.Num() > 0;
	}

	/** Clear the reference */
	void Reset()
	{
		StructType = nullptr;
		MemberPaths.Empty();
	}

	/** Get the full path description */
	FString GetFullDescription() const
	{
		if (!::IsValid(StructType) || MemberPaths.Num() == 0)
		{
			return NSLOCTEXT("MagnusNodesStruct", "InvalidStructRecursiveMemberReference", "Invalid").ToString();
		}

		if (MemberPaths.Num() == 1)
		{
			return FString::Printf(TEXT("%s::%s"), *StructType->GetName(), *MemberPaths[0]);
		}

		return FText::Format(NSLOCTEXT("MagnusNodesStruct", "RecursiveMemberReferenceMultipleMembers", "{0}::[{1} members]"),
			FText::FromString(StructType->GetName()),
			FText::AsNumber(MemberPaths.Num())).ToString();
	}

	// Comparison operators
	bool operator==(const FStructRecursiveMemberReference& Other) const
	{
		if (StructType != Other.StructType || MemberPaths.Num() != Other.MemberPaths.Num())
			return false;

		for (const FString& Path : MemberPaths)
		{
			if (!Other.MemberPaths.Contains(Path))
				return false;
		}
		return true;
	}

	bool operator!=(const FStructRecursiveMemberReference& Other) const
	{
		return !(*this == Other);
	}
};

#if WITH_EDITOR
BEGIN_MCPH_DEFINE(FStructRecursiveMemberReference)

	MCPH_HEADER_CUSTOM
	MCPH_CHILDREN_CUSTOM

	// Property handles
	TSharedPtr<IPropertyHandle> StructTypeHandle;
	TSharedPtr<IPropertyHandle> MemberPathsHandle;

	// Currently selected struct type
	// Weak pointer to avoid garbage collection issues
	TWeakObjectPtr<const UScriptStruct> CurrentStructType = nullptr;

	// Callbacks
	void OnStructTypeChanged();

	// Get the currently displayed text
	FText GetCurrentValueText() const;

	// Clear the selection
	FReply OnClearClicked();

	// Recursively build member rows (in ChildBuilder)
	void BuildRecursiveMemberRows(
		IDetailChildrenBuilder& ChildBuilder,
		const UScriptStruct* StructType,
		const TArray<FString>& ParentPath);

	// Recursively build member rows (in Group)
	void BuildRecursiveMemberRowsForGroup(
		IDetailGroup& Group,
		const UScriptStruct* StructType,
		const TArray<FString>& ParentPath);

	// Helper: check whether a path is selected
	bool IsPathSelected(const FString& Path) const;

	// Helper: check whether path A is a parent of path B
	// For example: IsParentOf("Transform.Location", "Transform.Location.X") returns true
	bool IsParentOf(const FString& ParentPath, const FString& ChildPath) const;

	// Helper: check whether path A is a child of path B
	bool IsChildOf(const FString& ChildPath, const FString& ParentPath) const;

	// Helper: toggle a path's selection state (handles hierarchy exclusivity)
	void TogglePathSelection(const FString& Path);

	// Helper: remove all paths with a parent/child relation to the given path
	void RemoveConflictingPaths(const FString& Path, TArray<FString>& Paths) const;

END_MCPH_DEFINE
#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Recursive struct member operation helpers
namespace StructMemberHelper
{
	// Find a property by name in a struct
	static FProperty* FindPropertyInStruct(const UStruct* InStruct, const FName InName)
	{
		if (!::IsValid(InStruct) || InName.IsNone())
		{
			return nullptr;
		}

		return FindFProperty<FProperty>(InStruct, InName);
	}

	// Find a property by single-level member name (first level only, e.g. "Translation"; no nested paths)
	static FProperty* FindPropertyBySinglePath(const UScriptStruct* InStruct, const FString& MemberPath)
	{
		if (!::IsValid(InStruct) || MemberPath.IsEmpty())
		{
			return nullptr;
		}

		// Only first-level members are supported, not nested paths (e.g. "Translation.X")
		if (MemberPath.Contains(TEXT(".")))
		{
			return nullptr;
		}

		// Look up the first-level property directly
		return FindFProperty<FProperty>(InStruct, FName(*MemberPath));
	}

	// Find a property by recursive member path (nested, e.g. "Translation.X")
	static FProperty* FindPropertyByRecursivePath(const UScriptStruct* InStruct, const FString& MemberPath)
	{
		if (!::IsValid(InStruct) || MemberPath.IsEmpty())
		{
			return nullptr;
		}

		// Split the path
		TArray<FString> PathParts;
		MemberPath.ParseIntoArray(PathParts, TEXT("."), true);

		if (PathParts.Num() == 0)
		{
			return nullptr;
		}

		// Walk the path, resolving level by level
		const UStruct* CurrentStruct = InStruct;
		FProperty* CurrentProperty = nullptr;

		for (int32 i = 0; i < PathParts.Num(); ++i)
		{
			const FString& PartName = PathParts[i];
			CurrentProperty = FindFProperty<FProperty>(CurrentStruct, FName(*PartName));

			if (!CurrentProperty)
			{
				return nullptr;
			}

			// If not the last level, check that it is a struct property
			if (i < PathParts.Num() - 1)
			{
				FStructProperty* StructProperty = CastField<FStructProperty>(CurrentProperty);
				if (!StructProperty || !StructProperty->Struct)
				{
					return nullptr;
				}
				CurrentStruct = StructProperty->Struct;
			}
		}

		return CurrentProperty;
	}

#if WITH_EDITOR
	// Check whether a pin can be created for a property
	static bool CanCreatePinForProperty(const FProperty* Property)
	{
		if (!Property)
		{
			return false;
		}

		const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();
		FEdGraphPinType DumbGraphPinType;
		return Schema->ConvertPropertyToPinType(Property, /*out*/ DumbGraphPinType);
	}
#endif

	// Compute the offset index sequence of a member path (for sorting)
	// For example: Transform.Location.X -> [0, 1, 0] (assuming Transform is #0, Location is #1 inside Transform, X is #0 inside Location)
	static TArray<int32> GetMemberOffsetIndices(const UScriptStruct* InStruct, const FString& MemberPath)
	{
		TArray<int32> OffsetIndices;

		if (!::IsValid(InStruct) || MemberPath.IsEmpty())
		{
			return OffsetIndices;
		}

		// Split the path
		TArray<FString> PathParts;
		MemberPath.ParseIntoArray(PathParts, TEXT("."), true);

		if (PathParts.Num() == 0)
		{
			return OffsetIndices;
		}

		// Walk the path, resolving the index level by level
		const UStruct* CurrentStruct = InStruct;

		for (int32 i = 0; i < PathParts.Num(); ++i)
		{
			const FString& PartName = PathParts[i];

			// Find the member's index in the current struct
			int32 MemberIndex = 0;
			bool bFound = false;

			for (TFieldIterator<FProperty> It(CurrentStruct); It; ++It)
			{
				FProperty* Property = *It;
				if (Property && Property->GetName() == PartName)
				{
					OffsetIndices.Add(MemberIndex);
					bFound = true;

					// If not the last level, check that it is a struct property
					if (i < PathParts.Num() - 1)
					{
						FStructProperty* StructProperty = CastField<FStructProperty>(Property);
						if (StructProperty && StructProperty->Struct)
						{
							CurrentStruct = StructProperty->Struct;
						}
						else
						{
							// Invalid path
							return TArray<int32>();
						}
					}
					break;
				}
				MemberIndex++;
			}

			if (!bFound)
			{
				// Member not found
				return TArray<int32>();
			}
		}

		return OffsetIndices;
	}

	// Compare two offset index sequences (depth-first)
	// Returning true means A should sort before B
	static bool CompareOffsetIndices(const TArray<int32>& A, const TArray<int32>& B)
	{
		int32 MinLen = FMath::Min(A.Num(), B.Num());

		for (int32 i = 0; i < MinLen; ++i)
		{
			if (A[i] < B[i])
			{
				return true;
			}
			else if (A[i] > B[i])
			{
				return false;
			}
			// Equal: keep comparing the next level
		}

		// If all preceding levels are equal, the shorter one sorts first
		return A.Num() < B.Num();
	}
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
