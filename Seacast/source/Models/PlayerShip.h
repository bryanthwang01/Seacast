#ifndef __PLAYER_SHIP_H__
#define __PLAYER_SHIP_H__

#include <cugl/cugl.h>
#include <cmath>
#include "../Data.h"

using namespace cugl;

class PlayerShip : public physics2::PolygonObstacle {
public:
    enum LifeState {
        ALIVE,
        DYING,
        DEAD
    };
private:
    float PHYSICS_SCALE;
    
    std::shared_ptr<scene2::SceneNode> _node;
    std::shared_ptr<scene2::SpriteNode> _shadowNode;
    std::shared_ptr<scene2::SpriteNode> _shipNode;
    std::shared_ptr<scene2::SpriteNode>      _deathNode;
    std::shared_ptr<cugl::graphics::Texture> _death;
    
    //std::shared_ptr<physics2::PolygonObstacle> _body;
    std::shared_ptr<graphics::Texture> _texture;
    float _animationSpeed;
    float _currFrame;
    // The number of frames of one angle (columns)
    float _numFrames;
    // The number of angles (rows)
    float _numAngles;
    int _currDirection;
    //True if the previous direction was westish
    bool _prevWest;

    // True if the ship was damaged on this frame
    bool _wasHit;
    // Determines how much time the ship has immunity after damage
    int _hitCooldownMax;
    // Current cooldown remainder
    int _hitCooldown;

    /** World point for swimming-wizard knockback (set by physics before hit). */
    bool _hasPendingHitSource;
    cugl::Vec2 _pendingHitSource;
    
    LifeState _lifeState;
    float _deathFrame;

public:
    
    PlayerShip();

    bool init(Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture, std::shared_ptr<cugl::graphics::Texture> shadow, std::shared_ptr<graphics::Texture> death);

    //std::shared_ptr<scene2::SceneNode> getNode() const;
    std::shared_ptr<scene2::SceneNode> getNode() const;
    //std::shared_ptr<cugl::physics2::PolygonObstacle> getBody() const;

    void spawn(const Vec2& pos, const Vec2& velocity, float angle = M_PI_2);

    void applyForce(Vec2 const direction, float mag);

    void applyForwardForce(float force);

    // This will be removed
    void applyRotationalForce(Vec2 direction, float force);

    // Was the ship hit this frame?
    bool wasHit() const {return _wasHit; }
    void resetHit(){_wasHit = false;}
    
    bool isAlive() const { return _lifeState == LifeState::ALIVE; }
    bool isDying() const { return _lifeState == LifeState::DYING; }
    bool isDead() const { return _lifeState == LifeState::DEAD; }
    bool beginDying();

    // Is the ship on hit cooldown?
    bool onHitCooldown() const { return _hitCooldown > 0; }

    // Try to set ship to be hit (only will return true if the ship is currently not hit and is not on cooldown)
    // Should only be called by physics controller during collision resolution (during physics update)
    bool hit();

    void setPendingHitSource(const Vec2 &worldPoint);

    bool consumePendingHitSource(Vec2 &outWorldPoint);

    // Match node to physics body, update specific logic
    // Note: collision resolution logic (i.e. wizard removal) should happen BEFORE this is called, but AFTER the physics world update!
    void updateNodeAndLogic(float dt);
    
    
};

#endif
