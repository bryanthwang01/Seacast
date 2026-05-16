#include "AIController.h"
#include <cstdlib>
#include <cmath>
#include <limits>
#include <algorithm>

using namespace cugl;

AIController::AIController()
:   _stopDistance(10.0f),
    _moveSpeed(2.0f),
    _distanceTolerance(1.0f),
    _shootRange(20.0f),
    _cellSize(5.0f),
    _pathWaypointRadius(1.25f),
    _pathReplanInterval(0.25f),
    _gridMarginCells(8) {
}

void AIController::removeEnemy(const Enemy* enemy) {
    Enemy* key = const_cast<Enemy*>(enemy);
    _eagleStates.erase(key);
    _eagleTimers.erase(key);
    _sharkSmoothedDir.erase(key);
    _sharkWanderPhase.erase(key);
}

AIController::GridCell AIController::worldToCell(const Vec2& p) const
{
    GridCell c;
    c.x = static_cast<int>(std::floor(p.x / _cellSize));
    c.y = static_cast<int>(std::floor(p.y / _cellSize));
    return c;
}

Vec2 AIController::cellToWorldCenter(const GridCell& c) const
{
    return Vec2((c.x + 0.5f) * _cellSize, (c.y + 0.5f) * _cellSize);
}

bool AIController::isInsideBounds(const GridCell& c, const GridCell& minCell, const GridCell& maxCell) const
{
    return c.x >= minCell.x && c.x <= maxCell.x &&
           c.y >= minCell.y && c.y <= maxCell.y;
}

bool AIController::isBlocked(const GridCell& c,
                             const std::unordered_set<GridCell, GridCellHash>& blocked) const
{
    return blocked.find(c) != blocked.end();
}

float AIController::heuristic(const GridCell& a, const GridCell& b) const
{
    float dx = static_cast<float>(a.x - b.x);
    float dy = static_cast<float>(a.y - b.y);
    return std::fabs(dx) + std::fabs(dy);
}

void AIController::buildBlockedCells(
    const std::vector<std::shared_ptr<Obstacle>>& obstacles,
    const std::vector<std::shared_ptr<Enemy>>& enemies,
    const std::shared_ptr<Enemy>& self,
    std::unordered_set<GridCell, GridCellHash>& blocked,
    GridCell& minCell,
    GridCell& maxCell,
    const Vec2& startPos,
    const Vec2& goalPos) const
{
    GridCell start = worldToCell(startPos);
    GridCell goal  = worldToCell(goalPos);

    minCell.x = std::min(start.x, goal.x) - _gridMarginCells;
    minCell.y = std::min(start.y, goal.y) - _gridMarginCells;
    maxCell.x = std::max(start.x, goal.x) + _gridMarginCells;
    maxCell.y = std::max(start.y, goal.y) + _gridMarginCells;

    for (const auto& obs : obstacles) {
        if (obs == nullptr || obs->isDestroyed()) continue;

        GridCell c = worldToCell(obs->getPosition());

        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                blocked.insert(GridCell{c.x + dx, c.y + dy});
            }
        }

        minCell.x = std::min(minCell.x, c.x - 2);
        minCell.y = std::min(minCell.y, c.y - 2);
        maxCell.x = std::max(maxCell.x, c.x + 2);
        maxCell.y = std::max(maxCell.y, c.y + 2);
    }

    for (const auto& other : enemies) {
        if (other == nullptr || other == self || other->isDestroyed()) continue;
        if (other->getType() != Enemy::BASIC) continue;

        GridCell c = worldToCell(other->getPosition());
        blocked.insert(c);
    }

    blocked.erase(start);
    blocked.erase(goal);
}

AIController::GridCell AIController::findNearestFreeCell(
    const GridCell& target,
    const GridCell& minCell,
    const GridCell& maxCell,
    const std::unordered_set<GridCell, GridCellHash>& blocked) const
{
    if (!isBlocked(target, blocked) && isInsideBounds(target, minCell, maxCell)) {
        return target;
    }

    for (int r = 1; r <= 6; ++r) {
        for (int dx = -r; dx <= r; ++dx) {
            for (int dy = -r; dy <= r; ++dy) {
                if (std::abs(dx) != r && std::abs(dy) != r) continue;
                GridCell c{target.x + dx, target.y + dy};
                if (!isInsideBounds(c, minCell, maxCell)) continue;
                if (!isBlocked(c, blocked)) return c;
            }
        }
    }

    return target;
}

