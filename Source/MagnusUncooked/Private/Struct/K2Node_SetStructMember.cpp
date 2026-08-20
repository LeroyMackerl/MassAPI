// Copyright 2026 Ember. All Rights Reserved.

#if WITH_EDITOR

#include "Struct/K2Node_SetStructMember.h"

// Engine
#include "BPTerminal.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "EdGraphUtilities.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/CompilerResultsLog.h"
#include "KismetCompiler.h"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

//================ Pin.Management																				========

//———————— Pin.Construction																							————

void UK2Node_SetStructMember::AllocateDefaultPins()
{
	// Create the exec pins | 创建执行引脚
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, UK2Node_SetStructMember::ExecPinName());
	CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, UK2Node_SetStructMember::ThenPinName());

	// Create the input pin: Struct (typed from MemberReference) | 创建输入引脚：Struct (根据 MemberReference 确定类型)
	UEdGraphPin* StructInputPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, UK2Node_SetStructMember::StructPinName());
	StructInputPin->PinType.bIsReference = true;

	// Create the input pin: FieldValue (typed from MemberReference) | 创建输入引脚：FieldValue (根据 MemberReference 确定类型)
	CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Wildcard, UK2Node_SetStructMember::MemberPinName());

	Super::AllocateDefaultPins();

	// Update pin types from MemberReference | 根据 MemberReference 更新引脚类型
	OnMemberReferenceChanged();
}

//———————— Pin.Modification																							————

void UK2Node_SetStructMember::ReallocatePinsDuringReconstruction(TArray<UEdGraphPin*>& OldPins)
{
	Super::ReallocatePinsDuringReconstruction(OldPins);
}

void UK2Node_SetStructMember::PostReconstructNode()
{
	Super::PostReconstructNode();

	// Update pin types after reconstruction | 重建后更新引脚类型
	OnMemberReferenceChanged();
}

//———————— Pin.ValueChange																							————

void UK2Node_SetStructMember::PinDefaultValueChanged(UEdGraphPin* Pin)
{
	Super::PinDefaultValueChanged(Pin);
}

void UK2Node_SetStructMember::PinTypeChanged(UEdGraphPin* Pin)
{
	Super::PinTypeChanged(Pin);
}

//———————— Pin.Connection																							————

bool UK2Node_SetStructMember::IsConnectionDisallowed(const UEdGraphPin* MyPin, const UEdGraphPin* OtherPin, FString& OutReason) const
{
	// Disallow connections while the input pin is Wildcard | 如果是输入引脚且为 Wildcard，不允许连接
	if (MyPin && MyPin->PinName == UK2Node_SetStructMember::MemberPinName() && MyPin->Direction == EGPD_Input)
	{
		if (MyPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Wildcard)
		{
			OutReason = TEXT("Please select a member in the Details panel first.");
			return true;
		}
	}

	// Restrict the input pin to the correct struct type | 限制输入引脚只能连接正确的结构体类型
	if (MyPin && MyPin->PinName == UK2Node_SetStructMember::StructPinName())
	{
		// If the input pin already has a type (from MemberReference), check the match | 如果输入引脚已经有类型（从 MemberReference 设置），检查类型匹配
		if (MyPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Struct)
		{
			if (OtherPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Struct ||
				OtherPin->PinType.PinSubCategoryObject != MyPin->PinType.PinSubCategoryObject)
			{
				UScriptStruct* ExpectedStruct = Cast<UScriptStruct>(MyPin->PinType.PinSubCategoryObject.Get());
				if (ExpectedStruct)
				{
					OutReason = FString::Printf(TEXT("Input must be of type '%s'."), *ExpectedStruct->GetName());
				}
				else
				{
					OutReason = TEXT("Struct type mismatch.");
				}
				return true;
			}
		}
	}

	return Super::IsConnectionDisallowed(MyPin, OtherPin, OutReason);
}

