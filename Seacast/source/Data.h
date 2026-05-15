#pragma once

enum class ObjectType {
    PLAYER,
    OBSTACLE,
    PROJECTILE,
    ENEMY
};

class BodyData {
public:
    ObjectType type;
    std::shared_ptr<void> obj;
    
    BodyData(ObjectType _type, std::shared_ptr<void> _obj): type(_type), obj(_obj) {}
};

namespace ObstacleData {
// ====================== ROCK ======================
constexpr float ROCK_WIDTH = 4.0f;
constexpr float ROCK_HEIGHT = 2.6667f;

constexpr float ROCK_DENSITY = 10.0f;
constexpr float ROCK_LINEAR_DAMPING = 1.0f;
constexpr float ROCK_FRICTION = 0.1f;
constexpr float ROCK_RESTITUTION = 0.0f;

constexpr bool ROCK_FIXED_ROTATION = true;
constexpr uint16 ROCK_CATEGORY_BITS = 0x0010;

// ====================== ICEBERG ======================
constexpr float ICEBERG_WIDTH = 3.0f;
constexpr float ICEBERG_HEIGHT = 2.0f;

constexpr float ICEBERG_DENSITY = 4.0f;
constexpr float ICEBERG_LINEAR_DAMPING = 0.0f;
constexpr float ICEBERG_FRICTION = 0.1f;
constexpr float ICEBERG_RESTITUTION = 0.0f;

constexpr bool ICEBERG_FIXED_ROTATION = true;
constexpr uint16 ICEBERG_CATEGORY_BITS = 0x0010;

constexpr float ICEBERG_MIN_ALPHA = 0.1f;

constexpr float ICEBERG_MAX_COOLDOWN = 3.0f;
constexpr float ICEBERG_COOLDOWN_DECAY = 0.5f;

// ===== ANIMATION =====
constexpr int ICEBERG_FRAMES = 6;
constexpr float ICEBERG_ANIMATION_SPEED = 0.1f;

constexpr int ICEBERG_SHEET_ROWS = 2;
constexpr int ICEBERG_SHEET_COLS = 3;

}

namespace ProjectileData {
// ===== SIZE =====
constexpr float CANNONBALL_WIDTH = 1.25f;
constexpr float CANNONBALL_HEIGHT = 0.75f;

constexpr float WIZARD_WIDTH = 1.5f;
constexpr float WIZARD_HEIGHT = 0.75f;


// ===== ANIMATION =====
constexpr int CANNONBALL_FRAMES = 4;
constexpr int CANNONBALL_ANGLES = 8;
constexpr float CANNONBALL_ANIMATION_SPEED = 0.1f;

constexpr int WIZARD_FRAMES = 7;
constexpr int WIZARD_ANGLES = 7;
constexpr float WIZARD_ANIMATION_SPEED = 0.2f;




// ===== PHYSICS =====
constexpr float CANNONBALL_DENSITY = 1.0f;
constexpr float CANNONBALL_LINEAR_DAMPING = 0.0f;
constexpr float CANNONBALL_ANGULAR_DAMPING = 2.0f;

constexpr float WIZARD_DENSITY = 0.35f;
constexpr float WIZARD_LINEAR_DAMPING = 2.5f;
constexpr float WIZARD_ANGULAR_DAMPING = 4.0f;
constexpr bool WIZARD_FIXED_ROTATION = true;

constexpr float RESTITUTION = 0.0f;
constexpr float FRICTION = 0.1f;

// ===== COLLISION =====
constexpr uint16 CATEGORY_BITS = 0x0002;
constexpr uint16 MASK_BITS = 0xFFFF;
constexpr int GROUP_INDEX = 0;

}

namespace WizardData {

constexpr int FRAMES = 22;
constexpr float ANIMATION_SPEED = 0.075f;

constexpr int SHEET_ROWS = 5;
constexpr int SHEET_COLS = 5;

}

namespace FieldData {

// ===== WIND =====
constexpr float WIND_HEIGHT = 3.0f;
constexpr float WIND_WIDTH = 1.5f;

constexpr int WIND_FRAMES = 1;
constexpr int WIND_ANGLES = 8;

constexpr float WIND_DENSITY = 1.0f;
constexpr float WIND_LINEAR_DAMPING = 0.0f;
constexpr bool WIND_FIXED_ROTATION = true;
constexpr float WIND_RESTITUTION = 0.0f;
constexpr float WIND_FRICTION = 0.0f;

constexpr float WIND_MAX_COOLDOWN = 3.0f;
constexpr float WIND_COOLDOWN_DECAY = 0.5f;
// ===== WAVE =====
constexpr float WAVE_SCREEN_HEIGHT_RATIO = 0.35f;
constexpr float WAVE_SHAPE_COMPRESS = 1.25f;

constexpr int WAVE_FRAMES = 2;
constexpr int WAVE_ANGLES = 2;

constexpr float WAVE_DENSITY = 10.0f;
constexpr float WAVE_LINEAR_DAMPING = 0.0f;
constexpr bool WAVE_FIXED_ROTATION = true;
constexpr float WAVE_RESTITUTION = 0.0f;
constexpr float WAVE_FRICTION = 0.1f;

// ===== COLLISION =====
constexpr uint16 CATEGORY_BITS = 0x0004;
constexpr uint16 MASK_BITS = 0xFFFF;
constexpr int GROUP_INDEX = 0;

// ===== ANIMATION =====
constexpr float WIND_ANIMATION_SPEED = 0.1f;
constexpr float WAVE_ANIMATION_SPEED = 0.2f;


}

