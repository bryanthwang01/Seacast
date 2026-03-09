//
//  Projectiles.h
//
//
//  Created by Keran on 2026/3/3.
//

#ifndef __PROJECTILE_H__
#define __PROJECTILE_H__

#include <cugl/cugl.h>

class Projectile {
private:
    std::shared_ptr<cugl::scene2::SceneNode> _node;
    cugl::Vec2 _velocity;
    cugl::Vec2 _pos;
    float _radius;
    float _mass;

public:
    Projectile(const cugl::Vec2 pos, const cugl::Vec2 velocity, float radius, float mass): _pos(pos), _velocity(velocity), _radius(radius), _mass(mass){};

    bool init();

    void update(float dt);

    void setVelocity(const cugl::Vec2& velocity);

    std::shared_ptr<cugl::scene2::SceneNode> getNode() const {
        return _node;
    }
};

#endif
