#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GroceryRunManagerActor.generated.h"

UCLASS()
class GROCERYSHOPPER_API AGroceryRunManagerActor : public AActor
{
	GENERATED_BODY()

public:
	AGroceryRunManagerActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery")
	FVector StartOverride = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery")
	bool bUseActorLocationAsStart = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery")
	bool bUseNavMeshForOptimalPath = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery")
	FVector CheckoutLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery")
	bool bAutoBindPlayerPathRecorder = true;

protected:
	virtual void BeginPlay() override;
};
