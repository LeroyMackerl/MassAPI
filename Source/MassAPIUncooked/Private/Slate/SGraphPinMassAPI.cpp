/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#include "Slate/SGraphPinMassAPI.h"

#if WITH_EDITOR
#include "Slate/SStructPicker.h"
#include "MassEntityTypes.h"
#include "MassAPIFlagSettings.h"
#include "MassAPIVersion.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraph/EdGraphSchema.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "ScopedTransaction.h"
#include "Widgets/Input/SComboBox.h"
#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#if WITH_EDITOR

//================ SGraphPinMassFragmentType																		========

//================ Construction																					========

void SGraphPinMassFragmentType::Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj)
{
	// Call the base class Construct | 调用基类的 Construct
	SGraphPin::Construct(SGraphPin::FArguments(), InGraphPinObj);
}

//================ Widget.Creation																				========

TSharedRef<SWidget> SGraphPinMassFragmentType::GetDefaultValueWidget()
{
	// Create a combo button to display and pick the Fragment | 创建下拉按钮，用于显示和选择 Fragment
	return SAssignNew(ComboButton, SComboButton)
		.OnGetMenuContent(this, &SGraphPinMassFragmentType::OnGetMenuContent)
		.ContentPadding(FMargin(2.0f, 2.0f))
		.ButtonContent()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(1.0f)
			[
				SNew(STextBlock)
				.Text(this, &SGraphPinMassFragmentType::GetSelectedFragmentText)
				.ToolTipText(this, &SGraphPinMassFragmentType::GetSelectedFragmentTooltip)
				.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")))
			]
		];
}

//================ Event.Handlers																				========

TSharedRef<SWidget> SGraphPinMassFragmentType::OnGetMenuContent()
{
	// Get the currently selected Fragment | 获取当前选中的 Fragment
	const UScriptStruct* CurrentFragment = GetCurrentlySelectedFragment();

	// Create a Fragment Picker (uses SStructPicker + custom filter) | 创建 Fragment Picker (使用 SStructPicker + 自定义过滤器)
	return SNew(SBox)
		.MinDesiredWidth(480.f)
		.MaxDesiredHeight(480.f)
		[
			SNew(SStructPicker)
			.InitiallySelectedStruct(CurrentFragment)
			.AllowNoneOption(true)
			.ShowSearchBox(true)
			.StructFilter(MakeShared<FMassFragmentStructFilter>())
			.OnStructPicked(this, &SGraphPinMassFragmentType::OnFragmentPicked)
		];
}

void SGraphPinMassFragmentType::OnFragmentPicked(const UScriptStruct* SelectedFragment)
{
	if (GraphPinObj)
	{
		// Create a transaction to support undo/redo | 创建事务以支持撤销/重做
		const FScopedTransaction Transaction(FText::FromString(TEXT("Change Fragment Type")));
		GraphPinObj->Modify();

		// Set the new Fragment type | 设置新的 Fragment 类型
		GraphPinObj->DefaultObject = const_cast<UScriptStruct*>(SelectedFragment);

		// Notify the Schema that the value changed | 通知 Schema 值已改变
		if (const UEdGraphSchema* Schema = GraphPinObj->GetSchema())
		{
			Schema->TrySetDefaultObject(*GraphPinObj, const_cast<UScriptStruct*>(SelectedFragment));
		}

		// Fire the pin value changed event | 触发引脚值改变事件
		if (GraphPinObj->GetOwningNode())
		{
			GraphPinObj->GetOwningNode()->PinDefaultValueChanged(GraphPinObj);
		}

		// Close the dropdown menu | 关闭下拉菜单
		if (ComboButton.IsValid())
		{
			ComboButton->SetIsOpen(false);
		}
	}
}

FText SGraphPinMassFragmentType::GetSelectedFragmentText() const
{
	const UScriptStruct* CurrentFragment = GetCurrentlySelectedFragment();

	if (CurrentFragment)
	{
		// Show the Fragment name | 显示 Fragment 的名称
		return FText::FromString(CurrentFragment->GetName());
	}

	// Show a placeholder when nothing is selected | 未选择时显示占位符
	return FText::FromString(TEXT("Select Fragment..."));
}

FText SGraphPinMassFragmentType::GetSelectedFragmentTooltip() const
{
	const UScriptStruct* CurrentFragment = GetCurrentlySelectedFragment();

	if (CurrentFragment)
	{
		// Show the full Fragment path | 显示完整的 Fragment 路径
		return FText::FromString(CurrentFragment->GetPathName());
	}

	return FText::FromString(TEXT("Click to select a Mass Fragment type"));
}

