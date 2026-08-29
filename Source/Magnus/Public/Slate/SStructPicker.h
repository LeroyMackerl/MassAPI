/*
* Magnus Extension
* Author: Ember, All Rights Reserved.
*/

#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "StructViewerFilter.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SComboButton;
struct FStructMemberTreeNode;

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Generic Struct Picker Widget
class MAGNUS_API SStructPicker : public SCompoundWidget
{

public:

	//================ Delegates																				========

	// Callback delegate fired when a struct is picked | 当 Struct 被选择时的回调委托
	DECLARE_DELEGATE_OneParam(FOnStructPicked, const UScriptStruct* /*SelectedStruct*/);

	//================ Slate.Arguments																			========

	SLATE_BEGIN_ARGS(SStructPicker)
		: _InitiallySelectedStruct(nullptr)
		, _AllowNoneOption(false)
		, _ShowSearchBox(true)
		, _StructFilter(nullptr)
	{}
		// Initially selected struct | 初始选中的 Struct
		SLATE_ARGUMENT(const UScriptStruct*, InitiallySelectedStruct)

		// Whether selecting the "None" option is allowed | 是否允许选择 "None" 选项
		SLATE_ARGUMENT(bool, AllowNoneOption)

		// Whether to show the search box | 是否显示搜索框
		SLATE_ARGUMENT(bool, ShowSearchBox)

		// Custom struct filter (optional — all structs shown when unset) | 自定义 Struct 过滤器（可选，不指定则显示所有结构体）
		SLATE_ARGUMENT(TSharedPtr<IStructViewerFilter>, StructFilter)

		// Callback when a struct is picked | 当 Struct 被选择时的回调
		SLATE_EVENT(FOnStructPicked, OnStructPicked)

	SLATE_END_ARGS()

	//================ Construction																				========

	// Constructor | 构造函数
	SStructPicker();
	virtual ~SStructPicker();

	// Construct the widget | 构造 Widget
	void Construct(const FArguments& InArgs);

	//================ Widget.Creation																			========

	// Create the internal struct viewer widget | 创建内部的 Struct Viewer Widget
	TSharedRef<SWidget> CreateStructViewerWidget();

	// Create the version using the engine StructViewer module | 创建使用引擎 StructViewer 模块的版本
	TSharedRef<SWidget> CreateUsingStructViewerModule();

	//================ Event.Handlers																			========

	// Handle the struct selection event | 处理 Struct 选择事件
	void OnStructSelected(const UScriptStruct* InStruct);

	//================ Properties.State																			========

	// Currently selected struct | 当前选中的 Struct
	const UScriptStruct* SelectedStruct;

	// Struct picked callback | Struct 选择回调
	FOnStructPicked OnStructPicked;

	// Whether the "None" option is allowed | 是否允许 "None" 选项
	bool bAllowNoneOption = false;

	// Whether to show the search box | 是否显示搜索框
	bool bShowSearchBox = false;

	// Custom filter | 自定义过滤器
	TSharedPtr<IStructViewerFilter> CustomStructFilter;

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Generic struct filter (no restriction — allows every struct) | 通用 Struct 过滤器（不做任何限制，允许所有结构体）
// Used by the StructViewer module | 用于 StructViewer 模块
class MAGNUS_API FGenericStructFilter : public IStructViewerFilter
{

public:

	//================ Filter.Override																			========

	// Check whether the given struct should be shown | 检查指定的 Struct 是否应该被显示
	virtual bool IsStructAllowed(
		const FStructViewerInitializationOptions& InInitOptions,
		const UScriptStruct* InStruct,
		TSharedRef<FStructViewerFilterFuncs> InFilterFuncs) override;

	// Check whether an unloaded struct should be shown | 检查未加载的 Struct 是否应该被显示
	virtual bool IsUnloadedStructAllowed(
		const FStructViewerInitializationOptions& InInitOptions,
		const FSoftObjectPath& InStructPath,
		TSharedRef<FStructViewerFilterFuncs> InFilterFuncs) override;

};

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#endif