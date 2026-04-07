#include "GroceryInteractionComponent.h"

#include "GroceryShoppingSubsystem.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"

bool UGroceryInteractionComponent::TryInteract()
{
	APawn* PawnOwner = Cast<APawn>(GetOwner());
	if (!PawnOwner)
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	UGroceryShoppingSubsystem* Subsystem = World->GetSubsystem<UGroceryShoppingSubsystem>();
	return Subsystem ? Subsystem->TryInteractAtLookTarget(PawnOwner, MaxTraceDistance, TraceSphereRadius) : false;
}
