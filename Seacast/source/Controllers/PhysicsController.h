#ifndef __PHYSICS_CONTROLLER_H__
#define __PHYSICS_CONTROLLER_H__

#include <memory>
#include <cugl/cugl.h>
#include <cmath>
#include <box2d/box2d.h>
#include "../Models/Obstacle.h"
#include "../Models/Projectile.h"
#include "../Models/Wizard.h"
#include "../Models/Field.h"
#include "../Models/Enemy.h"
#include "../Models/PlayerShip.h"
#include "../Data.h"

using namespace std;

class PhysicsController {
public:

    enum CollisionCategory {
        PLAYER_SHIP = 0x0001,
        PROJECTILE = 0x0002,
        FIELD = 0x0004,
        ENEMY = 0x0008,
        OBSTACLE = 0x0010,
        WALL = 0x0011
    };

private:

    const float PHYSICS_SCALE;
    const float HIT_VELOCITY = 4;

    shared_ptr<physics2::ObstacleWorld> _world;
    vector<shared_ptr<physics2::BoxObstacle>> walls;

    vector<shared_ptr<physics2::PolygonObstacle>> toAdd;
    
    int _enemiesKilled;

    cugl::Rect _visibleBounds;
    
    //sound effects
    shared_ptr<cugl::audio::Sound> _crashSFX;
    shared_ptr<cugl::audio::Sound> _explosionSFX;
    shared_ptr<cugl::audio::Sound> _cawSFX;
    shared_ptr<cugl::audio::Sound> _screamSFX;
    float _sfxVolume;

public:


    PhysicsController(float scale=50) : PHYSICS_SCALE(scale), _enemiesKilled(0), _sfxVolume(1.0f) {};

    ~PhysicsController() { dispose(); }
    
    // World size IN PHYSICS UNITS (meters)
    bool init(const Size& worldSize, const std::shared_ptr<cugl::AssetManager> &assets);

    void createWorldBounds(const Rect& bounds);

    // Add a block for world border - position is bottom left corner
    void addBorderBlock(const Rect& block, const Vec2& position);

    Rect getWorldSize() const;
    
    void addObstacle(shared_ptr<physics2::PolygonObstacle> obs);

    // Immediately removes an obstacle from the physics world.
    void removeObstacle(shared_ptr<physics2::PolygonObstacle> obs);

    // Analyzes object types and then delegates collision resolution to another method
    void detectCollision(b2Contact* contact);

    // Used when an object leaves a field
    void detectExit(b2Contact* contact);

    // Run first if either object is a projectile
    void projectileCollision(Projectile* proj, physics2::Obstacle* other);

    // Run if either object is a field (no projectiles)
    void fieldCollision(Field* field, physics2::Obstacle* other);

    // Run if either object is an enemy (no projectiles or fields)
    void enemyCollision(Enemy* enemy, physics2::Obstacle* other);

    // Run if either object is an obstacle (no projectiles, fields, or enemies)
    void obstacleCollision(Obstacle* obs, physics2::Obstacle* other);
    
    // Run if either object is an obstacle (no projectiles, fields, or enemies)
    void wallCollision(cugl::physics2::BoxObstacle* wall, physics2::Obstacle* other);
    
    bool testForCollision(b2Fixture* a, b2Fixture* b);
    
    //set<BodyData*> getToDestroy() {return _toDestroy;}
    
    shared_ptr<cugl::physics2::ObstacleWorld> getWorld() {return _world;}

    vector<shared_ptr<physics2::PolygonObstacle>> update(float dt);
    
    int getEnemiesKilled(){return _enemiesKilled;};

    void setVisibleBounds(const cugl::Rect& bounds) { _visibleBounds = bounds; }
    
    void updateSFXVolume(float volume){_sfxVolume = volume;};

    void dispose();
};

#endif
