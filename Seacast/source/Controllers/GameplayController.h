#pragma once
#include "../Models/Obstacle.h"
#include "../Models/Projectile.h"
#include "../Models/Wizard.h"
#include "../Models/Field.h"
#include "../Models/Enemy.h"
#include "../Models/PlayerShip.h"
#include "InputController.h"
#include "AudioController.h"
#include "AIController.h"
#include "PhysicsController.h"
#include "DeckController.h"

class GameplayController {
public:
    void init();
    
    void update(float dt);

private:
    std::vector<std::shared_ptr<Obstacle>> _obstacles;
    std::vector<std::shared_ptr<Projectile>> _projectiles;
    std::vector<std::shared_ptr<Wizard>> _wizards;
    std::vector<std::shared_ptr<Field>> _fields;
    std::vector<std::shared_ptr<Enemy>> _enemys;
    std::shared_ptr<PlayerShip> _playerShip;
    
    std::shared_ptr<InputController> _inputController;
    std::shared_ptr<AudioController> _audioController;
    std::shared_ptr<AIController> _aiController;
    std::shared_ptr<PhysicsController> _physicsController;
    std::shared_ptr<DeckController> _deckController;
};
