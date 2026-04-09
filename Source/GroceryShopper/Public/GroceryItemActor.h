#pragma once

#include "CoreMinimal.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Actor.h"
#include "GroceryItemTypes.h"
#include "GroceryItemActor.generated.h"

class APawn;
class UStaticMeshComponent;

UCLASS()
class GROCERYSHOPPER_API AGroceryItemActor : public AActor
{
	GENERATED_BODY()

public:
	AGroceryItemActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grocery")
	USphereComponent* CollisionSphere = nullptr;

	/** Visual mesh; often driven by ItemDefinition.WorldMesh in OnConstruction. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Grocery")
	TObjectPtr<UStaticMeshComponent> ItemMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery")
	FGroceryItemDefinition ItemDefinition;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery", meta = (ClampMin = "1"))
	int32 AvailableQuantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Interaction")
	float RequiredLookDot = 0.75f;

	/** If true, at BeginPlay trace downward and move the actor so it sits on geometry (fixes floating placements). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Placement")
	bool bSettleToGroundOnPlay = true;

	/** How far to trace down from the actor to find floor/shelf. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Placement", meta = (ClampMin = "100"))
	float GroundTraceDistance = 50000.f;

	/** Start the trace this far above the actor (helps if the actor is slightly inside geometry). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Placement", meta = (ClampMin = "0"))
	float SettleTraceStartOffset = 50.f;

	/** Extra gap above the hit surface along +Z after settling. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Placement")
	float GroundClearance = 2.f;

	UFUNCTION(BlueprintCallable, Category = "Grocery|Interaction")
	bool CanInteract(APawn* InteractingPawn) const;

	UFUNCTION(BlueprintCallable, Category = "Grocery|Interaction")
	bool TryInteract(APawn* InteractingPawn);

	UFUNCTION(BlueprintPure, Category = "Grocery|Interaction")
	FText GetInteractPrompt() const;

	UFUNCTION(BlueprintNativeEvent, Category = "Grocery")
	void OnCollected(class AActor* Collector);

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void NotifyActorBeginOverlap(AActor* Other) override;
	virtual void NotifyActorEndOverlap(AActor* Other) override;

	void ApplyVisualsFromDefinition();

	UPROPERTY()
	TSet<TWeakObjectPtr<APawn>> NearbyPawns;
};
