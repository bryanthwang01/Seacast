#include <cugl/audio/CUAudioEngine.h>
#include <cugl/audio/CUAudioQueue.h>
#include "PhysicsController.h"
using namespace cugl;
using namespace std;
using namespace audio;

bool PhysicsController::init(const Size &worldSize, const std::shared_ptr<cugl::AssetManager> &assets)
{
    _world = std::make_shared<physics2::ObstacleWorld>();
    Rect bounds = Rect(Vec2(0, 0), Vec2(worldSize.width, worldSize.height));
    _world->init(bounds, Vec2(0, 0));
    createWorldBounds(bounds);

    _enemiesKilled = 0;
    
    _world->activateCollisionCallbacks(true);
    _world->activateFilterCallbacks(true);
    _world->onBeginContact = [this](b2Contact *contact)
    { this->detectCollision(contact); };
    _world->onEndContact = [this](b2Contact *contact)
    { this->detectExit(contact); };
    _world->shouldCollide = [this](b2Fixture *a, b2Fixture *b)
    { return this->testForCollision(a, b); };
    
    _crashSFX = assets->get<Sound>("crash");
    _explosionSFX = assets->get<Sound>("explosion");
    _cawSFX = assets->get<Sound>("caw");
    _screamSFX = assets->get<Sound>("scream");

    return true;
}

void PhysicsController::createWorldBounds(const Rect &bounds)
{
    float thickness = 1.0f;

    auto bottom = physics2::BoxObstacle::alloc(Vec2(bounds.getMidX(), bounds.getMinY()),
                                               Size(bounds.size.width, thickness));
    bottom->setName("bottom");
    auto top = physics2::BoxObstacle::alloc(Vec2(bounds.getMidX(), bounds.getMaxY()),
                                            Size(bounds.size.width, thickness));
    top->setName("top");
    auto left = physics2::BoxObstacle::alloc(Vec2(bounds.getMinX(), bounds.getMidY()),
                                             Size(thickness, bounds.size.height));
    left->setName("left");
    auto right = physics2::BoxObstacle::alloc(Vec2(bounds.getMaxX(), bounds.getMidY()),
                                              Size(thickness, bounds.size.height));
    right->setName("right");
    walls = {bottom, top, left, right};

    for (auto &wall : walls)
    {
        wall->setBodyType(b2_staticBody);
        wall->setFriction(0);
        _world->addObstacle(wall);
        b2Filter filter;
        filter.categoryBits = PhysicsController::CollisionCategory::WALL;
        filter.maskBits = 0xFFFF;
        filter.groupIndex = 0;
        wall->setFilterData(filter);
    }
}

void PhysicsController::addBorderBlock(const Rect &block, const Vec2 &position)
{
    auto wall = physics2::BoxObstacle::alloc(position, block.size);
    wall->setBodyType(b2_staticBody);
    _world->addObstacle(wall);
    b2Filter filter;
    filter.categoryBits = PhysicsController::CollisionCategory::WALL;
    filter.maskBits = 0xFFFF;
    filter.groupIndex = 0;
    wall->setFilterData(filter);
    walls.push_back(wall);
}

Rect PhysicsController::getWorldSize() const
{
    return _world->getBounds();
}

void PhysicsController::addObstacle(shared_ptr<physics2::PolygonObstacle> obs)
{
    _world->addObstacle(obs);
}

void PhysicsController::removeObstacle(shared_ptr<physics2::PolygonObstacle> obs)
{
    if (_world == nullptr || obs == nullptr)
        return;
    _world->removeObstacle(std::static_pointer_cast<physics2::Obstacle>(obs));
}

bool PhysicsController::testForCollision(b2Fixture *a, b2Fixture *b)
{
    if (a == nullptr || b == nullptr)
        return true;

    physics2::Obstacle *obs1 = reinterpret_cast<physics2::Obstacle *>(
        a->GetBody()->GetUserData().pointer);
    physics2::Obstacle *obs2 = reinterpret_cast<physics2::Obstacle *>(
        b->GetBody()->GetUserData().pointer);

    if (obs1 == nullptr || obs2 == nullptr)
        return true;

    uint16 cat1 = obs1->getFilterData().categoryBits;
    uint16 cat2 = obs2->getFilterData().categoryBits;

    return true;
}

