#ifndef __OBSTACLE_H__
#define __OBSTACLE_H__

#include <cugl/cugl.h>
#include "../BodyData.h"

using namespace cugl;

class Obstacle : public physics2::PolygonObstacle {
public:
    enum Type {
        ROCK
    };

private:
    float PHYSICS_SCALE;
    std::shared_ptr<cugl::scene2::SceneNode> _node;
    //std::shared_ptr<cugl::physics2::PolygonObstacle> _body;
    std::shared_ptr<cugl::graphics::Texture> _texture;
    Type _type;
    int _lifetime; // -1 means lives forever
    bool _isDestroyed;

public:
    Obstacle();

    //bool init();

    //bool init(Size screenSize, Vec2 pos, float PHYSICS_SCALE, std::shared_ptr<cugl::graphics::Texture> texture);

    bool init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture);

    std::shared_ptr<cugl::scene2::SceneNode> getNode() const;
    //std::shared_ptr<cugl::physics2::PolygonObstacle> getBody() const;

    //cugl::Vec2 getPosition() const;
    //void setPosition(const cugl::Vec2& pos);
    //
    //cugl::Vec2 getVelocity() const;
    //void setVelocity(const cugl::Vec2& vel);

    Type getType() const;

    bool isDestroyed() const { return _isDestroyed; }

    void setDestroyed(bool isDestroyed) { _isDestroyed = isDestroyed; }

    void spawn(const Vec2& pos, int lifetime = -1, float angle = M_PI_2);

    void applyForce(Vec2 direction, float amplitude);

    void update(float dt);
    
    void draw(const std::shared_ptr<graphics::SpriteBatch> &batch, Size screenSize);
};

#endif
