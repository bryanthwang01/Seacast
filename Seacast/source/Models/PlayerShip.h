#ifndef __PLAYER_SHIP_H__
#define __PLAYER_SHIP_H__

#include <cugl/cugl.h>

class PlayerShip {
private:
    std::shared_ptr<cugl::scene2::SceneNode> _node;
    std::shared_ptr<cugl::physics2::PolygonObstacle> _body;

public:
    PlayerShip() : _node(nullptr), _body(nullptr) {}

    bool init(const std::shared_ptr<cugl::scene2::SceneNode>& node,
        const std::shared_ptr<cugl::physics2::PolygonObstacle>& body) {}

    const std::shared_ptr<cugl::scene2::SceneNode> getNode() const { return _node; }

    // Applies a linear force onto the ship as a whole
    void applyForceLin(cugl::Vec2 force) {}

    // Applies a rotational force onto the ship
    void applyForceRot(float force) {}

    // Moves the ship based on its momenta
    void update(float dt) {}
};

#endif