void PhysicsController::projectileCollision(
    Projectile *proj, physics2::Obstacle *other)
{
    if (proj == nullptr || other == nullptr)
    {
        return;
    }

    uint16 cat2 = other->getFilterData().categoryBits;

    switch (cat2)
    {
    case CollisionCategory::PROJECTILE:
    {
        Projectile *projectile = dynamic_cast<Projectile *>(other);
        if (projectile == nullptr)
        {
            return;
        }
        if (proj->getType() == Projectile::SWIMMING_WIZARD || projectile->getType() == Projectile::SWIMMING_WIZARD)
        {
            return;
        }
        proj->beginDying();
        projectile->beginDying();
        AudioEngine::get()->play("explosion", _explosionSFX, false, _sfxVolume, true);

        break;
    }
    case CollisionCategory::FIELD:
    {
        Field *field = dynamic_cast<Field *>(other);
        if (field != nullptr)
        {
            field->addToWithin(proj);
        }
        break;
    }
    case CollisionCategory::ENEMY:
    {
        //TODO: enemies should be able to be hit by cannonballs
        Enemy *enemy = dynamic_cast<Enemy *>(other);
        if (proj->getType() == Projectile::CANNONBALL){
            enemy->beginDying();
            proj->beginDying();
            AudioEngine::get()->play("explosion", _explosionSFX, false, _sfxVolume, true);
            _enemiesKilled++;
        }
//        else if(proj->getType() == Projectile::SWIMMING_WIZARD){
//            proj->beginDying();
//        }
        
        return;
    }
    case CollisionCategory::PLAYER_SHIP:
    {
        PlayerShip *playerShip = dynamic_cast<PlayerShip *>(other);
        if (playerShip != nullptr && proj->getType() != Projectile::SWIMMING_WIZARD)
        {
            playerShip->setPendingHitSource(proj->getPosition());
            playerShip->hit();
        }
        proj->beginDying();
        if (proj->getType() == Projectile::CANNONBALL){
            AudioEngine::get()->play("explosion", _explosionSFX, false, _sfxVolume, true);
        }else if (proj->getType() == Projectile::SWIMMING_WIZARD){
            AudioEngine::get()->play("scream", _screamSFX, false, _sfxVolume, true);
        }

        break;
    }
    case CollisionCategory::OBSTACLE:
    {
        Obstacle *obstacle = dynamic_cast<Obstacle *>(other);
        if (!obstacle->isAlive()) break;
//        if (proj->getType() != Projectile::SWIMMING_WIZARD)
//        {
        proj->beginDying();
        if (proj->getType() == Projectile::CANNONBALL){
            AudioEngine::get()->play("explosion", _explosionSFX, false, _sfxVolume, true);
        }else if (proj->getType() == Projectile::SWIMMING_WIZARD){
            AudioEngine::get()->play("scream", _screamSFX, false, _sfxVolume, true);
        }
        
        if (obstacle != nullptr && obstacle->getType() == Obstacle::ICEBERG){
            obstacle->beginDying();
        }
        //}
        break;
    }
    case CollisionCategory::WALL:
    {
        if (proj->getType() != Projectile::SWIMMING_WIZARD)
        {
            proj->beginDying();
            AudioEngine::get()->play("explosion", _explosionSFX, false, _sfxVolume, true);
        }
        break;
    }
    default:
        proj->beginDying();
        break;
    }
}

void PhysicsController::fieldCollision(
    Field *field, physics2::Obstacle *other)
{
    uint16 cat2 = other->getFilterData().categoryBits;
    switch (cat2)
    {
    case CollisionCategory::ENEMY:
    {
        Enemy *enemy = dynamic_cast<Enemy *>(other);
        if (field != nullptr && enemy != nullptr)
        {
            field->addToWithin(enemy);
            if (enemy->getType() == Enemy::EAGLE && field->getType() == Field::WIND) {
                enemy->beginDying();
            }
        }
        break;
    }
    case CollisionCategory::PLAYER_SHIP:
    {
        if (field->getType() == Field::Type::WIND)
            return;
        PlayerShip *playerShip = dynamic_cast<PlayerShip *>(other);
        if (field != nullptr && playerShip != nullptr)
        {
            field->addToWithin(playerShip);
        }
        break;
    }
    case CollisionCategory::OBSTACLE:
    {
        Obstacle *obstacle = dynamic_cast<Obstacle *>(other);
        if (!obstacle->isAlive()) break;
        if (obstacle != nullptr && obstacle->getType() == Obstacle::ROCK)
        {
//            if (field->getType() == Field::WAVE)
//            {
//                field->setDestroyed(true);
//            }
            return;
        }
        if (field != nullptr && obstacle != nullptr)
        {
            field->addToWithin(obstacle);
        }
        break;
    }
    case CollisionCategory::WALL:
    {
        if (field->getType() == Field::WAVE)
            field->setDestroyed(true);
        break;
    }
    default:
        break;
    }
}

