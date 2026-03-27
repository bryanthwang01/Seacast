#include "GameplayController.h"
#include <cmath>

#pragma mark Constructors
GameplayController::GameplayController() {}

void GameplayController::loadAssets(const std::shared_ptr<cugl::AssetManager> &assets)
{
    _oceanTexture = assets->get<cugl::graphics::Texture>("ocean background");
    _shipTexture = assets->get<cugl::graphics::Texture>("ship");
    _windFieldTexture = assets->get<cugl::graphics::Texture>("wind field temp");
    _iceFieldTexture = assets->get<cugl::graphics::Texture>("ice field temp");
    _deckWizardTexture = assets->get<cugl::graphics::Texture>("deck wizard");
    _deckTexture = assets->get<cugl::graphics::Texture>("deck");
    _obstacleTexture = assets->get<cugl::graphics::Texture>("obstacle");
    _projectileTexture = assets->get<cugl::graphics::Texture>("projectile");

    _joystickInside = assets->get<cugl::graphics::Texture>("joystick_inside");
    _joystickOutside = assets->get<cugl::graphics::Texture>("joystick_outside");
}

void GameplayController::loadLevel(const std::shared_ptr<cugl::JsonValue> &level)
{
    //_obstaclePositions.clear();
    // auto obstacles = level->get("obstacles");
    // for (int i = 0; i < obstacles->size(); i++)
    //{
    //    _obstaclePositions.emplace_back(
    //        cugl::Vec2(obstacles->get(i)->getFloat("x"),
    //                   obstacles->get(i)->getFloat("y")));
    //}
    // auto spawnPoints = level->get("spawn_points");
    // for (int i = 0; i < spawnPoints->size(); i++) {
    //    // TODO: add spawn point support
    //}

    _obstaclePositions.clear();
    _enemySpawnPositions.clear();
    _borderPositions.clear();

    auto layer = level->get("layers")->get(0);

    int mapHeight = layer->getInt("height");
    int mapWidth = layer->getInt("width");
    std::vector<int> map = layer->get("data")->asIntArray();

    float physicsWidth = _screenSize.width / PHYSICS_SCALE;
    float physicsHeight = _screenSize.height / PHYSICS_SCALE;
    float scaleX = physicsWidth / (float)mapWidth;
    float scaleY = physicsHeight / (float)mapHeight;

    // Vec2 scaleFactor = 1.0f; // Used to turn grid coords into physics coords
    _worldSize = Size(physicsWidth, physicsHeight);
    // level->get("tilesets")->get("tiles")->get("0")->getString("type");
    //  0: Rock
    //  1: Player_Spawn
    //  2: Enemy_Spawn
    //  3: World_Border
    //  4: Blank

    for (int i = 0; i < mapHeight; i++)
    {
        for (int j = 0; j < mapWidth; j++)
        {
            cugl::Vec2 position = cugl::Vec2(j, mapHeight - i);
            position.scale(scaleX, scaleY);
            switch (map[i * mapWidth + j] - 1)
            {
            case 0: // 0: Rock
                _obstaclePositions.emplace_back(position);
                break;
            case 1: // 1: Player_Spawn
                _playerSpawnPosition = position;
                break;
            case 2: // 2: Enemy_Spawn
                _enemySpawnPositions.emplace_back(position);
                break;
            case 3: // 3: World_Border
                // Ignored for now
                _borderPositions.emplace_back(position);
                break;
            default:
                break;
            }
        }
    }
}

void GameplayController::init(cugl::Size screenSize, const std::shared_ptr<cugl::scene2::SceneNode> &worldNode,
                              const std::shared_ptr<cugl::scene2::SceneNode> &HUDNode)
{
    _screenSize = screenSize;
    _joystickOuterSize = _screenSize.height * 0.3f;
    _joystickInnerSize = _joystickOuterSize / 3.0f;
    setWorldNode(worldNode);
    setHUDNode(HUDNode);
    reset();
}

