/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#pragma once

#include "CoreMinimal.h"
#include "K2Node.h"
#include "MassAPIEnums.h"
#include "Property/MagnusNodesStruct.h"
#include "K2Node_GetMassFragment.generated.h"

class FBlueprintActionDatabaseRegistrar;
class FKismetCompilerContext;
class UEdGraph;
class UEdGraphPin;
class UScriptStruct;

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

UCLASS()
class MASSAPIUNCOOKED_API UK2Node_GetMassFragment : public UK2Node
{
	GENERATED_BODY()

public:

	//================ Node.Configuration																		========

	//———————— Node.Config																							————

	virtual bool IsNodePure() const override { return true; }
	virtual bool ShouldShowNodeProperties() const override { return true; }

	//———————— WorldContext.Pin																					————

	/** Show an optional WorldContext input pin (off by default; when checked the pin appears and is wired through to the internal calls) | 显示可选的 WorldContext 输入引脚（默认关闭；勾选后出现并透传到内部调用） */
	UPROPERTY(EditAnywhere, Category = "WorldContext", DisplayName = "Show World Context Pin")
	bool bShowWorldContext = false;

	//———————— Node.Appearance																						————

	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FText GetMenuCategory() const override;
	virtual FText GetTooltipText() const override;
	virtual FSlateIcon GetIconAndTint(FLinearColor& OutColor) const override;
	virtual FLinearColor GetNodeTitleColor() const override;

	//================ Pin.Management																			========

	//———————— Pin.Construction																						————

	virtual void AllocateDefaultPins() override;

	//———————— Pin.Modification																						————

	virtual void ReallocatePinsDuringReconstruction(TArray<UEdGraphPin*>& OldPins) override;
	virtual void PostReconstructNode() override;

	//———————— Pin.ValueChange																						————

	virtual void PinDefaultValueChanged(UEdGraphPin* Pin) override;

	//———————— Pin.Connection																						————

	virtual bool IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const override;
	virtual void NotifyPinConnectionListChanged(UEdGraphPin* Pin) override;

	//================ DataSource.Access																		========

	// Cached DataSource type | 缓存的DataSource类型
	EMassFragmentSourceDataType CachedDataSourceType = EMassFragmentSourceDataType::None;

	// Update the DataSource type (inferred from the pin type) | 更新DataSource类型（从引脚类型推断）
	void UpdateDataSourceType();

	//================ Fragment.Access																			========

	UScriptStruct* GetFragmentStruct() const;
	UScriptStruct* GetFragmentStructFromOldPins(const TArray<UEdGraphPin*>& OldPins) const;
	virtual void OnFragmentTypeChanged();
	virtual bool IsValidFragmentStruct(const UScriptStruct* Struct) const;

	//================ Member.Access																			========

	/** Whether to get a struct member (if True, shows member selection instead of the Fragment pin) | 是否获取结构体成员（如果为True，则显示成员选择而非Fragment引脚） */
	UPROPERTY(EditAnywhere, Category = "MemberSelection")
	bool bGetMember = false;

	/** Struct member reference (supports recursive nesting and multi-select; used when bGetMember=True) | 结构体成员引用（支持递归嵌套和多选，当bGetMember=True时使用） */
	UPROPERTY(EditAnywhere, Category = "MemberSelection", meta = (EditCondition = "bGetMember"))
	FStructRecursiveMemberReference StructMemberReference;

	/** Called when the member reference changes | 当成员引用改变时调用 */
	virtual void OnMemberReferenceChanged();

	//================ Editor.PropertyChange																	========

	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

	//================ Blueprint.Integration																	========

	virtual void GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const override;

	//================ Compiler.Integration																		========

	virtual void ExpandNode(FKismetCompilerContext& CompilerContext, UEdGraph* SourceGraph) override;

	//================ Pin.Names																				========

	static FName DataSourcePinName() { return TEXT("DataSource"); }
	static FName FragmentTypePinName() { return TEXT("FragmentType"); }
	static FName FragmentOutPinName() { return TEXT("OutFragment"); }
	static FName OutputPinName(const FString& MemberPath);  // Member output pin name | 成员输出引脚名称

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
