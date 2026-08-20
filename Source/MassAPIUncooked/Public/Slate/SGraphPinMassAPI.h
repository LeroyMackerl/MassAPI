/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR
#include "SGraphPin.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "StructViewerFilter.h"
#endif

class SComboButton;
class UScriptStruct;

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#if WITH_EDITOR

 // Custom Pin Widget for selecting a Mass Fragment type in Blueprint nodes | 自定义 Pin Widget，用于在蓝图节点中选择 Mass Fragment 类型
class MASSAPIUNCOOKED_API SGraphPinMassFragmentType : public SGraphPin
{
public:

	//================ Slate.Arguments																				========

	SLATE_BEGIN_ARGS(SGraphPinMassFragmentType) {}
	SLATE_END_ARGS()

	//================ Construction																					========

	// Construct the widget | 构造 Widget
	void Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj);

	//================ Widget.Creation																				========

protected:

	// Override the base-class method to create the custom value-display widget | 重写基类方法，创建自定义的值显示 Widget
	virtual TSharedRef<SWidget> GetDefaultValueWidget() override;

	//================ Event.Handlers																				========

	// When the user clicks the dropdown button | 当用户点击下拉按钮时
	TSharedRef<SWidget> OnGetMenuContent();

	// When a Fragment is picked | 当 Fragment 被选择时
	void OnFragmentPicked(const UScriptStruct* SelectedFragment);

	// Get the display text of the currently selected Fragment | 获取当前选中的 Fragment 显示文本
	FText GetSelectedFragmentText() const;

	// Get the Tooltip of the currently selected Fragment | 获取当前选中的 Fragment Tooltip
	FText GetSelectedFragmentTooltip() const;

	//================ Properties.UI																					========

	// Reference to the dropdown button | 下拉按钮的引用
	TSharedPtr<SComboButton> ComboButton;

	// Get the currently selected Fragment | 获取当前选中的 Fragment
	const UScriptStruct* GetCurrentlySelectedFragment() const;

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Custom Pin Widget for selecting a general struct type in Blueprint nodes (not limited to Mass Fragments) | 自定义 Pin Widget，用于在蓝图节点中选择通用结构体类型（不限于 Mass Fragment）
class MASSAPIUNCOOKED_API SGraphPinStructType : public SGraphPin
{
public:

	//================ Slate.Arguments																				========

	SLATE_BEGIN_ARGS(SGraphPinStructType) {}
	SLATE_END_ARGS()

	//================ Construction																					========

	// Construct the widget | 构造 Widget
	void Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj);

	//================ Widget.Creation																				========

protected:

	// Override the base-class method to create the custom value-display widget | 重写基类方法，创建自定义的值显示 Widget
	virtual TSharedRef<SWidget> GetDefaultValueWidget() override;

	//================ Event.Handlers																				========

	// When the user clicks the dropdown button | 当用户点击下拉按钮时
	TSharedRef<SWidget> OnGetMenuContent();

	// When a Struct is picked | 当 Struct 被选择时
	void OnStructPicked(const UScriptStruct* SelectedStruct);

	// Get the display text of the currently selected Struct | 获取当前选中的 Struct 显示文本
	FText GetSelectedStructText() const;

	// Get the Tooltip of the currently selected Struct | 获取当前选中的 Struct Tooltip
	FText GetSelectedStructTooltip() const;

	//================ Properties.UI																					========

	// Reference to the dropdown button | 下拉按钮的引用
	TSharedPtr<SComboButton> ComboButton;

	// Get the currently selected Struct | 获取当前选中的 Struct
	const UScriptStruct* GetCurrentlySelectedStruct() const;

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Mass Fragment filter | Mass Fragment 过滤器
// Used by the StructViewer module; only shows Mass Fragment-related types | 用于 StructViewer 模块，只显示 Mass Fragment 相关的类型
class MASSAPIUNCOOKED_API FMassFragmentStructFilter : public IStructViewerFilter
{

public:

	//================ Filter.Override																			========

	// Check whether the given Fragment should be displayed | 检查指定的 Fragment 是否应该被显示
	virtual bool IsStructAllowed(
		const FStructViewerInitializationOptions& InInitOptions,
		const UScriptStruct* InFragment,
		TSharedRef<FStructViewerFilterFuncs> InFilterFuncs) override;

	// Check whether an unloaded Fragment should be displayed | 检查未加载的 Fragment 是否应该被显示
	virtual bool IsUnloadedStructAllowed(
		const FStructViewerInitializationOptions& InInitOptions,
		const FSoftObjectPath& InFragmentPath,
		TSharedRef<FStructViewerFilterFuncs> InFilterFuncs) override;

