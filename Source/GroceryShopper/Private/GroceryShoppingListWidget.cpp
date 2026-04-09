#include "GroceryShoppingListWidget.h"

#include "GroceryShoppingSubsystem.h"

void UGroceryShoppingListWidget::RefreshFromSubsystem(UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return;
	}
	CachedWorldContext = WorldContextObject;
	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return;
	}

	const UGroceryShoppingSubsystem* Subsystem = World->GetSubsystem<UGroceryShoppingSubsystem>();
	if (!Subsystem)
	{
		return;
	}

	const TArray<FGroceryListEntryView> Entries = Subsystem->GetShoppingListView();
	OnListDataUpdated(Entries, Subsystem->GetTotalCollectedItemCount(), Subsystem->GetTotalRequiredItemCount());
	OnTimerDataUpdated(Subsystem->GetElapsedShoppingSeconds(), Subsystem->IsShoppingTimerRunning());
}

void UGroceryShoppingListWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bAutoRefreshTimer || !CachedWorldContext.IsValid())
	{
		return;
	}

	UWorld* World = CachedWorldContext->GetWorld();
	if (!World)
	{
		return;
	}

	const UGroceryShoppingSubsystem* Subsystem = World->GetSubsystem<UGroceryShoppingSubsystem>();
	if (!Subsystem)
	{
		return;
	}
	OnTimerDataUpdated(Subsystem->GetElapsedShoppingSeconds(), Subsystem->IsShoppingTimerRunning());
}