void GameplayController::reset()
{
    _deckIsOpen = false;

    // Clear all storage
    _obstacles.clear();
    _enemies.clear();
    _projectiles.clear();
    _fields.clear();
    _pendingIcebergs.clear();

    // Clear all controllers
    if (_inputController)
        _inputController->dispose();
    if (_deckController)
        _deckController->dispose();
    if (_physicsController)
        _physicsController->dispose();

    // Clear layered world content so reset can rebuild (pause / restart)
    if (_backgroundLayer)
    {
        _backgroundLayer->removeAllChildren();
    }
    if (_inWaterLayer)
    {
        _inWaterLayer->removeAllChildren();
    }
    if (_aboveWaterLayer)
    {
        _aboveWaterLayer->removeAllChildren();
    }
    if (_topLayer)
    {
        _topLayer->removeAllChildren();
    }

    // Create new controllers

    _physicsController = std::make_shared<PhysicsController>();
    _physicsController->init(_screenSize);

    _aiController = std::make_shared<AIController>();

    _inputController = std::make_shared<InputController>();
    _inputController->init(_screenSize, _joystickOuterSize / 2);

    _deckController = std::make_shared<DeckController>(DeckController(_screenSize));
    _deckController->init(_inputController, 6, _deckWizardTexture, _deckTexture);
    _deckController->setBounds(cugl::Size(_screenSize.width / 3, _screenSize.height / 2.5f));

    // Scene graph: ocean background + ship sprite (physics sync in postUpdate)
    if (_backgroundLayer && _oceanTexture)
    {
        auto oceanNode = scene2::SpriteNode::allocWithSheet(_oceanTexture, 1, 1);
        oceanNode->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
        float sx = _screenSize.width / (float)_oceanTexture->getWidth();
        float sy = _screenSize.height / (float)_oceanTexture->getHeight();
        oceanNode->setScale(sx, sy);
        oceanNode->setPosition(Vec2::ZERO);
        _backgroundLayer->addChild(oceanNode);
    }
}

void GameplayController::startGameplay()
{

    // Initialize player ship
    cugl::Rect bounds = _physicsController->getWorldSize();
    cugl::Vec2 pos = cugl::Vec2(bounds.getMidX(), bounds.getMidY());

    _playerShip = std::make_shared<PlayerShip>();
    _playerShip->init(_screenSize, PHYSICS_SCALE, _shipTexture);

    _physicsController->addObstacle(_playerShip);
    _playerShip->spawn(_playerSpawnPosition, Vec2::ZERO);

    if (_inWaterLayer && _playerShip->getNode())
    {
        _inWaterLayer->addChild(_playerShip->getNode());
    }
    // if (_playerShip->getBody())
    //{
    //     BodyData* data = new BodyData(ObjectType::PLAYER, std::static_pointer_cast<void>(_playerShip));
    //     _playerShip->getBody()->GetUserData().pointer = reinterpret_cast<uintptr_t>(data);
    // }

    // Initialize a single enemy - TEMPORARY
    // std::shared_ptr<Enemy> enemy = std::make_shared<Enemy>();
    // enemy->init(Enemy::BASIC, _screenSize, PHYSICS_SCALE, _shipTexture);
    // enemy->spawn(Vec2(bounds.getMaxX() - 6.0f, bounds.getMaxY() - 4.0f), Vec2::ZERO);
    // enemy->setMoveSpeed(3.0f);
    // enemy->setShootCooldown(1.2f);
    //_enemies.push_back(enemy);
    //_physicsController->addObstacle(enemy);
    // if (_inWaterLayer && enemy->getNode())
    //{
    //    _inWaterLayer->addChild(enemy->getNode());
    //}
    for (int i = 0; i < _enemySpawnPositions.size(); i++)
    {
        std::shared_ptr<Enemy> enemy = std::make_shared<Enemy>();
        enemy->init(Enemy::BASIC, _screenSize, PHYSICS_SCALE, _shipTexture);
        enemy->spawn(_enemySpawnPositions[i], Vec2::ZERO);
        enemy->setMoveSpeed(3.0f);
        enemy->setShootCooldown(1.2f);
        _enemies.push_back(enemy);
        _physicsController->addObstacle(enemy);
        if (_inWaterLayer && enemy->getNode())
        {
            _inWaterLayer->addChild(enemy->getNode());
        }
    }

    // Initialize all obstacles
    for (int i = 0; i < _obstaclePositions.size(); i++)
    {
        std::printf("Obstacle");
        std::shared_ptr<Obstacle> obstacle = std::make_shared<Obstacle>();
        obstacle->init(Obstacle::ROCK, _screenSize, PHYSICS_SCALE, _obstacleTexture);
        obstacle->spawn(_obstaclePositions[i]);
        _obstacles.emplace_back(obstacle);
        _physicsController->addObstacle(obstacle);
        if (_inWaterLayer && obstacle->getNode())
        {
            _inWaterLayer->addChild(obstacle->getNode());
        }
    }
}

