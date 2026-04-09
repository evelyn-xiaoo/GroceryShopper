#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GroceryItemTypes.h"
#include "GroceryShoppingListWidget.generated.h"

UCLASS(Abstract, BlueprintType)
class GROCERYSHOPPER_API UGroceryShoppingListWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Grocery|UI")
	void RefreshFromSubsystem(UObject* WorldContextObject);

	UFUNCTION(BlueprintImplementableEvent, Category = "Grocery|UI")
	void OnListDataUpdated(const TArray<FGroceryListEntryView>& Entries, int32 CollectedTotal, int32 RequiredTotal);

	UFUNCTION(BlueprintImplementableEvent, Category = "Grocery|UI")
	void OnTimerDataUpdated(float ElapsedSeconds, bool bTimerRunning);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|UI")
	bool bAutoRefreshTimer = true;

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	TWeakObjectPtr<UObject> CachedWorldContext;
};
