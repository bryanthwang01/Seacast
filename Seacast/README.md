# Seacast

This is the repository of Seacast.

## Game Architechture

SeacastApp
   ↓
GameScene (Scene2)
   ↓
---------------------------
|  Systems                     |
|  - Physics                   |
|  - Collision                 |
|  - AI                        |
---------------------------------
   ↓
Entities
   - PlayerShip
   - Enemies
   - Projectiles
   ↓
Scene Graph (Nodes)
   ↓
SpriteBatch
   ↓
GPU