void GameplayController::update(float dt)
{
    if (_inputController == nullptr || _deckController == nullptr || _playerShip == nullptr || _physicsController == nullptr || _deckController->getWizardsNum() == 0)
    {
        return;
    }

    // Get player spell info
    std::vector<int> spells = _deckController->getSpellNums();
    float num = static_cast<float>(spells[0]) * 20.0f;
    int numWind = spells[1];
    int numIce = spells[2];
    int numTime = spells[3];

    float timeScale = 1.0f;
    if (numTime > 0)
        timeScale = 1.0f / (1.0f + 0.5f * static_cast<float>(numTime));
    float simDt = dt * timeScale;

    // Should any new enemies be spawned?
    // Update enemy AI actions
    // Movement and attacks
    // Spawning projectiles
    for (auto it = _enemies.begin(); it != _enemies.end();)
    {
        auto &enemy = *it;
        // enemy->update(simDt);
        if (enemy->isDestroyed())
        {
            _physicsController->removeObstacle(enemy);
            if (enemy->getNode())
            {
                enemy->getNode()->removeFromParent();
                it = _enemies.erase(it);
            }
        }
        else
        {
            _aiController->updateEnemy(enemy, _playerShip, simDt);

            if (_aiController->shouldShoot(enemy, _playerShip))
            {
                spawnEnemyProjectile(enemy, _playerShip);
            }
            ++it;
        }
    }

    // Update player ship
    _playerShip->applyForwardForce(num);
    //    if (_playerShip->wasHit()){
    //        _deckController->removeWizard(1);
    //    }

    // Update projectiles
    for (auto it = _projectiles.begin(); it != _projectiles.end();)
    {
        auto &proj = *it;
        // proj->update(simDt);
        if (proj->isDestroyed())
        {
            _physicsController->removeObstacle(proj);
            if (proj->getNode())
            {
                proj->getNode()->removeFromParent();
            }
            it = _projectiles.erase(it);
        }
        else
        {
            ++it;
        }
    }

    // Update fields
    for (auto it = _fields.begin(); it != _fields.end();)
    {
        auto &field = *it;
        // field->update(simDt);
        if (field->isDestroyed())
        {
            _physicsController->removeObstacle(field);
            if (field->getNode())
            {
                field->getNode()->removeFromParent();
            }
            it = _fields.erase(it);
        }
        else
        {
            ++it;
        }
    }

    // Update obstacles
    for (auto it = _obstacles.begin(); it != _obstacles.end();)
    {
        auto &obs = *it;
        // obs->update(simDt);
        if (obs->isDestroyed())
        {
            _physicsController->removeObstacle(obs);
            if (obs->getNode())
            {
                obs->getNode()->removeFromParent();
            }
            it = _obstacles.erase(it);
        }
        else
        {
            ++it;
        }
    }
    
    // Iceberg spell: tap on ocean to place an iceberg obstacle.
    if (numIce > 0 && _inputController->didTap())
    {
        Vec2 tap = _inputController->getTapPos();
        bool ignoreTap = (tap.x <= _screenSize.width * 0.3f &&
                          tap.y >= _screenSize.height * 0.5f);
        if (!ignoreTap)
        {
            tap.y = _screenSize.height - tap.y;
            Vec2 tapWorld = tap / static_cast<float>(PHYSICS_SCALE);

            // Delay placing multiple icebergs based on the number of ice wizards.
            float delayBetween = 0.15f; // seconds
            for (int i = 0; i < numIce; i++)
            {
                PendingIceberg p;
                p.position = tapWorld;
                p.timer = static_cast<float>(i) * delayBetween;
                _pendingIcebergs.push_back(p);
            }
        }
    }

    // Spawn pending icebergs whose timers have elapsed
    for (auto it = _pendingIcebergs.begin(); it != _pendingIcebergs.end();)
    {
        it->timer -= simDt;
        if (it->timer <= 0.0f)
        {
            spawnIceberg(it->position);
            it = _pendingIcebergs.erase(it);
        }
        else
        {
            ++it;
        }
    }

    // Update physics world, get collision reports
    CULog("start");
    vector<std::shared_ptr<cugl::physics2::PolygonObstacle>> toAdd = _physicsController->update(simDt);
    CULog("end");
    if (_playerShip->wasHit())
    {
        _deckController->removeWizard(1);
        _playerShip->setHit(false);
    }

    // Do collision resolutions (add things)
    for (auto it = toAdd.begin(); it != toAdd.end();)
    {
        switch ((*it)->getFilterData().categoryBits)
        {
        case PhysicsController::CollisionCategory::ENEMY:
            break;
        case PhysicsController::CollisionCategory::FIELD:
            break;
        case PhysicsController::CollisionCategory::OBSTACLE:
            break;
        case PhysicsController::CollisionCategory::PROJECTILE:
            break;
        default:
            break;
        }
        it++;
    }

    // Test for game over states

    // Get player input
    _inputController->update();

    // Get button presses

    // Update deck/spell cast as needed (based on player input)
    if (_deckIsOpen)
    {
        // All deck player inputs here
        _deckController->preUpdate(dt);
    }
    else
    {
        // All ocean player inputs here
        // Apply a rotational force based on joystick direction
        Vec2 dir = _inputController->getLeftStick().getNormalization();
        _playerShip->applyRotationalForce(dir, num);

        /* Wind spell: swipe on ocean spawns a moving wind field
         *
         * Important: joystick drags also end with a release, which can look like
         * a swipe. Ignore swipes that start inside the left-joystick region.
         */
        if (numWind > 0 && _inputController->didSwipe())
        {
            Vec2 swipe = _inputController->getSwipeDelta();
            Vec2 tap = _inputController->getTapPos();
            if (tap.x <= _screenSize.width * 0.3f && tap.y >= _screenSize.height * 0.5f)
            {
                CULog("Wind swipe ignored (joystick drag): tap=(%f,%f) swipe=(%f,%f)",
                      tap.x, tap.y, swipe.x, swipe.y);
            }
            else
            {
                CULog("Wind swipe detected: numWind=%d swipe=(%f,%f) swipeLen2=%f",
                      numWind, swipe.x, swipe.y, swipe.lengthSquared());
                if (swipe.lengthSquared() > 1.0f)
                {
                    swipe.normalize();
                    // Convert screen Y-down swipe to physics Y-up direction
                    swipe.y = -swipe.y;

                    auto field = std::make_shared<Field>();
                    int windFrame = numWind - 1;
                    if (windFrame < 0)
                    {
                        windFrame = 0;
                    }
                    if (windFrame > 3)
                    {
                        windFrame = 3;
                    }
                    bool windOk = false;
                    if (_windFieldTexture != nullptr)
                    {
                        windOk = field->init(Field::Type::WIND, _screenSize, PHYSICS_SCALE, _windFieldTexture, 2, 2, windFrame);
                    }
                    else
                    {
                        windOk = field->init(Field::Type::WIND, _screenSize, PHYSICS_SCALE, _shipTexture);
                    }
                    if (windOk)
                    {
                        Vec2 origin = _playerShip->getPosition();
                        float speed = 15.0f + 8.0f * static_cast<float>(numWind - 1);
                        float lifetime = 90.0f;
                        float magnitude = static_cast<float>(numWind);

                        Vec2 pos = origin + swipe * 1.5f;
                        Vec2 vel = swipe * speed;
                        field->spawn(pos, vel, magnitude, lifetime);

                        _physicsController->addObstacle(std::static_pointer_cast<physics2::PolygonObstacle>(field));
                        _fields.push_back(field);

                        if (_topLayer && field->getNode())
                        {
                            _topLayer->addChild(field->getNode());
                        }
                    }
                }
            }
        }

//        // Iceberg spell: tap on ocean to place an iceberg obstacle.
//        if (numIce > 0 && _inputController->didTap())
//        {
//            Vec2 tap = _inputController->getTapPos();
//            bool ignoreTap = (tap.x <= _screenSize.width * 0.3f &&
//                              tap.y >= _screenSize.height * 0.5f);
//            if (!ignoreTap)
//            {
//                tap.y = _screenSize.height - tap.y;
//                Vec2 tapWorld = tap / static_cast<float>(PHYSICS_SCALE);
//
//                // Delay placing multiple icebergs based on the number of ice wizards.
//                float delayBetween = 0.15f; // seconds
//                for (int i = 0; i < numIce; i++)
//                {
//                    PendingIceberg p;
//                    p.position = tapWorld;
//                    p.timer = static_cast<float>(i) * delayBetween;
//                    _pendingIcebergs.push_back(p);
//                }
//            }
//        }
    }
}