namespace EnemyData {

// ===== AI =====
constexpr float MOVE_SPEED_BASIC = 3.0f;
constexpr float MOVE_SPEED_ROWBOAT = 8.0f;
constexpr float MOVE_SPEED_EAGLE = 6.0f;
constexpr float MOVE_SPEED_SHARK = 3.8f;

constexpr float SHOOT_COOLDOWN_BASIC = 3.0f;

// ===== PHYSICS =====
constexpr float DENSITY = 0.2f;
constexpr float LINEAR_DAMPING = 0.0f;
constexpr float ANGULAR_DAMPING = 2.0f;
constexpr float FRICTION = 0.1f;
constexpr float RESTITUTION = 0.0f;

constexpr uint16 CATEGORY_BITS = 0x0008;

// ===== SHAPE =====
constexpr float BASIC_WIDTH = 5.0f;
constexpr float ROWBOAT_WIDTH = 2.5f;
constexpr float EAGLE_WIDTH = 3.0f;
constexpr float SHARK_WIDTH = 4.5f;
constexpr float HEIGHT_RATIO = 1.0f / 3.0f;

// ===== ANIMATION =====
constexpr float BASIC_ANIMATION_SPEED = 0.1f;


constexpr float BOMB_ANIMATION_SPEED = 0.2f;


// Eagle has its own animation layout (single row, single angle for now)
constexpr int EAGLE_ROWS = 3;
constexpr int EAGLE_COLS = 3;
constexpr int EAGLE_FRAMES = 7;
constexpr float EAGLE_ANIMATION_SPEED = 0.15f;


constexpr int SHARK_ROWS = 1;
constexpr int SHARK_COLS = 1;
constexpr int SHARK_FRAMES = 1;
constexpr float SHARK_ANIMATION_SPEED = 0.1f;

constexpr int ANGLES = 6;
constexpr int BASIC_FRAMES = 6;
constexpr int ROWBOAT_FRAMES = 24;


}

namespace PlayerShipData {

// ===== SIZE =====
constexpr float SHIP_WIDTH = 6.0f;
constexpr float SHIP_HEIGHT = 2.0f;

// ===== HIT =====
static constexpr int HIT_COOLDOWN_MAX = 30;

// ===== ANIMATION =====
static constexpr float ANIMATION_SPEED = 0.1f;

// ===== PHYSICS =====
constexpr float DENSITY = 0.5f;
constexpr float LINEAR_DAMPING = 1.0f;
constexpr float ANGULAR_DAMPING = 1.0f;
constexpr float RESTITUTION = 0.0f;
constexpr float FRICTION = 0.1f;

// ===== COLLISION =====
constexpr uint16 CATEGORY_BITS = 0x0001;
constexpr uint16 MASK_BITS = 0xFFFF;
constexpr int GROUP_INDEX = 0;

}

namespace DeckData {

// ===== ANIMATION =====
static constexpr int BELL_FRAMES = 77;
static constexpr float BELL_ANIMATION_SPEED = 0.7f;

static constexpr int STAR_FRAMES = 1;
static constexpr float STAR_ANIMATION_SPEED = 0.1f;

}

namespace DeathData {

// ===== ANIMATION =====
static constexpr int EXPLOSION_FRAMES = 12;
constexpr int EXPLOSION_ROWS = 3;
constexpr int EXPLOSION_COLS = 4;
static constexpr float EXPLOSION_ANIMATION_SPEED = 0.3f;


static constexpr int ICEBERG_FRAMES = 6;
static constexpr float ICEBERG_ANIMATION_SPEED = 0.2f;
constexpr int ICEBERG_ROWS = 2;
constexpr int ICEBERG_COLS = 3;
}

namespace ScaleData {

// ===== ANIMATION =====
static constexpr float SHIPS_SCALE = 1.35f; //enemy ships, player ship, cannonballs
static constexpr float ENVIRONMENT_SCALE = 1.0f; //wave obstacles, icebergs, force, rocks, swimming wizards
}

