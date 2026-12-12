// ============================================================
// Enemy AI: Quiet → Pre-Action → Combat Pacing Model
// ============================================================

type AIState = 'IDLE' | 'SUSPICIOUS' | 'COMBAT';

interface EnemyConfig {
  meanIdleInterval: number;      // seconds, average time between "events"
  suspiciousPollRate: number;    // Hz, perception updates in suspicious state
  combatPollRate: number;        // Hz, perception updates in combat
  awarenessEnterCombat: number;  // e.g. 0.85
  awarenessExitCombat: number;   // e.g. 0.15
  lostPlayerTimeout: number;     // seconds in combat without sight → suspicious
}

// ---------- Math Utilities ----------

/** Exponential distribution sampler (Poisson process inter-arrival time) */
function exponentialSample(lambda: number, rng: () => number): number {
  // Inverse transform sampling: -ln(U) / lambda
  const u = rng();
  return -Math.log(1 - u) / lambda;
}

function clamp(v: number, min: number, max: number): number {
  return Math.max(min, Math.min(max, v));
}

function lerp(a: number, b: number, t: number): number {
  return a + (b - a) * t;
}

// ---------- Seeded RNG (Mulberry32) ----------

function createRNG(seed: number): () => number {
  let state = seed >>> 0;
  return () => {
    state |= 0;
    state = (state + 0x6D2B79F5) | 0;
    let t = Math.imul(state ^ (state >>> 15), 1 | state);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

// ---------- Enemy AI ----------

class EnemyAI {
  private state: AIState = 'IDLE';
  private config: EnemyConfig;
  private rng: () => number;

  private idleTimer: number = 0;
  private nextIdleEvent: number = 0;
  private perceptionTimer: number = 0;
  private lostSightTimer: number = 0;

  /** Current awareness value (0 = unaware, 1 = fully alerted) */
  public awareness: number = 0;

  constructor(config: Partial<EnemyConfig> = {}, seed: number = 42) {
    this.config = {
      meanIdleInterval: 120,
      suspiciousPollRate: 4,
      combatPollRate: 60,
      awarenessEnterCombat: 0.85,
      awarenessExitCombat: 0.15,
      lostPlayerTimeout: 1.5,
      ...config,
    };
    this.rng = createRNG(seed);
    this.resetIdleTimer();
  }

  // ---------- Public update loop ----------

  /**
   * Called every frame from the game loop.
   * @param dt delta time in seconds
   * @param playerVisible whether the player is currently in line-of-sight
   * @param playerDistance distance to player (metres)
   */
  update(dt: number, playerVisible: boolean, playerDistance: number): void {
    // Update awareness based on visibility and distance
    if (playerVisible) {
      const proximity = clamp(1 - playerDistance / 30, 0, 1); // closer = higher awareness
      this.awareness = lerp(this.awareness, 1, dt * proximity * 5);
    } else {
      this.awareness = lerp(this.awareness, 0, dt * 0.5);
    }
    this.awareness = clamp(this.awareness, 0, 1);

    // State-specific logic
    switch (this.state) {
      case 'IDLE':
        this.updateIdle(dt);
        break;
      case 'SUSPICIOUS':
        this.updateSuspicious(dt);
        break;
      case 'COMBAT':
        this.updateCombat(dt, playerVisible);
        break;
    }
  }

  // ---------- State handlers ----------

  private updateIdle(dt: number): void {
    this.idleTimer += dt;

    // Poisson process: check if an "event" should fire
    if (this.idleTimer >= this.nextIdleEvent) {
      // A random event occurred — promote to suspicious
      this.state = 'SUSPICIOUS';
      this.perceptionTimer = 0;
      this.lostSightTimer = 0;
      console.log('[AI] Idle event → SUSPICIOUS');
      return;
    }

    // In IDLE, perception is very cheap (e.g., every 2 seconds)
    this.perceptionTimer += dt;
    if (this.perceptionTimer >= 2.0) {
      this.perceptionTimer = 0;
      if (this.awareness > 0.2) {
        // Already somewhat aware — skip the Poisson wait
        this.state = 'SUSPICIOUS';
      }
    }
  }

  private updateSuspicious(dt: number): void {
    // Poll perception at suspicious rate
    this.perceptionTimer += dt;
    const interval = 1 / this.config.suspiciousPollRate;
    if (this.perceptionTimer >= interval) {
      this.perceptionTimer = 0;

      // Transition to combat if awareness is high enough
      if (this.awareness >= this.config.awarenessEnterCombat) {
        this.state = 'COMBAT';
        this.lostSightTimer = 0;
        console.log('[AI] SUSPICIOUS → COMBAT');
        return;
      }

      // Return to idle if awareness fades
      if (this.awareness < this.config.awarenessExitCombat) {
        this.state = 'IDLE';
        this.resetIdleTimer();
        console.log('[AI] SUSPICIOUS → IDLE');
      }
    }
  }

  private updateCombat(dt: number, playerVisible: boolean): void {
    // Combat runs at full perception rate
    this.perceptionTimer += dt;
    const interval = 1 / this.config.combatPollRate;

    if (this.perceptionTimer >= interval) {
      this.perceptionTimer = 0;

      if (playerVisible) {
        this.lostSightTimer = 0;
      } else {
        this.lostSightTimer += interval;
      }

      // If player lost for too long, degrade to suspicious
      if (this.lostSightTimer >= this.config.lostPlayerTimeout) {
        this.state = 'SUSPICIOUS';
        this.perceptionTimer = 0;
        console.log('[AI] COMBAT → SUSPICIOUS (lost player)');
      }
    }
  }

  // ---------- Helpers ----------

  private resetIdleTimer(): void {
    this.idleTimer = 0;
    const lambda = 1 / this.config.meanIdleInterval; // rate parameter
    this.nextIdleEvent = exponentialSample(lambda, this.rng);
  }

  public getState(): AIState {
    return this.state;
  }
}