void UK2Node_SetStructMember::NotifyPinConnectionListChanged(UEdGraphPin* Pin)
{
	Super::NotifyPinConnectionListChanged(Pin);

	// When the Struct pin connection changes, sync the type and update MemberReference | 当 Struct 引脚连接改变时，同步类型并更新 MemberReference
	if (Pin && Pin->PinName == UK2Node_SetStructMember::StructPinName())
	{
		if (Pin->LinkedTo.Num() > 0)
		{
			// Connected: sync the type | 有连接，同步类型
			UEdGraphPin* LinkedPin = Pin->LinkedTo[0];
			if (LinkedPin && LinkedPin->PinType.PinSubCategoryObject.IsValid())
			{
				UScriptStruct* ConnectedStructType = Cast<UScriptStruct>(LinkedPin->PinType.PinSubCategoryObject.Get());
				if (ConnectedStructType)
				{
					// Update the pin type | 更新引脚类型
					Pin->PinType = LinkedPin->PinType;
					Pin->PinType.bIsReference = true;

					// Sync into MemberReference.StructType | 同步到 MemberReference.StructType
					if (StructMemberReference.StructType != ConnectedStructType)
					{
						StructMemberReference.StructType = ConnectedStructType;

						// Clear MemberPath if it is invalid in the new struct | 如果当前的 MemberPath 在新结构体中无效，清空它
						if (!StructMemberReference.MemberPath.IsEmpty())
						{
							FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(ConnectedStructType, StructMemberReference.MemberPath);
							if (!Property)
							{
								StructMemberReference.MemberPath.Empty();
							}
						}

						// Update the input pins | 更新输入引脚
						OnMemberReferenceChanged();
					}

					GetGraph()->NotifyNodeChanged(this);
				}
			}
		}
		else
		{
			// Disconnected: reset to Wildcard and clear StructType | 断开连接，重置为 Wildcard 并清空 StructType
			Pin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			Pin->PinType.PinSubCategoryObject = nullptr;
			Pin->PinType.bIsReference = true;

			// Reset StructMemberReference.StructType | 重置 StructMemberReference.StructType
			if (StructMemberReference.StructType.Get())
			{
				StructMemberReference.StructType = nullptr;

				// Clear MemberPath (no struct type remains) | 清空 MemberPath（因为没有结构体类型了）
				StructMemberReference.MemberPath.Empty();

				// Update the input pins to Wildcard | 更新输入引脚为 Wildcard
				OnMemberReferenceChanged();
			}

			GetGraph()->NotifyNodeChanged(this);
		}
	}
}

//———————— Pin.Reconstruct																							————

void UK2Node_SetStructMember::ValidateNodeDuringCompilation(class FCompilerResultsLog& MessageLog) const
{
	Super::ValidateNodeDuringCompilation(MessageLog);

	if (!StructMemberReference.IsValid())
	{
		MessageLog.Error(TEXT("No member selected. Please select a member in the Details panel. @@"), this);
		return;
	}

	UScriptStruct* StructType = StructMemberReference.StructType.Get();
	if (!StructType)
	{
		MessageLog.Error(TEXT("Struct type is invalid. @@"), this);
		return;
	}

	FProperty* Property = StructMemberHelper::FindPropertyBySinglePath(StructType, StructMemberReference.MemberPath);
	if (!Property)
	{
		MessageLog.Error(*FString::Printf(TEXT("Member '%s' not found in Struct type '%s' (only first-level members are supported). @@"),
			*StructMemberReference.MemberPath,
			*StructType->GetName()), this);
		return;
	}

	if (!StructMemberHelper::CanCreatePinForProperty(Property))
	{
		MessageLog.Error(*FString::Printf(TEXT("Member '%s' type is not supported in Blueprints. @@"),
			*StructMemberReference.MemberPath), this);
		return;
	}

	// Check whether the property is read-only | 检查属性是否为只读
	if (Property->HasAnyPropertyFlags(CPF_BlueprintReadOnly))
	{
		MessageLog.Error(*FString::Printf(TEXT("Member '%s' is read-only and cannot be set. @@"),
			*StructMemberReference.MemberPath), this);
	}
}

//================ Struct.Access																				========

UScriptStruct* UK2Node_SetStructMember::GetStructType() const
{
	// Get the struct type only from MemberReference | 只从 MemberReference 获取结构体类型
	return StructMemberReference.StructType.Get();
}

FProperty* UK2Node_SetStructMember::GetPropertyFromMemberReference() const
{
	if (!StructMemberReference.IsValid())
	{
		return nullptr;
	}

	UScriptStruct* StructType = GetStructType();
	if (!StructType)
	{
		return nullptr;
	}

	// Find the property via MemberPath | 使用 MemberPath 查找属性
	return StructMemberHelper::FindPropertyBySinglePath(StructType, StructMemberReference.MemberPath);
}

void UK2Node_SetStructMember::SetMemberPath(const FString& InMemberPath)
{
	StructMemberReference.MemberPath = InMemberPath;
	OnMemberReferenceChanged();
}

