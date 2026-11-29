/*
* Magnus Extension
* Author: Ember, All Rights Reserved.
*/

#pragma once

#if WITH_EDITOR


#if WITH_EDITOR

#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "PropertyCustomizationHelpers.h"
#include "IPropertyUtilities.h"
#include "IPropertyTypeCustomization.h"
#include "IDetailChildrenBuilder.h"
#include "IDetailGroup.h"
#include "PropertyHandle.h"

#include "CustomProperty/Magnus_CustomPropertyWidgetCreator.h"

using namespace PropertyCustomizationHelpers;

#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#if WITH_EDITOR

//———————— Define						    																        ————

// Start defining a custom property class (MakeInstance included automatically)
#define BEGIN_MCPH_DEFINE(StructName) \
class FMagnusCustomProperty_##StructName : public IPropertyTypeCustomization \
{ \
private: \
	typedef FMagnusCustomProperty_##StructName ThisClass; \
	typedef StructName TargetStructType; \
\
public: \
	static TSharedRef<IPropertyTypeCustomization> MakeInstance() \
	{ \
		return MakeShareable(new ThisClass); \
	}

// End the custom property class definition (pairs with BEGIN_MCPH_DEFINE)
#define END_MCPH_DEFINE \
};

// Get the custom property class name (a double-layer macro ensures arguments expand before ##)
#define MCPH_CLASS_IMPL(StructName) FMagnusCustomProperty_##StructName
#define MCPH_CLASS(StructName) MCPH_CLASS_IMPL(StructName)

//———————— Header						    																        ————

// Header row declaration
#define MCPH_HEADER_CUSTOM \
virtual void CustomizeHeader(TSharedRef<IPropertyHandle> PropertyHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& CustomizationUtils) override;

// Header empty implementation
#define MCPH_HEADER_EMPTY \
virtual void CustomizeHeader(TSharedRef<IPropertyHandle> PropertyHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& CustomizationUtils) override {}

// Header default implementation (name display only)
#define MCPH_HEADER_DEFAULT \
virtual void CustomizeHeader(TSharedRef<IPropertyHandle> PropertyHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& CustomizationUtils) override \
{ \
	HeaderRow.NameContent() \
	[ \
		PropertyHandle->CreatePropertyNameWidget() \
	] \
	.ValueContent() \
	[ \
		SNullWidget::NullWidget \
	]; \
}

//———————— Children						    																        ————

// Children rows declaration
#define MCPH_CHILDREN_CUSTOM \
virtual void CustomizeChildren(TSharedRef<IPropertyHandle> PropertyHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& CustomizationUtils) override;

// Children empty implementation
#define MCPH_CHILDREN_EMPTY \
virtual void CustomizeChildren(TSharedRef<IPropertyHandle> PropertyHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& CustomizationUtils) override {}

// Children default implementation (shows all child properties)
#define MCPH_CHILDREN_DEFAULT \
virtual void CustomizeChildren(TSharedRef<IPropertyHandle> PropertyHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& CustomizationUtils) override \
{ \
	uint32 NumChildren; \
	PropertyHandle->GetNumChildren(NumChildren); \
	for (uint32 i = 0; i < NumChildren; i++) \
	{ \
		TSharedRef<IPropertyHandle> ChildHandle = PropertyHandle->GetChildHandle(i).ToSharedRef(); \
		ChildBuilder.AddProperty(ChildHandle); \
	} \
}

//———————— Registry						    																        ————

// Register custom property template function
template<typename StructType, typename CustomizationType>
void MCPH_RegisterCustomProperty()
{
	FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	PropertyModule.RegisterCustomPropertyTypeLayout(
		StructType::StaticStruct()->GetFName(),
		FOnGetPropertyTypeCustomizationInstance::CreateStatic(&CustomizationType::MakeInstance)
	);
}

// Unregister custom property template function
template<typename StructType>
void MCPH_UnregisterCustomProperty()
{
	if (FModuleManager::Get().IsModuleLoaded("PropertyEditor"))
	{
		FPropertyEditorModule& PropertyModule = FModuleManager::GetModuleChecked<FPropertyEditorModule>("PropertyEditor");
		PropertyModule.UnregisterCustomPropertyTypeLayout(StructType::StaticStruct()->GetFName());
	}
}