std::vector<Vec2> AIController::computePathAStar(
    const Vec2& startPos,
    const Vec2& goalPos,
    const std::vector<std::shared_ptr<Obstacle>>& obstacles,
    const std::vector<std::shared_ptr<Enemy>>& enemies,
    const std::shared_ptr<Enemy>& self) const
{
    std::unordered_set<GridCell, GridCellHash> blocked;
    GridCell minCell, maxCell;
    buildBlockedCells(obstacles, enemies, self, blocked, minCell, maxCell, startPos, goalPos);

    GridCell start = worldToCell(startPos);
    GridCell goal  = worldToCell(goalPos);
    goal = findNearestFreeCell(goal, minCell, maxCell, blocked);

    std::priority_queue<AStarNode> open;
    std::unordered_map<GridCell, float, GridCellHash> gScore;
    std::unordered_map<GridCell, GridCell, GridCellHash> cameFrom;
    std::unordered_set<GridCell, GridCellHash> closed;

    gScore[start] = 0.0f;
    open.push({start, heuristic(start, goal)});

    const GridCell dirs[8] = {
        { 1, 0}, {-1, 0}, {0, 1}, {0,-1},
        { 1, 1}, { 1,-1}, {-1,1}, {-1,-1}
    };

    while (!open.empty()) {
        GridCell current = open.top().cell;
        open.pop();

        if (closed.find(current) != closed.end()) {
            continue;
        }
        closed.insert(current);

        if (current == goal) {
            std::vector<GridCell> rev;
            GridCell walk = goal;
            rev.push_back(walk);

            while (!(walk == start)) {
                auto it = cameFrom.find(walk);
                if (it == cameFrom.end()) break;
                walk = it->second;
                rev.push_back(walk);
            }

            std::reverse(rev.begin(), rev.end());

            std::vector<Vec2> path;
            path.reserve(rev.size());
            for (const auto& c : rev) {
                path.push_back(cellToWorldCenter(c));
            }

            if (!path.empty() && (path.front() - startPos).length() < _cellSize) {
                path.erase(path.begin());
            }
            return path;
        }

        float currentG = gScore[current];

        for (const auto& d : dirs) {
            GridCell next{current.x + d.x, current.y + d.y};

            if (!isInsideBounds(next, minCell, maxCell)) continue;
            if (isBlocked(next, blocked)) continue;

            if (d.x != 0 && d.y != 0) {
                GridCell sideA{current.x + d.x, current.y};
                GridCell sideB{current.x, current.y + d.y};
                if (isBlocked(sideA, blocked) || isBlocked(sideB, blocked)) {
                    continue;
                }
            }

            float stepCost = (d.x != 0 && d.y != 0) ? 1.41421356f : 1.0f;
            float tentativeG = currentG + stepCost;

            auto it = gScore.find(next);
            if (it == gScore.end() || tentativeG < it->second) {
                cameFrom[next] = current;
                gScore[next] = tentativeG;
                float f = tentativeG + heuristic(next, goal);
                open.push({next, f});
            }
        }
    }

    return {};
}

void AIController::applyCloseRangeSeparation(
    const std::shared_ptr<Enemy>& enemy,
    const std::vector<std::shared_ptr<Obstacle>>& obstacles,
    const std::vector<std::shared_ptr<Enemy>>& enemies)
{
    Vec2 enemyPos = enemy->getPosition();

    for (const auto& obs : obstacles) {
        if (obs == nullptr || obs->isDestroyed()) continue;
        Vec2 toEnemy = enemyPos - obs->getPosition();
        float d = toEnemy.length();
        float minDist = 5.0f;
        if (d < minDist && d > 0.001f) {
            b2Body* body = enemy->getBody();
            if (body) {
                Vec2 pushDir = toEnemy / d;
                float overlap = minDist - d;
                float impulseMag = overlap * body->GetMass() * 10.0f;
                body->ApplyLinearImpulse(
                    b2Vec2(pushDir.x * impulseMag, pushDir.y * impulseMag),
                    body->GetWorldCenter(), true);
            }
        }
    }

    for (const auto& other : enemies) {
        if (other == nullptr || other == enemy || other->isDestroyed()) continue;
        if (other->getType() != Enemy::BASIC) continue;

        Vec2 toEnemy = enemyPos - other->getPosition();
        float d = toEnemy.length();
        float minDist = 3.5f;
        if (d < minDist && d > 0.001f) {
            b2Body* body = enemy->getBody();
            if (body) {
                Vec2 pushDir = toEnemy / d;
                float overlap = minDist - d;
                float impulseMag = overlap * body->GetMass() * 8.0f;
                body->ApplyLinearImpulse(
                    b2Vec2(pushDir.x * impulseMag, pushDir.y * impulseMag),
                    body->GetWorldCenter(), true);
            }
        }
    }
}

