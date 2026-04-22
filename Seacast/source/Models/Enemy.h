#ifndef __ENEMY_H__
#define __ENEMY_H__

#include <cugl/cugl.h>
#include "../Data.h"

using namespace cugl;

class Enemy : public cugl::physics2::PolygonObstacle {
public:
    enum Type {
        BASIC,      // Will maintain some distance, launch cannons
        ROWBOAT,    // Will go towards player, explode on impact
        SHARK,      // Will target swimming wizards
        EAGLE       // Will circle player, eventually swoop in to steal a wizard
    };

private:
    // Physics scale
    float PHYSICS_SCALE;

    /** Visual node s*/
    std::shared_ptr<scene2::SceneNode> _node;
    std::shared_ptr<scene2::SpriteNode> _shadowNode;
    std::shared_ptr<scene2::SpriteNode> _enemyNode;
    

    /** Texture used to draw the enemy */
    std::shared_ptr<cugl::graphics::Texture> _texture;
    float _animationSpeed;
    float _currFrame;
    // The number of frames of one angle (columns)
    float _numFrames;
    // The number of angles (rows)
    float _numAngles;
    int _currDirection;
    //True if the previous direction was westish
    bool _prevWest;

    /** Default movement speed */
    float _moveSpeed;

    /** Time between shots */
    float _shootCooldown;

    /** Current remaining cooldown time */
    float _shootTimer;

    // Enemy type
    Type _type;

    // Is destroyed tracker
    bool _isDestroyed;

    // ROWBOAT charging state
    bool _isCharging;
    cugl::Vec2 _chargeDirection;

public:
    Enemy();

    /**
    * Initialize the enemy
    */
    bool init(Type type, cugl::Size screenSize, float physics_scale, std::shared_ptr<cugl::graphics::Texture> texture, std::shared_ptr<graphics::Texture> shaadow);

    /**
     * Returns the visual node.
     *
     * @return the scene node
     */
    std::shared_ptr<cugl::scene2::SceneNode> getNode() const;

    /**
     * Returns the enemy type.
     */
    Type getType() const;

    // Create an instance of the enemy in the game world
    void spawn(const cugl::Vec2& pos, const cugl::Vec2& velocity, float angle = M_PI_2);

    // Temporary way to turn velocity setting into the physics environment
    // Applies a restoring impulse to set the current velocity to inputted one
    void setPhysicsVelocity(const cugl::Vec2& vel);

    void applyForce(cugl::Vec2 const direction, float mag);

    /**
     * Returns the default movement speed.
     *
     * @return the move speed
     */
    float getMoveSpeed() const;

    /**
     * Sets the default movement speed.
     *
     * @param speed The move speed
     */
    void setMoveSpeed(float speed);

    /**
     * Returns the shooting cooldown.
     *
     * @return the shooting cooldown
     */
    float getShootCooldown() const;

    /**
     * Sets the shooting cooldown.
     *
     * @param cooldown  The new shooting cooldown
     */
    void setShootCooldown(float cooldown);

    /**
     * Returns the current shooting timer.
     *
     * @return the remaining shoot timer
     */
    float getShootTimer() const;

    /**
     * Sets the current shooting timer.
     *
     * @param timer The new shoot timer
     */
    void setShootTimer(float timer);

    /**
     * Returns whether the enemy can shoot right now.
     *
     * @return true if the enemy can shoot
     */
    bool canShoot() const;

    /**
     * Resets the shoot timer back to the cooldown value.
     */
    void resetShootTimer();

    /**
     * Moves the enemy toward a target position.
     *
     * @param target    The world-space target position
     * @param speed     The movement speed
     */
    void moveTowards(const cugl::Vec2& target, float speed);

    /**
     * Moves the enemy in a given direction.
     *
     * @param dir       The movement direction
     * @param speed     The movement speed
     */
    void moveInDirection(const cugl::Vec2& dir, float speed);

    /**
     * Stops the enemy.
     */
    void stop();

    /**
     * Rotates the enemy so it faces the target position.
     *
     * @param target    The world-space target position
     */
    void faceTowards(const cugl::Vec2& target);

    bool isDestroyed() const { return _isDestroyed; }

    void setDestroyed(bool isDestroyed) { _isDestroyed = isDestroyed; }

    bool isCharging() const { return _isCharging; }
    void setCharging(bool charging) { _isCharging = charging; }

    cugl::Vec2 getChargeDirection() const { return _chargeDirection; }
    void setChargeDirection(const cugl::Vec2& dir) { _chargeDirection = dir; }

    /**
     * Updates the enemy state each frame.
     *
     * @param dt    Delta time
     */
    void updateNodeAndLogic(float dt);
};

#endif
