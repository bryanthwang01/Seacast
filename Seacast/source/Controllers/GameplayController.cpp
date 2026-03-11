#include "GameplayController.h"
#pragma mark Constructors
GameplayController::GameplayController() {};

// Convert between pixels and Box2D units
#define PHYSICS_SCALE 50

void GameplayController::loadAssets(const std::shared_ptr<cugl::AssetManager>& assets) {
    _shipTexture = assets->get<cugl::graphics::Texture>(" ");
    _oceanTexture = assets->get<cugl::graphics::Texture>(" ");
}

void GameplayController::init(Size screenSize)
{
    _deckIsOpen = false;
    _screenSize = screenSize;

    // TODO: These should read from files
    //    _enemys.emplace_back(std::make_shared<Enemy>(Enemy()));
    //    _obstacles.emplace_back(std::make_shared<Obstacle>());

    // Create the models and controllers
    _playerShip = std::make_shared<PlayerShip>();

    _inputController = InputController();
    _inputController.init();
    _audioController = std::make_shared<AudioController>();
    //_audioController->init();
    _aiController = std::make_shared<AIController>();
    //_aiController->init();
    _physicsController = std::make_shared<PhysicsController>();
    _physicsController->init(screenSize);
    _deckController = std::make_shared<DeckController>(DeckController(_screenSize));
    _deckController->init(&_inputController, 6);                                          // TODO: Change to numWizardsStart
    _deckController->setBounds(Size(_screenSize.width / 3, _screenSize.height / 2.5)); // TODO: Change to json
    createPlayerShip();
}

void GameplayController::createPlayerShip()
{
    _playerShip = std::make_shared<PlayerShip>();

    // Define a simple rectangle for the ship for now
    float w = 5.0f;
    float h = 10.0f;
    std::vector<Vec2> vertices = {
        Vec2(-w / 2.0f, -h / 2.0f),
        Vec2(w / 2.0f, -h / 2.0f),
        Vec2(w / 2.0f,  h / 2.0f),
        Vec2(-w / 2.0f,  h / 2.0f)
    };

    // Initialize physics body
    auto body = cugl::physics2::PolygonObstacle::alloc(vertices);
    body->setBodyType(b2_dynamicBody);
    Rect bounds = _physicsController->getWorldSize();
    body->setPosition(Vec2(bounds.getMidX(), bounds.getMidY()));
    body->setAngle(M_PI_2);

    // Initialize node
    Poly2 visualPoly(vertices);
    visualPoly *= PHYSICS_SCALE; // Scale up for the screen
    auto node = cugl::scene2::PolygonNode::allocWithPoly(visualPoly);
    node->setColor(Color4::BLACK);

    _playerShip->init(node, body);

    _physicsController->addObstacle(_playerShip->getBody());
}

