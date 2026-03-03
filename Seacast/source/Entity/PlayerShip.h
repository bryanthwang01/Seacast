#ifndef __SC_PLAYER_SHIP_H__
#define __SC_PLAYER_SHIP_H__

#include <cugl/cugl.h>

class PlayerShip {
private:
    std::shared_ptr<cugl::scene2::SceneNode> _node;
    cugl::Vec2 _velocity;

public:
    PlayerShip() {}

    bool init();

    void update(float dt);

    void setDirection(const cugl::Vec2& dir);

    std::shared_ptr<cugl::scene2::SceneNode> getNode() const {
        return _node;
    }
};

#endif