//================ Properties.UI																					========

const UScriptStruct* SGraphPinMassFragmentType::GetCurrentlySelectedFragment() const
{
	if (GraphPinObj && GraphPinObj->DefaultObject)
	{
		return Cast<UScriptStruct>(GraphPinObj->DefaultObject);
	}

	return nullptr;
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ SGraphPinStructType																			========

//================ Construction																					========

void SGraphPinStructType::Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj)
{
	// Call the base class Construct | 调用基类的 Construct
	SGraphPin::Construct(SGraphPin::FArguments(), InGraphPinObj);
}

//================ Widget.Creation																				========

TSharedRef<SWidget> SGraphPinStructType::GetDefaultValueWidget()
{
	// Create a combo button to display and pick the Struct | 创建下拉按钮，用于显示和选择 Struct
	return SAssignNew(ComboButton, SComboButton)
		.OnGetMenuContent(this, &SGraphPinStructType::OnGetMenuContent)
		.ContentPadding(FMargin(2.0f, 2.0f))
		.ButtonContent()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(1.0f)
			[
				SNew(STextBlock)
				.Text(this, &SGraphPinStructType::GetSelectedStructText)
				.ToolTipText(this, &SGraphPinStructType::GetSelectedStructTooltip)
				.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")))
			]
		];
}

//================ Event.Handlers																				========

TSharedRef<SWidget> SGraphPinStructType::OnGetMenuContent()
{
	// Get the currently selected Struct | 获取当前选中的 Struct
	const UScriptStruct* CurrentStruct = GetCurrentlySelectedStruct();

	// Create a generic Struct Picker | 创建通用 Struct Picker
	return SNew(SBox)
		.MinDesiredWidth(480.f)
		.MaxDesiredHeight(480.f)
		[
			SNew(SStructPicker)
			.InitiallySelectedStruct(CurrentStruct)
			.AllowNoneOption(true)
			.ShowSearchBox(true)
			.OnStructPicked(this, &SGraphPinStructType::OnStructPicked)
		];
}

void SGraphPinStructType::OnStructPicked(const UScriptStruct* SelectedStruct)
{
	if (GraphPinObj)
	{
		// Create a transaction to support undo/redo | 创建事务以支持撤销/重做
		const FScopedTransaction Transaction(FText::FromString(TEXT("Change Struct Type")));
		GraphPinObj->Modify();

		// Set the new Struct type | 设置新的 Struct 类型
		GraphPinObj->DefaultObject = const_cast<UScriptStruct*>(SelectedStruct);

		// Notify the Schema that the value changed | 通知 Schema 值已改变
		if (const UEdGraphSchema* Schema = GraphPinObj->GetSchema())
		{
			Schema->TrySetDefaultObject(*GraphPinObj, const_cast<UScriptStruct*>(SelectedStruct));
		}

		// Fire the pin value changed event | 触发引脚值改变事件
		if (GraphPinObj->GetOwningNode())
		{
			GraphPinObj->GetOwningNode()->PinDefaultValueChanged(GraphPinObj);
		}

		// Close the dropdown menu | 关闭下拉菜单
		if (ComboButton.IsValid())
		{
			ComboButton->SetIsOpen(false);
		}
	}
}

FText SGraphPinStructType::GetSelectedStructText() const
{
	const UScriptStruct* CurrentStruct = GetCurrentlySelectedStruct();

	if (CurrentStruct)
	{
		// Show the Struct name | 显示 Struct 的名称
		return FText::FromString(CurrentStruct->GetName());
	}

	// Show a placeholder when nothing is selected | 未选择时显示占位符
	return FText::FromString(TEXT("Select Struct..."));
}

FText SGraphPinStructType::GetSelectedStructTooltip() const
{
	const UScriptStruct* CurrentStruct = GetCurrentlySelectedStruct();

	if (CurrentStruct)
	{
		// Show the full Struct path | 显示完整的 Struct 路径
		return FText::FromString(CurrentStruct->GetPathName());
	}

	return FText::FromString(TEXT("Click to select a Struct type"));
}

//================ Properties.UI																					========