void UK2Node_SetStructMember::OnMemberReferenceChanged()
{
	// Update the input pin types | 更新输入引脚类型
	if (UEdGraphPin* StructInputPin = FindPin(UK2Node_SetStructMember::StructPinName()))
	{
		UScriptStruct* StructType = GetStructType();

		// If the pin is unconnected, set its type from MemberReference | 如果引脚没有连接，根据 MemberReference 设置引脚类型
		if (StructInputPin->LinkedTo.Num() == 0)
		{
			if (StructType)
			{
				// Set the input pin to the given struct type | 设置输入引脚为指定的结构体类型
				StructInputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
				StructInputPin->PinType.PinSubCategoryObject = StructType;
				StructInputPin->PinType.bIsReference = true;
			}
			else
			{
				// No struct type: fall back to Wildcard | 没有结构体类型，设置为 Wildcard
				StructInputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
				StructInputPin->PinType.PinSubCategoryObject = nullptr;
				StructInputPin->PinType.bIsReference = true;
			}
		}
	}

	// Update the FieldValue input pin type | 更新 FieldValue 输入引脚类型
	UEdGraphPin* FieldInputPin = FindPin(UK2Node_SetStructMember::MemberPinName());
	if (!FieldInputPin)
	{
		return;
	}

	bool bPinTypeChanged = false;

	// If MemberReference is invalid, set the input to Wildcard | 如果 MemberReference 无效，设置输入为 Wildcard
	if (!StructMemberReference.IsValid())
	{
		if (FieldInputPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard)
		{
			FieldInputPin->BreakAllPinLinks();
			FieldInputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
			FieldInputPin->PinType.PinSubCategoryObject = nullptr;
			FieldInputPin->PinFriendlyName = FText::GetEmpty();
			bPinTypeChanged = true;
		}
	}
	else
	{
		// Have MemberReference: update the input pin types | 有 MemberReference，更新输入引脚类型
		FProperty* Property = GetPropertyFromMemberReference();
		if (Property && StructMemberHelper::CanCreatePinForProperty(Property))
		{
			const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();
			FEdGraphPinType NewPinType;

			if (Schema->ConvertPropertyToPinType(Property, /*out*/ NewPinType))
			{
				// Check whether the type changed | 检查类型是否改变
				if (FieldInputPin->PinType != NewPinType)
				{
					// Type mismatch: break the connections | 类型不匹配，断开连接
					if (FieldInputPin->LinkedTo.Num() > 0)
					{
						FieldInputPin->BreakAllPinLinks();
					}

					FieldInputPin->PinType = NewPinType;
					FieldInputPin->PinType.bIsReference = true;  // Pass by reference to avoid a copy | 使用引用传递，避免复制
					bPinTypeChanged = true;
				}

				// Always update the pin display name (even if the type is unchanged) | 始终更新引脚显示名称（即使类型未改变）
				FText NewFriendlyName = FText::FromString(StructMemberReference.MemberPath);

				if (!FieldInputPin->PinFriendlyName.EqualTo(NewFriendlyName))
				{
					FieldInputPin->PinFriendlyName = NewFriendlyName;
					bPinTypeChanged = true; // Flag a refresh as needed | 标记为需要刷新
				}
			}
		}
		else
		{
			// Property invalid: set Wildcard | 属性无效，设置为 Wildcard
			if (FieldInputPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Wildcard)
			{
				FieldInputPin->BreakAllPinLinks();
				FieldInputPin->PinType.PinCategory = UEdGraphSchema_K2::PC_Wildcard;
				FieldInputPin->PinType.PinSubCategoryObject = nullptr;
				FieldInputPin->PinFriendlyName = FText::GetEmpty();
				bPinTypeChanged = true;
			}
		}
	}

	// Notify node and blueprint changes immediately | 立即通知节点变化和蓝图修改
	if (bPinTypeChanged || GetStructType())
	{
		// Force a node display refresh | 强制刷新节点显示
		GetGraph()->NotifyGraphChanged();

		// Notify the blueprint structural change | 通知蓝图结构变化
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(GetBlueprint());
	}
}

