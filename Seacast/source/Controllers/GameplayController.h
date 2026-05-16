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
#include "../Data.h"


class GameplayController
{
private:
    bool inSafeArea(Vec2 tap);
    float nearestOceanCard(float posY);
public:
#pragma mark Constructors
    
    GameplayController();

    static constexpr float PHYSICS_SCALE = 50;

    // Get all relevant assets
    void loadAssets(const std::shared_ptr<cugl::AssetManager>& assets);

    // Get all relevant level details
    void loadLevel(const std::shared_ptr<cugl::JsonValue>& level);

    // Get all the info of waves
    void loadWaveData(const std::shared_ptr<cugl::JsonValue>& wave, int waveIdx=0);

    // Initialize the controller
    void init(cugl::Size screenSize, const std::shared_ptr<cugl::scene2::SceneNode>& worldNode,
        const std::shared_ptr<cugl::scene2::SceneNode>& HUDNode);
    
    void dispose();

    // Set up ocean card structure
    void initializeOceanCards();

    // Delete all game state info - only call AFTER a level has been loaded!
    void reset();

    // Spawn in gameplay elements
    void startGameplay();

    void update(float dt);

    /**
     * Draws UI not yet in the scene graph: deck wizards when deck is open,
     * and the on-screen joystick on the ocean view. Call between batch begin/end.
     */
    void drawInteractiveOverlays(const std::shared_ptr<cugl::graphics::SpriteBatch> &batch);

    bool deckIsOpen() { return _deckIsOpen; };

    // Updates all game entity nodes to match physics body
    void postUpdate(float dt);

    // Return player position in physics units
    cugl::Vec2 getPlayerPos();

    /**
     * Horizontal incoming wave (straight line across the map). Uses huge_wave.png (see assets "huge wave").
     * @param fromLeft  true = left edge → right; false = right edge → left
     */
    void spawnIncomingWaterWave(bool fromLeft);
    
    /**Returns the current game state.
     *  0 -> in progress
     *  1 -> lose
     *  2 -> win
     */
    int getGameState() const;
    
    int getWave() {return _wave;};
    int getEnemiesRemaining() {return int(_enemies.size());};
    int getWizardNum() {return int(_deckController->getWizardsNum());};
    vector<int> getSpellNum() {return _deckController->getSpellNums();}
    bool forceIsCast() {return _forceCast;}
    bool iceIsCast() {return _iceCast; }
    bool isShipDisplaced() {return _playerShip->getPosition().x != _playerSpawnPosition.x; }
    bool wizardIsRescued() {return _wizardRescued; }
    void setMusicVolume(float volume){_musicVolume = volume;};
    void setSFXVolume(float volume){_sfxVolume = volume;};
    //Returns the percent of cooldown completed
    float getForceCooldown(){return _windCooldown/_windMaxCooldown;};
    float getIcebergCooldown(){return _icebergCooldown/_icebergMaxCooldown;};
    tuple<float, int, int, int> getStats(){return make_tuple(_elapsedTime, _enemiesKilled, _forcesPushed, _iceBergsSpawned);};
    void queueMusic();
    
private:

    //sound effects
    shared_ptr<cugl::audio::Sound> _splooshSFX;
    shared_ptr<cugl::audio::Sound> _yaySFX;
    shared_ptr<cugl::audio::Sound> _cawSFX;
    
    // These nodes are also accessed by GameScene
    // Gameplay visuals and entities on-screen
    std::shared_ptr<scene2::SceneNode> _world;
    // All UI elements
    std::shared_ptr<scene2::SceneNode> _hud;

    // These nodes only exist here and are used for world layering (which objects are drawn on top of others)
    std::shared_ptr<scene2::SceneNode> _backgroundLayer;    // Static sky background
    std::shared_ptr<scene2::OrderedNode> _inWaterLayer;       // Obstacles, ships, anything sitting in water 
    std::shared_ptr<scene2::SceneNode> _aboveWaterLayer;    // Projectiles, anythin which will always appear over the water
    std::shared_ptr<scene2::SceneNode> _topLayer;           // Wind, other effects

