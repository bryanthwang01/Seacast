//
//  GLInputController.h
//  Geometry Lab
//
//  This class buffers in input from the devices and converts it into its
//  semantic meaning. If your game had an option that allows the player to
//  remap the control keys, you would store this information in this class.
//  That way, the main game scene does not have to keep track of the current
//  key mapping.
//
//  Author: Walker M. White
//  Version: 1/29/24
//
#ifndef __INPUT_CONTROLLER_H__
#define __INPUT_CONTROLLER_H__

using namespace cugl;

/**
 * Device-independent input manager.
 *
 * This class supports drag controls. This means pressing at a location,
 * dragging while pressed, and then releasing. However, the implementation
 * for this approach varies according to whether it is a mouse or mobile
 * touch controls. This interface hides the details.
 */
class InputController {
// Stylistically, I like common stuff protected, device specific private
protected:
    /** Whether the input device was successfully initialized */
    bool _active;
    /** The current touch/mouse position */
    cugl::Vec2 _currPos;
    /** The previous touch/mouse position */
    cugl::Vec2 _prevPos;
    /** The current touch/mouse position */
    cugl::Vec2 _currPos2;
    /** The previous touch/mouse position */
    cugl::Vec2 _prevPos2;
    /** Whether there is an active button/touch press */
    bool _currDown;
    /** Whether there was an active button/touch press last frame*/
    bool _prevDown;
    /** Whether there is an active button/touch press */
    bool _currDown2;
    /** Whether there was an active button/touch press last frame*/
    bool _prevDown2;

    float _dragThresholdDistance; // How far a pressed finger must move before registering as a drag instead of a tap
    float _maxDragDist1; // The maximum distance of the current gesture for finger 1
    float _maxDragDist2; // The maximum distance of the current gesture for finger 2
    cugl::Vec2 _startPos1; // The start position of finger 1
    cugl::Vec2 _startPos2; // The start position of finger 2

protected:
	/** The key for the mouse listeners */
	Uint32 _mouseKey;
    /** The mouse position (for mice-based interfaces) */
    cugl::Vec2 _mousePos;
    /** Whether the (left) mouse button is down */
    bool _mouseDown;
    
	// ADD NEW ATTRIBUTES HERE FOR EXTRA CREDIT
    /** The key for the touch listeners */
    Uint32 _touchKey;
    /** The finger position */
    Vec2 _touchPos1;
    Vec2 _touchPos2;
    /** Whether a finger is down */
    bool _touchDown1;
    bool _touchDown2;
    /** Currrent finger down */
    TouchID _touchID1;
    TouchID _touchID2;
    
    
    Size _screenSize;
    
    /** The joystick outer radius */
    float _joystickRadius;
    /** Left joystick direction (-1..1, -1..1) */
    cugl::Vec2 _leftStick;
    /** Right joystick direction (-1..1, -1..1) */
    cugl::Vec2 _rightStick;
    /** Which finger is on the left joystick */
    float _leftStickFinger;
    /** Which finger is on the right joystick */
    float _rightStickFinger;
    
    /** The base position of the left joystick */
    cugl::Vec2 _leftStickBase;
    /** The current position of the left joystick */
    cugl::Vec2 _leftStickPos;
    
    
    /** True if a tap was detected this frame */
    bool _tapThisFrame;
    /** Position of the tap detected this frame */
    cugl::Vec2 _tapPos;
    
    //Double tap logic
    /** The largest distance between taps accepted for a double tap in pixels*/
    static constexpr float DOUBLETAPDIST = 75;
    /** The longest time between taps accepted for a double tap in milliseconds*/
    static constexpr float DOUBLETAPTIME = 1000;
    /** True if a double tap was detected this frame */
    bool _doubleTap;
    /** Position of the double tap detected this frame */
    cugl::Vec2 _doubleTapPos;
    /** The timestamp of the most recent tap*/
    Timestamp _currTime;
    /** The position of the last tap and it's timestamp */
    std::tuple<Vec2, Timestamp> _lastTap;
    
    //Swipe logic
    /** True if a swipe was detected this frame */
    bool _swipeThisFrame;
    /** Delta of the swipe detected this frame */
    cugl::Vec2 _swipeDelta;
    
    
    
#pragma mark Input Control
public:
    /**
     * Creates a new input controller.
     *
     * This constructor DOES NOT attach any listeners, as we are not
     * ready to do so until the scene is created. You should call
     * the {@link #init} method to initialize the scene.
     */
    InputController();

    /**
     * Deletes this input controller, releasing all resources.
     */
    ~InputController() { dispose(); }
    
    /**
     * Initializes the control to support mouse or touch.
     *
     * This method attaches all of the listeners. It tests which
     * platform we are on (mobile or desktop) to pick the right
     * listeners.
     *
     * This method will fail (return false) if the listeners cannot
     * be registered or if there is a second attempt to initialize
     * this controller
     *
     * @return true if the initialization was successful
     */
    bool init(Size screenSize, float joystickRadius, float dragThresh = 10.0f);
        
    /**
     * Disposes this input controller, deactivating all listeners.
     *
     * As the listeners are deactived, the user will not be able to
     * monitor input until the controller is reinitialized with the
     * {@link #init} method.
     */
    void dispose();
    
