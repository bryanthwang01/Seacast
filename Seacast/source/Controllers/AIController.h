#pragma once

#include "../Models/Obstacle.h"
#include "../Models/Enemy.h"
#include "../Models/PlayerShip.h"
#include <vector>
#include <memory>
#include <unordered_set>
#include <unordered_map>
#include <queue>
#include <cugl/cugl.h>

class AIController {
public:
    enum class EagleState {
        CIRCLING,
        DIVING,
        GRABBING,
        FLEEING
    };

    AIController();

    void updateEnemy(const std::shared_ptr<Enemy>& enemy,
                     const std::shared_ptr<PlayerShip>& player,
                     const std::vector<std::shared_ptr<Obstacle>>& obstacles,
                     const std::vector<std::shared_ptr<Enemy>>& enemies,
                     float dt);

    void removeEnemy(const Enemy* enemy);

    // Returns true the exact frame the eagle grabs a wizard.
    bool updateEagle(const std::shared_ptr<Enemy>& enemy,
                     const std::shared_ptr<PlayerShip>& player,
                     float dt);

    bool shouldShoot(const std::shared_ptr<Enemy>& enemy,
                     const std::shared_ptr<PlayerShip>& player);

    void  setStopDistance(float dist);
    float getStopDistance() const;

    void  setMoveSpeed(float speed);
    float getMoveSpeed() const;

    void  setDistanceTolerance(float tol);
    float getDistanceTolerance() const;

    void  setShootRange(float range);
    float getShootRange() const;

private:
    std::unordered_map<Enemy*, EagleState> _eagleStates;
    std::unordered_map<Enemy*, float>      _eagleTimers;
    std::unordered_map<Enemy*, cugl::Vec2> _sharkSmoothedDir;
    std::unordered_map<Enemy*, float>      _sharkWanderPhase;

    struct GridCell {
        int x;
        int y;

        bool operator==(const GridCell& other) const {
            return x == other.x && y == other.y;
        }
    };

    struct GridCellHash {
        std::size_t operator()(const GridCell& c) const {
            return (static_cast<std::size_t>(static_cast<unsigned int>(c.x)) << 32) ^
                   static_cast<std::size_t>(static_cast<unsigned int>(c.y));
        }
    };

    struct AStarNode {
        GridCell cell;
        float f;

        bool operator<(const AStarNode& other) const {
            return f > other.f;
        }
    };

    GridCell worldToCell(const cugl::Vec2& p) const;
    cugl::Vec2 cellToWorldCenter(const GridCell& c) const;

    void buildBlockedCells(const std::vector<std::shared_ptr<Obstacle>>& obstacles,
                           const std::vector<std::shared_ptr<Enemy>>& enemies,
                           const std::shared_ptr<Enemy>& self,
                           std::unordered_set<GridCell, GridCellHash>& blocked,
                           GridCell& minCell,
                           GridCell& maxCell,
                           const cugl::Vec2& startPos,
                           const cugl::Vec2& goalPos) const;

    bool isInsideBounds(const GridCell& c, const GridCell& minCell, const GridCell& maxCell) const;
    bool isBlocked(const GridCell& c,
                   const std::unordered_set<GridCell, GridCellHash>& blocked) const;

    float heuristic(const GridCell& a, const GridCell& b) const;

    GridCell findNearestFreeCell(const GridCell& target,
                                 const GridCell& minCell,
                                 const GridCell& maxCell,
                                 const std::unordered_set<GridCell, GridCellHash>& blocked) const;

    std::vector<cugl::Vec2> computePathAStar(
        const cugl::Vec2& startPos,
        const cugl::Vec2& goalPos,
        const std::vector<std::shared_ptr<Obstacle>>& obstacles,
        const std::vector<std::shared_ptr<Enemy>>& enemies,
        const std::shared_ptr<Enemy>& self) const;

    void updateBasicEnemy(const std::shared_ptr<Enemy>& enemy,
                          const std::shared_ptr<PlayerShip>& player,
                          const std::vector<std::shared_ptr<Obstacle>>& obstacles,
                          const std::vector<std::shared_ptr<Enemy>>& enemies,
                          float dt);

    void applyCloseRangeSeparation(const std::shared_ptr<Enemy>& enemy,
                                   const std::vector<std::shared_ptr<Obstacle>>& obstacles,
                                   const std::vector<std::shared_ptr<Enemy>>& enemies);

    void updateShark(const std::shared_ptr<Enemy>& enemy,
                     const std::shared_ptr<PlayerShip>& player,
                     const std::vector<std::shared_ptr<Obstacle>>& obstacles,
                     const std::vector<std::shared_ptr<Enemy>>& enemies,
                     float dt);

    float _stopDistance         = 10.0f;
    float _distanceTolerance    = 1.0f;
    float _shootRange           = 20.0f;
    float _moveSpeed            = 2.0f;

    float _cellSize             = 5.0f;
    float _pathWaypointRadius   = 1.25f;
    float _pathReplanInterval   = 0.25f;
    int   _gridMarginCells      = 8;

    static constexpr float kEagleGrabRange   = 3.0f;
    static constexpr float kEagleDiveSpeed   = 8.0f;
    static constexpr float kEagleFleeSpeed   = 10.0f;
    static constexpr float kEagleFleeDuration = 5.0f; // seconds before self-destruct
    static constexpr float kEagleCircleRadius = 15.0f;
    static constexpr float kEagleCircleSpeed  = 1.5f; // angular velocity (rad/s)
    static constexpr float kEagleCircleDuration = 4.0f; // seconds to circle

    static constexpr float kSharkWanderAmp   = 2.2f;
    static constexpr float kSharkWanderFreq  = 1.7f;
    static constexpr float kSharkSteerSmooth = 6.0f;
};