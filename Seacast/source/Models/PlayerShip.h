#ifndef __PLAYER_SHIP_H__
#define __PLAYER_SHIP_H__

#include <cugl/cugl.h>

using namespace cugl;

class PlayerShip {
private:
    std::shared_ptr<cugl::scene2::SceneNode> _node;
    std::shared_ptr<cugl::physics2::PolygonObstacle> _body;

public:
    PlayerShip();

    bool init(Size _screenSize, Vec2 pos, float PHYSICS_SCALE);

    std::shared_ptr<cugl::scene2::SceneNode> getNode() const;
    std::shared_ptr<cugl::physics2::PolygonObstacle> getBody() const;

    void spawn(cugl::Vec2& pos, float angle = 0);

    void applyForwardForce(float force);

    void applyRotationalForce(cugl::Vec2 direction, float force);

    cugl::Vec2 getPosition() const;
    cugl::Vec2 getVelocity() const;
    float getAngle() const;

    void update(float dt);
    
    //temp
    void draw(const std::shared_ptr<graphics::SpriteBatch> &batch, Size screenSize);
};

#endif
