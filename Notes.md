That sounds like a useful analogy for AI pacing in an FPS: enemies spend long stretches in a “quiet / pre-action” state (patrol, idle, ambient behavior), then suddenly switch into a tight, high-frequency combat loop. The math should reflect both regimes rather than running the same expensive update every frame.

A practical model:

1. Quiet phase: sparse, stochastic events

Treat “something happens” as a Poisson process:

· Inter-arrival time: T \sim \text{Exponential}(\lambda)
· Long idle periods are natural; bursts still occur randomly.
· Use this for patrol pauses, ambient checks, radio chatter, investigation triggers, etc.

2. Pre-action phase: cheap polling + thresholds

While quiet, don’t run full perception every frame. Use:

· Time-sliced updates: each enemy updates perception every N frames, staggered.
· Distance/FOV culling: only test LOS when the player is within range and angle.
· Cheap heuristics first, expensive raycasts second.

3. Action phase: tight loop

When a threat threshold is crossed, promote the enemy to a high-priority state:

· Full perception every frame or every few frames.
· Steering, aiming, ballistic prediction, hit tests.
· Smooth rotation via turnToward, lerp, etc.
· Budgeted raycasts and path queries.

4. Hybrid scheduler

Use a state-dependent update budget:

\text{updateRate} =
\begin{cases}
\text{low}, & \text{idle/patrol} \\
\text{medium}, & \text{suspicious/pre-action} \\
\text{high}, & \text{combat}
\end{cases}

This mirrors real dispatch: long quiet periods, then compressed decision windows. In code terms: event-driven idle logic, threshold-triggered promotion, and frame-budgeted combat logic.

If you mean this specifically for enemy AI in your FPS, I can sketch a state machine and the math for the idle→pre-action→combat transition.
