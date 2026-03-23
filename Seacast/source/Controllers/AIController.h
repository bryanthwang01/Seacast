#ifndef __AI_CONTROLLER_H__
#define __AI_CONTROLLER_H__

#include <cugl/cugl.h>
#include "../Models/Enemy.h"
#include "../Models/PlayerShip.h"

class AIController {
private:
    /** Preferred distance to maintain from the player */
    float _stopDistance;

    /** Default movement speed for enemies */
    float _moveSpeed;

    /** Distance buffer to avoid jittering */
    float _distanceTolerance;

    /** Maximum distance at which the enemy can shoot */
    float _shootRange;

public:
    AIController();

    /**
     * Updates one enemy AI for this frame.
     *
     * @param enemy     The enemy being controlled
     * @param player    The player ship
     * @param dt        Delta time
     */
    void updateEnemy(const std::shared_ptr<Enemy>& enemy,
                     const std::shared_ptr<PlayerShip>& player,
                     float dt);

    /**
     * Returns whether the enemy should fire a projectile this frame.
     *
     * @param enemy     The enemy being controlled
     * @param player    The player ship
     * @param dt        Delta time
     *
     * @return true if the enemy should shoot
     */
    bool shouldShoot(const std::shared_ptr<Enemy>& enemy,
                     const std::shared_ptr<PlayerShip>& player,
                     float dt);

    /**
     * Sets the preferred stopping distance.
     *
     * @param dist  The stopping distance
     */
    void setStopDistance(float dist);

    /**
     * Returns the preferred stopping distance.
     *
     * @return the stopping distance
     */
    float getStopDistance() const;

    /**
     * Sets the movement speed used by the AI.
     *
     * @param speed The movement speed
     */
    void setMoveSpeed(float speed);

    /**
     * Returns the movement speed used by the AI.
     *
     * @return the movement speed
     */
    float getMoveSpeed() const;

    /**
     * Sets the distance tolerance band around the stop distance.
     *
     * @param tol   The tolerance value
     */
    void setDistanceTolerance(float tol);

    /**
     * Returns the distance tolerance band.
     *
     * @return the tolerance value
     */
    float getDistanceTolerance() const;

    /**
     * Sets the shooting range.
     *
     * @param range The shooting range
     */
    void setShootRange(float range);

    /**
     * Returns the shooting range.
     *
     * @return the shooting range
     */
    float getShootRange() const;
};

#endif