// Old update loop for reference
// void GameplayController::update(float dt)
//{
//    if (_inputController == nullptr || _deckController == nullptr || _playerShip == nullptr || _physicsController == nullptr) {
//        return;
//    }
//
//    _inputController->update();
//
//    if (_deckIsOpen && _deckController)
//    {
//        _deckController->preUpdate(dt);
//    }
//
//    /* Update the PlayerShip */
//    // Apply a force directly proportional to number of wizards on speed spell
//    // TODO: change scale
//    std::vector<int> spells = _deckController->getSpellNums();
//    float num = static_cast<float>(spells[0]) * 20.0f;
//    int numWind = spells[1];
//    int numIce = spells[2];
//    int numTime = spells[3];
//
//    // Time spell: globally slow down the physics simulation.
//    float timeScale = 1.0f;
//    if (numTime > 0)
//    {
//        timeScale = 1.0f / (1.0f + 0.5f * static_cast<float>(numTime));
//    }
//    float simDt = dt * timeScale;
//
//    _playerShip->applyForwardForce(num);
//
//    if (!_deckIsOpen)
//    {
//        // Apply a rotational force based on joystick direction
//        Vec2 dir = _inputController->getLeftStick().getNormalization();
//        // CULog("dir : %f %f", dir.x, dir.y);
//        _playerShip->applyRotationalForce(dir, num);
//
//        /* Wind spell: swipe on ocean spawns a moving wind field
//         *
//         * Important: joystick drags also end with a release, which can look like
//         * a swipe. Ignore swipes that start inside the left-joystick region.
//         */
//        if (numWind > 0 && _inputController->didSwipe())
//        {
//            Vec2 swipe = _inputController->getSwipeDelta();
//            Vec2 tap = _inputController->getTapPos();
//            if (tap.x <= _screenSize.width * 0.3f && tap.y >= _screenSize.height * 0.5f)
//            {
//                CULog("Wind swipe ignored (joystick drag): tap=(%f,%f) swipe=(%f,%f)",
//                    tap.x, tap.y, swipe.x, swipe.y);
//            }
//            else
//            {
//                CULog("Wind swipe detected: numWind=%d swipe=(%f,%f) swipeLen2=%f",
//                    numWind, swipe.x, swipe.y, swipe.lengthSquared());
//                if (swipe.lengthSquared() > 1.0f)
//                {
//                    swipe.normalize();
//                    // Convert screen Y-down swipe to physics Y-up direction
//                    swipe.y = -swipe.y;
//
//                    auto field = std::make_shared<Field>();
//                    int windFrame = numWind - 1;
//                    if (windFrame < 0) {
//                        windFrame = 0;
//                    }
//                    if (windFrame > 3) {
//                        windFrame = 3;
//                    }
//                    bool windOk = false;
//                    if (_windFieldTexture != nullptr) {
//                        windOk = field->init(Field::Type::WIND, _screenSize, PHYSICS_SCALE, _windFieldTexture, 2, 2, windFrame);
//                    }
//                    else {
//                        windOk = field->init(Field::Type::WIND, _screenSize, PHYSICS_SCALE, _shipTexture);
//                    }
//                    if (windOk)
//                    {
//                        Vec2 origin = _playerShip->getPosition();
//                        float speed = 15.0f + 8.0f * static_cast<float>(numWind - 1);
//                        float lifetime = 90.0f;
//                        float magnitude = static_cast<float>(numWind);
//
//                        Vec2 pos = origin + swipe * 1.5f;
//                        Vec2 vel = swipe * speed;
//                        field->spawn(pos, vel, magnitude, lifetime);
//
//                        _physicsController->addObstacle(std::static_pointer_cast<physics2::PolygonObstacle>(field));
//                        _fields.push_back(field);
//
//                        if (_topLayer && field->getNode())
//                        {
//                            _topLayer->addChild(field->getNode());
//                        }
//                    }
//                }
//            }
//        }
//
//        // Iceberg spell: tap on ocean to place an iceberg obstacle.
//        if (numIce > 0 && _inputController->didTap())
//        {
//            Vec2 tap = _inputController->getTapPos();
//            bool ignoreTap = (tap.x <= _screenSize.width * 0.3f &&
//                tap.y >= _screenSize.height * 0.5f);
//            if (!ignoreTap)
//            {
//                tap.y = _screenSize.height - tap.y;
//                Vec2 tapWorld = tap / static_cast<float>(PHYSICS_SCALE);
//
//                // Delay placing multiple icebergs based on the number of ice wizards.
//                float delayBetween = 0.15f; // seconds
//                for (int i = 0; i < numIce; i++)
//                {
//                    PendingIceberg p;
//                    p.position = tapWorld;
//                    p.timer = static_cast<float>(i) * delayBetween;
//                    _pendingIcebergs.push_back(p);
//                }
//            }
//        }
//    }
//
//    // Spawn pending icebergs whose timers have elapsed.
//    for (auto it = _pendingIcebergs.begin(); it != _pendingIcebergs.end();)
//    {
//        it->timer -= simDt;
//        if (it->timer <= 0.0f)
//        {
//            auto iceberg = std::make_shared<Field>();
//            bool iceOk = false;
//            if (_iceFieldTexture != nullptr) {
//                // 2x2 sheet: frame 0 = top-left (cyan / ice variant).
//                iceOk = iceberg->init(Field::Type::WAVE, _screenSize, PHYSICS_SCALE, _iceFieldTexture, 2, 2, 0);
//            }
//            else {
//                iceOk = iceberg->init(Field::Type::WAVE, _screenSize, PHYSICS_SCALE, _shipTexture);
//            }
//            if (iceOk)
//            {
//                float tickDt = (dt > 0.0f) ? dt : (1.0f / 60.0f);
//                float lifetime = 15.0f / tickDt;
//                float magnitude = 1.0f;
//                iceberg->spawn(it->position, Vec2::ZERO, magnitude, lifetime);
//
//                _physicsController->addObstacle(std::static_pointer_cast<physics2::PolygonObstacle>(iceberg));
//                _fields.push_back(iceberg);
//
//                if (_inWaterLayer && iceberg->getNode())
//                {
//                    _inWaterLayer->addChild(iceberg->getNode());
//                }
//            }
//            it = _pendingIcebergs.erase(it);
//        }
//        else
//        {
//            ++it;
//        }
//    }
//
//    // Physics world now automatically handles all object updates and collisions,
//    // given forces applied above
//    vector<PhysicsController::CollisionReport> reports = _physicsController->update(simDt);
//
//    // TODO: align below with new code
//
//    /* Update wind fields & remove when expired */
//    for (auto it = _fields.begin(); it != _fields.end();)
//    {
//        auto& field = *it;
//        field->update(simDt);
//        if (field->isDestroyed())
//        {
//            if (_physicsController)
//            {
//                _physicsController->removeObstacle(std::static_pointer_cast<physics2::PolygonObstacle>(field));
//            }
//            if (field->getNode())
//            {
//                field->getNode()->removeFromParent();
//            }
//            it = _fields.erase(it);
//        }
//        else
//        {
//            ++it;
//        }
//    }
//
//    if (_aiController && _playerShip)
//    {
//        for (auto it = _enemies.begin(); it != _enemies.end(); ++it)
//        {
//            if (*it)
//            {
//                // TODO: this should be handled by physics controller for movement, ai controller and/or enemy for
//                // behavior based on player position
//                _aiController->updateEnemy(*it, _playerShip, dt);
//
//                if (_aiController->shouldShoot(*it, _playerShip, dt))
//                {
//                    spawnEnemyProjectile(*it, _playerShip);
//                }
//            }
//        }
//    }
//
//    // TODO: use collision reports here to remove/spawn things appropriately
//    set<BodyData*> toDestroy = _physicsController->getToDestroy();
//    for(auto it = toDestroy.begin(); it != toDestroy.end(); it++)
//    {
//        if ((*it)->type == ObjectType::OBSTACLE)
//        {
//            shared_ptr<Obstacle> o = std::static_pointer_cast<Obstacle>((*it)->obj);
//            _physicsController->getWorld()->removeObstacle(o->getBody());
//            if (o->getBody()->getBody() && o->getBody()->getBody()->GetUserData().pointer != 0)
//            {
//                delete reinterpret_cast<BodyData*>(o->getBody()->getBody()->GetUserData().pointer);
//                o->getBody()->getBody()->GetUserData().pointer = 0;
//            }
//            _obstacles.erase(std::remove(_obstacles.begin(), _obstacles.end(), o), _obstacles.end());
//        }
//        else if ((*it)->type == ObjectType::PROJECTILE)
//        {
//            shared_ptr<Projectile> p = std::static_pointer_cast<Projectile>((*it)->obj);
//            _physicsController->getWorld()->removeObstacle(p->getBody());
//            if (p->getBody()->getBody() && p->getBody()->getBody()->GetUserData().pointer != 0)
//            {
//                delete reinterpret_cast<BodyData*>(p->getBody()->getBody()->GetUserData().pointer);
//                p->getBody()->getBody()->GetUserData().pointer = 0;
//            }
//            _projectiles.erase(std::remove(_projectiles.begin(), _projectiles.end(), p), _projectiles.end());
//        }
//        else if ((*it)->type == ObjectType::PLAYER)
//        {
//            _deckController->removeWizard(1);
//        }
//    }
//
//    for (auto report : reports) {
//        for (auto destroy : report.toBeDestroyed) {
//            // TODO: remove these objects from gameplaycontroller vector and physics world
//        }
//
//        for (auto add : report.toBeAdded) {
//            // TODO: add these objects to gameplaycontroller vector and physics world
//        }
//    }
//}

