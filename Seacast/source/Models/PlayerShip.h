#ifndef __PLAYER_SHIP_H__
#define __PLAYER_SHIP_H__

#include <cugl/cugl.h>
#include "../BodyData.h"

using namespace cugl;

class PlayerShip : public physics2::PolygonObstacle {
private:
    float PHYSICS_SCALE;
    std::shared_ptr<scene2::SpriteNode> _node;
    //std::shared_ptr<physics2::PolygonObstacle> _body;
    std::shared_ptr<graphics::Texture> _texture;
    bool _wasHit;
    int _hitCooldownMax;
    int _hitCooldown;

public:
    PlayerShip();

    bool init(Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture);

    //std::shared_ptr<scene2::SceneNode> getNode() const;
    std::shared_ptr<scene2::SpriteNode> getNode() const;
    //std::shared_ptr<cugl::physics2::PolygonObstacle> getBody() const;

    void spawn(const Vec2& pos, const Vec2& velocity, float angle = M_PI_2);

    void applyForce(Vec2 const direction, float mag);

    void applyForwardForce(float force);

    void applyRotationalForce(Vec2 direction, float force);

    //cugl::Vec2 getPosition() const;
    //cugl::Vec2 getVelocity() const;
    //float getAngle() const;

    bool wasHit() const { return _wasHit; }

    void setHit(bool wasHit = true);

    void update(float dt);
    
    //temp
    void draw(const std::shared_ptr<graphics::SpriteBatch> &batch, Size screenSize);
};

#endif
