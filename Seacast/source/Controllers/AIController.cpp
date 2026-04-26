#include "AIController.h"

using namespace cugl;

AIController::AIController()
: _stopDistance(6.0f),
  _moveSpeed(2.0f),
  _distanceTolerance(1.0f),
  _shootRange(12.0f) {
}

void AIController::updateEnemy(const std::shared_ptr<Enemy>& enemy,
                               const std::shared_ptr<PlayerShip>& player,
                               float dt) {
    if (enemy == nullptr || player == nullptr) {
        return;
    }

    Vec2 playerPos = player->getPosition();
    Vec2 enemyPos = enemy->getPosition();

    Vec2 toPlayer = playerPos - enemyPos;
    float dist = toPlayer.length();

    // ROWBOAT logic:
    // Before charging: face player and wait for trigger
    // After charging: lock direction and keep moving straight
    if (enemy->getType() == Enemy::ROWBOAT) {
        float chargeTriggerRange = 8.0f;

        if (!enemy->isCharging()) {
            enemy->faceTowards(playerPos);

            if (dist <= chargeTriggerRange) {
                Vec2 chargeDir = playerPos - enemyPos;
                if (chargeDir.lengthSquared() > 0.0001f) {
                    chargeDir.normalize();
                    enemy->setChargeDirection(chargeDir);
                    enemy->setCharging(true);
                }
            } else {
                enemy->stop();
            }
        }

        if (enemy->isCharging()) {
            enemy->moveInDirection(enemy->getChargeDirection(), enemy->getMoveSpeed());
        }

        return;
    }

    // BASIC logic unchanged
    enemy->faceTowards(playerPos);

    // Too far: move closer
    if (dist > _stopDistance + _distanceTolerance) {
        enemy->moveTowards(playerPos, _moveSpeed);
    }
    // Too close: move away
    else if (dist < _stopDistance - _distanceTolerance) {
        enemy->moveInDirection(enemyPos - playerPos, _moveSpeed * 0.7f);
    }
    // In the preferred range: stay still
    else {
        enemy->stop();
    }
}

bool AIController::shouldShoot(const std::shared_ptr<Enemy>& enemy,
                               const std::shared_ptr<PlayerShip>& player) {
    if (enemy == nullptr || player == nullptr) {
        return false;
    }

    // ROWBOAT does not shoot
    if (enemy->getType() == Enemy::ROWBOAT) {
        return false;
    }

    Vec2 playerPos = player->getPosition();
    Vec2 enemyPos = enemy->getPosition();

    float dist = (playerPos - enemyPos).length();

    if (dist <= _shootRange && enemy->canShoot()) {
        enemy->resetShootTimer();
        return true;
    }

    return false;
}

void AIController::setStopDistance(float dist) {
    _stopDistance = dist;
}

float AIController::getStopDistance() const {
    return _stopDistance;
}

void AIController::setMoveSpeed(float speed) {
    _moveSpeed = speed;
}

float AIController::getMoveSpeed() const {
    return _moveSpeed;
}

void AIController::setDistanceTolerance(float tol) {
    _distanceTolerance = tol;
}

float AIController::getDistanceTolerance() const {
    return _distanceTolerance;
}

void AIController::setShootRange(float range) {
    _shootRange = range;
}

float AIController::getShootRange() const {
    return _shootRange;
}