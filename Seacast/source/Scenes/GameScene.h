#ifndef __SC_GAME_SCENE_H__
#define __SC_GAME_SCENE_H__

#include <cugl/cugl.h>
#include <vector>
#include "../Controllers/GameplayController.h"
#include "SettingsScene.h"


using namespace cugl;
using namespace std;

class GameScene : public cugl::scene2::Scene2
{
protected:
    /** The world node (for visualizing game entities) and HUD node (for deck, UI/buttons) */
    std::shared_ptr<cugl::scene2::SceneNode> _world;
    std::shared_ptr<cugl::scene2::SceneNode> _hud;
    /** The world node for UI only in gamescene */
    std::shared_ptr<cugl::scene2::SceneNode> _ui;

    /** The asset manager for this game mode. */
    std::shared_ptr<cugl::AssetManager> _assets;

    GameplayController _gameplayController;

    /** The pause button */
    std::shared_ptr<cugl::scene2::Button> _pauseButton;
    
    std::shared_ptr<cugl::scene2::Button> _loseSettings;
    std::shared_ptr<cugl::scene2::Button> _loseRestart;
    std::shared_ptr<cugl::scene2::Button> _loseExit;
    
    std::shared_ptr<cugl::scene2::Button> _winSettings;
    std::shared_ptr<cugl::scene2::Button> _winRestart;
    std::shared_ptr<cugl::scene2::Button> _winExit;

    std::shared_ptr<cugl::scene2::SceneNode> _winMessage;
    std::shared_ptr<cugl::scene2::SceneNode> _loseMessage;
    
    bool _winInit;
    
    std::shared_ptr<cugl::scene2::SceneNode> _totalWizards;
    std::shared_ptr<cugl::scene2::SceneNode> _wave;
    std::shared_ptr<cugl::scene2::SceneNode> _enemiesRemaining;
    
    
    std::shared_ptr<cugl::scene2::SceneNode> _force;
    std::shared_ptr<cugl::scene2::SceneNode> _iceberg;
    std::shared_ptr<cugl::scene2::PolygonNode> _forceCooldown;
    std::shared_ptr<cugl::scene2::PolygonNode> _icebergCooldown;
    int _numVertices;
    float _cooldownRadius;
    
    shared_ptr<cugl::audio::Sound> _winSound;
    shared_ptr<cugl::audio::Sound> _loseSound;
    bool _played;
    bool _done;
    float _curVol;
    

    /**Whether the game is paused */
    bool _isPaused;
    bool _isOpen;
    bool _pauseRequested;
    bool _settingsOn;
    bool _restartRequested;

    cugl::Spline2 _spline;
    cugl::Poly2 capsule;
    
    /** UI for tutorial*/
    std::shared_ptr<cugl::scene2::Label> _tutorialLabel;

public:
#pragma mark -
#pragma mark Constructors
    GameScene() : cugl::scene2::Scene2(), _isPaused(false), _isOpen(false), _pauseRequested(false), _numVertices(60), _settingsOn(false), _restartRequested(false) {}

    ~GameScene() { dispose(); }

    void dispose() override;

    bool init(const std::shared_ptr<cugl::AssetManager> &assets,
              const std::shared_ptr<cugl::JsonValue> &level,
              const std::shared_ptr<cugl::JsonValue> &wave);

#pragma mark -
#pragma mark Pause Handling
    // Called by SCApp to check if player pressed pause
    bool isPauseRequested() const { return _pauseRequested; }
    bool isRestartRequested() const { return _restartRequested; }
    // Called by SCApp to enter paused state
    void pauseGame();
    // Called by SCApp after PauseScene closes
    void resume();
    bool isPaused() const { return _isPaused; }
    bool isOver(){return _gameplayController.getGameState() != 0;};

#pragma mark -
#pragma mark Gameplay Handling
    void update(float dt, float musicVolume, float sfxVolume);
    void render() override;

    bool isOpen() const { return _isOpen; }
    bool isSettingsOpen() const { return _settingsOn; }
    void closeSettings() { _settingsOn = false; };
    void open() { _isOpen = true; }
    void updateWizardUI();
    
    GameplayController* getGameplay() {return &_gameplayController;}
    
    void setTutorialText(const std::string text);
    
    void updateCooldowns();
    
    void initWinScreen();
    
    void reset() override;
};

#endif /* __SC_GAME_SCENE_H__ */