void GameplayController::drawJoystick(const std::shared_ptr<graphics::SpriteBatch> &batch)
{
    if (_inputController->getLeftStickFinger() == -1)
    {
        return;
    }

    cugl::Vec2 base = _inputController->getTapPos();
    cugl::Vec2 curr = _inputController->getPosition(1);

    base.y = _screenSize.height - base.y;
    curr.y = _screenSize.height - curr.y;

    cugl::Vec2 offset = curr - base;

    if (offset.length() > _joystickInnerSize)
    {
        offset.normalize();
        offset *= _joystickInnerSize;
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
        if (_deckController)
        {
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
            batch->setColor(cugl::Color4::WHITE);
        }

        drawJoystick(batch);
    }
}

void GameplayController::drawInteractiveOverlays(const shared_ptr<graphics::SpriteBatch> &batch)
{
    if (batch == nullptr)
    {
        return;
    }
    if (_deckIsOpen && _deckController)
    {
        _deckController->draw(batch);
    }
    else
    {
        drawJoystick(batch);
    }
}

void GameplayController::setWorldNode(const std::shared_ptr<cugl::scene2::SceneNode> &node)
{
    _world = node;
    _backgroundLayer = cugl::scene2::SceneNode::alloc();
    _world->addChild(_backgroundLayer);
    _inWaterLayer = cugl::scene2::SceneNode::alloc();
    _world->addChild(_inWaterLayer);
    _aboveWaterLayer = cugl::scene2::SceneNode::alloc();
    _world->addChild(_aboveWaterLayer);
    _topLayer = cugl::scene2::SceneNode::alloc();
    _world->addChild(_topLayer);
}

