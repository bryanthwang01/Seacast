#include "GameplayController.h"
#include <cmath>

#pragma mark Constructors
GameplayController::GameplayController() {}

#define PHYSICS_SCALE 50

void GameplayController::loadAssets(const std::shared_ptr<cugl::AssetManager> &assets)
{
    _oceanTexture = assets->get<cugl::graphics::Texture>("ocean background");
    _shipTexture = assets->get<cugl::graphics::Texture>("ship");
    _deckWizardTexture = assets->get<cugl::graphics::Texture>("deck wizard");
    _deckTexture = assets->get<cugl::graphics::Texture>("deck");
    _obstacleTexture = assets->get<cugl::graphics::Texture>("obstacle");
    _projectileTexture = assets->get<cugl::graphics::Texture>("projectile");

    _joystickInside = assets->get<cugl::graphics::Texture>("joystick_inside");
    _joystickOutside = assets->get<cugl::graphics::Texture>("joystick_outside");
}

void GameplayController::loadLevel(const std::shared_ptr<cugl::JsonValue> &level)
{
    _obstaclePositions.clear();
    auto obstacles = level->get("obstacles");
    for (int i = 0; i < obstacles->size(); i++)
    {
        _obstaclePositions.emplace_back(
            cugl::Vec2(obstacles->get(i)->getFloat("x"),
                       obstacles->get(i)->getFloat("y")));
    }
}

void GameplayController::init(cugl::Size screenSize)
{
    _screenSize = screenSize;
    _joystickOuterSize = _screenSize.height * 0.3f;
    _joystickInnerSize = _joystickOuterSize / 3.0f;

    reset();
}

void GameplayController::update(float dt)
{
    if (_inputController == nullptr || _deckController == nullptr || _playerShip == nullptr || _physicsController == nullptr) {
        return;
    }

    _inputController->update();

    if (_deckIsOpen && _deckController)
    {
        _deckController->preUpdate(dt);
    }

    float num = _deckController->getSpellNums()[0] * 20.0f;
    _playerShip->applyForwardForce(num);

    if (!_deckIsOpen)
    {
        cugl::Vec2 dir = _inputController->getLeftStick().getNormalization();
        _playerShip->applyRotationalForce(dir, num);
    }

    if (_aiController && _playerShip)
    {
        for (auto it = _enemies.begin(); it != _enemies.end(); ++it)
        {
            if (*it)
            {
                _aiController->updateEnemy(*it, _playerShip, dt);

                if (_aiController->shouldShoot(*it, _playerShip, dt))
                {
                    spawnEnemyProjectile(*it, _playerShip);
                }
            }
        }
    }

    _physicsController->update(dt);
    set<BodyData*> toDestroy = _physicsController->getToDestroy();
    for(auto it = toDestroy.begin(); it != toDestroy.end(); it++)
    {
        if ((*it)->type == ObjectType::OBSTACLE)
        {
            shared_ptr<Obstacle> o = std::static_pointer_cast<Obstacle>((*it)->obj);
            _physicsController->getWorld()->removeObstacle(o->getBody());
            if (o->getBody()->getBody() && o->getBody()->getBody()->GetUserData().pointer != 0)
            {
                delete reinterpret_cast<BodyData*>(o->getBody()->getBody()->GetUserData().pointer);
                o->getBody()->getBody()->GetUserData().pointer = 0;
            }
            _obstacles.erase(std::remove(_obstacles.begin(), _obstacles.end(), o), _obstacles.end());
        }
        else if ((*it)->type == ObjectType::PROJECTILE)
        {
            shared_ptr<Projectile> p = std::static_pointer_cast<Projectile>((*it)->obj);
            _physicsController->getWorld()->removeObstacle(p->getBody());
            if (p->getBody()->getBody() && p->getBody()->getBody()->GetUserData().pointer != 0)
            {
                delete reinterpret_cast<BodyData*>(p->getBody()->getBody()->GetUserData().pointer);
                p->getBody()->getBody()->GetUserData().pointer = 0;
            }
            _projectiles.erase(std::remove(_projectiles.begin(), _projectiles.end(), p), _projectiles.end());
        }
        else if ((*it)->type == ObjectType::PLAYER)
        {
            _deckController->removeWizard(1);
        }
    }
    
}

