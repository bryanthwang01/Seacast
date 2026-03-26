#ifndef __PHYSICS_CONTROLLER_H__
#define __PHYSICS_CONTROLLER_H__

#include <memory>
#include <cugl/cugl.h>
#include <box2d/box2d.h>
#include "../Models/Obstacle.h"
#include "../Models/Projectile.h"
#include "../Models/Wizard.h"
#include "../Models/Field.h"
#include "../Models/Enemy.h"
#include "../Models/PlayerShip.h"
#include "../BodyData.h"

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

    struct CollisionReport {
        vector<Obstacle*> toBeDestroyed;
        vector<Obstacle*> toBeAdded;
    };

private:

    const float PHYSICS_SCALE;

    shared_ptr<physics2::ObstacleWorld> _world;
    vector<shared_ptr<physics2::BoxObstacle>> walls;
    
    //set<BodyData*> _toDestroy;

    vector<CollisionReport> reports;

public:


    PhysicsController(float scale=50) : PHYSICS_SCALE(scale) {};

    ~PhysicsController() { dispose(); }
    
    bool init(const Size& display);

    void createWorldBounds(const Rect& bounds);

    Rect getWorldSize() const;
    
    void addObstacle(shared_ptr<physics2::PolygonObstacle> obs);

    // Immediately removes an obstacle from the physics world.
    void removeObstacle(shared_ptr<physics2::PolygonObstacle> obs);

    // Analyzes object types and then delegates collision resolution to another method
    void detectCollision(b2Contact* contact);

    // Run first if either object is a projectile
    CollisionReport projectileCollision(Projectile* proj, physics2::Obstacle* other);

    // Run if either object is a field (no projectiles)
    CollisionReport fieldCollision(Field* field, physics2::Obstacle* other);

    // Run if either object is an enemy (no projectiles or fields)
    CollisionReport enemyCollision(Enemy* enemy, physics2::Obstacle* other);

    // Run if either object is an obstacle (no projectiles, fields, or enemies)
    CollisionReport obstacleCollision(Obstacle* obs, physics2::Obstacle* other);
    
    bool testForCollision(b2Fixture* a, b2Fixture* b);
    
    //set<BodyData*> getToDestroy() {return _toDestroy;}
    
    shared_ptr<cugl::physics2::ObstacleWorld> getWorld() {return _world;}

    vector<CollisionReport> update(float dt);

    void dispose();
};

#endif
