#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GroceryInteractionComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class GROCERYSHOPPER_API UGroceryInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Grocery|Interaction")
	bool TryInteract();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Interaction", meta = (ClampMin = "50"))
	float MaxTraceDistance = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Interaction", meta = (ClampMin = "1"))
	float TraceSphereRadius = 10.f;
};