void AIController::updateShark(
    const std::shared_ptr<Enemy>& enemy,
    const std::shared_ptr<PlayerShip>& player,
    const std::vector<std::shared_ptr<Obstacle>>& obstacles,
    const std::vector<std::shared_ptr<Enemy>>& enemies,
    float dt)
{
    if (enemy == nullptr || player == nullptr) return;

    Enemy* key = enemy.get();

    if (_sharkSmoothedDir.find(key) == _sharkSmoothedDir.end()) {
        _sharkSmoothedDir[key] = Vec2(1.0f, 0.0f);
    }
    if (_sharkWanderPhase.find(key) == _sharkWanderPhase.end()) {
        _sharkWanderPhase[key] = static_cast<float>(std::rand() % 6283) / 1000.0f;
    }

    Vec2 enemyPos = enemy->getPosition();
    Vec2 playerPos = player->getPosition();
    float speed = enemy->getMoveSpeed();

    Vec2 toPlayer = playerPos - enemyPos;
    if (toPlayer.lengthSquared() < 1e-6f) {
        enemy->stop();
        return;
    }

    Vec2 pursue = toPlayer;
    pursue.normalize();

    Vec2 perp(-pursue.y, pursue.x);

    float& phase = _sharkWanderPhase[key];
    phase += dt * kSharkWanderFreq;
    if (phase > 2.0f * static_cast<float>(M_PI)) {
        phase -= 2.0f * static_cast<float>(M_PI);
    }

    Vec2 desired = pursue;
    desired.x += perp.x * kSharkWanderAmp * std::sin(phase);
    desired.y += perp.y * kSharkWanderAmp * std::sin(phase);

    if (desired.lengthSquared() > 1e-6f) {
        desired.normalize();
    } else {
        desired = pursue;
    }

    Vec2& smoothed = _sharkSmoothedDir[key];
    float alpha = std::min(1.0f, dt * kSharkSteerSmooth);
    smoothed.x = smoothed.x + (desired.x - smoothed.x) * alpha;
    smoothed.y = smoothed.y + (desired.y - smoothed.y) * alpha;
    if (smoothed.lengthSquared() > 1e-6f) {
        smoothed.normalize();
    } else {
        smoothed = desired;
    }

    applyCloseRangeSeparation(enemy, obstacles, enemies);

    enemy->faceTowards(enemyPos + smoothed);
    enemy->setPhysicsVelocity(smoothed * speed);
}