void GameplayController::setHUDNode(const std::shared_ptr<cugl::scene2::SceneNode> &node)
{
    _hud = node;
}

void GameplayController::postUpdate(float dt)
{
    //    if (_playerShip)
    //    {
    //        _playerShip->update(dt);
    //    }

    //    for (auto it = _enemies.begin(); it != _enemies.end(); ++it)
    //    {
    //        if (*it)
    //        {
    //            (*it)->update(dt);
    //        }
    //    }
    //
    //    for (auto it = _projectiles.begin(); it != _projectiles.end(); ++it)
    //    {
    //        if (*it && (*it)->getBody() != nullptr)
    //        {
    //            (*it)->update(dt);
    //        }
    //    }
    //
    //    for (auto it = _obstacles.begin(); it != _obstacles.end(); ++it)
    //    {
    //        if (*it && (*it)->getBody() != nullptr)
    //        {
    //            (*it)->update(dt);
    //        }
    //    }
    //
    //    for (auto it = _fields.begin(); it != _fields.end(); ++it)
    //    {
    //        if (*it && (*it)->getBody() != nullptr)
    //        {
    //            (*it)->update(dt);
    //        }
    //    }
}

cugl::Vec2 GameplayController::getPlayerPos()
{
    if (_playerShip)
    {
        return _playerShip->getPosition();
    }
    return cugl::Vec2::ZERO;
}

