
import React, { useState, useEffect, useRef, useCallback } from 'react';
import DeckView from './components/DeckView';
import SeaView from './components/SeaView';
import {
  Wizard, WizardType, SlotType, Ship, Enemy, Projectile, GameState, GameStats, Entity, PendingSpell
} from './types';
import {
  WORLD_WIDTH, WORLD_HEIGHT, SHIP_RADIUS,
  BASE_SPEED, SPEED_PER_WIZARD, BASE_TURN_SPEED, TURN_SPEED_PER_WIZARD,
  TAP_COOLDOWN, SWIPE_COOLDOWN, CAST_TIME, ICEBERG_LIFETIME, TORNADO_LIFETIME, WAVE_SPEED, GUST_SPEED,
  TORNADO_SPEED,
  ENEMY_SPAWN_RATE, ENEMY_SPEED, PROJECTILE_RADIUS, TORNADO_PULL_RADIUS, TORNADO_FORCE,
  ENEMY_SHOOT_COOLDOWN
} from './constants';
import { Heart, Waves, Anchor, Play, RefreshCw, Smartphone, Timer, Snowflake, X } from 'lucide-react';

export interface GamePendingSpell extends PendingSpell {
  progress: number;
}

const getInitialWizards = (): Wizard[] => [
  { id: 'w1', type: WizardType.WIZARD, slot: null },
  { id: 'w2', type: WizardType.WIZARD, slot: null },
  { id: 'w3', type: WizardType.WIZARD, slot: null },
  { id: 'w4', type: WizardType.WIZARD, slot: null },
  { id: 'w5', type: WizardType.WIZARD, slot: null },
];

const getInitialShip = (): Ship => ({
  id: 'player',
  x: WORLD_WIDTH / 2,
  y: WORLD_HEIGHT / 2,
  radius: SHIP_RADIUS,
  rotation: -Math.PI / 2,
  color: 'blue',
  speed: 0,
  maxSpeed: 0,
  turnSpeed: 0,
  angularVelocity: 0,
  lives: 3,
  invulnerableTime: 0,
});

const getShipPointDistance = (ship: Ship, px: number, py: number) => {
  const fx = Math.cos(ship.rotation);
  const fy = Math.sin(ship.rotation);
  const startX = ship.x + fx * 45;
  const startY = ship.y + fy * 45;
  const endX = ship.x - fx * 15;
  const endY = ship.y - fy * 15;

  const dx = endX - startX;
  const dy = endY - startY;
  const l2 = dx * dx + dy * dy;
  let t = 0;
  if (l2 > 0) {
    t = ((px - startX) * dx + (py - startY) * dy) / l2;
    t = Math.max(0, Math.min(1, t));
  }
  const projX = startX + t * dx;
  const projY = startY + t * dy;

  const distX = px - projX;
  const distY = py - projY;
  const dist = Math.sqrt(distX * distX + distY * distY);

  return { dist, projX, projY };
};