    cugl::Size _screenSize;
    float _joystickOuterSize;
    float _joystickInnerSize;

    /** The state of the deck */
    bool _deckIsOpen;
    // These floats determine the drawing state of the controller when swapping between ocean and deck views
    // When state = 0, the player sees ocean, and when state = 1, player sees deck
    // As such, transition state is within [0, 1]
    float transitionState;
    float transitionRate;

    // Values for the bell ringing
    float _bellRingRate;
    float _bellCooldown;
    
    //Counters for win screen stats
    float _elapsedTime; //in seconds
    int _enemiesKilled;
    int _forcesPushed;
    int _iceBergsSpawned;
    
    

    void setWorldNode(const std::shared_ptr<scene2::SceneNode>& node);

    void setHUDNode(const std::shared_ptr<scene2::SceneNode>& node);
    void updateCamera(float currentScale);

    /**
     * Draws the left-half-screen joystick.
     *
     * @param batch     The sprite batch to draw to
     */
    void drawJoystick(const std::shared_ptr<cugl::graphics::SpriteBatch> &batch);

    /**
     * Spawns a projectile fired by an enemy toward the player.
     *
     * @param enemy     The firing enemy
     * @param player    The target player
     */
    void spawnEnemyProjectile(const std::shared_ptr<Enemy>& enemy,
                              const std::shared_ptr<PlayerShip>& player);

    void spawnIceberg(const Vec2& position);

    void spawnSwimmingWizard(const cugl::Vec2 &worldPos, const cugl::Vec2 &velWorld);

    bool tryRescueSwimmingWizardWithTap(const cugl::Vec2 &tapScreen);

    void updateEnemyIndicators();

    void updateThreatDetection(float dt);
    
    void updateMaxCooldowns();

    /**
    * Helper function for diminishing wizard strengths
    * 
    * @param numWizards             how many wizards involved
    * @param basePower              initial strength
    * @param decayRate              how much decay
    * @param minFloorMultiplier     minimum contribution value (as a proportion of base)
    */
    float diminishingPowerCalculator(int numWizards, float basePower, float decayRate, float minFloorMultiplier) const;

    struct PendingIceberg
    {
        cugl::Vec2 position;
        float timer;
    };

    // Ocean background style for new visual system
    // This struct represents a horizontal "slice" of the ocean
    struct OceanCard {
        // Node to be repeated horizontally
        std::shared_ptr < cugl::scene2::PolygonNode> node;
        // Used for sinusoidal motion effects - amplitude, frequency, current phase value
        std::tuple<float, float, float> sineParams;
        // Used for positioning to ignore sinusoidal effects
        float yValue = 0;
    };


    
    float _oceanGridHeight;
    float _oceanGridWidth;

    // Wave progress info
    int _wave; // What wave the game is currently on
    std::vector<std::shared_ptr<Enemy>> _enemyQueue; // List of unspawned enemies for this wave

    float _spawnTimer; // How much time between spawns at each spawn point
    std::shared_ptr<cugl::JsonValue> _waveData;
    
    float _icebergCooldown;
    float _icebergMaxCooldown;
    float _windCooldown; // Cooldown timer for wind spell
    float _windMaxCooldown;
    
    // A point where enemies will spawn in the game
    struct EnemySpawnPoint {
        cugl::Vec2 pos; // In physics units
        float cooldown; // How much time until next enemy can spawn here
        bool active; // Can this spawn point currently spawn anything?
    };
    // Storage of all spawn points in game
    std::vector<EnemySpawnPoint> _spawnPoints;

    // Ocean world off-screen enemy indicators
    struct EnemyIndicator {
        std::shared_ptr<cugl::scene2::PolygonNode> node; // The visual for the indicator
        std::weak_ptr<Enemy> enemy; // The enemy this indicator refers to
    };
    std::vector<EnemyIndicator> _indicators;