const UScriptStruct* SGraphPinStructType::GetCurrentlySelectedStruct() const
{
	if (GraphPinObj && GraphPinObj->DefaultObject)
	{
		return Cast<UScriptStruct>(GraphPinObj->DefaultObject);
	}

	return nullptr;
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ FMassFragmentStructFilter																		========

bool FMassFragmentStructFilter::IsStructAllowed(
	const FStructViewerInitializationOptions& InInitOptions,
	const UScriptStruct* InFragment,
	TSharedRef<FStructViewerFilterFuncs> InFilterFuncs)
{
	if (!InFragment)
	{
		return false;
	}

	// Check whether it is an allowed Mass Fragment type | 检查是否是允许的 Mass Fragment 类型
	return IsAllowedMassFragmentType(InFragment);
}

bool FMassFragmentStructFilter::IsUnloadedStructAllowed(
	const FStructViewerInitializationOptions& InInitOptions,
	const FSoftObjectPath& InFragmentPath,
	TSharedRef<FStructViewerFilterFuncs> InFilterFuncs)
{
	// 未加载的结构体都是用户自定义结构体（User Defined Structs）
	// User-defined structs support no inheritance, so they can never be a Mass Fragment subclass | 用户自定义结构体不支持继承，因此永远不可能是 Mass Fragment 的子类
	// All Mass Fragments are C++ native structs loaded at startup | 所有的 Mass Fragment 都是 C++ 原生结构体，在启动时就会被加载
	// Therefore return false here, filtering out all unloaded structs | 因此这里直接返回 false，过滤掉所有未加载的结构体
	return false;
}

//================ Filter.Utilities																				========

bool FMassFragmentStructFilter::IsAllowedMassFragmentType(const UScriptStruct* InFragment) const
{
	if (!InFragment)
	{
		return false;
	}

	// Get the Mass Fragment base types | 获取 Mass Fragment 基类型
	static const UScriptStruct* MassFragmentStruct = FMassFragment::StaticStruct();
	static const UScriptStruct* MassChunkFragmentStruct = FMassChunkFragment::StaticStruct();
	static const UScriptStruct* MassSharedFragmentStruct = FMassSharedFragment::StaticStruct();
#if MASSAPI_ENGINE_AT_LEAST(5, 5)
	static const UScriptStruct* MassConstSharedFragmentStruct = FMassConstSharedFragment::StaticStruct();
#endif

	// Check whether it inherits from one of these 4 Fragment types | 检查是否继承自这 4 种 Fragment 类型之一
	const bool bIsMassFragment = InFragment->IsChildOf(MassFragmentStruct);
	const bool bIsChunkFragment = InFragment->IsChildOf(MassChunkFragmentStruct);
	const bool bIsSharedFragment = InFragment->IsChildOf(MassSharedFragmentStruct);
#if MASSAPI_ENGINE_AT_LEAST(5, 5)
	const bool bIsConstSharedFragment = InFragment->IsChildOf(MassConstSharedFragmentStruct);
	return bIsMassFragment || bIsChunkFragment || bIsSharedFragment || bIsConstSharedFragment;
#else
	// 5.4: no engine const-shared type exists. | 5.4 无引擎常量共享类型。
	return bIsMassFragment || bIsChunkFragment || bIsSharedFragment;
#endif
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ SGraphPinMassTagType																				========

//================ Construction																					========

void SGraphPinMassTagType::Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj)
{
	// Call the base class Construct | 调用基类的 Construct
	SGraphPin::Construct(SGraphPin::FArguments(), InGraphPinObj);
}

//================ Widget.Creation																				========

TSharedRef<SWidget> SGraphPinMassTagType::GetDefaultValueWidget()
{
	// Create a combo button to display and pick the Tag | 创建下拉按钮，用于显示和选择 Tag
	return SAssignNew(ComboButton, SComboButton)
		.OnGetMenuContent(this, &SGraphPinMassTagType::OnGetMenuContent)
		.ContentPadding(FMargin(2.0f, 2.0f))
		.ButtonContent()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(1.0f)
			[
				SNew(STextBlock)
				.Text(this, &SGraphPinMassTagType::GetSelectedTagText)
				.ToolTipText(this, &SGraphPinMassTagType::GetSelectedTagTooltip)
				.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")))
			]
		];
}

//================ Event.Handlers																				========