// Manual registration macro
#define MCPH_REGISTER(StructType) \
MCPH_RegisterCustomProperty<StructType, FMagnusCustomProperty_##StructType>();

// Manual deregistration macro
#define MCPH_UNREGISTER(StructType) \
MCPH_UnregisterCustomProperty<StructType>();

//———————— Auto-Registration				    															        ————

// Delegate declarations: register and unregister custom properties
DECLARE_MULTICAST_DELEGATE(FOnMCPHRegisterCustomProperties);
DECLARE_MULTICAST_DELEGATE(FOnMCPHUnregisterCustomProperties);

// Custom property auto-registrar base class
class FMCPHCustomPropertyAdder
{
public:
	FMCPHCustomPropertyAdder();
	virtual ~FMCPHCustomPropertyAdder() = default;

	// Derived classes implement: register/unregister their concrete custom properties
	virtual void RegisterProperty() = 0;
	virtual void UnregisterProperty() = 0;

	// Get the global delegate
	static FOnMCPHRegisterCustomProperties& OnRegisterCustomProperties();
	static FOnMCPHUnregisterCustomProperties& OnUnregisterCustomProperties();
};

// Inline function implementations
inline FMCPHCustomPropertyAdder::FMCPHCustomPropertyAdder()
{
	// Automatically bind to the register delegate
	OnRegisterCustomProperties().AddRaw(this, &FMCPHCustomPropertyAdder::RegisterProperty);
	OnUnregisterCustomProperties().AddRaw(this, &FMCPHCustomPropertyAdder::UnregisterProperty);
}

inline FOnMCPHRegisterCustomProperties& FMCPHCustomPropertyAdder::OnRegisterCustomProperties()
{
	// Static local variable, guaranteed to be constructed before any static initialization
	static FOnMCPHRegisterCustomProperties RegisterDelegate;
	return RegisterDelegate;
}

inline FOnMCPHUnregisterCustomProperties& FMCPHCustomPropertyAdder::OnUnregisterCustomProperties()
{
	// Static local variable, guaranteed to be constructed before any static initialization
	static FOnMCPHUnregisterCustomProperties UnregisterDelegate;
	return UnregisterDelegate;
}

// Auto-generate the registrar class and a global static instance
#define MCPH_AUTO_REGISTER(StructType) \
class FMCPHCustomPropertyAdder_##StructType : public FMCPHCustomPropertyAdder \
{ \
public: \
	virtual void RegisterProperty() override \
	{ \
		MCPH_RegisterCustomProperty<StructType, FMagnusCustomProperty_##StructType>(); \
	} \
	virtual void UnregisterProperty() override \
	{ \
		MCPH_UnregisterCustomProperty<StructType>(); \
	} \
}; \
static FMCPHCustomPropertyAdder_##StructType GMCPHAutoRegister_##StructType;

//———————— Implementation (CPP)			    																        ————

// Start the implementation block (registers the custom property)
#define BEGIN_MCPH_IMPLEMENT(StructName) \
_Pragma("warning(push)") \
_Pragma("warning(disable: 4996)") \
MCPH_AUTO_REGISTER(StructName)

// Header implementation (the macro takes no arguments; StructName is provided via MCPH_CURRENT_STRUCT, see below)
#define MCPH_HEADER_IMPLEMENT \
void MCPH_THIS_CLASS::CustomizeHeader(TSharedRef<IPropertyHandle> PropertyHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& CustomizationUtils)

// Children implementation (the macro takes no arguments; StructName is provided via MCPH_CURRENT_STRUCT, see below)
#define MCPH_CHILDREN_IMPLEMENT \
void MCPH_THIS_CLASS::CustomizeChildren(TSharedRef<IPropertyHandle> PropertyHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& CustomizationUtils)

// Get the current custom property class (define MCPH_CURRENT_STRUCT at the top of each .cpp)
// Usage: add #define MCPH_CURRENT_STRUCT YourStructName before BEGIN_MCPH_IMPLEMENT
#define MCPH_THIS_CLASS MCPH_CLASS(MCPH_CURRENT_STRUCT)

// End the implementation block
#define END_MCPH_IMPLEMENT \
_Pragma("warning(pop)") \
/* Undef MCPH_CURRENT_STRUCT at the end of the file to avoid pollution */

#endif // WITH_EDITOR

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

#endif