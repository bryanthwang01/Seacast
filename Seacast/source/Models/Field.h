
#ifndef __FIELD_H__
#define __FIELD_H__

#include <cugl/cugl.h>
#include "../Data.h"

using namespace cugl;

class Field : public physics2::PolygonObstacle {
public:
    enum Type {
        WIND,
        WAVE
    };

private:
    float PHYSICS_SCALE;
    
    std::shared_ptr<scene2::SceneNode> _node;
    std::shared_ptr<scene2::SpriteNode> _shadowNode;
    std::shared_ptr<scene2::SpriteNode> _fieldNode;
    
    float _animationSpeed;
    float _currFrame;
    // The number of frames of one angle (columns)
    float _numFrames;
    // The number of angles (rows)
    float _numAngles;
    int _currDirection;
    
    Type _type;
    float _lifetime; // -1 means lives forever
    bool _isDestroyed;
    // Unlike projectiles, fields cannot be influenced by forces and gradually grow weaker until gone
    float _magnitude;
    float max_magnitude;
    float max_lifetime;

    // Each field stores all objects inside it that it exerts a force on each frame
    std::vector<cugl::physics2::Obstacle*> _within;

public:
    Field();

    /**
     * @param sheetRows/cols  Sprite sheet grid (e.g. 2x2). Use 1,1 for a single-frame texture.
     * @param frameIndex      Initial frame in the sheet (0 = top-left, row-major).
     */
    bool init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture, std::shared_ptr<graphics::Texture> shadow,
              int sheetRows = 1, int sheetCols = 1, int frameIndex = 0, float angle = 0.0f);

    std::shared_ptr<cugl::scene2::SceneNode> getNode() const;

    Type getType() const;

    // Add an object to this field
    void addToWithin(cugl::physics2::Obstacle* obs);

    // Remove an object from this field
    void removeFromWithin(cugl::physics2::Obstacle* obs);

    float getMagnitude() const { return _magnitude; }

    // The force this field exerts is the magnitude in the direction of the velocity
    cugl::Vec2 getForce() const;

    // Exert its force on all contained objects
    void exertForces();

    bool isDestroyed() const { return _isDestroyed; }

    void setDestroyed(bool isDestroyed) { _isDestroyed = isDestroyed; }

    void spawn(const Vec2& pos, const Vec2& velocity, float magnitude, float lifetime = -1, float angle = M_PI_2);

    /** WAVE only: mirror wave art when traveling right→left (default art faces left→right). */
    void setWaveSpriteFlipForRightToLeftTravel(bool travelingLeftward);

    void updateNodeAndLogic(float dt);
};

#endif
