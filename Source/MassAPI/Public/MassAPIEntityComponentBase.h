/*
* MassAPI
* Created: 2026
* Author: Leroy Works, All Rights Reserved.
*/
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "MassAPIStructs.h"

#include "MassAPIEntityComponentBase.generated.h"

/**
 * Datasource contract for MassAPI's smart nodes.
 *
 * A component derived from this class can be plugged straight into a MassAPI node's DataSource pin. The node asks
 * the component where its data currently lives: an uninitialized component answers with its spawn template (edits
 * land in the template), an initialized one answers with its live entity handle (edits land in the entity).
 *
 * The contract lives here, in the generic MassAPI module, because MassAPI is a standalone plugin and must not know
 * about any gameplay module's concrete component classes. Gameplay modules derive from it (MassBattle's entity
 * component base does) and implement the four virtuals against their own storage.
 *
 *
 */
UCLASS(Abstract, ClassGroup = (MassAPI))
class MASSAPI_API UMassAPIEntityComponentBase : public USceneComponent
{
	GENERATED_BODY()

public:

	/**
	 * True once the component owns a live entity; false while only the spawn template exists.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "MassAPI|DataSource", meta = (DisplayName = "Is Entity Initialized"))
	virtual bool IsEntityInitialized() const;

	/**
	 * Entity handle the nodes should read and write when the component is initialized.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "MassAPI|DataSource", meta = (DisplayName = "Get DataSource Entity"))
	virtual FEntityHandle GetDataSourceEntity() const;

	/**
	 * Spawn template the nodes should edit while the component is not initialized.
	 * Not const on purpose: an implementation may build the template lazily on first access.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "MassAPI|DataSource", meta = (DisplayName = "Get DataSource Template"))
	virtual FEntityTemplateData GetDataSourceTemplate();

	/**
	 * Stores an edited template back on the component so the next spawn consumes it.
	 */
	UFUNCTION(BlueprintCallable, Category = "MassAPI|DataSource", meta = (DisplayName = "Set DataSource Template"))
	virtual void SetDataSourceTemplate(const FEntityTemplateData& InTemplateData);
};