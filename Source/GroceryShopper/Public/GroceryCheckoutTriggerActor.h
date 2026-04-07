#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GroceryCheckoutTriggerActor.generated.h"

class UBoxComponent;

UCLASS()
class GROCERYSHOPPER_API AGroceryCheckoutTriggerActor : public AActor
{
	GENERATED_BODY()

public:
	AGroceryCheckoutTriggerActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grocery")
	UBoxComponent* TriggerBox = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery")
	bool bRequirePawn = true;

protected:
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
};