void AIController::updateBasicEnemy(
    const std::shared_ptr<Enemy>& enemy,
    const std::shared_ptr<PlayerShip>& player,
    const std::vector<std::shared_ptr<Obstacle>>& obstacles,
    const std::vector<std::shared_ptr<Enemy>>& enemies,
    float dt)
{
    Vec2 playerPos = player->getPosition();
    Vec2 enemyPos  = enemy->getPosition();
    float dist     = (playerPos - enemyPos).length();
    float speed    = enemy->getMoveSpeed();

    float timer = enemy->getPathReplanTimer() - dt;
    enemy->setPathReplanTimer(timer);

    bool needReplan = false;
    if (timer <= 0.0f) needReplan = true;
    if ((enemy->getLastPathGoal() - playerPos).lengthSquared() > (_cellSize * _cellSize)) needReplan = true;
    if (!enemy->hasPathWaypoints()) needReplan = true;

    // Prevent oscillating between retreating and advancing by clearing the path
    // when within the stop/shoot distance, so it stays locked onto the player.
    if (dist <= _stopDistance + _distanceTolerance) {
        needReplan = false;
        enemy->clearPathWaypoints();
    }

    if (needReplan) {
        std::vector<Vec2> path = computePathAStar(enemyPos, playerPos, obstacles, enemies, enemy);
        enemy->setPathWaypoints(path);
        enemy->setLastPathGoal(playerPos);
        enemy->setPathReplanTimer(_pathReplanInterval);
    }

    applyCloseRangeSeparation(enemy, obstacles, enemies);

    if (dist <= _stopDistance - _distanceTolerance) {
        enemy->moveInDirection(enemyPos - playerPos, speed * 0.7f);
        enemy->faceTowards(playerPos);
        return;
    }

    if (dist <= _stopDistance + _distanceTolerance && !enemy->hasPathWaypoints()) {
        enemy->stop();
        enemy->faceTowards(playerPos);
        return;
    }

    if (enemy->hasPathWaypoints()) {
        Vec2 wp = enemy->getCurrentPathWaypoint();

        if ((wp - enemyPos).length() <= _pathWaypointRadius) {
            enemy->advancePathWaypoint();
            if (enemy->hasPathWaypoints()) {
                wp = enemy->getCurrentPathWaypoint();
            }
        }

        if (enemy->hasPathWaypoints()) {
            enemy->faceTowards(wp);
            enemy->moveTowards(wp, speed);
            return;
        }
    }

    enemy->faceTowards(playerPos);
    if (dist > _stopDistance + _distanceTolerance) {
        enemy->moveTowards(playerPos, speed);
    } else {
        enemy->stop();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Eagle state machine
// ─────────────────────────────────────────────────────────────────────────────
bool AIController::updateEagle(
    const std::shared_ptr<Enemy>& enemy,
    const std::shared_ptr<PlayerShip>& player,
    float dt)
{
    if (enemy == nullptr || player == nullptr) return false;

    Enemy* key = enemy.get();

    if (_eagleStates.find(key) == _eagleStates.end()) {
        _eagleStates[key]     = EagleState::CIRCLING;
        _eagleTimers[key]     = 0.0f;
    }

    EagleState& state = _eagleStates[key];
    Vec2 eaglePos  = enemy->getPosition();
    Vec2 playerPos = player->getPosition();
    float dist     = (playerPos - eaglePos).length();

    bool grabbedThisFrame = false;

    switch (state) {
        case EagleState::CIRCLING: {
            _eagleTimers[key] += dt;

            // Calculate angle based on time and an offset derived from the pointer to avoid clumping
            float offset = static_cast<float>(reinterpret_cast<std::uintptr_t>(key) % 100) / 100.0f * 6.28318f;
            float angle = _eagleTimers[key] * kEagleCircleSpeed + offset;

            Vec2 targetPos = playerPos;
            targetPos.x += kEagleCircleRadius * std::cos(angle);
            targetPos.y += kEagleCircleRadius * std::sin(angle);

            Vec2 dir = targetPos - eaglePos;
            if (dir.lengthSquared() > 1e-6f) {
                dir.normalize();
            } else {
                dir = Vec2(1.0f, 0.0f);
            }

            enemy->faceTowards(eaglePos + dir);
            if (enemy->getBody()) {
                // Use dive speed or maybe a separate circle speed?
                // We will just use dive speed for flying towards the circle path
                enemy->getBody()->SetLinearVelocity(
                    b2Vec2(dir.x * kEagleDiveSpeed, dir.y * kEagleDiveSpeed));
            }

            if (_eagleTimers[key] >= kEagleCircleDuration) {
                state = EagleState::DIVING;
            }
            break;
        }

        case EagleState::DIVING: {
            Vec2 dir = playerPos - eaglePos;
            if (dir.lengthSquared() > 1e-6f) dir.normalize();
            enemy->faceTowards(playerPos);
            if (enemy->getBody()) {
                enemy->getBody()->SetLinearVelocity(
                    b2Vec2(dir.x * kEagleDiveSpeed, dir.y * kEagleDiveSpeed));
            }
            if (dist <= kEagleGrabRange) {
                state = EagleState::GRABBING;
            }
            break;
        }

        case EagleState::GRABBING: {
            enemy->stop();
            grabbedThisFrame = true;

            Vec2 fleeDir = eaglePos - playerPos;
            if (fleeDir.lengthSquared() < 1e-6f) fleeDir = Vec2(1.0f, 0.0f);
            fleeDir.normalize();
            enemy->setChargeDirection(fleeDir);
            _eagleTimers[key] = 0.0f;

            state = EagleState::FLEEING;
            break;
        }

        case EagleState::FLEEING: {
            _eagleTimers[key] += dt;

            Vec2 fleeDir = enemy->getChargeDirection();
            if (fleeDir.lengthSquared() < 1e-6f) fleeDir = Vec2(1.0f, 0.0f);

            enemy->faceTowards(eaglePos + fleeDir);
            if (enemy->getBody()) {
                enemy->getBody()->SetLinearVelocity(
                    b2Vec2(fleeDir.x * kEagleFleeSpeed, fleeDir.y * kEagleFleeSpeed));
            }

            // Destroy after flying away for kEagleFleeDuration seconds
            if (_eagleTimers[key] >= kEagleFleeDuration) {
                _eagleStates.erase(key);
                _eagleTimers.erase(key);
                enemy->setDestroyed(true);
            }
            break;
        }
    }

    return grabbedThisFrame;
}

void AIController::updateEnemy(
    const std::shared_ptr<Enemy>& enemy,
    const std::shared_ptr<PlayerShip>& player,
    const std::vector<std::shared_ptr<Obstacle>>& obstacles,
    const std::vector<std::shared_ptr<Enemy>>& enemies,
    float dt)
{
    if (enemy == nullptr || player == nullptr) return;

    if (enemy->getType() == Enemy::EAGLE) return;

    if (enemy->getType() == Enemy::SHARK) {
        updateShark(enemy, player, obstacles, enemies, dt);
        return;
    }

    Vec2 playerPos = player->getPosition();
    Vec2 enemyPos  = enemy->getPosition();
    float dist     = (playerPos - enemyPos).length();
    float speed    = enemy->getMoveSpeed();

    if (enemy->getType() == Enemy::ROWBOAT) {
        const float trackSpeed  = speed * 0.4f;
        const float chargeSpeed = speed * 0.55f; // More subtle effect
        const float chargeRange = 8.0f;
        const float cancelRange = 20.0f; // The distance at which the rowboat gives up the divebomb

        if (enemy->isCharging() && dist > cancelRange) {
            // Stop charging if too far from player
            enemy->setCharging(false);
        }

        if (enemy->isCharging()) {
            Vec2 dir = enemy->getChargeDirection();
            enemy->getBody()->SetLinearVelocity(b2Vec2(dir.x * chargeSpeed,
                                                       dir.y * chargeSpeed));
        } else {
            enemy->faceTowards(playerPos);
            if (dist <= chargeRange) {
                Vec2 dir = playerPos - enemyPos;
                if (dir.lengthSquared() > 1e-6f) dir.normalize();
                enemy->setChargeDirection(dir);
                enemy->setCharging(true);
                enemy->getBody()->SetLinearVelocity(b2Vec2(dir.x * chargeSpeed,
                                                           dir.y * chargeSpeed));
            } else {
                Vec2 dir = playerPos - enemyPos;
                if (dir.lengthSquared() > 1e-6f) dir.normalize();
                enemy->getBody()->SetLinearVelocity(b2Vec2(dir.x * trackSpeed,
                                                           dir.y * trackSpeed));
                enemy->faceTowards(playerPos);
            }
        }
        return;
    }

    updateBasicEnemy(enemy, player, obstacles, enemies, dt);
}

bool AIController::shouldShoot(const std::shared_ptr<Enemy>& enemy,
                               const std::shared_ptr<PlayerShip>& player)
{
    if (enemy == nullptr || player == nullptr) return false;
    if (enemy->getType() == Enemy::ROWBOAT) return false;
    if (enemy->getType() == Enemy::EAGLE)   return false;
    if (enemy->getType() == Enemy::SHARK)   return false;

    float dist = (player->getPosition() - enemy->getPosition()).length();
    if (dist <= _shootRange && enemy->canShoot()) {
        enemy->resetShootTimer();
        return true;
    }
    return false;
}

void AIController::setStopDistance(float dist)     { _stopDistance = dist; }
float AIController::getStopDistance() const        { return _stopDistance; }

void AIController::setMoveSpeed(float speed)       { _moveSpeed = speed; }
float AIController::getMoveSpeed() const           { return _moveSpeed; }

void AIController::setDistanceTolerance(float tol) { _distanceTolerance = tol; }
float AIController::getDistanceTolerance() const   { return _distanceTolerance; }

void AIController::setShootRange(float range)      { _shootRange = range; }
float AIController::getShootRange() const          { return _shootRange; }