void GameplayController::update(float dt)
{
    // Update the input FIRST so didPress/didRelease/isDown reflect this frame
    _inputController.update();

    // When deck is open, update deck logic (wizard dragging, etc.) using fresh input
    if (_deckIsOpen && _deckController)
    {
        _deckController->preUpdate(dt);
    }

    // TODO: implement win/lose state detection

    /* Time spell: global slow motion based on number of time wizards */
    int numTime = _deckController->getSpellNums()[3];
    float timeScale = 1.0f;
    if (numTime > 0)
    {
        // More time wizards → slower world (cap to avoid freezing)
        timeScale = 1.0f / (1.0f + 0.5f * numTime);
    }
    float slowDt = dt * timeScale;

    /* Update the PlayerShip */
    // Apply a force directly proportional to number of wizards on speed spell
    int num = _deckController->getSpellNums()[0];
    _playerShip->applyForwardForce(num);
    // Apply a rotational force based on joystick direction
    cugl::Vec2 dir = _inputController.getLeftStick().getNormalization();
    _playerShip->applyRotationalForce(dir);

    /* Tornado spell*/
    if (_inputController.didSwipe())
    {
        cugl::Vec2 swipe = _inputController.getSwipeDelta();
        if (swipe.lengthSquared() > 0)
        {
            swipe.normalize();
            int numTornado = _deckController->getSpellNums()[1];
            if (numTornado > 0)
            {
                cugl::Vec2 spawnPos = _playerShip->getPosition() + swipe * 30.0f;
                float speed = 60.0f + 20.0f * (numTornado - 1);
                float radius = 30.0f;
                float mass = 1.0f;
                std::shared_ptr<Field> field = std::make_shared<Field>(spawnPos, swipe * speed, radius, mass);
                if (field->init())
                {
                    _fields.emplace_back(field);
                }
            }
        }
    }

    /* Update fields */
    for (auto &field : _fields)
    {
        field->update(slowDt);
    }

    /* Tornado and Iceberg interaction: push icebergs*/
    for (auto &field : _fields)
    {
        auto fieldNode = field->getNode();
        if (!fieldNode)
            continue;
        cugl::Vec2 fpos = fieldNode->getPosition();
        float fradius = 30.0f;
        for (auto &iceberg : _obstacles)
        {
            auto inode = iceberg->getNode();
            if (!inode)
                continue;
            cugl::Vec2 ipos = inode->getPosition();
            cugl::Vec2 diff = ipos - fpos;
            float dist2 = diff.lengthSquared();
            float range = fradius + 40.0f;
            if (dist2 <= range * range && dist2 > 0)
            {
                diff.normalize();
                float pushSpeed = 80.0f;
                iceberg->setVelocity(diff * pushSpeed);
            }
        }
    }

    /* Iceberg spell */
    // TEMP: use a tap to place iceberg at tap pos; delay based on # of ice wizards
    if (_inputController.didTap())
    {
        int numIce = _deckController->getSpellNums()[2];
        if (numIce > 0)
        {
            PendingIceberg pending;
            pending.position = _inputController.getTapPos();
            pending.timer = 1.0f;
            _pendingIcebergs.push_back(pending);
        }
    }

    // Update pending icebergs and spawn
    for (auto it = _pendingIcebergs.begin(); it != _pendingIcebergs.end();)
    {
        it->timer -= slowDt;
        if (it->timer <= 0.0f)
        {
            cugl::Vec2 pos = it->position;
            cugl::Vec2 vel = cugl::Vec2::ZERO;
            float radius = 40.0f;
            float mass = 5.0f;
            std::shared_ptr<Obstacle> iceberg = std::make_shared<Obstacle>(pos, vel, radius, mass);
            if (iceberg->init())
            {
                _obstacles.emplace_back(iceberg);
            }
            it = _pendingIcebergs.erase(it);
        }
        else
        {
            ++it;
        }
    }

    /* Update the projectiles */
    // TODO: update lifetime

    /* Update the enemies */
    // TODO: use aiController to determine its actions
    // TODO: implement projectile spawning

    /* Iceberg and Enemy interaction: moving icebergs destroy enemies on contact */
    for (auto eit = _enemies.begin(); eit != _enemies.end();)
    {
        bool destroyed = false;
        cugl::Vec2 epos = (*eit)->getPosition();
        for (auto &iceberg : _obstacles)
        {
            auto inode = iceberg->getNode();
            if (!inode)
                continue;
            cugl::Vec2 ipos = inode->getPosition();
            cugl::Vec2 diff = epos - ipos;
            float dist2 = diff.lengthSquared();
            float collideRange = 40.0f + 20.0f;
            if (dist2 <= collideRange * collideRange)
            {
                eit = _enemies.erase(eit);
                destroyed = true;
                break;
            }
        }
        if (!destroyed)
        {
            ++eit;
        }
    }

    // TODO: implement new enemy spawning

    // Physics world now automatically handles all object updates and collisions,
    // given forces applied above
    _physicsController->update(slowDt);
}

void GameplayController::draw(const shared_ptr<graphics::SpriteBatch> &batch)
{

    if (_deckIsOpen)
    {
        _deckController->draw(batch);
    }
    else
    {
        // Background
        batch->setColor(Color4(1, 174, 223, 255));
        batch->fill(Rect(0, 0, _screenSize.width, _screenSize.height));

        // Draw player ship as a simple rectangle for now
        if (_playerShip)
        {
            Vec2 shipPos = _playerShip->getPosition() * PHYSICS_SCALE;
            float shipW = 20.0f;
            float shipH = 40.0f;
            batch->setColor(Color4::WHITE);
            batch->fill(Rect(shipPos.x - shipW / 2.0f,
                             shipPos.y - shipH / 2.0f,
                             shipW,
                             shipH));
        }

        // TODO: Draw enemies
        // TODO: Draw obstacles
        // TODO: Draw projectiles
        // TODO: Draw fields
    }
}

void GameplayController::postUpdate(float dt) {
    _playerShip->update(dt);

    // Have camera follow ship
    //auto camera = _camera;
    //Vec2 shipPos = _playerShip->getPosition() * PHYSICS_SCALE;
    //camera->setPosition(shipPos);
    //camera->update();
}
       