	//================ Filter.Utilities																			========

	// Check whether it is an allowed Mass Fragment type | 检查是否是允许的 Mass Fragment 类型
	bool IsAllowedMassFragmentType(const UScriptStruct* InFragment) const;

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Custom Pin Widget for selecting a Mass Tag type in Blueprint nodes | 自定义 Pin Widget，用于在蓝图节点中选择 Mass Tag 类型
class MASSAPIUNCOOKED_API SGraphPinMassTagType : public SGraphPin
{
public:

	//================ Slate.Arguments																				========

	SLATE_BEGIN_ARGS(SGraphPinMassTagType) {}
	SLATE_END_ARGS()

	//================ Construction																					========

	// Construct the widget | 构造 Widget
	void Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj);

	//================ Widget.Creation																				========

protected:

	// Override the base-class method to create the custom value-display widget | 重写基类方法，创建自定义的值显示 Widget
	virtual TSharedRef<SWidget> GetDefaultValueWidget() override;

	//================ Event.Handlers																				========

	// When the user clicks the dropdown button | 当用户点击下拉按钮时
	TSharedRef<SWidget> OnGetMenuContent();

	// When a Tag is picked | 当 Tag 被选择时
	void OnTagPicked(const UScriptStruct* SelectedTag);

	// Get the display text of the currently selected Tag | 获取当前选中的 Tag 显示文本
	FText GetSelectedTagText() const;

	// Get the Tooltip of the currently selected Tag | 获取当前选中的 Tag Tooltip
	FText GetSelectedTagTooltip() const;

	//================ Properties.UI																					========

	// Reference to the dropdown button | 下拉按钮的引用
	TSharedPtr<SComboButton> ComboButton;

	// Get the currently selected Tag | 获取当前选中的 Tag
	const UScriptStruct* GetCurrentlySelectedTag() const;

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Mass Tag filter | Mass Tag 过滤器
// Used by the StructViewer module; only shows Mass Tag-related types | 用于 StructViewer 模块，只显示 Mass Tag 相关的类型
class MASSAPIUNCOOKED_API FMassTagStructFilter : public IStructViewerFilter
{

public:

	//================ Filter.Override																			========

	// Check whether the given Tag should be displayed | 检查指定的 Tag 是否应该被显示
	virtual bool IsStructAllowed(
		const FStructViewerInitializationOptions& InInitOptions,
		const UScriptStruct* InTag,
		TSharedRef<FStructViewerFilterFuncs> InFilterFuncs) override;

	// Check whether an unloaded Tag should be displayed | 检查未加载的 Tag 是否应该被显示
	virtual bool IsUnloadedStructAllowed(
		const FStructViewerInitializationOptions& InInitOptions,
		const FSoftObjectPath& InTagPath,
		TSharedRef<FStructViewerFilterFuncs> InFilterFuncs) override;

	//================ Filter.Utilities																			========

	// Check whether it is an allowed Mass Tag type | 检查是否是允许的 Mass Tag 类型
	bool IsAllowedMassTagType(const UScriptStruct* InTag) const;

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Custom Pin Widget for selecting named flags from the FlagRegistry settings | 旗标名称下拉选择器
class MASSAPIUNCOOKED_API SGraphPinFlagNameList : public SGraphPin
{
public:

	//================ Slate.Arguments																				========

	SLATE_BEGIN_ARGS(SGraphPinFlagNameList) {}
	SLATE_END_ARGS()

	//================ Construction																					========

	void Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj);

	//================ Widget.Creation																				========

protected:

	virtual TSharedRef<SWidget> GetDefaultValueWidget() override;

	//================ Event.Handlers																				========

	TSharedRef<SWidget> OnGetMenuContent();

	void OnFlagNamePicked(FName SelectedFlagName);

	FText GetSelectedFlagNameText() const;

	FText GetSelectedFlagNameTooltip() const;

	//================ Options.Provider																			========

	// Build options list from settings registry | 从设置注册表构建选项列表
	static void RefreshFlagNameOptions(TArray<FName>& OutOptions);

	//================ Properties.UI																					========

	TSharedPtr<SComboButton> ComboButton;

	TArray<FName> FlagNameOptions;

	// Get currently selected flag name from pin DefaultValue | 获取当前选中的旗标名
	FName GetCurrentlySelectedFlagName() const;

};

#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————