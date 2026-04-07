# GroceryShopper
GameAI Final Project

## Gameplay Wiring Guide

The C++ layer now provides all systems for pickup interaction, randomized shopping lists with quantities, checkout completion, and finish scoring UI.

### 1) Player setup (E interaction + path recording)
- In `BP_FirstPersonCharacter`, add `GroceryPathRecorderComponent` (if not already present).
- Add `GroceryInteractionComponent` to the same character.
- Bind your `E` input action to call `TryInteract` on `GroceryInteractionComponent`.

### 2) Item containers
- Use `AGroceryItemActor` (or a BP child) for each container cube/shelf.
- Set:
  - `ItemDefinition.ItemId`
  - `ItemDefinition.DisplayName`
  - `AvailableQuantity`
  - `ItemDefinition.MinRequiredQuantity` and `MaxRequiredQuantity`
  - optional spoil settings.
- Player must overlap and look at the container, then press `E` to collect.

### 3) Run initialization and timer/path start
- Place `AGroceryRunManagerActor` in your level.
- Configure `CheckoutLocation` (or provide a matching checkout actor location).
- Keep `bAutoBindPlayerPathRecorder = true` for automatic path binding.
- On `BeginPlay`, it resets the run, registers placed items, starts timer/path tracking, and generates a random list.

### 4) Shopping list HUD
- Create a widget blueprint inheriting from `UGroceryShoppingListWidget`.
- Implement `OnListDataUpdated` to render entries (`collected/required`) and total progress.
- Refresh this widget after list generation/collection events by calling `RefreshFromSubsystem`.

### 5) Checkout and finish screen
- Place `AGroceryCheckoutTriggerActor` in the checkout area (trigger box).
- Entering the trigger always finalizes the run (even with missing items).
- Place `AGroceryFinishFlowActor` and set `FinishWidgetClass` to your finish widget.
- Create your finish widget as a BP child of `UGroceryFinishWidget`, implement `OnFinishDataUpdated` to show:
  - elapsed time
  - missed items
  - optimal vs player distance
  - path accuracy/composite score.

### 6) Blueprint helper nodes (optional)
Use `UGroceryShoppingBlueprintLibrary` nodes:
- `Initialize Grocery Run`
- `Try Interact At Look Target`
- `Get Shopping List View`
- `Get Missed Items View`
- `Get Last Score`
- `Get Player Path Points`
- `Get Optimal Path Points`
- `Apply Finish Screen Mode`

### 7) Path comparison widget (top-down map)
- Create a widget blueprint with parent class `UGroceryPathComparisonWidget` (for example `WBP_PathCompare`).
- In Designer, put your top-down map image as the background and place this widget on top (or use this widget itself as an overlay layer).
- Set `MapWorldMinXY` and `MapWorldMaxXY` to match your store bounds in world coordinates.
- In your finish screen `Construct` (or after `OnFinishDataUpdated`), call `RefreshFromSubsystem` on `WBP_PathCompare`.
- The widget draws:
  - optimal path in `OptimalPathColor`
  - player path in `PlayerPathColor`
- Tune `PathThickness` and `bFlipY` if path orientation does not match your map image.
