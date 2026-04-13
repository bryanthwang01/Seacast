#include "PhysicsController.h"
using namespace cugl;

bool PhysicsController::init(const Size& worldSize) {
	_world = std::make_shared<physics2::ObstacleWorld>();
	Rect bounds = Rect(Vec2(0, 0), Vec2(worldSize.width, worldSize.height));
	_world->init(bounds, Vec2(0, 0));
	createWorldBounds(bounds);

	_world->activateCollisionCallbacks(true);
	_world->activateFilterCallbacks(true);
	_world->onBeginContact = [this](b2Contact* contact) { this->detectCollision(contact); };
	_world->shouldCollide = [this](b2Fixture* a, b2Fixture* b) { return this->testForCollision(a, b); };

	return true;
}

void PhysicsController::createWorldBounds(const Rect& bounds) {
	float thickness = 1.0f; // 1 meter thick walls

	auto bottom = physics2::BoxObstacle::alloc(Vec2(bounds.getMidX(), bounds.getMinY()),
		Size(bounds.size.width, thickness));
	auto top = physics2::BoxObstacle::alloc(Vec2(bounds.getMidX(), bounds.getMaxY()),
		Size(bounds.size.width, thickness));
	auto left = physics2::BoxObstacle::alloc(Vec2(bounds.getMinX(), bounds.getMidY()),
		Size(thickness, bounds.size.height));
	auto right = physics2::BoxObstacle::alloc(Vec2(bounds.getMaxX(), bounds.getMidY()),
		Size(thickness, bounds.size.height));
	walls = { bottom, top, left, right };

	for (auto& wall : walls) {
		wall->setBodyType(b2_staticBody);
		_world->addObstacle(wall);
		b2Filter filter;
		filter.categoryBits = PhysicsController::CollisionCategory::WALL;
		filter.maskBits = 0xFFFF;
		filter.groupIndex = 0;
		wall->setFilterData(filter); 
	}
}

void PhysicsController::addBorderBlock(const Rect& block, const Vec2& position) {
	auto wall = physics2::BoxObstacle::alloc(position, block.size);
	wall->setBodyType(b2_staticBody);
	_world->addObstacle(wall);
	b2Filter filter;
	filter.categoryBits = PhysicsController::CollisionCategory::WALL;
	filter.maskBits = 0xFFFF;
	filter.groupIndex = 0;
	wall->setFilterData(filter);
	walls.push_back(wall);
}

Rect PhysicsController::getWorldSize() const {
	return _world->getBounds();
}

void PhysicsController::addObstacle(shared_ptr<physics2::PolygonObstacle> obs) {
	_world->addObstacle(obs);
}

void PhysicsController::removeObstacle(shared_ptr<physics2::PolygonObstacle> obs) {
	if (_world == nullptr || obs == nullptr) {
		return;
	}
	_world->removeObstacle(std::static_pointer_cast<physics2::Obstacle>(obs));
}

bool PhysicsController::testForCollision(b2Fixture* a, b2Fixture* b) {
	return true;
}

void PhysicsController::projectileCollision(
	Projectile* proj, physics2::Obstacle* other) {
    if (proj == nullptr || other == nullptr) {
        return;
    }

	uint16 cat2 = other->getFilterData().categoryBits;

	if (proj->getType() == Projectile::SWIMMING_WIZARD) {
		switch (cat2) {
		case CollisionCategory::FIELD: {
			Field* field = dynamic_cast<Field*>(other);
			if (field != nullptr) {
				proj->applyForce(field->getLinearVelocity(), field->getMagnitude());
			}
			return;
		}
		case CollisionCategory::PROJECTILE: {
			Projectile* op = dynamic_cast<Projectile*>(other);
			if (op != nullptr) {
				op->setDestroyed(true);
			}
			proj->setDestroyed(true);
			return;
		}
		case CollisionCategory::ENEMY:
		case CollisionCategory::PLAYER_SHIP:
		case CollisionCategory::OBSTACLE:
		case CollisionCategory::WALL:
			proj->setDestroyed(true);
			return;
		default:
			proj->setDestroyed(true);
			return;
		}
	}

    CULog("projectile collision");

	switch (cat2) {
	case CollisionCategory::PROJECTILE: {
		Projectile* projectile = dynamic_cast<Projectile*>(other);
		if (projectile != nullptr && projectile->getType() == Projectile::SWIMMING_WIZARD) {
			projectile->setDestroyed(true);
			proj->setDestroyed(true);
			return;
		}
		if (projectile != nullptr) {
			projectile->setDestroyed(true);
		}
		break;
	}
	case CollisionCategory::FIELD: {
		Field* field = dynamic_cast<Field*>(other);
		proj->applyForce(field->getLinearVelocity(), field->getMagnitude());
		return;
	}
	case CollisionCategory::ENEMY: {
		Enemy* enemy = dynamic_cast<Enemy*>(other);
		enemy->setDestroyed(true);
		break;
	}
	case CollisionCategory::PLAYER_SHIP: {
		PlayerShip* playerShip = dynamic_cast<PlayerShip*>(other);
        CULog("player hit");
		playerShip->setPendingHitSource(proj->getPosition());
		playerShip->hit();
		break;
	}
	case CollisionCategory::OBSTACLE: {
		break;
	}
	default:
		break;
	}
	proj->setDestroyed(true);
}

