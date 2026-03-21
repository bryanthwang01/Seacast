
#ifndef __FIELD_H__
#define __FIELD_H__

#include <cugl/cugl.h>

using namespace cugl;

class Field : public physics2::PolygonObstacle {
public:
    enum Type {
        WIND,
        WAVE
    };

private:
    float PHYSICS_SCALE;
    std::shared_ptr<scene2::SpriteNode> _node;
    std::shared_ptr<graphics::Texture> _texture;
    Type _type;
    int _lifetime; // -1 means lives forever
    bool _isDestroyed;
    // Unlike projectiles, fields cannot be influenced by forces and gradually grow weaker until gone
    float _magnitude;
    float max_magnitude;
    int max_lifetime;

public:
    Field() {};

    bool init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture);

    std::shared_ptr<cugl::scene2::SpriteNode> getNode() const;

    Type getType() const;

    bool isDestroyed() const { return _isDestroyed; }

    void spawn(const Vec2& pos, const Vec2& velocity, float magnitude, float lifetime = -1, float angle = M_PI_2);

    void update(float dt);

    void draw(const std::shared_ptr<graphics::SpriteBatch>& batch, Size screenSize);
};

#endif
