#include <cugl/cugl.h>
#include "GameplayController.h"

enum class TutorialState
{
    OpenDeck,
    DragWind,
    CloseDeck,
    MoveShip,
    EncounterEnemy,
    DragForce,
    CastForce,
    DragIce,
    CastIce,
    WizardRescue,
    Complete
};

class TutorialController
{
public:
    TutorialController(GameplayController* game);
    std::string getCurrentText();
    void tutorialStep();
    
private:
    GameplayController* _game;
    TutorialState _state;
};
