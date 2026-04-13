
#ifndef __WIZARD_H__
#define __WIZARD_H__

#include <cugl/cugl.h>

using namespace cugl;
using namespace std;

class Wizard {
private:
    
    std::shared_ptr<scene2::SpriteNode> _node;
    Poly2 _body;
    Vec2 _pos;
    float _radius;
    std::shared_ptr<cugl::graphics::Texture> _texture;


public:

    Wizard() {};

    bool init(std::shared_ptr<cugl::graphics::Texture> texture, Vec2 pos, float radius);
    
    void update(float dt);
    
    std::shared_ptr<cugl::scene2::SpriteNode> getNode() const { return _node; }
    
    const Vec2& getPosition(){return _pos;};
    
    void setPosition(const Vec2& position);
    
    /**
     * Draws this wizard on the screen.
     *
     * @param batch     The sprite batch to draw to
     */
    //void draw(const shared_ptr<graphics::SpriteBatch>& batch);
};

#endif