TSharedRef<SWidget> SGraphPinMassTagType::OnGetMenuContent()
{
	// Get the currently selected Tag | 获取当前选中的 Tag
	const UScriptStruct* CurrentTag = GetCurrentlySelectedTag();

	// Create a Tag Picker (uses SStructPicker + custom filter) | 创建 Tag Picker (使用 SStructPicker + 自定义过滤器)
	return SNew(SBox)
		.MinDesiredWidth(480.f)
		.MaxDesiredHeight(480.f)
		[
			SNew(SStructPicker)
			.InitiallySelectedStruct(CurrentTag)
			.AllowNoneOption(true)
			.ShowSearchBox(true)
			.StructFilter(MakeShared<FMassTagStructFilter>())
			.OnStructPicked(this, &SGraphPinMassTagType::OnTagPicked)
		];
}

void SGraphPinMassTagType::OnTagPicked(const UScriptStruct* SelectedTag)
{
	if (GraphPinObj)
	{
		// Create a transaction to support undo/redo | 创建事务以支持撤销/重做
		const FScopedTransaction Transaction(FText::FromString(TEXT("Change Tag Type")));
		GraphPinObj->Modify();

		// Set the new Tag type | 设置新的 Tag 类型
		GraphPinObj->DefaultObject = const_cast<UScriptStruct*>(SelectedTag);

		// Notify the Schema that the value changed | 通知 Schema 值已改变
		if (const UEdGraphSchema* Schema = GraphPinObj->GetSchema())
		{
			Schema->TrySetDefaultObject(*GraphPinObj, const_cast<UScriptStruct*>(SelectedTag));
		}

		// Fire the pin value changed event | 触发引脚值改变事件
		if (GraphPinObj->GetOwningNode())
		{
			GraphPinObj->GetOwningNode()->PinDefaultValueChanged(GraphPinObj);
		}

		// Close the dropdown menu | 关闭下拉菜单
		if (ComboButton.IsValid())
		{
			ComboButton->SetIsOpen(false);
		}
	}
}

FText SGraphPinMassTagType::GetSelectedTagText() const
{
	const UScriptStruct* CurrentTag = GetCurrentlySelectedTag();

	if (CurrentTag)
	{
		// Show the Tag name | 显示 Tag 的名称
		return FText::FromString(CurrentTag->GetName());
	}

	// Show a placeholder when nothing is selected | 未选择时显示占位符
	return FText::FromString(TEXT("Select Tag..."));
}

FText SGraphPinMassTagType::GetSelectedTagTooltip() const
{
	const UScriptStruct* CurrentTag = GetCurrentlySelectedTag();

	if (CurrentTag)
	{
		// Show the full Tag path | 显示完整的 Tag 路径
		return FText::FromString(CurrentTag->GetPathName());
	}

	return FText::FromString(TEXT("Click to select a Mass Tag type"));
}

//================ Properties.UI																					========

