/*
* Magnus Extension
* Author: Ember, All Rights Reserved.
*/

#pragma once

#if WITH_EDITOR

#if WITH_EDITOR

#include "CoreMinimal.h"

// Widget-related headers
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Colors/SColorBlock.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SOverlay.h"
#include "Styling/SlateColor.h"
#include "Styling/AppStyle.h"
#include "Framework/SlateDelegates.h"
#include "Misc/Attribute.h"

#include "Kismet/KismetMathLibrary.h"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//———————— Widget Creator						    																        ————

// Generic dynamic grid UI template function
inline TSharedRef<SWidget> MCWH_ComboValueOptions(
	const TArray<TPair<TFunction<TSharedRef<SWidget>(int32)>, float>>& ColumnDefinitions,
	int32 PropertyRow = 2,
	float MinWidgetHeight = 0.f,
	float ComboSpacerWidth = 15.f,
	float EdgeSpacerHeight = 5.f)
{
	// Create the horizontal box container
	TSharedRef<SHorizontalBox> HorizontalBox = SNew(SHorizontalBox);

	// Iterate each column definition
	for (int32 ColIndex = 0; ColIndex < ColumnDefinitions.Num(); ++ColIndex)
	{
		const TPair<TFunction<TSharedRef<SWidget>(int32)>, float>& ColumnDef = ColumnDefinitions[ColIndex];
		const TFunction<TSharedRef<SWidget>(int32)>& GetWidgetForRow = ColumnDef.Key;
		const float ColumnWidth = ColumnDef.Value;

		// Unless this is the first column, add a spacer
		if (ColIndex > 0)
		{
			HorizontalBox->AddSlot()
			.AutoWidth()
			[
				SNew(SSpacer)
				.Size(FVector2D(ComboSpacerWidth, 0.f))
			];
		}

		// Create the vertical box for this column
		TSharedRef<SVerticalBox> ColumnVerticalBox = SNew(SVerticalBox);
		for (int32 RowIndex = 0; RowIndex < PropertyRow; ++RowIndex)
		{
			ColumnVerticalBox->AddSlot()
			.FillHeight(1.f)
			.VAlign(VAlign_Center)
			[
				GetWidgetForRow(RowIndex)
			];
		}

		// Add the column to the horizontal box
		HorizontalBox->AddSlot()
		.AutoWidth()
		[
			SNew(SBox)
			.MinDesiredWidth(ColumnWidth)
			[
				ColumnVerticalBox
			]
		];
	}

	// No edge spacers and no min height — return the horizontal box directly
	if (EdgeSpacerHeight <= 0.f && MinWidgetHeight <= 0.f)
	{
		return HorizontalBox;
	}

	// Create the final content widget
	TSharedRef<SWidget> ContentWidget = HorizontalBox;

	// Wrap in a vertical box when edge spacers are needed
	if (EdgeSpacerHeight > 0.f)
	{
		ContentWidget = SNew(SVerticalBox)
			// Top spacer
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SSpacer)
				.Size(FVector2D(0.f, EdgeSpacerHeight))
			]
			// Main content
			+ SVerticalBox::Slot()
			.FillHeight(1.f)
			[
				ContentWidget
			]
			// Bottom spacer
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SSpacer)
				.Size(FVector2D(0.f, EdgeSpacerHeight))
			];
	}

	// Wrap in SBox when a min height is set
	if (MinWidgetHeight > 0.f)
	{
		return SNew(SBox)
			.MinDesiredHeight(MinWidgetHeight)
			[
				ContentWidget
			];
	}

	return ContentWidget;
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Title-style Button widget
inline TSharedRef<SWidget> MCWH_TitleButton(
	const FText& Text,
	const FOnClicked& OnClickedDelegate
)
{
	// Take the ToggleButtonCheckbox style and map it to a Button style
	const FCheckBoxStyle* ToggleCheckBoxStyle = &FAppStyle::Get().GetWidgetStyle<FCheckBoxStyle>("ToggleButtonCheckbox");
	static const FButtonStyle TitleButtonStyle = FButtonStyle()
		.SetNormal(ToggleCheckBoxStyle->UncheckedImage)
		.SetHovered(ToggleCheckBoxStyle->UncheckedHoveredImage)
		.SetPressed(ToggleCheckBoxStyle->CheckedImage)
		.SetNormalForeground(FSlateColor::UseSubduedForeground())
		.SetHoveredForeground(ToggleCheckBoxStyle->HoveredForeground)
		.SetPressedForeground(ToggleCheckBoxStyle->CheckedForeground)
		.SetDisabledForeground(FSlateColor::UseForeground());

	return SNew(SButton)
		.ButtonStyle(&TitleButtonStyle)
		.ContentPadding(FMargin(6.0f, 2.0f))
		.OnClicked(OnClickedDelegate)
		[
			SNew(STextBlock)
			.Text(Text)
			.Font(IDetailLayoutBuilder::GetDetailFont())
			.ColorAndOpacity(FSlateColor::UseForeground())
			.Justification(ETextJustify::Center)
		];
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// Title-style CheckBox widget
inline TSharedRef<SWidget> MCWH_TitleCheckBox(
	const FText& Text,
	const FOnCheckStateChanged& OnCheckStateChangedDelegate,
	const TAttribute<ECheckBoxState>& IsCheckedAttribute
)
{
	return SNew(SCheckBox)
		.Style(FAppStyle::Get(), "ToggleButtonCheckbox")
		.IsChecked(IsCheckedAttribute)
		.OnCheckStateChanged(OnCheckStateChangedDelegate)
		[
			SNew(STextBlock)
			.Text(Text)
			.Font(IDetailLayoutBuilder::GetDetailFont())
			.ColorAndOpacity_Lambda([IsCheckedAttribute]() -> FSlateColor
			{
				ECheckBoxState CheckState = IsCheckedAttribute.Get();
				return (CheckState == ECheckBoxState::Checked) ? FSlateColor::UseForeground() : FSlateColor::UseSubduedForeground();
			})
		];
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#endif

#endif