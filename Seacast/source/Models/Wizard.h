
#ifndef __WIZARD_H__
#define __WIZARD_H__

#include <cugl/cugl.h>

using namespace cugl;
using namespace std;

class Wizard {
private:
    
    Poly2 _body;
    Vec2 _velocity;
    Vec2 _pos;
    float _radius;
    float _mass;
    std::shared_ptr<cugl::graphics::Texture> _texture;


public:
    Wizard(const Vec2 pos, const Vec2 velocity, float radius): _pos(pos), _velocity(velocity), _radius(radius), _mass(1){};

    bool init(std::shared_ptr<cugl::graphics::Texture> texture);
    
    void update(float dt);
    
    

    void setVelocity(const Vec2& velocity);
    
    const Vec2& getPosition(){return _pos;};
    
    void setPosition(const Vec2& position);

//    std::shared_ptr<scene2::SceneNode> getNode() const {
//        return _node;
//    }
    
    /**
     * Draws this wizard on the screen.
     *
     * @param batch     The sprite batch to draw to
     */
    void draw(const shared_ptr<graphics::SpriteBatch>& batch);
};

#endif
