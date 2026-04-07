#include "GroceryCheckoutTriggerActor.h"

#include "Components/BoxComponent.h"
#include "GroceryShoppingSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

AGroceryCheckoutTriggerActor::AGroceryCheckoutTriggerActor()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	SetRootComponent(TriggerBox);
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
	TriggerBox->SetGenerateOverlapEvents(true);
}

void AGroceryCheckoutTriggerActor::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (!OtherActor)
	{
		return;
	}
	if (bRequirePawn && !OtherActor->IsA<APawn>())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (UGroceryShoppingSubsystem* Subsystem = World->GetSubsystem<UGroceryShoppingSubsystem>())
	{
		Subsystem->Checkout();
	}
}
