#include "GroceryRunManagerActor.h"

#include "GroceryShoppingSubsystem.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

AGroceryRunManagerActor::AGroceryRunManagerActor()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AGroceryRunManagerActor::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UGroceryShoppingSubsystem* Subsystem = World->GetSubsystem<UGroceryShoppingSubsystem>();
	if (!Subsystem)
	{
		return;
	}

	Subsystem->ResetShoppingRun();
	Subsystem->RegisterAllPlacedItemActors();

	const FVector Start = bUseActorLocationAsStart ? GetActorLocation() : StartOverride;
	Subsystem->BeginShoppingRun(Start, CheckoutLocation, bUseNavMeshForOptimalPath);

	if (bAutoBindPlayerPathRecorder)
	{
		if (AActor* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0))
		{
			Subsystem->BindPathRecorderFromActor(PlayerPawn);
		}
	}
}