void GameplayController::drawJoystick(const std::shared_ptr<graphics::SpriteBatch> &batch)
{
    if (_inputController->getLeftStickFinger() == -1 &&
        _inputController->getRightStickFinger() == -1)
    {
        return;
    }

    cugl::Vec2 base = _inputController->getTapPos();
    cugl::Vec2 curr = _inputController->getPosition(1);

    base.y = _screenSize.height - base.y;
    curr.y = _screenSize.height - curr.y;

    cugl::Vec2 offset = curr - base;

    float maxRadius = _joystickInnerSize;
    if (offset.length() > maxRadius)
    {
        offset.normalize();
        offset *= maxRadius;
    }

    cugl::Vec2 knob = base + offset;

    batch->setColor(cugl::Color4::WHITE);

    if (_joystickOutside)
    {
        batch->draw(_joystickOutside,
                    cugl::Rect(base.x - _joystickOuterSize / 2.0f,
                               base.y - _joystickOuterSize / 2.0f,
                               _joystickOuterSize,
                               _joystickOuterSize));
    }

    if (_joystickInside)
    {
        batch->draw(_joystickInside,
                    cugl::Rect(knob.x - _joystickInnerSize / 2.0f,
                               knob.y - _joystickInnerSize / 2.0f,
                               _joystickInnerSize,
                               _joystickInnerSize));
    }
}

void GameplayController::draw(const std::shared_ptr<cugl::graphics::SpriteBatch> &batch)
{
    if (_deckIsOpen)
    {
        if (_deckController) {
            _deckController->draw(batch);
        }
    }
    else
    {
        batch->setColor(cugl::Color4::WHITE);
        batch->draw(_oceanTexture, cugl::Rect(0, 0, _screenSize.width, _screenSize.height));

        if (_playerShip)
        {
            _playerShip->draw(batch, _screenSize);
        }

        for (auto it = _enemies.begin(); it != _enemies.end(); ++it)
        {
            if (*it)
            {
                (*it)->draw(batch, _screenSize);
            }
        }

        for (auto it = _obstacles.begin(); it != _obstacles.end(); ++it)
        {
            if (*it) {
                (*it)->draw(batch, _screenSize);
            }
        }

        for (auto it = _projectiles.begin(); it != _projectiles.end(); ++it)
        {
            if (*it)
            {
                (*it)->draw(batch, _screenSize);
            }
        }

        drawJoystick(batch);
    }
}

void GameplayController::postUpdate(float dt)
{
    if (_playerShip)
    {
        _playerShip->update(dt);
    }

    for (auto it = _enemies.begin(); it != _enemies.end(); ++it)
    {
        if (*it)
        {
            (*it)->update(dt);
        }
    }

    for (auto it = _projectiles.begin(); it != _projectiles.end(); ++it)
    {
        if (*it && (*it)->getBody() != nullptr)
        {
            (*it)->update(dt);
        }
    }
}

cugl::Vec2 GameplayController::getPlayerPos()
{
    if (_playerShip)
    {
        return _playerShip->getPosition();
    }
    return cugl::Vec2::ZERO;
}

void GameplayController::spawnEnemyProjectile(const std::shared_ptr<Enemy>& enemy,
                                              const std::shared_ptr<PlayerShip>& player)
{
    if (enemy == nullptr || player == nullptr)
    {
        return;
    }

    if (_physicsController == nullptr || _projectileTexture == nullptr)
    {
        return;
    }

    std::shared_ptr<Projectile> projectile = std::make_shared<Projectile>();

    cugl::Vec2 enemyPos = enemy->getPosition();
    cugl::Vec2 playerPos = player->getPosition();

    // Use the enemy's current facing direction
    float enemyAngle = enemy->getAngle();
    cugl::Vec2 forward = cugl::Vec2(std::cos(enemyAngle), std::sin(enemyAngle));

    // Spawn the projectile from the front of the enemy ship
    float muzzleOffset = 1.5f;
    cugl::Vec2 spawnPos = enemyPos + forward * muzzleOffset;

    // Aim from the muzzle position to the player position for better accuracy
    cugl::Vec2 aimDir = playerPos - spawnPos;
    if (aimDir.lengthSquared() <= 0.0001f)
    {
        return;
    }
    aimDir.normalize();

    bool ok = projectile->init(_screenSize, spawnPos, PHYSICS_SCALE, _projectileTexture);
    if (!ok || projectile->getBody() == nullptr)
    {
        return;
    }

    float projectileSpeed = 12.0f;
    projectile->setVelocity(aimDir * projectileSpeed);

    float angle = std::atan2(aimDir.y, aimDir.x);
    projectile->setAngle(angle);

    _physicsController->addObstacle(projectile->getBody());
    _projectiles.push_back(projectile);
    if(projectile->getBody()->getBody())
    {
        BodyData* data = new BodyData(ObjectType::PROJECTILE, std::static_pointer_cast<void>(projectile));
        projectile->getBody()->getBody()->GetUserData().pointer = reinterpret_cast<uintptr_t>(data);
    }
}

