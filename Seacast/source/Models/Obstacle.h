#ifndef __OBSTACLE_H__
#define __OBSTACLE_H__

#include <cugl/cugl.h>
#include "../Data.h"

using namespace cugl;

class Obstacle : public physics2::PolygonObstacle {
public:
    enum Type {
        ROCK,
        ICEBERG
    };
    enum LifeState {
        BUILDING,
        ALIVE,
        DYING,
        DEAD
    };

private:
    float PHYSICS_SCALE;
    
    std::shared_ptr<scene2::SceneNode> _node;
    std::shared_ptr<scene2::SpriteNode> _shadowNode;
    std::shared_ptr<scene2::SpriteNode> _obstacleNode;
    std::shared_ptr<scene2::SpriteNode>      _deathNode;
    std::shared_ptr<cugl::graphics::Texture> _death;
    
    Type _type;
    int _maxLifetime;
    int _lifetime; // -1 means lives forever
    float _alpha;
    bool _isDestroyed;
    float _currFrame;
    
    float _deathFrame;
    LifeState _lifeState;
    float _deathTimer;
    float _deathDuration;
    bool _explode;

public:
    Obstacle();

    bool init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture, std::shared_ptr<graphics::Texture> shadow, std::shared_ptr<cugl::graphics::Texture> death);

    std::shared_ptr<cugl::scene2::SceneNode> getNode() const;

    Type getType() const;

    bool isDestroyed() const { return _isDestroyed; }

    void setDestroyed(bool isDestroyed) { _isDestroyed = isDestroyed; }
    
    bool isAlive() const { return _lifeState == LifeState::ALIVE; }
    bool isDying() const { return _lifeState == LifeState::DYING; }
    bool isDead() const { return _lifeState == LifeState::DEAD; }
    bool beginDying();

    void spawn(const Vec2& pos, int lifetime = -1, float angle = 0);

    void applyForce(Vec2 direction, float amplitude);

    void updateNodeAndLogic(float dt);
};

#endif
