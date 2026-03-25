#ifndef __PROJECTILE_H__
#define __PROJECTILE_H__

#include <cugl/cugl.h>
#include "../BodyData.h"

using namespace cugl;

class Projectile {
private:
    std::shared_ptr<cugl::scene2::SceneNode> _node;
    std::shared_ptr<cugl::physics2::PolygonObstacle> _body;
    std::shared_ptr<cugl::graphics::Texture> _texture;

public:
    Projectile();

    bool init(Size screenSize, Vec2 pos, float PHYSICS_SCALE, std::shared_ptr<cugl::graphics::Texture> texture);

    std::shared_ptr<cugl::scene2::SceneNode> getNode() const;
    std::shared_ptr<cugl::physics2::PolygonObstacle> getBody() const;

    cugl::Vec2 getPosition() const;
    void setPosition(const cugl::Vec2& pos);

    float getAngle() const;
    void setAngle(const float& ang);

    cugl::Vec2 getVelocity() const;
    void setVelocity(const cugl::Vec2& vel);

    void update(float dt);
    
    void draw(const std::shared_ptr<graphics::SpriteBatch> &batch, Size screenSize);
};

#endif
