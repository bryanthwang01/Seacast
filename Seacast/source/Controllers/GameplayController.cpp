#include "GameplayController.h"

#pragma mark Constructors
GameplayController::GameplayController() {};

// Convert between pixels and Box2D units
#define PHYSICS_SCALE 50

void GameplayController::loadAssets(const std::shared_ptr<cugl::AssetManager> &assets)
{
    _shipTexture = assets->get<cugl::graphics::Texture>(" ");
    _oceanTexture = assets->get<cugl::graphics::Texture>(" ");

    _joystickInside = assets->get<cugl::graphics::Texture>("joystick_inside");
    _joystickOutside = assets->get<cugl::graphics::Texture>("joystick_outside");
}

void GameplayController::init(Size screenSize)
{
    _deckIsOpen = false;
    _screenSize = screenSize;

    // Create the models and controllers
    _playerShip = std::make_shared<PlayerShip>();

    _inputController = std::make_shared<InputController>();
    _inputController->init();
    _physicsController = std::make_shared<PhysicsController>();
    _physicsController->init(screenSize);
    _deckController = std::make_shared<DeckController>(DeckController(_screenSize));
    _deckController->init(_inputController, 6);                                        // TODO: Change to numWizardsStart
    _deckController->setBounds(Size(_screenSize.width / 3, _screenSize.height / 2.5)); // TODO: Change to json
    _playerShip = std::make_shared<PlayerShip>();
    Rect bounds = _physicsController->getWorldSize();
    Vec2 pos = Vec2(bounds.getMidX(), bounds.getMidY());
    _playerShip->init(_screenSize, pos, PHYSICS_SCALE);
    _physicsController->addObstacle(_playerShip->getBody());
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
        //            CULog("dir : %f %f", dir.x, dir.y);
        _playerShip->applyRotationalForce(dir, num);
    }

    // Physics world now automatically handles all object updates and collisions,
    // given forces applied above
    _physicsController->update(dt);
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
        batch->setColor(Color4(1, 174, 223, 255));
        batch->fill(Rect(0, 0, _physicsController->getWorldSize().size.width * PHYSICS_SCALE, _physicsController->getWorldSize().size.height * PHYSICS_SCALE));

        // Draw player ship as a simple rectangle for now
        if (_playerShip)
        {
            _playerShip->draw(batch, _screenSize);
        }

        // TODO: Draw enemies
        // TODO: Draw obstacles
        // TODO: Draw projectiles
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

    /*_obstacles.clear();
     _projectiles.clear();
     _fields.clear();
     _enemies.clear();*/

    Rect bounds = _physicsController->getWorldSize();
    Vec2 pos = Vec2(bounds.getMidX(), bounds.getMidY());
    _playerShip->spawn(pos, cugl::Vec2(0, 0));

    _deckController->dispose();
    _deckController->init(_inputController, 6); // TODO: Change to numWizardsStart
}
