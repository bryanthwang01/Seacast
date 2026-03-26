#ifndef __ENEMY_H__
#define __ENEMY_H__

#include <cugl/cugl.h>

class Enemy : public physics2::PolygonObstacle {
public:
    enum Type {
        BASIC,
        ROWBOAT,
        SHARK,
        EAGLE
    };

private:
    /** Visual node */
    std::shared_ptr<cugl::scene2::SceneNode> _node;

    /** Physics body */
    //std::shared_ptr<cugl::physics2::PolygonObstacle> _body;

    /** Texture used to draw the enemy */
    std::shared_ptr<cugl::graphics::Texture> _texture;

    /** Default movement speed */
    float _moveSpeed;

    /** Time between shots */
    float _shootCooldown;

    /** Current remaining cooldown time */
    float _shootTimer;

    // Enemy type
    Type _type;

public:
    Enemy();

    /**
     * Initializes the enemy with an existing scene node, physics body, and texture.
     *
     * @param node      The visual scene node
     * @param body      The physics body
     * @param texture   The texture used for drawing
     *
     * @return true if initialization succeeds
     */
    //bool init(const std::shared_ptr<cugl::scene2::SceneNode>& node,
    //          const std::shared_ptr<cugl::physics2::PolygonObstacle>& body,
    //          const std::shared_ptr<cugl::graphics::Texture>& texture);

    /**
    * Initialize the enemy
    */
    bool init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture);

    /**
     * Returns the visual node.
     *
     * @return the scene node
     */
    std::shared_ptr<cugl::scene2::SceneNode> getNode() const;

    /**
     * Returns the physics body.
     *
     * @return the physics body
     */
    //std::shared_ptr<cugl::physics2::PolygonObstacle> getBody() const;


    /**
     * Sets the enemy position.
     *
     * @param pos   The new position
     */
    void setPosition(const cugl::Vec2& pos);

    /**
     * Returns the enemy linear velocity.
     *
     * @return the current velocity
     */
    cugl::Vec2 getVelocity() const;

    /**
     * Sets the enemy linear velocity.
     *
     * @param vel   The new velocity
     */
    void setVelocity(const cugl::Vec2& vel);

    /**
     * Returns the enemy angle in radians.
     *
     * @return the current angle
     */
    float getAngle() const;

    /**
     * Sets the enemy angle in radians.
     *
     * @param angle The new angle
     */
    void setAngle(float angle);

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

    /**
     * Updates the enemy state each frame.
     *
     * @param dt    Delta time
     */
    void update(float dt);

    /**
     * Draws the enemy.
     *
     * @param batch         The sprite batch
     * @param screenSize    The current screen size
     */
    void draw(const std::shared_ptr<cugl::graphics::SpriteBatch>& batch,
              cugl::Size screenSize);
};

#endif