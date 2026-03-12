#ifndef __ENEMY_H__
#define __ENEMY_H__

#include <cugl/cugl.h>

class Enemy {
private:
    std::shared_ptr<cugl::scene2::SceneNode> _node;
    std::shared_ptr<cugl::physics2::PolygonObstacle> _body;

public:
    Enemy();

    bool init(const std::shared_ptr<cugl::scene2::SceneNode>& node,
              const std::shared_ptr<cugl::physics2::PolygonObstacle>& body);

    std::shared_ptr<cugl::scene2::SceneNode> getNode() const;
    std::shared_ptr<cugl::physics2::PolygonObstacle> getBody() const;

    cugl::Vec2 getPosition() const;
    void setPosition(const cugl::Vec2& pos);

    cugl::Vec2 getVelocity() const;
    void setVelocity(const cugl::Vec2& vel);

    float getAngle() const;
    void setAngle(float angle);

    void update(float dt);
};

#endif