void PhysicsController::enemyCollision(
    Enemy *enemy, physics2::Obstacle *other)
{
    if (enemy == nullptr || other == nullptr)
        return;
    if (!enemy->isAlive())
        return;

    uint16 cat2 = other->getFilterData().categoryBits;

    switch (cat2)
    {
    case CollisionCategory::PLAYER_SHIP:
    {
        PlayerShip *playerShip = dynamic_cast<PlayerShip *>(other);
        if (playerShip != nullptr)
        {
            playerShip->setPendingHitSource(enemy->getPosition());
            playerShip->hit();
        }
        if (enemy->getType() == Enemy::ROWBOAT)
        {
            enemy->beginDying();
            AudioEngine::get()->play("explosion", _explosionSFX, false, _sfxVolume, true);

            //_enemiesKilled++;
        }
        break;
    }
    case CollisionCategory::OBSTACLE:
    {
        // Eagle is not harmed by obstacles (including icebergs)
        if (enemy->getType() == Enemy::EAGLE) break;
        Obstacle *obstacle = dynamic_cast<Obstacle *>(other);
        if (enemy->getLinearVelocity().length() < HIT_VELOCITY && obstacle->getLinearVelocity().length() < HIT_VELOCITY) break;
        if (!obstacle->isAlive()) break;
        
        // Check if BOTH the enemy and the obstacle are inside the visible bounds
        if (!_visibleBounds.contains(enemy->getPosition()) ||
            !_visibleBounds.contains(other->getPosition()))
        {
            break;
        }
        
        
        if (obstacle != nullptr && obstacle->getType() == Obstacle::ICEBERG){
            obstacle->beginDying();
        }

        enemy->beginDying();
        AudioEngine::get()->play("explosion", _explosionSFX, false, _sfxVolume, true);

        _enemiesKilled++;
        break;
    }
    case CollisionCategory::WALL:
    {
        // Eagle ignores walls so it can fly off-screen
        if (enemy->getType() == Enemy::EAGLE) break;

        // Should enemies die when hitting world boundary?
        //enemy->beginDying();
        //_enemiesKilled++;
        break;
    }
    case CollisionCategory::ENEMY:
    {
        Enemy *enemy2 = dynamic_cast<Enemy *>(other);
        if (enemy2 != nullptr)
        {
            // Eagle does not die from colliding with other enemies
            if (enemy->getType() == Enemy::EAGLE || enemy2->getType() == Enemy::EAGLE) break;
            enemy->beginDying();
            enemy2->beginDying();
            AudioEngine::get()->play("explosion", _explosionSFX, false, _sfxVolume, true);

            _enemiesKilled += 2;
        }
        break;
    }
    default:
        break;
    }
    return;
}

void PhysicsController::obstacleCollision(
    Obstacle *obs, physics2::Obstacle *other)
{
    if (!obs->isAlive()) return;
    uint16 cat2 = other->getFilterData().categoryBits;
    switch (cat2)
    {
    case CollisionCategory::PLAYER_SHIP:
    {
        PlayerShip *playerShip = dynamic_cast<PlayerShip *>(other);
        if (playerShip != nullptr)
        {
            Vec2 vel = playerShip->getLinearVelocity();
            if (hypot(vel.x, vel.y) > HIT_VELOCITY)
            {
                playerShip->setPendingHitSource(obs->getPosition());
                playerShip->hit();
                AudioEngine::get()->play("crash", _crashSFX, false, _sfxVolume, true);
            }
        }
        break;
    }
    case CollisionCategory::OBSTACLE:
    {
        Obstacle *obstacle = dynamic_cast<Obstacle *>(other);
        if ((obstacle != nullptr && obstacle->getType() == Obstacle::ICEBERG && obstacle->isAlive())
            && (obs != nullptr && obs->getType() == Obstacle::ICEBERG && obs->isAlive())){
            obstacle->beginDying();
            obs->beginDying();
            AudioEngine::get()->play("crash", _crashSFX, false, _sfxVolume, true);
        }
        break;
    }
    default:
        break;
    }
}

