/*
* MassAPI
* Created: 2025
* Author: Leroy Works, Ember, All Rights Reserved.
*/

#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraphSchema_K2.h"
#include "UObject/Object.h"

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

/**
 * Shared helpers for the optional WorldContext pass-through pin on MassAPI smart K2 nodes.
 * The pin only exists while the node's bShowWorldContext detail checkbox is checked; when absent,
 * the spawned internal calls keep their DefaultToSelf behavior — default-off is a zero-behavior change.
 */
namespace MassAPIWorldContext
{
	/** The shared pin name */
	FORCEINLINE FName PinName()
	{
		static const FName N(TEXT("WorldContext"));
		return N;
	}

	/** Creates the input pin, placed directly below the exec pin (or at the top for pure nodes without exec) */
	FORCEINLINE UEdGraphPin* CreateOn(UEdGraphNode* Node)
	{
		UEdGraphPin* Pin = Node->CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Object, UObject::StaticClass(), PinName());
		Pin->DefaultValue = TEXT("self");
		// Pin display order follows the Pins array — place right after the first input exec pin
		if (Node->Pins.Num() > 1)
		{
			Node->Pins.Remove(Pin);
			int32 InsertIndex = 0;
			for (int32 i = 0; i < Node->Pins.Num(); ++i)
			{
				UEdGraphPin* P = Node->Pins[i];
				if (P->Direction == EGPD_Input && P->PinType.PinCategory == UEdGraphSchema_K2::PC_Exec)
				{
					InsertIndex = i + 1;
					break;
				}
			}
			Node->Pins.Insert(Pin, InsertIndex);
		}
		UE_LOG(LogTemp, Log, TEXT("[MassAPI] WorldContext pin created on %s"), *Node->GetName());
		return Pin;
	}

	/**
	 * Surgically adds/removes the WorldContext pin to match bShowWorldContext.
	 * Mirrors the plugin's proven bDeferred pattern (PinDefaultValueChanged handler):
	 * direct CreatePin / BreakAllPinLinks+RemovePin — no full ReconstructNode round-trip.
	 */
	FORCEINLINE void SyncPinOn(UEdGraphNode* Node, bool bShow)
	{
		UEdGraphPin* Pin = Node->FindPin(PinName(), EGPD_Input);
		if (bShow && !Pin)
		{
			CreateOn(Node);
		}
		else if (!bShow && Pin)
		{
			Pin->BreakAllPinLinks();
			Node->RemovePin(Pin);
		}
	}
}

/**
 * Wires the node's WorldContext proxy pin (if shown) to a spawned internal call's WorldContext input.
 * Expand inside an HNCH compiler handler only (uses Link / ProxyPin / OwnerNode).
 */
#define MASSAPI_LINK_WC(CallNode) \
	if (OwnerNode->bShowWorldContext) \
	{ \
		if (UEdGraphPin* WCProxy = ProxyPin(MassAPIWorldContext::PinName())) \
		{ \
			if (UEdGraphPin* WCInternal = (CallNode)->FindPin(MassAPIWorldContext::PinName(), EGPD_Input)) \
			{ \
				Link(WCProxy, WCInternal); \
			} \
		} \
	}

#endif

//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————//——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
