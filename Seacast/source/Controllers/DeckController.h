// DeckController.h
// Seacast

#ifndef __DeckController_H__
#define __DeckController_H__

#include <cugl/cugl.h>
#include "InputController.h"
#include "../Models/Wizard.h"
#include "../Data.h"

using namespace cugl;
using namespace std;

class DeckController
{
private:

    /** The node that this draws to */
    std::shared_ptr<scene2::SceneNode> _node;

    /** The controller to manage the ocean */
    std::shared_ptr<InputController> _input;

    /** The state of the deck */
    bool _open;

    /** The size of the screen */
    Size _screenSize;

    /** The regions the contain each spell on the deck */
    Size _bounds;

    /** The wizards on the deck */
    vector<shared_ptr<Wizard>> _wizards;

    /** The radius of the wizards */
    float _wizardRadius;

    // Struct for wizards mid-death animation
    struct DyingWizard {
        std::shared_ptr<Wizard> wiz;
        bool flinging;
        cugl::Vec2 vel;
        float alpha;
    };

    vector<DyingWizard> _dyingWizards;

    /** The number of wizards in each spell */
    int _numSpeed;
    int _numWind;
    int _numIce;
    int _numTime;

    /** Currently grabbed wizard index, or -1 if none */
    int _grabbedIndex = -1;
    int _grabbedIndex2 = -1;
    std::unordered_map<int, int> _grabbedWizards; // TouchID -> Wizard Index
    
    std::shared_ptr<cugl::graphics::Texture> _wizardTexture;
    std::shared_ptr<cugl::graphics::Texture> _deckTexture;
    std::shared_ptr<cugl::graphics::Texture> _deckTopTexture;
    std::shared_ptr<scene2::SpriteNode> _topNode;

    std::shared_ptr<cugl::scene2::SpriteNode> _bellNode;
    cugl::Vec2 _bellPos;
    float _bellRadius;
    float _bellFrame;
    bool _isBellRinging;
    
    float _animationSpeed;
    float _currFrame;
    float _numFrames;

public:
#pragma mark Constructors
    /**
     * Creates a new deck controller.
     *
     */
    DeckController();

    /**
     * Deletes this input controller, releasing all resources.
     */
    ~DeckController() { dispose(); }

    // Sets this deck's scene node
    void setNode(std::shared_ptr<scene2::SceneNode> const node) { _node = node; }

    std::shared_ptr<scene2::SceneNode> getNode() const { return _node; }

    /**
     * Initializes the controller for the deck.
     *
     * This method initializes the starting wizards on the deck and their posiitons.
     *
     * @param assets       The asset manager for the deck.
     * @param input       The input controller.
     * @param num       The number of wizards to start with.
     */
    //void init(std::shared_ptr<InputController> input, int num, std::shared_ptr<cugl::graphics::Texture> wizardTexture, std::shared_ptr<cugl::graphics::Texture> deckTexture, std::shared_ptr<cugl::graphics::Texture> deckTopTexture);

    void init(Size screenSize, std::shared_ptr<InputController> input, int num, 
        std::shared_ptr<cugl::graphics::Texture> wizardTexture, std::shared_ptr<cugl::graphics::Texture> deckTexture, std::shared_ptr<cugl::graphics::Texture> deckTopTexture, 
        std::shared_ptr<cugl::graphics::Texture> bellTexture);

    /**
     * Sets the regoins of the deck which counts wizards for certain spells.
     *
     * @param bound     The size that defines bounds for the spells
     */
    void setBounds(Size bound);

    /**
     * Disposes this deck controller
     *
     */
    void dispose();

#pragma mark Gameplay Handling

    /**
     * The method called to indicate the start of a deterministic loop.
     *
     * @param dt    The amount of time (in seconds) since the last frame
     */
    void preUpdate(float dt);

    /**
     * The method called to provide a deterministic application loop.
     *
     * @param step    The fixed timestep in microseconds
     */
    void fixedUpdate(Uint64 step);

    /**
     * The method called to indicate the end of a deterministic loop.
     *
     * @param remain    The amount of time (in seconds) last fixedUpdate
     */
    void postUpdate(float remain);

    /**
     * Adds one wizard to the deck, at the nearest point to the center where there is no other wizard.
     */
    void addWizard();

    /**
     * Removes wizards from the deck at random.
     *
     * @param num    The number of wizards to remove.
     * @param flingOff   whether to animate the wizard flinging off screen or not
     */
    void removeWizard(int num = 1, bool flingOff = false);

#pragma mark Attributes
    /**
     * Gets the total number of wizards
     *
     * @return the total number of wizards on the deck.
     */
    int getWizardsNum() { return int(_wizards.size()); };

    /**
     * Gets the number of wizards in each spell in the following order:
     * speed, wind, ice, time
     *
     * @return the number of wizards in each spell
     */
    vector<int> getSpellNums();

    /**
     * Gets the state of the deck
     *
     * @return if the deck is open
     */
    bool isOpen() { return _open; };

    /**
     * Sets the state of the deck
     *
     * @param open    if the deck is open
     */
    void setOpen(bool open) { _open = open; };

    // Initiate bell ringing
    void ringBell();

//#pragma mark Visual
    /**
     * Draws the deck.
     *
     * @param batch     The sprite batch to draw to
     */
    //void draw(const shared_ptr<graphics::SpriteBatch> &batch);
};
#endif
