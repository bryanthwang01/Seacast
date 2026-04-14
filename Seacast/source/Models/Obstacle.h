#ifndef __OBSTACLE_H__
#define __OBSTACLE_H__

#include <cugl/cugl.h>
#include "../BodyData.h"

using namespace cugl;

class Obstacle : public physics2::PolygonObstacle {
public:
    enum Type {
        ROCK,
        ICEBERG
    };

private:
    float PHYSICS_SCALE;
    
    std::shared_ptr<scene2::SceneNode> _node;
    std::shared_ptr<scene2::SpriteNode> _shadowNode;
    std::shared_ptr<scene2::SpriteNode> _obstacleNode;
    
    Type _type;
    int _maxLifetime;
    int _lifetime; // -1 means lives forever
    float _alpha;
    bool _isDestroyed;

public:
    Obstacle();

    bool init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture, std::shared_ptr<graphics::Texture> shadow);

    std::shared_ptr<cugl::scene2::SceneNode> getNode() const;

    Type getType() const;

    bool isDestroyed() const { return _isDestroyed; }

    void setDestroyed(bool isDestroyed) { _isDestroyed = isDestroyed; }

    void spawn(const Vec2& pos, int lifetime = -1, float angle = 0);

    void applyForce(Vec2 direction, float amplitude);

    void updateNodeAndLogic(float dt);
};

#endif
