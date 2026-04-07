#pragma once

#include "CoreMinimal.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Actor.h"
#include "GroceryItemTypes.h"
#include "GroceryItemActor.generated.h"

class APawn;

UCLASS()
class GROCERYSHOPPER_API AGroceryItemActor : public AActor
{
	GENERATED_BODY()

public:
	AGroceryItemActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grocery")
	USphereComponent* CollisionSphere = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery")
	FGroceryItemDefinition ItemDefinition;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery", meta = (ClampMin = "1"))
	int32 AvailableQuantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Interaction")
	float RequiredLookDot = 0.75f;

	UFUNCTION(BlueprintCallable, Category = "Grocery|Interaction")
	bool CanInteract(APawn* InteractingPawn) const;

	UFUNCTION(BlueprintCallable, Category = "Grocery|Interaction")
	bool TryInteract(APawn* InteractingPawn);

	UFUNCTION(BlueprintPure, Category = "Grocery|Interaction")
	FText GetInteractPrompt() const;

	UFUNCTION(BlueprintNativeEvent, Category = "Grocery")
	void OnCollected(class AActor* Collector);

protected:
	virtual void NotifyActorBeginOverlap(AActor* Other) override;
	virtual void NotifyActorEndOverlap(AActor* Other) override;

	UPROPERTY()
	TSet<TWeakObjectPtr<APawn>> NearbyPawns;
};