    std::vector<cugl::Vec2> _obstaclePositions; // Where obstacles should spawn in a new level
    std::vector<cugl::Vec2> _enemySpawnPositions; // Where enemy spawn points should be
    std::vector<cugl::Vec2> _borderPositions; // Where border blocks should spawn in a new level (ignored for now)
    cugl::Vec2 _playerSpawnPosition; // Where the player should spawn in a new level
    //std::vector<std::vector<EnemySpawn>> _waveSpawn;

    /** Placeholder: periodic incoming waves until level spawn is wired (seconds). */
    float _incomingWaveTimer;
    bool _incomingWaveNextFromLeft;

    // Currently existing game objects
    std::vector<std::shared_ptr<Obstacle>> _obstacles;
    std::vector<std::shared_ptr<Projectile>> _projectiles;
    std::vector<std::shared_ptr<Field>> _fields;
    std::vector<std::shared_ptr<Enemy>> _enemies;
    std::vector<PendingIceberg> _pendingIcebergs;
    std::shared_ptr<PlayerShip> _playerShip;

    std::shared_ptr<InputController> _inputController;
    std::shared_ptr<AudioController> _audioController;
    std::shared_ptr<AIController> _aiController;
    std::shared_ptr<PhysicsController> _physicsController;
    std::shared_ptr<DeckController> _deckController;

    std::shared_ptr<cugl::graphics::Texture> _shipTexture;
    std::shared_ptr<cugl::graphics::Texture> _playerShipTexture;
    std::shared_ptr<cugl::graphics::Texture> _basicEnemyTexture;
    std::shared_ptr<cugl::graphics::Texture> _rowboatEnemyTexture;
    std::shared_ptr<cugl::graphics::Texture> _eagleTexture;
    /** 2x2 sprite sheets for wind / ice fields (see assets.json "wind field temp", "ice field temp"). */
    std::shared_ptr<cugl::graphics::Texture> _forceFieldTexture;
    /** Incoming wave field art (see assets.json "huge wave"). */
    std::shared_ptr<cugl::graphics::Texture> _incomingWaveTexture;
    std::shared_ptr<cugl::graphics::Texture> _iceFieldTexture;
    std::shared_ptr<cugl::graphics::Texture> _iceDeathTexture;
    std::shared_ptr<cugl::graphics::Texture> _oceanTexture;
    std::shared_ptr<cugl::graphics::Texture> _oceanCardTexture;
    std::shared_ptr<cugl::graphics::Texture> _shadowTexture;
    std::shared_ptr<cugl::graphics::Texture> _deckWizardTexture;
    std::shared_ptr<cugl::graphics::Texture> _deckTexture;
    std::shared_ptr<cugl::graphics::Texture> _deckTopTexture;
    std::shared_ptr<cugl::graphics::Texture> _swimmingWizardTexture;
    std::shared_ptr<cugl::graphics::Texture> _obstacleTexture;
    std::shared_ptr<cugl::graphics::Texture> _cannonballTexture;

    std::shared_ptr<cugl::graphics::Texture> _indicatorTexture;
    std::shared_ptr<cugl::graphics::Texture> _bellTexture;
    
    std::shared_ptr<cugl::graphics::Texture> _explosionTexture;
    std::shared_ptr<cugl::graphics::Texture> _playerDeath;



    cugl::Size _worldSize; // Physics units

    // Joystick textures
    std::shared_ptr<cugl::graphics::Texture> _joystickInside;
    std::shared_ptr<cugl::graphics::Texture> _joystickOutside;

    // Storage for ocean tiles
    std::vector<OceanCard> _oceanCards;
    
    //Safe area for tapping the ship
    Size _safeArea;
    
    /** The audio buffers*/
    std::vector<std::shared_ptr<cugl::audio::Sound>> _buffer;
    
    float _musicVolume;
    float _sfxVolume;
    std::shared_ptr<cugl::AssetManager> _assets;
    
    /** Boolean for tutorial*/
    bool _forceCast;
    bool _iceCast;
    bool _wizardRescued;
    
};

#endif
