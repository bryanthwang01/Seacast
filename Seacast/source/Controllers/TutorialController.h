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

private:
    void tutorialStep();
    
private:
    GameplayController* _game;
    TutorialState _state;
};