void GameplayController::reset()
{
    _deckIsOpen = false;

    _obstacles.clear();
    for (int i = 0; i < _obstaclePositions.size(); i++)
    {
        _obstacles.emplace_back(std::make_shared<Obstacle>());
        _obstacles[i]->init(_screenSize, _obstaclePositions[i], PHYSICS_SCALE, _obstacleTexture);
    }

    _enemies.clear();
    _projectiles.clear();
    _fields.clear();

    if (_inputController)
    {
        _inputController->dispose();
    }

    if (_deckController)
    {
        _deckController->dispose();
    }

    _physicsController = std::make_shared<PhysicsController>();
    _physicsController->init(_screenSize);

    _aiController = std::make_shared<AIController>();

    cugl::Rect bounds = _physicsController->getWorldSize();
    cugl::Vec2 pos = cugl::Vec2(bounds.getMidX(), bounds.getMidY());

    _playerShip = std::make_shared<PlayerShip>();
    _playerShip->init(_screenSize, pos, PHYSICS_SCALE, _shipTexture);

    _physicsController->addObstacle(_playerShip->getBody());
    if (_playerShip->getBody()->getBody())
    {
        BodyData* data = new BodyData(ObjectType::PLAYER, std::static_pointer_cast<void>(_playerShip));
        _playerShip->getBody()->getBody()->GetUserData().pointer = reinterpret_cast<uintptr_t>(data);
    }

    for (auto it = _obstacles.begin(); it != _obstacles.end(); ++it)
    {
        _physicsController->addObstacle((*it)->getBody());
        if ((*it)->getBody()->getBody())
        {
            BodyData* data = new BodyData(ObjectType::OBSTACLE, std::static_pointer_cast<void>(*it));
            (*it)->getBody()->getBody()->GetUserData().pointer = reinterpret_cast<uintptr_t>(data);
        }
    }

    {
        float w = _screenSize.height * 0.15f / (2 * PHYSICS_SCALE);
        float h = w / 2.0f;
        cugl::Rect r = cugl::Rect(0, 0, w, h);

        auto body = cugl::physics2::PolygonObstacle::alloc(r);
        body->setAngle(M_PI_2);
        body->setBodyType(b2_dynamicBody);
        body->setDensity(10.0f);
        body->setLinearDamping(1.0f);
        body->setAngularDamping(2.0f);
        body->setRestitution(0.0f);
        body->setFriction(0.1f);
        body->setName("enemy ship");

        cugl::Vec2 enemyPos = cugl::Vec2(bounds.getMaxX() - 6.0f, bounds.getMaxY() - 4.0f);
        body->setPosition(enemyPos);

        cugl::Poly2 visualPoly(r);
        visualPoly *= PHYSICS_SCALE;

        auto node = cugl::scene2::PolygonNode::allocWithPoly(visualPoly);
        node->setColor(cugl::Color4::WHITE);

        std::shared_ptr<Enemy> enemy = std::make_shared<Enemy>();
        enemy->init(node, body, _shipTexture);
        enemy->setMoveSpeed(3.0f);
        enemy->setShootCooldown(1.2f);

        _physicsController->addObstacle(enemy->getBody());
        _enemies.push_back(enemy);
        if(enemy->getBody()->getBody())
        {
            BodyData* data = new BodyData(ObjectType::ENEMY, std::static_pointer_cast<void>(enemy));
            enemy->getBody()->getBody()->GetUserData().pointer = reinterpret_cast<uintptr_t>(data);
        }
    }

    _inputController = std::make_shared<InputController>();
    _inputController->init(_screenSize, _joystickOuterSize / 2);

    _deckController = std::make_shared<DeckController>(DeckController(_screenSize));
    _deckController->init(_inputController, 6, _deckWizardTexture, _deckTexture);
    _deckController->setBounds(cugl::Size(_screenSize.width / 3, _screenSize.height / 2.5f));
}