    /**
     * Updates the input controller for the latest frame.
     *
     * It might seem weird to have this method given that everything
     * is processed with call back functions.  But we need some way
     * to synchronize the input with the animation frame.  Otherwise,
     * how can we know what was the touch location *last frame*?
     * Maybe there has been no callback function executed since the
     * last frame. This method guarantees that everything is properly
     * synchronized.
     */
    void update();

#pragma mark Attributes
    /**
     * Returns true if this control is active.
     *
     * An active control is one where all of the listeners are attached
     * and it is actively monitoring input. An input controller is only
     * active if {@link #init} is called, and if {@link #dispose} is not.
     *
     * @return true if this control is active.
     */
    bool isActive() const { return _active; }
    
    /**
     * Returns the current mouse/touch position
     *
     * @return the current mouse/touch position
     */
    const cugl::Vec2& getPosition(int finger) const {
        return finger == 1 ? _currPos : _currPos2;
    }

    /**
     * Returns the previous mouse/touch position
     *
     * @return the previous mouse/touch position
     */
    const cugl::Vec2& getPrevious(int finger) const {
        return finger == 1 ? _prevPos : _prevPos2;
    }
    
    /**
     * Return true if the user initiated a press this frame.
     *
     * A press means that the user is pressing (button/finger) this
     * animation frame, but was not pressing during the last frame.
     *
     * @return true if the user initiated a press this frame.
     */
    bool didPress(int finger) const {
        return finger == 1 ? !_prevDown && _currDown : !_prevDown2 && _currDown2;
    }

    /**
     * Return true if the user initiated a release this frame.
     *
     * A release means that the user was pressing (button/finger) last
     * animation frame, but is not pressing during this frame.
     *
     * @return true if the user initiated a release this frame.
     */
    bool didRelease(int finger) const {
        return finger == 1 ? !_currDown && _prevDown : !_currDown2 && _prevDown2;
    }

    /**
     * Return true if the user is actively pressing this frame.
     *
     * This method only checks that a press is active or ongoing.
     * It does not care when the press was initiated.
     *
     * @return true if the user is actively pressing this frame.
     */
    bool isDown(int finger) const {
        return finger == 1 ? _currDown : _currDown2;
    }

    /** Returns the current left joystick vector */
    cugl::Vec2 getLeftStick() const { return _leftStick; }
    
    /** Returns the current right joystick vector */
    cugl::Vec2 getRightStick() const { return _rightStick; }
    
    /** Returns the current finger on the left joystick */
    float getLeftStickFinger() { return _leftStickFinger; }
    
    /** Returns the base position of the left joystick */
    cugl::Vec2 getLeftStickBase() const { return _leftStickBase; }
    
    /** Returns the current position of the left joystick */
    cugl::Vec2 getLeftStickPos() const { return _leftStickPos; }
    
    /** Returns the current finger on the right joystick */
    float getRightStickFinger() { return _rightStickFinger; }
    
    /** Returns true if a tap started and ended this frame */
    bool didTap() const { return _tapThisFrame; }
    
    /** Returns the tap position for this frame (if any) */
    cugl::Vec2 getTapPos() const { return _tapPos; }
    /** Returns true if a tap started and ended this frame */
    bool didDoubleTap() const { return _doubleTap; }
    
    /** Returns the tap position for this frame (if any) */
    cugl::Vec2 getDoubleTapPos() const { return _doubleTapPos; }
    
    /** Returns true if a swipe was completed this frame */
    bool didSwipe() const { return _swipeThisFrame; }
    
    /** Returns the swipe delta for this frame (if any) */
    cugl::Vec2 getSwipeDelta() const { return _swipeDelta; }

#pragma mark Mouse Callbacks
private:
    /**
     * Call back to execute when a mouse button is first pressed.
     *
     * This function will record a press only if the left button is pressed.
     *
     * @param event     The event with the mouse information
     * @param clicks    The number of clicks (for double clicking)
     * @param focus     Whether this device has focus (UNUSED)
     */
    void buttonDownCB(const cugl::MouseEvent& event, Uint8 clicks, bool focus);

    /**
     * Call back to execute when a mouse button is first released.
     *
     * This function will record a release for the left mouse button.
     *
     * @param event     The event with the mouse information
     * @param clicks    The number of clicks (for double clicking)
     * @param focus     Whether this device has focus (UNUSED)
     */
    void buttonUpCB(const cugl::MouseEvent& event, Uint8 clicks, bool focus);

    /**
     * Call back to execute when the mouse moves.
     *
     * This input controller sets the pointer awareness only to monitor a mouse
     * when it is dragged (moved with button down), not when it is moved. This
     * cuts down on spurious inputs. In addition, this method only pays attention
     * to drags initiated with the left mouse button.
     *
     * @param event     The event with the mouse information
     * @param previous  The previously reported mouse location
     * @param focus     Whether this device has focus (UNUSED)
     */
    void motionCB(const cugl::MouseEvent& event, const cugl::Vec2 previous, bool focus);

#pragma mark Touch Callbacks
    
    void touchDownCB(const TouchEvent& event, bool focus);

    void touchUpCB(const TouchEvent& event, bool focus);

    void touchMotionCB(const TouchEvent& event, const cugl::Vec2 previous, bool focus);
    
    
};

#endif /* __GL_INPUT_CONTROLLER_H__ */