const App: React.FC = () => {
  const [gameState, setGameState] = useState<GameState>(GameState.MENU);
  const [view, setView] = useState<'SEA' | 'DECK'>('SEA');
  const [wizards, setWizards] = useState<Wizard[]>(getInitialWizards());
  const [stats, setStats] = useState<GameStats>({ wave: 1, enemiesDefeated: 0 });
  const [isPortrait, setIsPortrait] = useState(false);

  // Refs for loop state
  const gameStateRef = useRef(gameState);
  const viewRef = useRef(view);
  const wizardsRef = useRef(wizards);
  const statsRef = useRef(stats);
  const isPortraitRef = useRef(isPortrait);

  // Sync refs
  useEffect(() => { gameStateRef.current = gameState; }, [gameState]);
  useEffect(() => { viewRef.current = view; }, [view]);
  useEffect(() => { wizardsRef.current = wizards; }, [wizards]);
  useEffect(() => { statsRef.current = stats; }, [stats]);
  useEffect(() => { isPortraitRef.current = isPortrait; }, [isPortrait]);

  // Game Entities Refs
  const playerRef = useRef<Ship>(getInitialShip());
  const enemiesRef = useRef<Enemy[]>([]);
  const projectilesRef = useRef<Projectile[]>([]);
  const pendingSpellsRef = useRef<GamePendingSpell[]>([]);

  // Timing Refs
  const lastTimeRef = useRef<number>(0);
  const gameTimeRef = useRef<number>(0);
  const lastSpawnGameTimeRef = useRef<number>(0);
  const lastTapRealTimeRef = useRef<number>(0);
  const steerInputRef = useRef<{ type: 'TURN', dir: number } | { type: 'TARGET', angle: number } | null>(null);
  const windInputRef = useRef<{ dx: number, dy: number } | null>(null);
  const lastWindGameTimeRef = useRef<number>(0);

  const [orbDragPos, setOrbDragPos] = useState<{ x: number, y: number } | null>(null);
  const orbDragRef = useRef<{ id: number } | null>(null);

  // Tick for re-render
  const [, setTick] = useState(0);

  useEffect(() => {
    const checkOrientation = () => setIsPortrait(window.innerHeight > window.innerWidth);
    checkOrientation();
    window.addEventListener('resize', checkOrientation);
    return () => window.removeEventListener('resize', checkOrientation);
  }, []);

  // Keyboard Controls
  useEffect(() => {
    const keys = new Set<string>();

    const handleKey = (e: KeyboardEvent, isDown: boolean) => {
      if (gameStateRef.current !== GameState.PLAYING || viewRef.current === 'DECK') return;
      const k = e.key.toLowerCase();
      if (['a', 'd', 'arrowleft', 'arrowright'].includes(k)) {
        if (isDown) keys.add(k); else keys.delete(k);

        const left = keys.has('a') || keys.has('arrowleft');
        const right = keys.has('d') || keys.has('arrowright');

        if (left && !right) steerInputRef.current = { type: 'TURN', dir: -1 };
        else if (right && !left) steerInputRef.current = { type: 'TURN', dir: 1 };
        else steerInputRef.current = null;
      }
    };

    const onDown = (e: KeyboardEvent) => handleKey(e, true);
    const onUp = (e: KeyboardEvent) => handleKey(e, false);

    window.addEventListener('keydown', onDown);
    window.addEventListener('keyup', onUp);
    return () => {
      window.removeEventListener('keydown', onDown);
      window.removeEventListener('keyup', onUp);
    };
  }, []);

  const spawnEnemy = (gameTime: number) => {
    let ex = 0, ey = 0;
    const side = Math.floor(Math.random() * 4);
    if (side === 0) { ex = Math.random() * WORLD_WIDTH; ey = -50; }
    else if (side === 1) { ex = WORLD_WIDTH + 50; ey = Math.random() * WORLD_HEIGHT; }
    else if (side === 2) { ex = Math.random() * WORLD_WIDTH; ey = WORLD_HEIGHT + 50; }
    else { ex = -50; ey = Math.random() * WORLD_HEIGHT; }

    enemiesRef.current.push({
      id: `e_${gameTime}_${Math.random()}`,
      x: ex,
      y: ey,
      radius: 18,
      rotation: Math.random() * Math.PI * 2,
      color: 'red',
      hp: 100,
      maxHp: 100,
      type: Math.random() > 0.7 ? 'SHOOTER' : 'CHASER',
      lastShotTime: gameTime
    });
  };

  const resetGame = () => {
    try {
      if (document.documentElement.requestFullscreen) {
        document.documentElement.requestFullscreen().catch(() => {
          // Ignore errors (usually happens if not triggered by direct user interaction, though this is click-bound)
        });
      }
    } catch (err) {
      // Fullscreen API might not be fully supported, ignore
    }

    playerRef.current = getInitialShip();
    enemiesRef.current = [];
    projectilesRef.current = [];
    pendingSpellsRef.current = [];
    steerInputRef.current = null;
    windInputRef.current = null;
    lastTimeRef.current = 0;
    gameTimeRef.current = 0;
    lastTapRealTimeRef.current = 0;
    lastSpawnGameTimeRef.current = 0;
    setWizards(getInitialWizards());
    setStats({ wave: 1, enemiesDefeated: 0 });
    setGameState(GameState.PLAYING);
    setView('SEA');
  };

  // MAIN GAME LOOP
  useEffect(() => {
    let frameId: number;
    const loop = (time: number) => {
      // Use Refs to access current state without breaking closure
      if (gameStateRef.current !== GameState.PLAYING || isPortraitRef.current) {
        if (gameStateRef.current === GameState.PLAYING) {
          // If paused or portrait, just keep time moving to avoid jumps
          lastTimeRef.current = time;
        }
        frameId = requestAnimationFrame(loop);
        return;
      }

      if (lastTimeRef.current === 0) {
        lastTimeRef.current = time;
        frameId = requestAnimationFrame(loop);
        return;
      }

      const dtRaw = time - lastTimeRef.current;
      lastTimeRef.current = time;
      // Clamp dt to avoid huge jumps if tab was inactive
      const dt = Math.min(dtRaw / 1000, 0.1);

      // 1. CALCULATE TIME SCALE
      let timeScale = 1.0;
      const currentWizards = wizardsRef.current;
      const timeWizards = currentWizards.filter(w => w.slot === SlotType.TIME).length;

      // Removed viewRef.current === 'DECK' check here.
      // Time scale is now solely determined by wizards.
      if (timeWizards === 1) timeScale = 0.9;
      else if (timeWizards === 2) timeScale = 0.8;
      else if (timeWizards >= 3) timeScale = 0.6;

      const gameDt = dt * timeScale;
      gameTimeRef.current += gameDt;

      // 2. PLAYER UPDATE (SCALED BY GAME TIME)
      const moveWizards = currentWizards.filter(w => w.slot === SlotType.MOVEMENT).length;
      const speedStat = BASE_SPEED + (moveWizards * SPEED_PER_WIZARD);
      const turnStat = BASE_TURN_SPEED + (moveWizards * TURN_SPEED_PER_WIZARD);

      // Steering with Angular Momentum
      const maxTurnRate = turnStat * 60; // Max rad/s target
      const turnAccel = maxTurnRate * 1.5; // Turn acceleration (rad/s^2)
      const damping = Math.exp(-2.0 * gameDt); // Friction so it stops turning eventually

      let rotAccel = 0;
      if (steerInputRef.current) {
        if (steerInputRef.current.type === 'TURN') {
          rotAccel = steerInputRef.current.dir * turnAccel;
        } else if (steerInputRef.current.type === 'TARGET') {
          let diff = steerInputRef.current.angle - playerRef.current.rotation;
          while (diff < -Math.PI) diff += Math.PI * 2;
          while (diff > Math.PI) diff -= Math.PI * 2;

          // Steer towards target using force
          rotAccel = Math.sign(diff) * turnAccel;

          // Slow down acceleration if we are close to the target, to prevent infinite oscillation (PD controller)
          if (Math.abs(diff) < 0.5) {
            rotAccel = (diff * turnAccel * 4) - (playerRef.current.angularVelocity * 3);
          }
        }
      }

      playerRef.current.angularVelocity += rotAccel * gameDt;
      playerRef.current.angularVelocity *= damping; // Apply rotational friction
      playerRef.current.rotation += playerRef.current.angularVelocity * gameDt;

      // Movement: Apply gameDt so speed slows down with time
      // speedStat is roughly pixels/frame. Convert to pixels/sec by * 60, then * gameDt
      const pxPerSec = speedStat * 60;

      playerRef.current.x += Math.cos(playerRef.current.rotation) * pxPerSec * gameDt;
      playerRef.current.y += Math.sin(playerRef.current.rotation) * pxPerSec * gameDt;

      // Boundary
      const shipMaxL = 70;
      playerRef.current.x = Math.max(shipMaxL, Math.min(playerRef.current.x, WORLD_WIDTH - shipMaxL));
      playerRef.current.y = Math.max(shipMaxL, Math.min(playerRef.current.y, WORLD_HEIGHT - shipMaxL));

      if (playerRef.current.invulnerableTime > 0) {
        playerRef.current.invulnerableTime -= dt; // Invulnerability cooldown stays real-time
      }

      // 3. PENDING SPELLS (Game Time)
      pendingSpellsRef.current = pendingSpellsRef.current.filter(spell => {
        spell.progress += gameDt / (CAST_TIME / 1000);
        if (spell.progress >= 1) {
          projectilesRef.current.push({
            id: `ice_${time}_${Math.random()}`,
            x: spell.x, y: spell.y, vx: 0, vy: 0, radius: 50, rotation: Math.random() * Math.PI * 2,
            color: 'cyan', damage: 0, source: 'PLAYER', type: 'ICEBERG', lifeTime: ICEBERG_LIFETIME
          });
          return false;
        }
        return true;
      });

      // 3.5 WIND SPELL (Game Time)
      const windCD = SWIPE_COOLDOWN / 1000;
      if (windInputRef.current && (gameTimeRef.current - lastWindGameTimeRef.current > windCD)) {
        const wizardsCount = wizardsRef.current.filter(w => w.slot === SlotType.SHORT_RANGE).length;
        if (wizardsCount > 0) {
          const { dx, dy } = windInputRef.current;
          const angle = Math.atan2(dy, dx);

          const spread = wizardsCount === 1 ? 0 : (wizardsCount === 2 ? 0.2 : 0.4);
          const baseSpeed = wizardsCount === 1 ? 800 : (wizardsCount === 2 ? 1000 : 1300);

          for (let i = 0; i < wizardsCount; i++) {
            const offsetAngle = angle + (i * spread) - (spread * (wizardsCount - 1) / 2);
            projectilesRef.current.push({
              id: `torn_${time}_${i}_${Math.random()}`,
              x: playerRef.current.x + Math.cos(offsetAngle) * 40,
              y: playerRef.current.y + Math.sin(offsetAngle) * 40,
              vx: Math.cos(offsetAngle) * baseSpeed,
              vy: Math.sin(offsetAngle) * baseSpeed,
              rotation: offsetAngle,
              radius: 60 + (i * 20),
              color: 'rgba(255, 255, 255, 0.5)',
              damage: 0,
              source: 'PLAYER',
              type: 'TORNADO',
              lifeTime: 0.25 + (wizardsCount * 0.05) // Lives longer if more wizards
            });
          }
          lastWindGameTimeRef.current = gameTimeRef.current;
        }
      }

      // 4. ENEMIES (Game Time)
      const spawnRate = (ENEMY_SPAWN_RATE / 1000) / (statsRef.current.wave * 0.5);
      if (gameTimeRef.current - lastSpawnGameTimeRef.current > spawnRate) {
        if (enemiesRef.current.length < 10 + statsRef.current.wave * 2) {
          spawnEnemy(gameTimeRef.current);
          lastSpawnGameTimeRef.current = gameTimeRef.current;
        }
      }

      enemiesRef.current.forEach(enemy => {
        const dx = playerRef.current.x - enemy.x;
        const dy = playerRef.current.y - enemy.y;
        const dist = Math.sqrt(dx * dx + dy * dy);
        let targetAngle = Math.atan2(dy, dx);

        // SHOOTER Kiting AI: Keep distance!
        // If they get too close (under 300px), they will turn away and run.
        if (enemy.type === 'SHOOTER' && dist < 300) {
          targetAngle = Math.atan2(enemy.y - playerRef.current.y, enemy.x - playerRef.current.x);
        }

        // TURN RATE SCALED (Game Time)
        const turnStep = 3.0 * gameDt;
        let diff = targetAngle - enemy.rotation;
        while (diff < -Math.PI) diff += Math.PI * 2;
        while (diff > Math.PI) diff -= Math.PI * 2;

        // Shooters turn faster to react to distancing
        const finalTurnStep = enemy.type === 'SHOOTER' ? turnStep * 1.5 : turnStep;
        enemy.rotation += Math.max(-finalTurnStep, Math.min(finalTurnStep, diff));

        // MOVEMENT SPEED SCALED (Game Time)
        // Chasers go much faster (approx 2x), Shooters move normal speed
        const speedBoost = enemy.type === 'CHASER' ? 2.0 : 1.0;
        const pxPerSec = ENEMY_SPEED * speedBoost * 60;

        // Stop going closer if Chaser hits deadzone, or Flee if Shooter
        if (dist > 50 || (enemy.type === 'SHOOTER' && dist < 300)) {
          enemy.x += Math.cos(enemy.rotation) * pxPerSec * gameDt;
          enemy.y += Math.sin(enemy.rotation) * pxPerSec * gameDt;
        }

        // PLAYER COLLISION
        const enemyColl = getShipPointDistance(playerRef.current, enemy.x, enemy.y);
        if (enemyColl.dist < enemy.radius + 25 && playerRef.current.invulnerableTime <= 0) {
          playerRef.current.lives -= 1;
          playerRef.current.invulnerableTime = 2;
          if (playerRef.current.lives <= 0) setGameState(GameState.GAME_OVER);

          if (enemy.type === 'CHASER') {
            // Kamikaze: Chaser explodes and dies upon impact
            enemy.hp = 0;
            setStats(s => ({ ...s, enemiesDefeated: s.enemiesDefeated + 1 }));
          } else {
            // Normal bump logic
            const kbAngle = Math.atan2(playerRef.current.y - enemy.y, playerRef.current.x - enemy.x);
            playerRef.current.x += Math.cos(kbAngle) * 60;
            playerRef.current.y += Math.sin(kbAngle) * 60;
          }
        }

        // SHOOTING SCALED (Game Time)
        const shootCD = 2.5; // Shooters fire every 2.5 seconds
        if (enemy.type === 'SHOOTER' && gameTimeRef.current - enemy.lastShotTime > shootCD) {
          if (dist < 400) { // Only start firing when much closer to the player
            projectilesRef.current.push({
              id: `p_${time}_${Math.random()}`,
              x: enemy.x + Math.cos(enemy.rotation) * 20,
              y: enemy.y + Math.sin(enemy.rotation) * 20,
              // Speed: 150 px/sec
              vx: Math.cos(enemy.rotation) * 150,
              vy: Math.sin(enemy.rotation) * 150,
              rotation: enemy.rotation,
              radius: 6,
              color: 'black', damage: 1, source: 'ENEMY', type: 'CANNONBALL', lifeTime: 5 // 5 seconds
            });
            enemy.lastShotTime = gameTimeRef.current;
          }
        }
      });

      // 5. PROJECTILES (Game Time)
      projectilesRef.current = projectilesRef.current.filter(p => {
        p.lifeTime -= gameDt; // Lifetime in game seconds

        // Movement strictly scaled by gameDt
        // vx/vy for new projectiles are in px/sec
        const velocityScale = (Math.abs(p.vx) < 50 && Math.abs(p.vy) < 50) ? 60 : 1;

        p.x += p.vx * velocityScale * gameDt;
        p.y += p.vy * velocityScale * gameDt;

        if (p.type === 'ICEBERG') {
          // Friction for icebergs, gradually slow down
          p.vx *= Math.exp(-2.5 * gameDt);
          p.vy *= Math.exp(-2.5 * gameDt);
        }

        // Enemy Projectile Hits Iceberg Check
        if (p.source === 'ENEMY') {
          const hitIceberg = projectilesRef.current.some(other =>
            other.type === 'ICEBERG' &&
            (p.x - other.x) ** 2 + (p.y - other.y) ** 2 < (p.radius + other.radius) ** 2
          );
          if (hitIceberg) return false;
        }

        if (p.source === 'PLAYER') {
          // Wind pushing Icebergs
          if (p.type === 'TORNADO') {
            projectilesRef.current.forEach(ice => {
              if (ice.type === 'ICEBERG') {
                const dx = p.x - ice.x, dy = p.y - ice.y;
                if (dx * dx + dy * dy < (p.radius + ice.radius) ** 2) {
                  ice.vx += Math.cos(p.rotation) * 1000 * gameDt; // Constant strong pushing force (reduced from 2000)
                  ice.vy += Math.sin(p.rotation) * 1000 * gameDt;
                }
              }
            });
          }

          let hasHit = false;
          enemiesRef.current = enemiesRef.current.filter(e => {
            const dx = p.x - e.x, dy = p.y - e.y;
            const distSq = dx * dx + dy * dy;
            const rSum = p.radius + e.radius;
            if (distSq < rSum * rSum) {
              if (p.type === 'TORNADO') {
                // Wind pushes enemies slightly away but doesn't instantly consume itself
                const pushDist = 200 * gameDt;
                const angle = p.rotation;
                e.x += Math.cos(angle) * pushDist;
                e.y += Math.sin(angle) * pushDist;
              } else if (p.type !== 'ICEBERG') {
                e.hp -= p.damage;
                hasHit = true;
                if (e.hp <= 0) {
                  setStats(s => ({ ...s, enemiesDefeated: s.enemiesDefeated + 1 }));
                }
              }
              return e.hp > 0;
            }
            return true;
          });
          // Consume projectile on hit for WAVE, GUST, and now TORNADO (no piercing)
          if (hasHit && (p.type === 'WAVE' || p.type === 'GUST' || p.type === 'TORNADO')) return false;
        } else {
          const projColl = getShipPointDistance(playerRef.current, p.x, p.y);
          if (projColl.dist < p.radius + 25) {
            if (playerRef.current.invulnerableTime <= 0) {
              playerRef.current.lives -= 1;
              playerRef.current.invulnerableTime = 2;
              if (playerRef.current.lives <= 0) setGameState(GameState.GAME_OVER);
            }
            return false;
          }
        }
        return p.lifeTime > 0 && p.x > -300 && p.x < WORLD_WIDTH + 300 && p.y > -300 && p.y < WORLD_HEIGHT + 300;
      });

      // 6. COLLISION RESOLUTION
      const icebergs = projectilesRef.current.filter(p => p.type === 'ICEBERG');

      // Player vs Iceberg Collision
      for (const ice of icebergs) {
        const iceColl = getShipPointDistance(playerRef.current, ice.x, ice.y);
        const rSum = 25 + ice.radius;
        if (iceColl.dist < rSum && iceColl.dist > 0) {
          const push = (rSum - iceColl.dist);
          const dx = iceColl.projX - ice.x;
          const dy = iceColl.projY - ice.y;
          playerRef.current.x += (dx / iceColl.dist) * push;
          playerRef.current.y += (dy / iceColl.dist) * push;
        }
      }

      for (let iter = 0; iter < 2; iter++) {
        for (let i = 0; i < enemiesRef.current.length; i++) {
          const e1 = enemiesRef.current[i];
          if (e1.hp <= 0) continue;

          // Enemy vs Iceberg Collision (Instant Kill)
          for (const ice of icebergs) {
            const dx = e1.x - ice.x;
            const dy = e1.y - ice.y;
            const distSq = dx * dx + dy * dy;
            const rSum = e1.radius + ice.radius;
            if (distSq < rSum * rSum) {
              e1.hp = 0; // Destroy enemy on iceberg contact
              setStats(s => ({ ...s, enemiesDefeated: s.enemiesDefeated + 1 }));
            }
          }

          if (e1.hp <= 0) continue;

          // Enemy vs Enemy Collision
          for (let j = i + 1; j < enemiesRef.current.length; j++) {
            const e2 = enemiesRef.current[j];
            if (e2.hp <= 0) continue;

            const dx = e1.x - e2.x, dy = e1.y - e2.y;
            const distSq = dx * dx + dy * dy;
            const rSum = e1.radius + e2.radius;
            if (distSq < rSum * rSum && distSq > 0) {
              const d = Math.sqrt(distSq);
              const push = (rSum - d) * 0.5 * (timeScale < 0.1 ? 0.1 : 1.0);
              e1.x += (dx / d) * push; e1.y += (dy / d) * push;
              e2.x -= (dx / d) * push; e2.y -= (dy / d) * push;
            }
          }
        }
      }

      // Cleanup dead enemies from collisions
      enemiesRef.current = enemiesRef.current.filter(e => e.hp > 0);

      setTick(t => t + 1);
      frameId = requestAnimationFrame(loop);
    };

    frameId = requestAnimationFrame(loop);
    return () => cancelAnimationFrame(frameId);
  }, []); // Run once on mount, never restart

  const handleTap = (x: number, y: number) => {
    if (view === 'DECK') return;
    const now = performance.now();
    const wizards = wizardsRef.current;
    const count = wizards.filter(w => w.slot === SlotType.LONG_RANGE).length;
    if (count === 0) return;
    const currentIceCD = count === 1 ? 5000 : (count === 2 ? 3000 : 1500);
    if (now - lastTapRealTimeRef.current < currentIceCD) return;

    pendingSpellsRef.current.push({
      id: `pending_${now}`, x, y, startTime: now, targetTime: 0, type: 'ICEBERG', progress: 0
    });
    lastTapRealTimeRef.current = now;
  };

  const handleOrbDown = (e: React.PointerEvent) => {
    e.preventDefault();
    if (e.target instanceof Element) e.target.setPointerCapture(e.pointerId);
    orbDragRef.current = { id: e.pointerId };
    setOrbDragPos({ x: e.clientX, y: e.clientY });
  };
  const handleOrbMove = (e: React.PointerEvent) => {
    if (orbDragRef.current?.id === e.pointerId) {
      setOrbDragPos({ x: e.clientX, y: e.clientY });
    }
  };
  const handleOrbUp = (e: React.PointerEvent) => {
    if (orbDragRef.current?.id === e.pointerId) {
      if (e.target instanceof Element && e.target.hasPointerCapture(e.pointerId)) {
        try { e.target.releasePointerCapture(e.pointerId); } catch (err) { }
      }

      if (e.type === 'pointerup') {
        const cx = window.innerWidth / 2;
        const cy = window.innerHeight - 32 - 28; // Approximate center of original orb
        const distBack = Math.hypot(e.clientX - cx, e.clientY - cy);

        if (distBack > 60) {
          // Convert screen coords to world coords to drop iceberg
          const vx = window.innerWidth / 2;
          const vy = window.innerHeight / 2;
          const zoom = window.innerWidth < 768 ? 0.55 : (window.innerWidth < 1024 ? 0.75 : 1.0);
          const wx = playerRef.current.x + (e.clientX - vx) / zoom;
          const wy = playerRef.current.y + (e.clientY - vy) / zoom;
          handleTap(wx, wy);
        }
      }

      orbDragRef.current = null;
      setOrbDragPos(null);
    }
  };



  const timeWizards = wizards.filter(w => w.slot === SlotType.TIME).length;
  let currentTimeScale = 1.0;
  // Removed view === 'DECK' check for visual time scale as well
  if (timeWizards === 1) currentTimeScale = 0.9;
  else if (timeWizards === 2) currentTimeScale = 0.8;
  else if (timeWizards >= 3) currentTimeScale = 0.6;

  const iceWizards = wizards.filter(w => w.slot === SlotType.LONG_RANGE).length;
  const currentIceCD = iceWizards === 1 ? 5000 : (iceWizards === 2 ? 3000 : 1500);
  const nowRender = performance.now();
  const iceProgress = iceWizards === 0 ? 0 : Math.min(1, (nowRender - lastTapRealTimeRef.current) / currentIceCD);
  const isIceReady = iceProgress >= 1 && iceWizards > 0;

  const windWizards = wizards.filter(w => w.slot === SlotType.SHORT_RANGE).length;
  const hasWind = windWizards > 0;

  if (isPortrait) {
    return (
      <div className="fixed inset-0 bg-white flex flex-col items-center justify-center p-8 text-center z-50">
        <div className="mb-8 animate-pulse"><Smartphone size={64} className="rotate-90" /></div>
        <h2 className="text-3xl font-bold mb-4">Rotate Device</h2>
        <p className="text-slate-500 font-medium">Please switch to landscape.</p>
      </div>
    );
  }

  return (
    <div className="fixed inset-0 bg-white overflow-hidden font-sans select-none no-select">
      {(gameState === GameState.PLAYING || gameState === GameState.GAME_OVER) && (
        <SeaView
          player={playerRef.current}
          enemies={enemiesRef.current}
          projectiles={projectilesRef.current}
          pendingSpells={pendingSpellsRef.current}
          onTap={handleTap}
          onWindSteer={(input) => windInputRef.current = input}
          onSteer={(input) => steerInputRef.current = input}
          timeScale={currentTimeScale}
          hasWind={hasWind}
        />
      )}

      {view === 'DECK' && gameState === GameState.PLAYING && (
        <DeckView wizards={wizards} onUpdateWizards={setWizards} onResume={() => setView('SEA')} />
      )}

      {view === 'SEA' && gameState === GameState.PLAYING && (
        <div className="absolute inset-0 pointer-events-none p-4">

          {/* Top Left: Status */}
          <div className="absolute top-4 left-4 flex flex-col gap-3 pointer-events-auto">
            <div className="flex gap-1">
              {[...Array(3)].map((_, i) => (
                <Heart key={i} className={`w-5 h-5 md:w-10 md:h-10 transition-colors ${i < playerRef.current.lives ? 'text-red-500 fill-red-500' : 'text-slate-200'}`} />
              ))}
            </div>

            {timeWizards > 0 && (
              <div className={`flex items-center gap-1.5 md:gap-3 px-2 py-1 md:px-4 md:py-2 rounded-xl md:rounded-2xl border shadow-xl transition-all duration-700 ${currentTimeScale < 0.1 ? 'bg-indigo-950 text-cyan-400 border-cyan-500/50' : 'bg-indigo-700 text-white border-white/20'}`}>
                <Timer className={`w-3.5 h-3.5 md:w-6 md:h-6 ${currentTimeScale < 0.1 ? 'animate-[spin_3s_linear_infinite]' : 'animate-pulse'}`} />
                <div className="flex flex-col">
                  <span className="text-[7px] md:text-[10px] font-black uppercase tracking-[0.2em] leading-none opacity-60">Chronos</span>
                  <span className="text-sm md:text-2xl font-black leading-none mt-0.5">{Math.round(currentTimeScale * 100)}%</span>
                </div>
              </div>
            )}
          </div>

          {/* Top Center: Wave Info */}
          <div className="absolute top-2 md:top-4 left-1/2 -translate-x-1/2 flex flex-col items-center gap-0.5 md:gap-1">
            <span className="text-xl md:text-4xl font-black text-slate-900 tracking-tighter drop-shadow-sm">WAVE {stats.wave}</span>
            <span className="text-[9px] md:text-sm font-bold text-slate-500 uppercase tracking-widest bg-white/60 px-2 py-0.5 md:px-3 md:py-1 rounded-full backdrop-blur-sm shadow-sm">{stats.enemiesDefeated} SUNK</span>
          </div>

          {/* Top Right: Crew Station */}
          <div className="absolute top-4 right-4 pointer-events-auto">
            <button
              onClick={() => setView('DECK')}
              className="bg-amber-600 hover:bg-amber-500 text-white p-2 md:px-6 md:py-3 rounded-xl md:rounded-2xl font-black shadow-lg md:shadow-xl border-b-[3px] md:border-b-4 border-amber-800 transition-all hover:scale-105 active:scale-95 flex items-center gap-1.5 md:gap-2"
            >
              <Anchor className="w-4 h-4 md:w-6 md:h-6" />
              <span className="hidden sm:inline text-xs md:text-base">STATION</span>
            </button>
          </div>

          {/* Bottom Center: Iceberg Orb Drag Zone */}
          {iceWizards > 0 && (
            <div className="absolute bottom-6 md:bottom-8 left-1/2 -translate-x-1/2 pointer-events-auto select-none touch-none w-14 h-14 md:w-16 md:h-16">

              {/* Visual Base Slot: Shows X if dragging, else shows Charge Progress/Snowflake */}
              {orbDragPos ? (
                <div className="absolute inset-0 rounded-full border-4 border-red-500/50 bg-red-900/50 flex items-center justify-center">
                  <X className="w-8 h-8 text-red-500" />
                </div>
              ) : (
                <div className={`absolute inset-0 rounded-full border-4 overflow-hidden flex items-center justify-center
                     ${isIceReady ? 'border-cyan-200 shadow-[0_0_20px_rgba(6,182,212,0.6)]' : 'border-slate-600'}`}>
                  <div className="absolute inset-0 bg-slate-800/80" />
                  <div className="absolute bottom-0 w-full bg-gradient-to-t from-cyan-600 to-cyan-400 transition-all duration-[50ms]" style={{ height: `${iceProgress * 100}%` }} />
                  <Snowflake className={`relative z-10 w-6 h-6 md:w-8 md:h-8 transition-all ${isIceReady ? 'text-white drop-shadow-[0_0_10px_white] animate-pulse' : 'text-slate-400'}`} />
                </div>
              )}

              {/* Draggable Layer Overlay: Takes touch events and turns into floating Snowflake when dragged */}
              {isIceReady && (
                <div
                  onPointerDown={handleOrbDown}
                  onPointerMove={handleOrbMove}
                  onPointerUp={handleOrbUp}
                  onPointerCancel={handleOrbUp}
                  className="absolute inset-[-20px] rounded-full cursor-grab flex items-center justify-center transition-transform z-20"
                  style={orbDragPos ? { position: 'fixed', left: orbDragPos.x, top: orbDragPos.y, transform: 'translate(-50%, -50%) scale(1.15)', zIndex: 100 } : { touchAction: 'none' }}
                >
                  <div className="rounded-full w-14 h-14 md:w-16 md:h-16 flex items-center justify-center overflow-hidden"
                    style={orbDragPos ? { border: '4px solid #a5f3fc', boxShadow: '0 0 30px rgba(6,182,212,0.8)', backgroundColor: 'rgba(22, 78, 99, 0.9)' } : {}}>
                    {orbDragPos && (
                      <Snowflake className="relative z-10 w-8 h-8 md:w-10 md:h-10 text-white drop-shadow-[0_0_10px_white] animate-pulse" />
                    )}
                  </div>
                </div>
              )}
            </div>
          )}

        </div>
      )}

      {gameState === GameState.MENU && (
        <div className="absolute inset-0 flex flex-col items-center justify-center bg-white z-50 p-2 md:p-4">
          <div className="mb-2 md:mb-8 p-3 md:p-8 bg-blue-50 rounded-2xl md:rounded-[40px] border-[3px] md:border-4 border-blue-500 shadow-xl md:shadow-2xl animate-bounce">
            <Waves className="w-8 h-8 md:w-20 md:h-20 text-blue-600" />
          </div>
          <h1 className="text-4xl md:text-8xl font-black mb-1 md:mb-2 tracking-tighter text-blue-700 text-center">SEACAST</h1>
          <p className="text-slate-400 mb-6 md:mb-12 max-w-sm text-center font-bold text-[10px] md:text-lg uppercase tracking-widest">Master of the Arcane Tides</p>
          <button onClick={resetGame} className="px-6 py-3 md:px-16 md:py-6 bg-blue-600 hover:bg-blue-500 text-white font-black rounded-xl md:rounded-3xl text-lg md:text-3xl transition-all shadow-xl md:shadow-2xl hover:scale-110 active:scale-90 flex items-center gap-2 md:gap-4 border-b-4 md:border-b-8 border-blue-900">
            <Play fill="currentColor" className="w-5 h-5 md:w-8 md:h-8" /> SET SAIL
          </button>
        </div>
      )}

      {gameState === GameState.GAME_OVER && (
        <div className="absolute inset-0 flex flex-col items-center justify-center bg-white/95 text-slate-900 z-50 animate-in fade-in duration-500 p-4">
          <h2 className="text-5xl md:text-8xl font-black text-red-600 mb-2 md:mb-4 tracking-tighter italic text-center">SUNK</h2>
          <p className="text-xs md:text-2xl mb-6 md:mb-12 font-black text-slate-400 uppercase tracking-[0.3em] text-center">The ocean claims all.</p>
          <button onClick={resetGame} className="px-5 py-3 md:px-12 md:py-5 bg-blue-600 text-white font-black rounded-xl md:rounded-2xl hover:bg-blue-500 flex items-center gap-2 md:gap-3 shadow-xl transition-transform active:scale-90 text-sm md:text-xl"><RefreshCw className="w-4 h-4 md:w-6 md:h-6" /> RESTART</button>
        </div>
      )}
    </div>
  );
};

export default App;
