#include <cugl/cugl.h>
#include "TutorialController.h"

TutorialController::TutorialController(GameplayController* game): _game(game), _state(TutorialState::OpenDeck) {}

void TutorialController::tutorialStep()
{
    switch(_state)
    {
        case TutorialState::OpenDeck:
        {
            CULog("Double tap on the ship to open the deck");
            if (_game->deckIsOpen())
            {
                _state = TutorialState::DragWind;
            }
            break;
        }
        
        case TutorialState::DragWind:
        {
            CULog("Drag the wizard to 'Wind' slot");
            if (_game->getSpellNum()[0] != 0) // get speed num
            {
                _state = TutorialState::CloseDeck;
            }
            break;
        }
            
        case TutorialState::CloseDeck:
        {
            CULog("Double tap the screen to close the deck");
            if (!_game->deckIsOpen())
            {
                _state = TutorialState::MoveShip;
            }
            break;
        }
            
        case TutorialState::MoveShip:
        {
            CULog("Use the left-bottom joystick to controll the movement of the ship");
            if (_game->isShipDisplaced()) // test the user path
            {
                _state = TutorialState::EncounterEnemy;
            }
            break;
        }
            
        case TutorialState::EncounterEnemy:
        {
            CULog("Now you encountered an enemy!");
            if (_game->getEnemiesRemaining() > 0)
            {
                _state = TutorialState::DragForce;
            }
            break;
        }
            
        case TutorialState::DragForce:
        {
            CULog("Drag the wizard to 'Force' slot");
            if (_game->getSpellNum()[1] != 0) // get force num
            {
                _state = TutorialState::CastForce;
            }
            break;
        }
            
        case TutorialState::CastForce:
        {
            CULog("Swipe from the ship to enemy to cast the force spell");
            if (_game->forceIsCast()) // cast force
            {
                _state = TutorialState::DragIce;
            }
            break;
        }
        
        case TutorialState::DragIce:
        {
            CULog("You can also try other spells, what about ice?");
            if (_game->getSpellNum()[2] != 0) // get ice num
            {
                _state = TutorialState::CastIce;
            }
            break;
        }
            
        case TutorialState::CastIce:
        {
            CULog("Tap on the screen to spawn an iceberg there");
            if (_game->iceIsCast()) // cast ice
            {
                _state = TutorialState::WizardRescue;
            }
            break;
        }
            
        case TutorialState::WizardRescue:
        {
            CULog("Tap on the floating wizard to rescue them");
            if (_game->wizardIsRescued()) // test if the user rescued a wizard
            {
                _state = TutorialState::Complete;
            }
            break;
        }
            
        case TutorialState::Complete:
        {
            CULog("Now you completed the tutorial! Feel free to try other spells in this tutorial, or set sail!");
            break;
        }
    }
}
