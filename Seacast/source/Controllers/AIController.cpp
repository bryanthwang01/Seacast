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
    if (enemy == nullptr || player == nullptr) return;

    Vec2 playerPos = player->getPosition();
    Vec2 enemyPos  = enemy->getPosition();
    Vec2 toPlayer  = playerPos - enemyPos;
    float dist     = toPlayer.length();

    if (enemy->getType() == Enemy::ROWBOAT) {
        float chargeTriggerRange = 8.0f;
        float chargeAbandonRange = 20.0f;

        if (enemy->isCharging()) {
            if (dist > chargeAbandonRange) {
                enemy->setCharging(false);
                enemy->stop();
            } else {
                enemy->moveInDirection(enemy->getChargeDirection(), enemy->getMoveSpeed());
            }
        } else {
            enemy->faceTowards(playerPos);

            if (dist <= chargeTriggerRange) {
                Vec2 chargeDir = toPlayer;
                chargeDir.normalize();
                enemy->setChargeDirection(chargeDir);
                enemy->setCharging(true);
            } else {
                enemy->moveTowards(playerPos, enemy->getMoveSpeed() * 0.5f);
            }
        }
        return;
    }

    // BASIC logic
    enemy->faceTowards(playerPos);

    if (dist > _stopDistance + _distanceTolerance) {
        enemy->moveTowards(playerPos, _moveSpeed);
    } else if (dist < _stopDistance - _distanceTolerance) {
        enemy->moveInDirection(enemyPos - playerPos, _moveSpeed * 0.7f);
    } else {
        enemy->stop();
    }
}

bool AIController::shouldShoot(const std::shared_ptr<Enemy>& enemy,
                               const std::shared_ptr<PlayerShip>& player) {
    if (enemy == nullptr || player == nullptr) return false;

    if (enemy->getType() == Enemy::ROWBOAT) return false;

    Vec2 playerPos = player->getPosition();
    Vec2 enemyPos  = enemy->getPosition();
    float dist     = (playerPos - enemyPos).length();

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