#ifndef __PROJECTILE_H__
#define __PROJECTILE_H__

#include "entity.h"

/**
* @brief spawn a projectile entity
* @param projectileName name of the projectile to spawn
* @param position the position of the new projectile
* @param dir the direction of the new projectile
* @param damage the damage the projectile can deal
* @param owner who shot the projectile
*/
Entity *projectile_spawn(const char *projectileName, GFC_Vector3D position, GFC_Vector3D dir, Uint8 damage, Entity *owner);

#endif
