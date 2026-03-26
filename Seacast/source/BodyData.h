#pragma once

enum class ObjectType {
    PLAYER,
    OBSTACLE,
    PROJECTILE,
    ENEMY
};

class BodyData {
public:
    ObjectType type;
    std::shared_ptr<void> obj;
    
    BodyData(ObjectType _type, std::shared_ptr<void> _obj): type(_type), obj(_obj) {}
};