void UK2Node_SetStructMember::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = (PropertyChangedEvent.Property != nullptr) ? PropertyChangedEvent.Property->GetFName() : NAME_None;
	const FName MemberPropertyName = (PropertyChangedEvent.MemberProperty != nullptr) ? PropertyChangedEvent.MemberProperty->GetFName() : NAME_None;

	// Check whether StructMemberReference or one of its sub-properties changed | 检查是否是 StructMemberReference 或其子属性发生了变化
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_SetStructMember, StructMemberReference) ||
		MemberPropertyName == GET_MEMBER_NAME_CHECKED(UK2Node_SetStructMember, StructMemberReference))
	{
		// Update the pins immediately | 立即更新引脚
		OnMemberReferenceChanged();
	}
}

//================ Blueprint.Integration																		========

//———————— Blueprint.Compile																						————

class FKCHandler_SetStructMemberField : public FNodeHandlingFunctor
{
public:
	FKCHandler_SetStructMemberField(FKismetCompilerContext& InCompilerContext)
		: FNodeHandlingFunctor(InCompilerContext)
	{
	}

	FBPTerminal* RegisterInputTerm(FKismetFunctionContext& Context, UK2Node_SetStructMember* Node)
	{
		check(Node);

		UScriptStruct* StructType = Node->GetStructType();
		if (!StructType)
		{
			CompilerContext.MessageLog.Error(TEXT("Unknown Struct type @@"), Node);
			return nullptr;
		}

		// Find the input pin | 找到输入引脚
		UEdGraphPin* InputPin = Node->FindPin(UK2Node_SetStructMember::StructPinName());
		if (!InputPin)
		{
			CompilerContext.MessageLog.Error(TEXT("Missing input pin @@"), Node);
			return nullptr;
		}

		// Get the input pin net | 获取输入引脚的 Net
		UEdGraphPin* Net = FEdGraphUtilities::GetNetFromPin(InputPin);
		check(Net);

		FBPTerminal** FoundTerm = Context.NetMap.Find(Net);
		FBPTerminal* Term = FoundTerm ? *FoundTerm : nullptr;

		if (!Term)
		{
			// Literals are not allowed | 不允许字面量
			if ((Net->Direction == EGPD_Input) && (Net->LinkedTo.Num() == 0))
			{
				CompilerContext.MessageLog.Error(TEXT("No input Struct connected @@"), Net);
				return nullptr;
			}
			// Standard net registration | 标准注册 net
			else
			{
				Term = Context.CreateLocalTerminalFromPinAutoChooseScope(Net, Context.NetNameMap->MakeValidName(Net));
			}
			Context.NetMap.Add(Net, Term);
		}

		// Verify the types match | 验证类型匹配
		UStruct* StructInTerm = Cast<UStruct>(Term->Type.PinSubCategoryObject.Get());
		if (!StructInTerm || !StructInTerm->IsChildOf(StructType))
		{
			CompilerContext.MessageLog.Error(TEXT("Struct types don't match @@"), Node);
		}

		return Term;
	}

	FBPTerminal* RegisterValueTerm(FKismetFunctionContext& Context, UK2Node_SetStructMember* Node, UScriptStruct* StructType)
	{
		if (!Node->StructMemberReference.IsValid())
		{
			CompilerContext.MessageLog.Error(TEXT("No member selected @@"), Node);
			return nullptr;
		}

		// Check for a nested path (unsupported) | 检查是否为嵌套路径（不支持）
		if (Node->StructMemberReference.MemberPath.Contains(TEXT(".")))
		{
			CompilerContext.MessageLog.Error(TEXT("Nested member paths are not supported. Only first-level members are allowed. @@"), Node);
			return nullptr;
		}

		FProperty* BoundProperty = StructMemberHelper::FindPropertyBySinglePath(StructType, Node->StructMemberReference.MemberPath);
		if (!BoundProperty)
		{
			CompilerContext.MessageLog.Error(*FString::Printf(TEXT("Member '%s' not found in Struct @@"),
				*Node->StructMemberReference.MemberPath), Node);
			return nullptr;
		}

		// Check whether the property is read-only | 检查是否为只读属性
		if (BoundProperty->HasAnyPropertyFlags(CPF_BlueprintReadOnly))
		{
			CompilerContext.MessageLog.Error(*FString::Printf(TEXT("Member '%s' is read-only and cannot be set. @@"),
				*Node->StructMemberReference.MemberPath), Node);
			return nullptr;
		}

		if (BoundProperty->HasAnyPropertyFlags(CPF_Deprecated))
		{
			FString Message = FString::Printf(TEXT("@@ : Member '%s' of Struct '%s' is deprecated."),
				*BoundProperty->GetDisplayNameText().ToString(),
				*StructType->GetDisplayNameText().ToString());
			CompilerContext.MessageLog.Warning(*Message, Node);
		}

		// Get the value input pin | 获取输入值引脚
		UEdGraphPin* ValueInputPin = Node->FindPin(UK2Node_SetStructMember::MemberPinName());
		if (!ValueInputPin)
		{
			CompilerContext.MessageLog.Error(TEXT("Missing value input pin @@"), Node);
			return nullptr;
		}

		// Register the value terminal | 注册输入值 terminal
		UEdGraphPin* ValueNet = FEdGraphUtilities::GetNetFromPin(ValueInputPin);
		check(ValueNet);

		FBPTerminal** FoundValueTerm = Context.NetMap.Find(ValueNet);
		FBPTerminal* ValueTerm = FoundValueTerm ? *FoundValueTerm : nullptr;

		if (!ValueTerm)
		{
			ValueTerm = Context.CreateLocalTerminalFromPinAutoChooseScope(ValueNet, Context.NetNameMap->MakeValidName(ValueNet));
			Context.NetMap.Add(ValueNet, ValueTerm);
		}

		return ValueTerm;
	}

