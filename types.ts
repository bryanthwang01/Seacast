
export enum WizardType {
  WIZARD = 'WIZARD',
}

export enum SlotType {
  LONG_RANGE = 'LONG_RANGE',   // Top Right (Tap)
  SHORT_RANGE = 'SHORT_RANGE', // Bottom Right (Swipe)
  MOVEMENT = 'MOVEMENT',       // Bottom Left (Passive)
  TIME = 'TIME',               // Top Left (Passive)
}

export interface Wizard {
  id: string;
  type: WizardType;
  slot: SlotType | null; // null means in inventory/pool
}

export interface Entity {
  id: string;
  x: number;
  y: number;
  radius: number;
  rotation: number; // in radians
  color: string;
}

export interface Ship extends Entity {
  speed: number;
  maxSpeed: number;
  turnSpeed: number;
  angularVelocity: number;
  lives: number;
  invulnerableTime: number;
}

export interface Enemy extends Entity {
  hp: number;
  maxHp: number;
  type: 'CHASER' | 'SHOOTER';
  lastShotTime: number;
}

export interface Projectile extends Entity {
  vx: number;
  vy: number;
  damage: number;
  source: 'PLAYER' | 'ENEMY';
  type: 'CANNONBALL' | 'WAVE' | 'GUST' | 'ICEBERG' | 'TORNADO';
  lifeTime: number;
}

// New interface for delayed spells
export interface PendingSpell {
  id: string;
  x: number;
  y: number;
  startTime: number;
  targetTime: number;
  type: 'ICEBERG'; // Currently only Iceberg uses cast time
}

export enum GameState {
  MENU = 'MENU',
  PLAYING = 'PLAYING',
  GAME_OVER = 'GAME_OVER',
  VICTORY = 'VICTORY',
}

export interface GameStats {
  wave: number;
  enemiesDefeated: number;
}
