#ifndef __GameplayController_H__
#define __GameplayController_H__

#include <cugl/cugl.h>
#include "../Models/Obstacle.h"
#include "../Models/Projectile.h"
#include "../Models/Field.h"
#include "../Models/Enemy.h"
#include "../Models/PlayerShip.h"
#include "InputController.h"
#include "AudioController.h"
#include "AIController.h"
#include "PhysicsController.h"
#include "DeckController.h"

class GameplayController
{
public:
#pragma mark Constructors
    GameplayController();

    void loadAssets(const std::shared_ptr<cugl::AssetManager>& assets);

    void init(Size screenSize);

    void update(float dt);

    /**
     * Draws the gameplay.
     *
     * @param batch     The sprite batch to draw to
     */
    void draw(const shared_ptr<graphics::SpriteBatch> &batch);

    void setDeck(bool isOpen) { _deckIsOpen = isOpen; };

    void postUpdate(float dt);
    
    Vec2 getPlayerPos();

private:
    
    Size _screenSize;

    /** The state of the deck*/
    bool _deckIsOpen;

    struct PendingIceberg
    {
        cugl::Vec2 position;
        float timer;
    };

    std::vector<std::shared_ptr<Obstacle>> _obstacles;
    std::vector<std::shared_ptr<Projectile>> _projectiles;
    std::vector<std::shared_ptr<Field>> _fields;
    std::vector<std::shared_ptr<Enemy>> _enemies;
    std::vector<PendingIceberg> _pendingIcebergs;
    std::shared_ptr<PlayerShip> _playerShip;

    InputController _inputController;
    std::shared_ptr<AudioController> _audioController;
    std::shared_ptr<AIController> _aiController;
    std::shared_ptr<PhysicsController> _physicsController;
    std::shared_ptr<DeckController> _deckController;

    std::shared_ptr<cugl::graphics::Texture> _shipTexture;
    std::shared_ptr<cugl::graphics::Texture> _oceanTexture;
};

#endif
