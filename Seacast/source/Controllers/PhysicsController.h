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

using namespace std;

class PhysicsController {
private:

    const float PHYSICS_SCALE;

    shared_ptr<cugl::physics2::ObstacleWorld> _world;

public:

    PhysicsController(float scale=50) : PHYSICS_SCALE(scale) {};
    
    bool init(const Size& display);

    cugl::Rect getWorldSize() const;
    
    void addObstacle(shared_ptr<cugl::physics2::PolygonObstacle> obs);

    void handleCollision(b2Contact* contact);

    void update(float dt);
};

#endif