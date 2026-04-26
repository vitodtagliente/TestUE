# Test — Multiplayer Cube Character (UE5)

A minimal Unreal Engine 5 project demonstrating a custom movement system for a box-shaped pawn with multiplayer support.

---

## Features

- Custom `UActorComponent`-based movement (no `UCharacterMovementComponent`)
- Horizontal movement with car-like acceleration / deceleration
- Gravity and ground detection via line trace
- Sweep-based collision with wall sliding
- Camera-relative rotation
- Listen-server multiplayer replication via a per-frame Server RPC + `SetReplicateMovement`

---

## Project Structure

```
Source/Test/
├── TestCubeCharacter.h / .cpp      — APawn subclass; owns input and components
└── Components/
    ├── TestCubeMovementComponent.h — Movement component interface & properties
    └── TestCubeMovementComponent.cpp — Movement simulation, gravity, networking
```

### Key Classes

#### `ATestCubeCharacter`
Pawn that represents a cube. Responsibilities:
- Creates `UBoxComponent` (collision root), `UStaticMeshComponent` (visuals), `USpringArmComponent` + `UCameraComponent`
- Forwards Enhanced Input events to `UTestCubeMovementComponent`
- Camera look (yaw/pitch) via `AddControllerYawInput` / `AddControllerPitchInput`

#### `UTestCubeMovementComponent`
Self-contained movement component. Each tick runs five steps:

| Step | Method | Description |
|---|---|---|
| 1 | `CheckGrounded()` | Line trace downward to detect floor |
| 2 | `ApplyGravity()` | Accumulate downward velocity when airborne |
| 3 | `FilterInput()` | Consume and clamp pending input |
| 4 | `CalcVelocity()` | Interpolate toward target speed (air control applied when airborne) |
| 5 | `PerformMovement()` | Sweep box, slide along blocking surfaces |

After movement: rotation is updated to match controller yaw, then the owning client sends its transform to the server via `ServerUpdateTransform` (unreliable RPC).

---

## Multiplayer Replication Flow

```
Owning client simulates locally
  → ServerUpdateTransform RPC → Server sets actor transform
    → SetReplicateMovement → all other clients receive updated position
```

- The listen-server host has `HasAuthority() == true`, so it skips the RPC and moves directly.
- Remote clients skip the movement tick entirely and just render the replicated transform.

---

## Getting Started

### Requirements
- Unreal Engine 5.x
- Visual Studio 2022 with C++ game development workload

### Setup

1. Clone the repository.
2. Right-click `Test.uproject` → **Generate Visual Studio project files** (or run `regen.bat`).
3. Open `Test.sln` and build the **DebugGame Editor** configuration.
4. Launch the project through the Unreal Editor.

### In-Editor Setup

Before playing, ensure the following are assigned in your **GameMode** and **Blueprint**:

- **GameMode → Default Pawn Class**: set to your `BP_TestCubeCharacter` Blueprint (derived from `ATestCubeCharacter`)
- **BP_TestCubeCharacter → Input**:
  - `DefaultMappingContext` → `IMC_Default`
  - `MoveAction`, `LookAction`, `MouseLookAction` → corresponding `UInputAction` assets

---

## Tunable Properties

All properties are exposed to the Blueprint details panel under the **Movement** category.

| Property | Default | Description |
|---|---|---|
| `MoveSpeed` | 600 | Top horizontal speed (units/s) |
| `Acceleration` | 1200 | Speed build-up rate (units/s²) |
| `Deceleration` | 800 | Speed bleed-off rate (units/s²) |
| `Gravity` | 980 | Downward acceleration when airborne (units/s²) |
| `MaxFallSpeed` | 2000 | Terminal fall velocity (units/s) |
| `AirControl` | 0.3 | Fraction of ground control applied in the air (0–1) |
