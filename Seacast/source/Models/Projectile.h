#ifndef __PROJECTILE_H__
#define __PROJECTILE_H__

#include <cugl/cugl.h>
#include "../Data.h"

using namespace cugl;

class Projectile : public physics2::PolygonObstacle {
public:
    enum Type {
        CANNONBALL,
        SWIMMING_WIZARD
    };
    
    enum LifeState {
        ALIVE,
        DYING,
        DEAD
    };

private:
    float PHYSICS_SCALE;
    
    std::shared_ptr<scene2::SceneNode> _node;
    std::shared_ptr<scene2::SpriteNode> _shadowNode;
    std::shared_ptr<scene2::SpriteNode> _projectileNode;
    std::shared_ptr<scene2::SpriteNode>      _deathNode;
    std::shared_ptr<cugl::graphics::Texture> _death;

    
    float _animationSpeed;
    float _currFrame;
    // The number of frames of one angle (columns)
    float _numFrames;
    // The number of angles (rows)
    float _numAngles;
    int _currDirection;
    
    float _deathFrame;
    
    Type _type;
    float _lifetime; // -1 means lives forever
    bool _isDestroyed;
    LifeState _lifeState;
    float _deathTimer;
    float _deathDuration;
    bool _explode;

public:
    Projectile();

    bool init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture, std::shared_ptr<graphics::Texture> shadow, std::shared_ptr<graphics::Texture> death);

    std::shared_ptr<cugl::scene2::SceneNode> getNode() const;

    Type getType() const;

    bool isDestroyed() const { return _isDestroyed; }

    void setDestroyed(bool isDestroyed) { _isDestroyed = isDestroyed; _lifeState = LifeState::DEAD; }
    bool isAlive() const { return _lifeState == LifeState::ALIVE; }
    bool isDying() const { return _lifeState == LifeState::DYING; }
    bool isDead() const { return _lifeState == LifeState::DEAD; }
    bool beginDying();

    void spawn(const Vec2& pos, const Vec2& velocity, int lifetime = -1, float angle = M_PI_2);

    void applyForce(Vec2 direction, float amplitude);

    void updateNodeAndLogic(float dt);
};

#endif