void PhysicsController::fieldCollision(
	Field* field, physics2::Obstacle* other) {

	// TODO: add force applied to these objects

	uint16 cat2 = other->getFilterData().categoryBits;
	switch (cat2) {
	case CollisionCategory::ENEMY: {
		Enemy* enemy = dynamic_cast<Enemy*>(other);
		//enemy->applyForce(field->getLinearVelocity(), field->getMagnitude());
		break;
	}
	case CollisionCategory::PLAYER_SHIP: {
		if (field->getType() == Field::Type::WIND) return; // A wind gust should not affect the player
		PlayerShip* playerShip = dynamic_cast<PlayerShip*>(other);
		playerShip->applyForce(field->getLinearVelocity(), field->getMagnitude());
		break;
	}
	case CollisionCategory::OBSTACLE: {
        //field->setDestroyed(true);
		Obstacle* obstacle = dynamic_cast<Obstacle*>(other);
		obstacle->applyForce(field->getLinearVelocity(), field->getMagnitude());
		break;
	}
	default:
		break;
	}
}

void PhysicsController::enemyCollision(
    Enemy* enemy, physics2::Obstacle* other) {

    if (enemy == nullptr || other == nullptr) {
        return;
    }

    uint16 cat2 = other->getFilterData().categoryBits;

    // ROWBOAT special behavior
    if (enemy->getType() == Enemy::ROWBOAT) {
        switch (cat2) {
        case CollisionCategory::PLAYER_SHIP: {
            PlayerShip* playerShip = dynamic_cast<PlayerShip*>(other);
            if (playerShip != nullptr) {
                playerShip->setPendingHitSource(enemy->getPosition());
                playerShip->hit();
            }
            enemy->setDestroyed(true);
            break;
        }
        case CollisionCategory::OBSTACLE: {
            enemy->setDestroyed(true);
            break;
        }
        case CollisionCategory::WALL: {
            enemy->setDestroyed(true);
            break;
        }
        case CollisionCategory::ENEMY: {
            enemy->setDestroyed(true);
            break;
        }
        default:
            break;
        }
        return;
    }

    // BASIC: keep original behavior
    switch (cat2) {
    case CollisionCategory::ENEMY: {
        Enemy* otherEnemy = dynamic_cast<Enemy*>(other);
        if (otherEnemy != nullptr) {
            otherEnemy->setDestroyed(true);
        }
        break;
    }
    case CollisionCategory::PLAYER_SHIP: {
        PlayerShip* playerShip = dynamic_cast<PlayerShip*>(other);
        if (playerShip != nullptr) {
            playerShip->setPendingHitSource(enemy->getPosition());
            playerShip->hit();
        }
        break;
    }
    case CollisionCategory::OBSTACLE: {
        break;
    }
    default:
        break;
    }
    enemy->setDestroyed(true);
}

void PhysicsController::obstacleCollision(
	Obstacle* obs, physics2::Obstacle* other) {

	uint16 cat2 = other->getFilterData().categoryBits;
	switch (cat2) {
	case CollisionCategory::PLAYER_SHIP: {
		PlayerShip* playerShip = dynamic_cast<PlayerShip*>(other);
		if (playerShip != nullptr && playerShip->getLinearVelocity() > HIT_VELOCITY) {
			playerShip->setPendingHitSource(obs->getPosition());
			playerShip->hit();
		}
		break;
	}
	case CollisionCategory::OBSTACLE: {
		break;
	}
	default:
		break;
	}
}

void PhysicsController::detectCollision(b2Contact* contact) {
    
	physics2::Obstacle* obs1 = reinterpret_cast<physics2::Obstacle*>(
		contact->GetFixtureA()->GetBody()->GetUserData().pointer);
	physics2::Obstacle* obs2 = reinterpret_cast<physics2::Obstacle*>(
		contact->GetFixtureB()->GetBody()->GetUserData().pointer);

	if (obs1 == nullptr || obs2 == nullptr) return;
    
    
    
	uint16 cat1 = obs1->getFilterData().categoryBits;
	uint16 cat2 = obs2->getFilterData().categoryBits;
    
	// Remove redundancies in comparisons
    if (cat1 > cat2){
        swap(cat1, cat2);
        swap(obs1,obs2);
    }
    
    if (cat1 == CollisionCategory::PLAYER_SHIP) {
            swap(cat1, cat2);
            swap(obs1,obs2);
    }
    
	// obs1 should now always be whichever category is first (lower int)

	// NOTE: this relies on WALL being the highest filter value!!!!!

	// See .h file for descriptions of each of these methods
    CULog("obj1 %x, obj2 %x", cat1, cat2);
	switch (cat1) {
	case CollisionCategory::PROJECTILE: {
        CULog("projectile");
		projectileCollision(dynamic_cast<Projectile*>(obs1), obs2);
		break;
	}
	case CollisionCategory::FIELD: {
        CULog("field");
		fieldCollision(dynamic_cast<Field*>(obs1), obs2);
		break;
	}
	case CollisionCategory::ENEMY: {
        CULog("enemy");
		enemyCollision(dynamic_cast<Enemy*>(obs1), obs2);
		break;
	}
	case CollisionCategory::OBSTACLE: {
        CULog("obstacle");
		obstacleCollision(dynamic_cast<Obstacle*>(obs1), obs2);
		break;
	}
	default:
		break;
	}
    
}

// Returns a report of all collisions: what objects to delete/add after physics world update
vector<shared_ptr<physics2::PolygonObstacle>> PhysicsController::update(float dt) {
	_world->update(dt);
	auto output = toAdd;
	toAdd.clear();
	return output;
}

void PhysicsController::dispose() {
	_world->dispose();
	walls.clear();
	toAdd.clear();
}
