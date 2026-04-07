#include "GroceryItemActor.h"

#include "Components/SphereComponent.h"
#include "GroceryShoppingSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

AGroceryItemActor::AGroceryItemActor()
{
	PrimaryActorTick.bCanEverTick = false;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	SetRootComponent(CollisionSphere);
	CollisionSphere->InitSphereRadius(40.f);
	CollisionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	CollisionSphere->SetGenerateOverlapEvents(true);
}

void AGroceryItemActor::NotifyActorBeginOverlap(AActor* Other)
{
	Super::NotifyActorBeginOverlap(Other);

	if (APawn* Pawn = Cast<APawn>(Other))
	{
		NearbyPawns.Add(Pawn);
	}
}

void AGroceryItemActor::NotifyActorEndOverlap(AActor* Other)
{
	Super::NotifyActorEndOverlap(Other);

	if (APawn* Pawn = Cast<APawn>(Other))
	{
		NearbyPawns.Remove(Pawn);
	}
}

bool AGroceryItemActor::CanInteract(APawn* InteractingPawn) const
{
	if (!IsValid(InteractingPawn) || AvailableQuantity <= 0)
	{
		return false;
	}
	if (!NearbyPawns.Contains(InteractingPawn))
	{
		return false;
	}

	const FVector EyeLoc = InteractingPawn->GetPawnViewLocation();
	const FVector ViewDir = InteractingPawn->GetViewRotation().Vector().GetSafeNormal();
	const FVector ToItem = (GetActorLocation() - EyeLoc).GetSafeNormal();
	return FVector::DotProduct(ViewDir, ToItem) >= RequiredLookDot;
}

bool AGroceryItemActor::TryInteract(APawn* InteractingPawn)
{
	if (!CanInteract(InteractingPawn) || ItemDefinition.ItemId.IsNone())
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	UGroceryShoppingSubsystem* Sub = World->GetSubsystem<UGroceryShoppingSubsystem>();
	if (!Sub || !Sub->TryCollectItem(ItemDefinition.ItemId))
	{
		return false;
	}

	AvailableQuantity = FMath::Max(0, AvailableQuantity - 1);
	OnCollected(InteractingPawn);
	if (AvailableQuantity == 0)
	{
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
	}
	return true;
}

FText AGroceryItemActor::GetInteractPrompt() const
{
	const FText NameText =
		ItemDefinition.DisplayName.IsEmpty() ? FText::FromName(ItemDefinition.ItemId) : ItemDefinition.DisplayName;
	return FText::Format(NSLOCTEXT("GroceryItem", "InteractPrompt", "Press E to pick up {0}"), NameText);
}

void AGroceryItemActor::OnCollected_Implementation(AActor* Collector)
{
}
