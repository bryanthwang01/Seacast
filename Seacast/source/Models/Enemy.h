#ifndef __ENEMY_H__
#define __ENEMY_H__

#include <cugl/cugl.h>
#include "../Data.h"
#include <vector>

using namespace cugl;

class Enemy : public cugl::physics2::PolygonObstacle {
public:
    enum Type {
        BASIC,
        ROWBOAT,
        SHARK,
        EAGLE
    };

    enum LifeState {
        ALIVE,
        DYING,
        DEAD
    };

private:
    float PHYSICS_SCALE;

    std::shared_ptr<scene2::SceneNode>       _node;
    std::shared_ptr<scene2::SpriteNode>      _shadowNode;
    std::shared_ptr<scene2::SpriteNode>      _enemyNode;
    std::shared_ptr<scene2::SpriteNode>      _deathNode;
    std::shared_ptr<cugl::graphics::Texture> _texture;
    std::shared_ptr<cugl::graphics::Texture> _death;


    float _animationSpeed;
    float _currFrame;
    float _numFrames;
    float _numAngles;
    int   _currDirection;
    bool  _prevWest;
    
    float _deathFrame;

    float _moveSpeed;
    float _shootCooldown;
    float _shootTimer;

    Type _type;
    bool _isDestroyed;
    LifeState _lifeState;
    float _deathTimer;
    float _deathDuration;

    bool       _isCharging;
    cugl::Vec2 _chargeDirection;

    std::vector<cugl::Vec2> _pathWaypoints;
    int   _pathIndex;
    float _pathReplanTimer;
    cugl::Vec2 _lastPathGoal;
    bool  _hasPath;
    
    Vec2 kPos[6];
    
    //For fixing jitter
    float _angleSwitchCooldown;
    float _currSwitchCooldown;

public:
    Enemy();

    bool init(Type type, cugl::Size screenSize, float physics_scale,
              std::shared_ptr<cugl::graphics::Texture> texture,
              std::shared_ptr<cugl::graphics::Texture> shadow, std::shared_ptr<cugl::graphics::Texture> death);

    std::shared_ptr<cugl::scene2::SceneNode> getNode() const;
    Type getType() const;

    void spawn(const cugl::Vec2& pos, const cugl::Vec2& velocity,
               float angle = M_PI_2);

    void applyForce(cugl::Vec2 direction, float magnitude);
    void moveTowards(const cugl::Vec2& target, float speed);
    void moveInDirection(const cugl::Vec2& dir, float speed);
    void stop();
    void faceTowards(const cugl::Vec2& target);

    void setPhysicsVelocity(const cugl::Vec2& vel);

    float getMoveSpeed() const;
    void  setMoveSpeed(float speed);

    float getShootCooldown() const;
    void  setShootCooldown(float cooldown);

    float getShootTimer() const;
    void  setShootTimer(float timer);

    bool canShoot() const;
    void resetShootTimer();

    bool isDestroyed() const  { return _isDestroyed; }
    void setDestroyed(bool v);
    bool isAlive() const { return _lifeState == LifeState::ALIVE; }
    bool isDying() const { return _lifeState == LifeState::DYING; }
    bool isDead() const { return _lifeState == LifeState::DEAD; }
    bool beginDying();

    bool       isCharging() const         { return _isCharging; }
    void       setCharging(bool v)        { _isCharging = v; }
    cugl::Vec2 getChargeDirection() const { return _chargeDirection; }
    void       setChargeDirection(const cugl::Vec2& d) { _chargeDirection = d; }

    const std::vector<cugl::Vec2>& getPathWaypoints() const { return _pathWaypoints; }
    void setPathWaypoints(const std::vector<cugl::Vec2>& pts) {
        _pathWaypoints = pts;
        _pathIndex = 0;
        _hasPath = !_pathWaypoints.empty();
    }

    void clearPathWaypoints() {
        _pathWaypoints.clear();
        _pathIndex = 0;
        _hasPath = false;
    }

    bool hasPathWaypoints() const { return _hasPath && _pathIndex < (int)_pathWaypoints.size(); }
    cugl::Vec2 getCurrentPathWaypoint() const {
        if (_pathIndex >= 0 && _pathIndex < (int)_pathWaypoints.size()) {
            return _pathWaypoints[_pathIndex];
        }
        return cugl::Vec2::ZERO;
    }

    void advancePathWaypoint() {
        if (_pathIndex < (int)_pathWaypoints.size()) {
            _pathIndex++;
        }
        if (_pathIndex >= (int)_pathWaypoints.size()) {
            _hasPath = false;
        }
    }

    int getPathIndex() const { return _pathIndex; }

    float getPathReplanTimer() const { return _pathReplanTimer; }
    void setPathReplanTimer(float t) { _pathReplanTimer = t; }

    cugl::Vec2 getLastPathGoal() const { return _lastPathGoal; }
    void setLastPathGoal(const cugl::Vec2& p) { _lastPathGoal = p; }

    void updateNodeAndLogic(float dt);
};

#endif
