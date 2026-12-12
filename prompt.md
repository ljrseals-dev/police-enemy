You are a senior gameplay engineer. Generate a modular, production-ready enemy AI component for a first-person shooter in TypeScript.

REQUIREMENTS:
1. Implement a state machine with three primary states: IDLE (patrol/ambient), SUSPICIOUS (pre-action), COMBAT (tight loop).
2. In IDLE, enemy transitions to SUSPICIOUS after a random interval drawn from an exponential distribution (Poisson process). The average interval is configurable (e.g., 120 seconds).
3. SUSPICIOUS polls perception more frequently. If awareness exceeds 0.85, transition to COMBAT. If awareness drops below 0.15, return to IDLE.
4. In COMBAT, run full perception and aiming every frame. If the player is lost for >1.5 seconds, go back to SUSPICIOUS.
5. Use a seeded pseudo-random generator for reproducibility.
6. Include utility functions: exponentialSample(lambda), clamp, lerp.
7. Expose configuration: meanIdleInterval, suspiciousPollRate, combatPollRate, awarenessThresholds.
8. Keep the math (vector distances, angle checks) separate from the state logic so it can be unit-tested.
9. Provide JSDoc comments for every public method.
10. Output the complete file in a single code block with clear section headers.
