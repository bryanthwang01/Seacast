#ifndef __SC_GAME_SCENE_H__
#define __SC_GAME_SCENE_H__

#include <cugl/cugl.h>
#include <vector>
#include "../Controllers/GameplayController.h"

using namespace cugl;
using namespace std;

/**
 * This class manages the gameplay controller and renders the gameplay scene.
 */
class GameScene : public cugl::scene2::Scene2 {
protected:

    /** The world node (for visualizing game entities) and HUD node (for deck, UI/buttons) */
    std::shared_ptr<cugl::scene2::SceneNode> _world;
    std::shared_ptr<cugl::scene2::SceneNode> _hud;

    /** The asset manager for this game mode. */
    std::shared_ptr<cugl::AssetManager> _assets;
    
    /** Root gameplay controller */
    GameplayController _gameplayController;
    
    /** The deck button */
    std::shared_ptr<cugl::scene2::Button> _deckButton;
    /** The ocean button */
    std::shared_ptr<cugl::scene2::Button> _oceanButton;
    /** The pause button */
    std::shared_ptr<cugl::scene2::Button> _pauseButton;
    
    /** The win message */
    std::shared_ptr<cugl::scene2::Label> _winMessage;
    /** The lose message */
    std::shared_ptr<cugl::scene2::Label> _loseMessage;
    
    
    /** The state of the deck*/
    bool _deckIsOpen;
    
    /**Whether the game is paused */
    bool _isPaused;
    /**Whether the game is open */
    bool _isOpen;

    /** Optional scene geometry / debug geometry */
    cugl::Spline2 _spline;
    cugl::Poly2 capsule;

    /**
     * Rebuilds any local geometry owned by the scene.
     *
     * This should only contain scene-specific geometry work. Gameplay objects
     * themselves should be managed by GameplayController.
     */
    void buildGeometry();

public:
#pragma mark -
#pragma mark Constructors
    GameScene() : cugl::scene2::Scene2() {}
    ~GameScene() { dispose(); }

    void dispose() override;

    bool init(const std::shared_ptr<cugl::AssetManager>& assets, const std::shared_ptr<cugl::JsonValue> &level, const std::shared_ptr<cugl::JsonValue> &wave);

#pragma mark -
#pragma mark Gameplay Handling
    void preUpdate(float dt);
    void fixedUpdate(Uint64 step);
    void postUpdate(float remain);
    void render() override;
    bool isPaused(){return _isPaused;};
    void resume(){_isPaused = false;};
    bool isOpen(){return _isOpen;};
    void open(){if (!_isOpen)_isOpen = true;};
    
};

#endif /* __SC_GAME_SCENE_H__ */
