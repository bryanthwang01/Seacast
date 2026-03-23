#include "GameplayController.h"

#pragma mark Constructors
GameplayController::GameplayController() {};

// Convert between pixels and Box2D units
#define PHYSICS_SCALE 50

void GameplayController::loadAssets(const std::shared_ptr<cugl::AssetManager> &assets)
{
    _oceanTexture = assets->get<cugl::graphics::Texture>("ocean background");
    _shipTexture = assets->get<cugl::graphics::Texture>("ship");
    _deckWizardTexture = assets->get<cugl::graphics::Texture>("deck wizard");
    _deckTexture = assets->get<cugl::graphics::Texture>("deck");
    _obstacleTexture = assets->get<cugl::graphics::Texture>("obstacle");
    _projectileTexture = assets->get<cugl::graphics::Texture>("projectiles");

    

    _joystickInside = assets->get<cugl::graphics::Texture>("joystick_inside");
    _joystickOutside = assets->get<cugl::graphics::Texture>("joystick_outside");
}

void GameplayController::loadLevel(const std::shared_ptr<cugl::JsonValue> &level)
{
    _obstaclePositions.clear();
    auto obstacles = level->get("obstacles");
    for(int i = 0; i < obstacles->size(); i++)
    {
        _obstaclePositions.emplace_back(cugl::Vec2(obstacles->get(i)->getFloat("x"), obstacles->get(i)->getFloat("y")));
    }
}

void GameplayController::init(Size screenSize)
{
    _screenSize = screenSize;
    _joystickOuterSize = _screenSize.height * 0.3;
    _joystickInnerSize = _joystickOuterSize / 3;
    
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
    float num = _deckController->getSpellNums()[0] * 20;

    _playerShip->applyForwardForce(num);

    
    if (!_deckIsOpen)
    {
        // Apply a rotational force based on joystick direction
        Vec2 dir = _inputController->getLeftStick().getNormalization();
//        CULog("dir : %f %f", dir.x, dir.y);
        _playerShip->applyRotationalForce(dir, num);
    }

    // Physics world now automatically handles all object updates and collisions,
    // given forces applied above
    _physicsController->update(dt);
}

void GameplayController::drawJoystick(const std::shared_ptr<graphics::SpriteBatch> &batch)
{
    if (_inputController->getLeftStickFinger() == -1 && _inputController->getRightStickFinger() == -1){
        return;
    }

    Vec2 base = _inputController->getTapPos();
    
    Vec2 curr = _inputController->getPosition(1);

    //TODO: Remove after fixing input controller
    base.y = _screenSize.height - base.y;
    curr.y = _screenSize.height - curr.y;

    Vec2 offset = curr - base;

    float maxRadius = _joystickInnerSize;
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
                    Rect(base.x - _joystickOuterSize / 2.0f,
                         base.y - _joystickOuterSize / 2.0f,
                         _joystickOuterSize,
                         _joystickOuterSize));
    }

    if (_joystickInside)
    {
        batch->draw(_joystickInside,
                    Rect(knob.x - _joystickInnerSize / 2.0f,
                         knob.y - _joystickInnerSize / 2.0f,
                         _joystickInnerSize,
                         _joystickInnerSize));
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

        // TODO: Draw enemies
        // TODO: Draw obstacles
        for (auto it = _obstacles.begin(); it != _obstacles.end(); it++)
        {
            (*it)->draw(batch, _screenSize);
        }
        // TODO: Draw projectiles
        for (auto it = _projectiles.begin(); it != _projectiles.end(); it++)
        {
            (*it)->draw(batch, _screenSize);
        }
        // TODO: Draw fields

        drawJoystick(batch);
    }
}

void GameplayController::postUpdate(float dt)
{
    _playerShip->update(dt);
}

void GameplayController::reset()
{
    _deckIsOpen = false;
    
    //TODO: Dispose

    // Set the obstacles
    _obstacles.clear();
    for(int i = 0; i < _obstaclePositions.size(); i++)
    {
        _obstacles.emplace_back(make_shared<Obstacle>());
        _obstacles[i]->init(_screenSize, _obstaclePositions[i], PHYSICS_SCALE, _obstacleTexture);
    }

    
//    _playerShip->dispose();
    if (_inputController){
        _inputController->dispose();
    }
    //_physicsController->dispose();
    if (_deckController){
        _deckController->dispose();
    }
    
    
    
    // Create the models and controllers
    
    _physicsController = std::make_shared<PhysicsController>();
        _physicsController->init(_screenSize);
    
    
    Rect bounds = _physicsController->getWorldSize();
        Vec2 pos = Vec2(bounds.getMidX(), bounds.getMidY());
    _playerShip = std::make_shared<PlayerShip>();
    _playerShip->init(_screenSize, pos, PHYSICS_SCALE, _shipTexture);
    
    _physicsController->addObstacle(_playerShip->getBody());
    for (auto it = _obstacles.begin(); it != _obstacles.end(); it++)
    {
        _physicsController->addObstacle((*it)->getBody());
    }

    _inputController = std::make_shared<InputController>();
    _inputController->init(_screenSize, _joystickOuterSize/2);
    
    _deckController = std::make_shared<DeckController>(DeckController(_screenSize));
    _deckController->init(_inputController, 6, _deckWizardTexture, _deckTexture);                                        // TODO: Change to numWizardsStart
    _deckController->setBounds(Size(_screenSize.width / 3, _screenSize.height / 2.5)); // TODO: Change to json
}
