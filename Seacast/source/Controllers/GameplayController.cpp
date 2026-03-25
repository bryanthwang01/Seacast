#include "GameplayController.h"

#pragma mark Constructors
GameplayController::GameplayController() {};

// Convert between pixels and Box2D units
#define PHYSICS_SCALE 50

void GameplayController::loadAssets(const std::shared_ptr<cugl::AssetManager> &assets)
{
    _oceanTexture = assets->get<cugl::graphics::Texture>("ocean background");
    _shipTexture = assets->get<cugl::graphics::Texture>("ship");
    _windFieldTexture = assets->get<cugl::graphics::Texture>("wind field temp");
    _iceFieldTexture = assets->get<cugl::graphics::Texture>("ice field temp");
    _deckWizardTexture = assets->get<cugl::graphics::Texture>("deck wizard");
    _deckTexture = assets->get<cugl::graphics::Texture>("deck");

    

    _joystickInside = assets->get<cugl::graphics::Texture>("joystick_inside");
    _joystickOutside = assets->get<cugl::graphics::Texture>("joystick_outside");
}

void GameplayController::init(Size screenSize)
{
    _screenSize = screenSize;
    
    reset();
}

void GameplayController::update(float dt)
{
    // Update the input FIRST so didPress/didRelease/isDown reflect this frame
    _inputController->update();

    // When deck is open, update deck logic (wizard dragging, etc.) using fresh input
    if (_deckIsOpen && _deckController)
    {
        _deckController->preUpdate(dt);
    }

    /* Update the PlayerShip */
    // Apply a force directly proportional to number of wizards on speed spell
    // TODO: change scale
    std::vector<int> spells = _deckController->getSpellNums();
    float num = static_cast<float>(spells[0]) * 20.0f;
    int numWind = spells[1];
    int numIce = spells[2];
    int numTime = spells[3];

    // Time spell: globally slow down the physics simulation.
    float timeScale = 1.0f;
    if (numTime > 0)
    {
        timeScale = 1.0f / (1.0f + 0.5f * static_cast<float>(numTime));
    }
    float simDt = dt * timeScale;

    _playerShip->applyForwardForce(num);

    if (!_deckIsOpen)
    {
        // Apply a rotational force based on joystick direction
        Vec2 dir = _inputController->getLeftStick().getNormalization();
        // CULog("dir : %f %f", dir.x, dir.y);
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
                    if (windFrame < 0) {
                        windFrame = 0;
                    }
                    if (windFrame > 3) {
                        windFrame = 3;
                    }
                    bool windOk = false;
                    if (_windFieldTexture != nullptr) {
                        windOk = field->init(Field::Type::WIND, _screenSize, PHYSICS_SCALE, _windFieldTexture, 2, 2, windFrame);
                    } else {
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
    }

    // Spawn pending icebergs whose timers have elapsed.
    for (auto it = _pendingIcebergs.begin(); it != _pendingIcebergs.end();)
    {
        it->timer -= simDt;
        if (it->timer <= 0.0f)
        {
            auto iceberg = std::make_shared<Field>();
            bool iceOk = false;
            if (_iceFieldTexture != nullptr) {
                // 2x2 sheet: frame 0 = top-left (cyan / ice variant).
                iceOk = iceberg->init(Field::Type::WAVE, _screenSize, PHYSICS_SCALE, _iceFieldTexture, 2, 2, 0);
            } else {
                iceOk = iceberg->init(Field::Type::WAVE, _screenSize, PHYSICS_SCALE, _shipTexture);
            }
            if (iceOk)
            {
                float tickDt = (dt > 0.0f) ? dt : (1.0f / 60.0f);
                float lifetime = 15.0f / tickDt; 
                float magnitude = 1.0f; 
                iceberg->spawn(it->position, Vec2::ZERO, magnitude, lifetime);

                _physicsController->addObstacle(std::static_pointer_cast<physics2::PolygonObstacle>(iceberg));
                _fields.push_back(iceberg);

                if (_inWaterLayer && iceberg->getNode())
                {
                    _inWaterLayer->addChild(iceberg->getNode());
                }
            }
            it = _pendingIcebergs.erase(it);
        }
        else
        {
            ++it;
        }
    }

    // Physics world now automatically handles all object updates and collisions,
    // given forces applied above
    _physicsController->update(simDt);

    /* Update wind fields & remove when expired */
    for (auto it = _fields.begin(); it != _fields.end();)
    {
        auto& field = *it;
        field->update(simDt);
        if (field->isDestroyed())
        {
            if (_physicsController)
            {
                _physicsController->removeObstacle(std::static_pointer_cast<physics2::PolygonObstacle>(field));
            }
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
}

void GameplayController::drawJoystick(const std::shared_ptr<graphics::SpriteBatch> &batch)
{
    if (!_inputController->isDown(1))
    {
        return;
    }

    Vec2 base = _inputController->getTapPos();
    Vec2 curr = _inputController->getPosition(1);

    base.y = _screenSize.height - base.y;
    curr.y = _screenSize.height - curr.y;
    if (base.x > _screenSize.width * 0.3f || base.y > _screenSize.height * 0.5f)
    {
        return;
    }

    float outerSize = _screenSize.height * 0.3;
    float innerSize = outerSize / 2;

    Vec2 offset = curr - base;

    float maxRadius = innerSize;
    if (offset.length() > maxRadius)
    {
        offset.normalize();
        offset *= maxRadius;
    }

    Vec2 knob = base + offset;

    batch->setColor(Color4::WHITE);

    if (_joystickOutside)
    {
        batch->draw(_joystickOutside,
                    Rect(base.x - outerSize / 2.0f,
                         base.y - outerSize / 2.0f,
                         outerSize,
                         outerSize));
    }

    if (_joystickInside)
    {
        batch->draw(_joystickInside,
                    Rect(knob.x - innerSize / 2.0f,
                         knob.y - innerSize / 2.0f,
                         innerSize,
                         innerSize));
    }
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
        batch->setColor(Color4::WHITE);
        batch->draw(_oceanTexture, Rect(0, 0, _screenSize.width, _screenSize.height));

        // Draw player ship as a simple rectangle for now
        if (_playerShip)
        {
            _playerShip->draw(batch, _screenSize);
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

void GameplayController::setWorldNode(const std::shared_ptr<cugl::scene2::SceneNode>& node) {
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

void GameplayController::setHUDNode(const std::shared_ptr<cugl::scene2::SceneNode>& node) {
    _hud = node;
}

void GameplayController::postUpdate(float dt)
{
    if (_playerShip)
    {
        _playerShip->update(dt);
    }
}

void GameplayController::reset()
{
    _deckIsOpen = false;
    
    //TODO: Dispose

//    _playerShip->dispose();
    if (_inputController){
        _inputController->dispose();
    }
    //_physicsController->dispose();
    if (_deckController){
        _deckController->dispose();
    }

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

    _fields.clear();
    _pendingIcebergs.clear();
    
    
    // Create the models and controllers
    
    _physicsController = std::make_shared<PhysicsController>();
        _physicsController->init(_screenSize);
    
    
    Rect bounds = _physicsController->getWorldSize();
    Vec2 pos = Vec2(bounds.getMidX(), bounds.getMidY());
    _playerShip = std::make_shared<PlayerShip>();
    _playerShip->init(_screenSize, PHYSICS_SCALE, _shipTexture);
    
    _physicsController->addObstacle(_playerShip);
    _playerShip->setPosition(pos);
    _playerShip->setAngle(M_PI_2);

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
    if (_inWaterLayer && _playerShip->getNode())
    {
        _inWaterLayer->addChild(_playerShip->getNode());
    }
    if (_playerShip)
    {
        _playerShip->update(0.0f);
    }

    _inputController = std::make_shared<InputController>();
    _inputController->init(_screenSize);
    
    _deckController = std::make_shared<DeckController>(DeckController(_screenSize));
    _deckController->init(_inputController, 6, _deckWizardTexture, _deckTexture);      // TODO: Change to numWizardsStart
    _deckController->setBounds(Size(_screenSize.width / 3, _screenSize.height / 2.5)); // TODO: Change to json
}
