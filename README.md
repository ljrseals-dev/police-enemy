Enemy AI Pacing — README.md

Below is a complete, GitHub-ready README.md for the project. Copy it into your repository root as README.md.

---

```markdown
# Enemy AI Pacing Model

> **Quiet → Pre-Action → Combat** — a Poisson-driven state machine for first-person shooter enemy AI.

[![TypeScript](https://img.shields.io/badge/TypeScript-5.0+-3178c6?logo=typescript&logoColor=white)](https://www.typescriptlang.org/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Status: Alpha](https://img.shields.io/badge/status-alpha-orange)]()

---

## Overview

Most FPS enemies either **idle forever** or **sprint at you the instant you spawn**. Neither feels right.

Real-world dispatch behavior — and good game pacing — has **long quiet periods**, followed by **short, intense bursts of action**. This library models that pattern mathematically:

| Phase | Behavior | Update Cost |
|-------|----------|-------------|
| **IDLE** | Patrol, ambient behavior, occasional random "events" | Very low (2 s polling) |
| **SUSPICIOUS** | Investigating, alert, moderate perception | Medium (4 Hz) |
| **COMBAT** | Full perception, aiming, steering | High (60 Hz) |

Transitions are driven by **awareness** (a 0–1 float derived from visibility and distance) and, in IDLE, by a **Poisson process** that produces naturally irregular quiet periods.

---

## Why Poisson?

A naive timer (`every 5 seconds, check`) feels mechanical. A Poisson process produces **exponential inter-arrival times** — long gaps are common, short gaps happen, and the average is controlled by one parameter.

```

P(T > t) = e^(-λt)          λ = 1 / meanIdleInterval

```

This is the same math used for modeling real-world call arrivals. In gameplay terms:

- Enemies stay quiet longer than you expect
- When they *do* react, it feels earned
- The pacing never repeats in the same rhythm

---

## Installation

```bash
npm install game-maths-ai
```

Or drop src/EnemyAI.ts directly into your project — it has zero runtime dependencies.

---

Quick Start

```typescript
import { EnemyAI } from './EnemyAI';

const enemy = new EnemyAI({
  meanIdleInterval: 120,       // average 2 min between idle "events"
  suspiciousPollRate: 4,        // 4 Hz perception while suspicious
  combatPollRate: 60,           // 60 Hz perception in combat
  awarenessEnterCombat: 0.85,
  awarenessExitCombat: 0.15,
  lostPlayerTimeout: 1.5,
}, /* seed */ 42);

function gameLoop(dt: number, player: Player) {
  const visible = raycastLineOfSight(enemy.position, player.position);
  const distance = enemy.position.distanceTo(player.position);

  enemy.update(dt, visible, distance);

  switch (enemy.getState()) {
    case 'IDLE':       playIdleAnimation(enemy);      break;
    case 'SUSPICIOUS': playAlertAnimation(enemy);     break;
    case 'COMBAT':     playCombatAnimation(enemy);    break;
  }
}
```

---

API Reference

new EnemyAI(config?, seed?)

Option Type Default Description
meanIdleInterval number 120 Average seconds between idle events
suspiciousPollRate number 4 Perception polls per second in SUSPICIOUS
combatPollRate number 60 Perception polls per second in COMBAT
awarenessEnterCombat number 0.85 Awareness threshold to escalate to combat
awarenessExitCombat number 0.15 Awareness threshold to fall back to idle
lostPlayerTimeout number 1.5 Seconds without sight before combat degrades
seed number 42 Seed for the internal PRNG (reproducible runs)

enemy.update(dt, playerVisible, playerDistance)

Call every frame. Updates internal awareness, advances the state machine, and fires transitions.

Param Type Description
dt number Delta time in seconds
playerVisible boolean Result of your line-of-sight raycast
playerDistance number Distance to player (in your world units)

enemy.getState()

Returns the current AIState: 'IDLE' | 'SUSPICIOUS' | 'COMBAT'.

enemy.awareness

Public number in [0, 1]. Useful for animation blending, HUD indicators, or audio cues.

---

State Diagram

```
         ┌────────────────────────┐
         │                        │
         ▼                        │
    ┌─────────┐   Poisson    ┌────────────┐   awareness    ┌─────────┐
    │  IDLE   │────event────▶│ SUSPICIOUS │───≥ 0.85──────▶│ COMBAT  │
    └─────────┘              └────────────┘                └─────────┘
         ▲                        │    ▲                      │
         │                        │    │                      │
         │   awareness < 0.15     │    └─── lost sight ───────┘
         └────────────────────────┘         > 1.5 s
```

---

Awareness Model

Awareness is a smoothed 0–1 value that increases with proximity and visibility:

```typescript
if (playerVisible) {
  const proximity = clamp(1 - distance / 30, 0, 1);
  awareness = lerp(awareness, 1, dt * proximity * 5);
} else {
  awareness = lerp(awareness, 0, dt * 0.5);
}
```

Tweak the constants (30, 5, 0.5) to match your game's scale and difficulty target.

---

Extending

Goal Where to change
Different idle rhythm (e.g. bursty) Swap exponentialSample for a log-normal or Weibull sampler
Add a fourth "SEARCH" state Add case in update(), adjust thresholds
Drive transitions from a blackboard / behavior tree Replace update* handlers with tree ticks
Network-replicated deterministic AI Expose seed and forward the RNG from the server

---

Testing

```bash
npm test
```

The math utilities (exponentialSample, clamp, lerp) and the seeded RNG are pure functions with no side effects and can be unit-tested in isolation.

Example — verify the mean of the exponential sampler:

```typescript
const rng = createRNG(1);
const lambda = 1 / 120;
let sum = 0;
for (let i = 0; i < 100_000; i++) sum += exponentialSample(lambda, rng);
// sum / 100_000 ≈ 120
```

---

Design Notes

· State logic and math are separated so both can be unit-tested independently.
· Seeded RNG (Mulberry32) ensures the same "random" quiet periods on every playthrough — invaluable for reproducing bugs and for server-authoritative AI.
· No engine dependencies — the code is pure TypeScript and works with Three.js, Babylon.js, PlayCanvas, or a custom renderer.
· Frame-budget friendly — the expensive part (full perception) only runs in COMBAT.

---

References

· ljrseals-dev/game-maths — the mathematical framing that inspired this pacing model (procedural generation + reachability calculus)
· Poisson process — Introduction to Probability Models, Sheldon Ross, Ch. 5
· Game AI Pro — Vol. 1, Ch. 12 ("Behavior Selection Algorithms")

---

License

MIT © Your Name

```

---

### Suggested repository layout

```

game-maths-ai/
├── README.md
├── LICENSE
├── package.json
├── tsconfig.json
├── src/
│   ├── EnemyAI.ts
│   ├── rng.ts
│   └── math.ts
├── test/
│   ├── enemyAI.test.ts
│   └── math.test.ts
└── examples/
└── threejs-integration.ts

```

That gives you a clean, shippable repo that documents both the *why* (pacing model) and the *how* (implementation). Replace `Your Name` in the license line and you're ready to `git push`.