const UScriptStruct* SGraphPinMassTagType::GetCurrentlySelectedTag() const
{
	if (GraphPinObj && GraphPinObj->DefaultObject)
	{
		return Cast<UScriptStruct>(GraphPinObj->DefaultObject);
	}

	return nullptr;
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ FMassTagStructFilter																			========

bool FMassTagStructFilter::IsStructAllowed(
	const FStructViewerInitializationOptions& InInitOptions,
	const UScriptStruct* InTag,
	TSharedRef<FStructViewerFilterFuncs> InFilterFuncs)
{
	if (!InTag)
	{
		return false;
	}

	// Check whether it is an allowed Mass Tag type | 检查是否是允许的 Mass Tag 类型
	return IsAllowedMassTagType(InTag);
}

bool FMassTagStructFilter::IsUnloadedStructAllowed(
	const FStructViewerInitializationOptions& InInitOptions,
	const FSoftObjectPath& InTagPath,
	TSharedRef<FStructViewerFilterFuncs> InFilterFuncs)
{
	// 未加载的结构体都是用户自定义结构体（User Defined Structs）
	// User-defined structs support no inheritance, so they can never be a Mass Tag subclass | 用户自定义结构体不支持继承，因此永远不可能是 Mass Tag 的子类
	// All Mass Tags are C++ native structs loaded at startup | 所有的 Mass Tag 都是 C++ 原生结构体，在启动时就会被加载
	// Therefore return false here, filtering out all unloaded structs | 因此这里直接返回 false，过滤掉所有未加载的结构体
	return false;
}

//================ Filter.Utilities																				========

bool FMassTagStructFilter::IsAllowedMassTagType(const UScriptStruct* InTag) const
{
	if (!InTag)
	{
		return false;
	}

	// Get the Mass Tag base type | 获取 Mass Tag 基类型
	static const UScriptStruct* MassTagStruct = FMassTag::StaticStruct();

	// Check whether it inherits from FMassTag | 检查是否继承自 FMassTag
	return InTag->IsChildOf(MassTagStruct);
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ SGraphPinFlagNameList | 旗标名称下拉选择器                                                  ========

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

void SGraphPinFlagNameList::Construct(const FArguments& InArgs, UEdGraphPin* InGraphPinObj)
{
	SGraphPin::Construct(SGraphPin::FArguments(), InGraphPinObj);
	RefreshFlagNameOptions(FlagNameOptions);
}

TSharedRef<SWidget> SGraphPinFlagNameList::GetDefaultValueWidget()
{
	return SAssignNew(ComboButton, SComboButton)
		.OnGetMenuContent(this, &SGraphPinFlagNameList::OnGetMenuContent)
		.ContentPadding(FMargin(2.0f, 2.0f))
		.ButtonContent()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(1.0f)
			[
				SNew(STextBlock)
				.Text(this, &SGraphPinFlagNameList::GetSelectedFlagNameText)
				.ToolTipText(this, &SGraphPinFlagNameList::GetSelectedFlagNameTooltip)
				.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")))
			]
		];
}

TSharedRef<SWidget> SGraphPinFlagNameList::OnGetMenuContent()
{
	// Refresh options from settings (designer may have added flags since last open) | 从设置刷新选项
	RefreshFlagNameOptions(FlagNameOptions);

	return SNew(SBox)
		.MinDesiredWidth(280.f)
		.MaxDesiredHeight(400.f)
		[
			SNew(SComboBox<FName>)
			.OptionsSource(&FlagNameOptions)
			.InitiallySelectedItem(GetCurrentlySelectedFlagName())
			.OnSelectionChanged_Lambda([this](FName Item, ESelectInfo::Type)
			{
				OnFlagNamePicked(Item);
			})
			.OnGenerateWidget_Lambda([](FName Item) -> TSharedRef<SWidget>
			{
				return SNew(SBox)
					.Padding(FMargin(6.0f, 3.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromName(Item))
						.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")))
					];
			})
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { return GetSelectedFlagNameText(); })
				.Font(FAppStyle::GetFontStyle(TEXT("PropertyWindow.NormalFont")))
			]
		];
}

void SGraphPinFlagNameList::OnFlagNamePicked(FName SelectedFlagName)
{
	if (GraphPinObj)
	{
		const FScopedTransaction Transaction(FText::FromString(TEXT("Change Flag Name")));
		GraphPinObj->Modify();

		// Write FName string to DefaultValue | 将 FName 字符串写入 DefaultValue
		GraphPinObj->DefaultValue = SelectedFlagName.ToString();

		if (const UEdGraphSchema* Schema = GraphPinObj->GetSchema())
		{
			Schema->TrySetDefaultValue(*GraphPinObj, SelectedFlagName.ToString());
		}

		if (GraphPinObj->GetOwningNode())
		{
			GraphPinObj->GetOwningNode()->PinDefaultValueChanged(GraphPinObj);
		}

		if (ComboButton.IsValid())
		{
			ComboButton->SetIsOpen(false);
		}
	}
}

FText SGraphPinFlagNameList::GetSelectedFlagNameText() const
{
	const FName Current = GetCurrentlySelectedFlagName();
	if (!Current.IsNone())
	{
		return FText::FromName(Current);
	}
	return FText::FromString(TEXT("Select Flag..."));
}

FText SGraphPinFlagNameList::GetSelectedFlagNameTooltip() const
{
	const FName Current = GetCurrentlySelectedFlagName();
	if (!Current.IsNone())
	{
		return FText::FromName(Current);
	}
	return FText::FromString(TEXT("Click to select a flag name from Project Settings | 从项目设置选择旗标名"));
}

void SGraphPinFlagNameList::RefreshFlagNameOptions(TArray<FName>& OutOptions)
{
	OutOptions.Reset();
	if (const UMassAPIFlagSettings* Settings = GetDefault<UMassAPIFlagSettings>())
	{
		Settings->FlagRegistry.GetKeys(OutOptions);
		// Sort for consistent UI | 排序保持 UI 一致性
		OutOptions.Sort([](const FName& A, const FName& B) { return A.FastLess(B); });
	}
}

FName SGraphPinFlagNameList::GetCurrentlySelectedFlagName() const
{
	if (GraphPinObj && !GraphPinObj->DefaultValue.IsEmpty())
	{
		return FName(*GraphPinObj->DefaultValue);
	}
	return NAME_None;
}

#endif // WITH_EDITOR

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