// TODO: actual object creation happens in physics controller, here we should just add it to the game logic
void GameplayController::spawnEnemyProjectile(const std::shared_ptr<Enemy> &enemy,
                                              const std::shared_ptr<PlayerShip> &player)
{
    if (enemy == nullptr || player == nullptr)
    {
        return;
    }

    if (_physicsController == nullptr || _projectileTexture == nullptr)
    {
        return;
    }

    cugl::Vec2 enemyPos = enemy->getPosition();
    cugl::Vec2 playerPos = player->getPosition();

    // Use the enemy's current facing direction
    float enemyAngle = enemy->getAngle();
    cugl::Vec2 forward = cugl::Vec2(std::cos(enemyAngle), std::sin(enemyAngle));

    // Spawn the projectile from the front of the enemy ship
    float muzzleOffset = 1.5f;
    cugl::Vec2 spawnPos = enemyPos + forward * muzzleOffset;
    float projectileSpeed = 12.0f;

    // Aim from the muzzle position to the player position for better accuracy
    cugl::Vec2 aimDir = playerPos - spawnPos;
    if (aimDir.lengthSquared() <= 0.0001f)
    {
        return;
    }
    aimDir.normalize();
    float angle = std::atan2(aimDir.y, aimDir.x);

    // TODO: use projectile init and then spawn methods for this
    std::shared_ptr<Projectile> projectile = std::make_shared<Projectile>();
    projectile->init(Projectile::CANNONBALL, _screenSize, PHYSICS_SCALE, _projectileTexture);
    projectile->spawn(spawnPos, aimDir * projectileSpeed, angle);

    _physicsController->addObstacle(projectile);
    _projectiles.push_back(projectile);
    if (_aboveWaterLayer && projectile->getNode())
    {
        _aboveWaterLayer->addChild(projectile->getNode());
    }
    // BodyData* data = new BodyData(ObjectType::PROJECTILE, std::static_pointer_cast<void>(projectile));
    // projectile->getBody()->GetUserData().pointer = reinterpret_cast<uintptr_t>(data);
}

void GameplayController::spawnIceberg(const Vec2 &position)
{
    auto iceberg = std::make_shared<Field>();
    bool iceOk = false;
    if (_iceFieldTexture != nullptr)
    {
        // 2x2 sheet: frame 0 = top-left (cyan / ice variant).
        iceOk = iceberg->init(Field::Type::WAVE, _screenSize, PHYSICS_SCALE, _iceFieldTexture, 2, 2, 0);
    }
    else
    {
        iceOk = iceberg->init(Field::Type::WAVE, _screenSize, PHYSICS_SCALE, _shipTexture);
    }
    if (iceOk)
    {
        float lifetime = 100.0f * _deckController->getSpellNums()[2];
        float magnitude = 1.0f;
        iceberg->spawn(position, Vec2::ZERO, magnitude, lifetime);

        _physicsController->addObstacle(std::static_pointer_cast<physics2::PolygonObstacle>(iceberg));
        _fields.push_back(iceberg);

        if (_inWaterLayer && iceberg->getNode())
        {
            _inWaterLayer->addChild(iceberg->getNode());
        }
    }
}