void PhysicsController::wallCollision(cugl::physics2::BoxObstacle *wall, physics2::Obstacle *other)
{
    uint16 cat2 = other->getFilterData().categoryBits;
    switch (cat2)
    {
    case CollisionCategory::PLAYER_SHIP:
    {
        PlayerShip *playerShip = dynamic_cast<PlayerShip *>(other);
        if (playerShip == nullptr || wall == nullptr)
        {
            break;
        }

        Vec2 direction = Vec2();
        float mag = 0;
        string name = wall->getName();
        bool stuck = false;
        float stuckRange = 5;
        Size size = _world->getBounds().size;

        Vec2 pos = playerShip->getPosition();
        if (name == "bottom")
        {
            direction = Vec2(0, 1);
            mag = 500;
            stuck = (pos.x < stuckRange && pos.y < stuckRange) || (pos.x > size.width - stuckRange && pos.y < stuckRange);
        }
        else if (name == "top")
        {
            direction = Vec2(0, -1);
            mag = 500;
            stuck = (pos.x < stuckRange && pos.y > size.height - stuckRange) || (pos.x > size.width - stuckRange && pos.y > size.height - stuckRange);
        }
        else if (name == "left")
        {
            direction = Vec2(1, 0);
            mag = 250;
            stuck = (pos.x < stuckRange && pos.y < stuckRange) || (pos.x > size.width - stuckRange && pos.y < stuckRange);
        }
        else if (name == "right")
        {
            direction = Vec2(-1, 0);
            mag = 250;
        }

        stuck = (pos.x < stuckRange && pos.y < stuckRange) ||
                (pos.x > size.width - stuckRange && pos.y < stuckRange) ||
                (pos.x < stuckRange && pos.y > size.height - stuckRange) ||
                (pos.x > size.width - stuckRange && pos.y > size.height - stuckRange);

        if (stuck)
            playerShip->applyForce(direction, mag / 2);
        playerShip->applyRotationalForce(direction, mag);
        break;
    }
    default:
        break;
    }
}

void PhysicsController::detectCollision(b2Contact *contact)
{
    physics2::Obstacle *obs1 = reinterpret_cast<physics2::Obstacle *>(
        contact->GetFixtureA()->GetBody()->GetUserData().pointer);
    physics2::Obstacle *obs2 = reinterpret_cast<physics2::Obstacle *>(
        contact->GetFixtureB()->GetBody()->GetUserData().pointer);

    if (obs1 == nullptr || obs2 == nullptr)
        return;

    uint16 cat1 = obs1->getFilterData().categoryBits;
    uint16 cat2 = obs2->getFilterData().categoryBits;

    if (cat1 > cat2)
    {
        swap(cat1, cat2);
        swap(obs1, obs2);
    }

    if (cat1 == CollisionCategory::PLAYER_SHIP)
    {
        swap(cat1, cat2);
        swap(obs1, obs2);
    }

    switch (cat1)
    {
    case CollisionCategory::PROJECTILE:
        projectileCollision(dynamic_cast<Projectile *>(obs1), obs2);
        break;
    case CollisionCategory::FIELD:
        fieldCollision(dynamic_cast<Field *>(obs1), obs2);
        break;
    case CollisionCategory::ENEMY:
        enemyCollision(dynamic_cast<Enemy *>(obs1), obs2);
        break;
    case CollisionCategory::OBSTACLE:
        obstacleCollision(dynamic_cast<Obstacle *>(obs1), obs2);
        break;
    case CollisionCategory::WALL:
        wallCollision(dynamic_cast<cugl::physics2::BoxObstacle *>(obs1), obs2);
        break;
    default:
        break;
    }
}

void PhysicsController::detectExit(b2Contact *contact)
{
    physics2::Obstacle *obs1 = reinterpret_cast<physics2::Obstacle *>(
        contact->GetFixtureA()->GetBody()->GetUserData().pointer);
    physics2::Obstacle *obs2 = reinterpret_cast<physics2::Obstacle *>(
        contact->GetFixtureB()->GetBody()->GetUserData().pointer);

    if (obs1 == nullptr || obs2 == nullptr)
        return;

    uint16 cat1 = obs1->getFilterData().categoryBits;
    uint16 cat2 = obs2->getFilterData().categoryBits;

    if (cat1 != CollisionCategory::FIELD)
    {
        if (cat2 != CollisionCategory::FIELD)
        {
            return;
        }
        else
        {
            swap(cat1, cat2);
            swap(obs1, obs2);
        }
    }
    if (cat2 == CollisionCategory::FIELD)
        return;

    Field *field = dynamic_cast<Field *>(obs1);
    if (field != nullptr)
    {
        field->removeFromWithin(obs2);
    }
}

vector<shared_ptr<physics2::PolygonObstacle>> PhysicsController::update(float dt)
{
    _world->update(dt);
    auto output = toAdd;
    toAdd.clear();
    return output;
}

void PhysicsController::dispose()
{
    _world->dispose();
    walls.clear();
    toAdd.clear();
    _crashSFX = nullptr;
    _explosionSFX = nullptr;
    _cawSFX = nullptr;
    _screamSFX = nullptr;
}
