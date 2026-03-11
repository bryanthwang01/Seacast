#include <cugl/cugl.h>
#include "GameScene.h"

using namespace cugl;
using namespace std;

#pragma mark -
#pragma mark Constructors

bool GameScene::init(const std::shared_ptr<cugl::AssetManager>& assets) {
    if (assets == nullptr) {
        return false;
    }
    if (!Scene2::init()) {
        return false;
    }

    // Use deterministic update loop if desired by the engine setup
    //setDeterministic(true);

    // Initialize gameplay controller
    _gameplayController = GameplayController();
    _gameplayController.init(getSize());

    // Build any scene-owned geometry if needed
    buildGeometry();

    return true;
}

void GameScene::dispose() {
    Scene2::dispose();
}

#pragma mark -
#pragma mark Gameplay Handling

void GameScene::preUpdate(float dt) {
    // Forward high-level update to the gameplay controller
    _gameplayController.update(dt);
}

void GameScene::fixedUpdate(Uint64 step) {
    // Reserved for deterministic physics updates later if needed
    // float dt = step / 1000000.0f;
}

void GameScene::postUpdate(float remain) {
    // Reserved for interpolation / visual sync later if needed
}

void GameScene::render() {
    Scene2::render();
}

void GameScene::buildGeometry() {
    // Scene-specific geometry can be built here later if needed.
    // Gameplay objects should be managed by GameplayController.
}