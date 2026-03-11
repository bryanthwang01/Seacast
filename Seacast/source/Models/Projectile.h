#ifndef __PROJECTILE_H__
#define __PROJECTILE_H__

#include <cugl/cugl.h>

class Projectile {
private:
    std::shared_ptr<cugl::scene2::SceneNode> _node;
    std::shared_ptr<cugl::physics2::PolygonObstacle> _body;

public:
    Projectile();

    bool init(const std::shared_ptr<cugl::scene2::SceneNode>& node,
              const std::shared_ptr<cugl::physics2::PolygonObstacle>& body);

    std::shared_ptr<cugl::scene2::SceneNode> getNode() const;
    std::shared_ptr<cugl::physics2::PolygonObstacle> getBody() const;

    cugl::Vec2 getPosition() const;
    void setPosition(const cugl::Vec2& pos);

    cugl::Vec2 getVelocity() const;
    void setVelocity(const cugl::Vec2& vel);

    void update(float dt);
};

#endif
