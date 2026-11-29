/*
* MassAPI
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR
#include "IPropertyTypeCustomization.h"
#include "DetailWidgetRow.h"

class IPropertyHandle;
class IDetailChildrenBuilder;

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

/**
 * Property customization for FEntityQuery and FMassBattleQuery structs.
 * Replaces TArray<FName> flag arrays with ComboBox-per-element via FDetailArrayBuilder.
 */
class MASSAPIUNCOOKED_API FMassBattleFlagPropertyCustomization : public IPropertyTypeCustomization
{
public:

	static TSharedRef<IPropertyTypeCustomization> MakeInstance();

	//———————— IPropertyTypeCustomization

	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> PropertyHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& CustomizationUtils) override;
	virtual void CustomizeChildren(TSharedRef<IPropertyHandle> PropertyHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& CustomizationUtils) override;

private:

	/** FDetailArrayBuilder per-element callback: renders a ComboBox for one FName element. */
	void OnGenerateFlagArrayElement(TSharedRef<IPropertyHandle> ElementHandle, int32 Index, IDetailChildrenBuilder& ChildrenBuilder);

	/** Check whether a child property is a flag array and should be customized. */
	bool IsFlagArrayProperty(const TSharedRef<IPropertyHandle>& ChildHandle) const;
};

#endif // WITH_EDITOR

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
