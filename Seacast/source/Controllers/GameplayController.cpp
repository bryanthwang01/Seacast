#include "GameplayController.h"

#pragma mark Constructors
GameplayController::GameplayController() {};

// Convert between pixels and Box2D units
#define PHYSICS_SCALE 50

void GameplayController::loadAssets(const std::shared_ptr<cugl::AssetManager>& assets) {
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

    _inputController = InputController();
    _inputController.init();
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
    float w = _screenSize.width * 0.08f;
    float h = _screenSize.height * 0.3f;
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

    /* Update the PlayerShip */
    // Apply a force directly proportional to number of wizards on speed spell
    int num = _deckController->getSpellNums()[0];
    _playerShip->applyForwardForce(num);

    // Apply a rotational force based on joystick direction
    cugl::Vec2 dir = _inputController.getLeftStick().getNormalization();
    _playerShip->applyRotationalForce(dir);

    // Physics world now automatically handles all object updates and collisions,
    // given forces applied above
    _physicsController->update(dt);
}

void GameplayController::drawJoystick(const std::shared_ptr<graphics::SpriteBatch>& batch)
{
    if (!_inputController.isDown(1)) {
        return;
    }

    Vec2 base = _inputController.getTapPos();
    Vec2 curr = _inputController.getPosition(1);


    base.y = _screenSize.height - base.y;
    curr.y = _screenSize.height - curr.y;

    if (base.x > _screenSize.width * 0.5f) {
        return;
    }

    Vec2 offset = curr - base;

    float maxRadius = 60.0f;
    if (offset.length() > maxRadius) {
        offset.normalize();
        offset *= maxRadius;
    }

    Vec2 knob = base + offset;

    float outerSize = 120.0f;
    float innerSize = 60.0f;

    batch->setColor(Color4::WHITE);

    if (_joystickOutside) {
        batch->draw(_joystickOutside,
                    Rect(base.x - outerSize / 2.0f,
                         base.y - outerSize / 2.0f,
                         outerSize,
                         outerSize));
    }

    if (_joystickInside) {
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

        drawJoystick(batch);
    }
}

void GameplayController::postUpdate(float dt) {
    _playerShip->update(dt);
}