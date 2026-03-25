#ifndef __PLAYER_SHIP_H__
#define __PLAYER_SHIP_H__

#include <cugl/cugl.h>
#include "../BodyData.h"

using namespace cugl;

class PlayerShip {
private:
    std::shared_ptr<cugl::scene2::SceneNode> _node;
    std::shared_ptr<cugl::physics2::PolygonObstacle> _body;
    std::shared_ptr<cugl::graphics::Texture> _texture;

public:
    PlayerShip();

    bool init(Size _screenSize, Vec2 pos, float PHYSICS_SCALE, std::shared_ptr<cugl::graphics::Texture> texture);

    std::shared_ptr<cugl::scene2::SceneNode> getNode() const;
    std::shared_ptr<cugl::physics2::PolygonObstacle> getBody() const;

    void spawn(const cugl::Vec2& pos, const cugl::Vec2& velocity, float angle = M_PI_2);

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
