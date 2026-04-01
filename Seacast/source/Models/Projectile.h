#ifndef __PROJECTILE_H__
#define __PROJECTILE_H__

#include <cugl/cugl.h>
#include "../BodyData.h"

using namespace cugl;

class Projectile : public physics2::PolygonObstacle {
public:
    enum Type {
        CANNONBALL,
        SWIMMING_WIZARD
    };

private:
    float PHYSICS_SCALE;
    std::shared_ptr<scene2::SpriteNode> _node;
    std::shared_ptr<graphics::Texture> _texture;
    Type _type;
    int _lifetime; // -1 means lives forever
    bool _isDestroyed;

public:
    Projectile();

    bool init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture);

    std::shared_ptr<cugl::scene2::SpriteNode> getNode() const;

    Type getType() const;

    bool isDestroyed() const { return _isDestroyed; }

    void setDestroyed(bool isDestroyed) { _isDestroyed = isDestroyed; }

    void spawn(const Vec2& pos, const Vec2& velocity, int lifetime = -1, float angle = M_PI_2);

    void applyForce(Vec2 direction, float amplitude);

    void update(float dt);

    //temp
    void draw(const std::shared_ptr<graphics::SpriteBatch>& batch, Size screenSize);
};

#endif
