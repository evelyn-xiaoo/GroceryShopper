#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GroceryItemTypes.h"
#include "GroceryFinishFlowActor.generated.h"

class UGroceryFinishWidget;
class UGroceryShoppingSubsystem;

UCLASS()
class GROCERYSHOPPER_API AGroceryFinishFlowActor : public AActor
{
	GENERATED_BODY()

public:
	AGroceryFinishFlowActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|UI")
	TSubclassOf<UGroceryFinishWidget> FinishWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|UI")
	int32 PlayerControllerIndex = 0;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleRunFinished(const FGroceryRunScore& Score);
};