	virtual void RegisterNets(FKismetFunctionContext& Context, UEdGraphNode* InNode) override
	{
		UK2Node_SetStructMember* Node = Cast<UK2Node_SetStructMember>(InNode);
		check(Node);

		UScriptStruct* StructType = Node->GetStructType();
		if (!StructType)
		{
			return;
		}

		// Register the input pin | 注册输入引脚
		RegisterInputTerm(Context, Node);

		// Register the value pin | 注册值引脚
		RegisterValueTerm(Context, Node, StructType);
	}

	virtual void Compile(FKismetFunctionContext& Context, UEdGraphNode* InNode) override
	{
		UK2Node_SetStructMember* Node = Cast<UK2Node_SetStructMember>(InNode);
		check(Node);

		UScriptStruct* StructType = Node->GetStructType();
		if (!StructType)
		{
			return;
		}

		if (!Node->StructMemberReference.IsValid())
		{
			return;
		}

		FProperty* BoundProperty = StructMemberHelper::FindPropertyBySinglePath(StructType, Node->StructMemberReference.MemberPath);
		if (!BoundProperty)
		{
			return;
		}

		// Get the struct terminal | 获取结构体 terminal
		UEdGraphPin* StructInputPin = Node->FindPin(UK2Node_SetStructMember::StructPinName());
		UEdGraphPin* StructNet = FEdGraphUtilities::GetNetFromPin(StructInputPin);
		FBPTerminal** FoundStructTerm = Context.NetMap.Find(StructNet);
		if (!FoundStructTerm || !*FoundStructTerm)
		{
			return;
		}
		FBPTerminal* StructContextTerm = *FoundStructTerm;

		// Get the value terminal | 获取值 terminal
		UEdGraphPin* ValueInputPin = Node->FindPin(UK2Node_SetStructMember::MemberPinName());
		UEdGraphPin* ValueNet = FEdGraphUtilities::GetNetFromPin(ValueInputPin);
		FBPTerminal** FoundValueTerm = Context.NetMap.Find(ValueNet);
		if (!FoundValueTerm || !*FoundValueTerm)
		{
			return;
		}
		FBPTerminal* ValueTerm = *FoundValueTerm;

		// Create the destination member terminal | 创建目标成员 terminal
		const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();
		FEdGraphPinType TargetPinType;
		Schema->ConvertPropertyToPinType(BoundProperty, TargetPinType);

		FBPTerminal* DestinationTerm = new FBPTerminal();
		DestinationTerm->Type = TargetPinType;
		DestinationTerm->bPassedByReference = true;
		DestinationTerm->AssociatedVarProperty = BoundProperty;
		DestinationTerm->Context = StructContextTerm;

		// Emit the assignment statement | 生成赋值语句
		FBlueprintCompiledStatement& Statement = Context.AppendStatementForNode(Node);
		Statement.Type = KCST_Assignment;
		Statement.LHS = DestinationTerm;
		Statement.RHS.Add(ValueTerm);

		// Emit the goto | 生成 goto
		GenerateSimpleThenGoto(Context, *Node);
	}
};

FNodeHandlingFunctor* UK2Node_SetStructMember::CreateNodeHandler(class FKismetCompilerContext& CompilerContext) const
{
	return new FKCHandler_SetStructMemberField(CompilerContext);
}

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————


#endif