#include "simple_logger.h"

#include "gfc_config.h"

#include "player.h"
#include "monster.h"
#include "projectile.h"

typedef struct
{
	Entity		*owner;			/**<who shot the projectile*/
	Uint8		damage;
	float		gravity;
	float		fallSpeed;		/**<maximum fall speed*/
	float		distance;
	float		distanceMax;	/**<how far a projectile can move travel before being destroyed*/
} ProjectileData;

// projectile entity functions

static int projectile_think(Entity *self);
static int projectile_update(Entity *self);
static int projectile_draw(Entity *self);
static void projectile_free(Entity *self);

// projectile collision detection

static void projectile_handle_touches(Entity *self);

Entity *projectile_spawn(const char *projectileName, GFC_Vector3D position, GFC_Vector3D dir, Uint8 damage, Entity *owner)
{
	int i, c;
	SJson *json, *projectileList, *projectile = NULL, *projectileData;
	Entity *self;
	ProjectileData *data;
	Model *model;
	GFC_Box bounds;
	GFC_Vector3D scale;
	GFC_Color color;
	const char *str1, *str2;
	float speed, gravity, fallSpeed, distanceMax;

	if (!projectileName) return NULL;

	json = sj_load("defs/entities/projectiles.json");
	if (!json)
	{
		slog("failed to load projectile file");
		return NULL;
	}
	projectileList = sj_object_get_value(json, "projectile");
	if (!projectileList)
	{
		slog("cannot load projectile names from projectile file");
		sj_free(json);
		return NULL;
	}
	c = sj_array_get_count(projectileList);
	for (i = 0; i < c; i++)
	{
		projectile = sj_array_get_nth(projectileList, i);
		if (!projectile) continue;
		str1 = sj_object_get_string(projectile, "name");
		if (gfc_strlcmp(str1, projectileName) == 0) break;
	}
	if (i == c || projectile == NULL)
	{
		slog("failed to find projectile '%s' in projectile file", projectileName);
		sj_free(json);
		return NULL;
	}
	str2 = sj_object_get_string(projectile, "model");
	if (!str2)
	{
		slog("failed to locate model for projecitle '%s'", projectileName);
		sj_free(json);
		return NULL;
	}
	model = model_load(str2);
	if (!model)
	{
		slog("failed to load model for projectile '%s'", projectileName);
		sj_free(json);
		return NULL;
	}
	bounds = gfc_box_from_config(sj_object_get_value(projectile, "bounds"));
	if (bounds.w == 0 && bounds.h == 0 && bounds.d == 0)
	{
		slog("failed to load bounds for projectile '%s'", projectileName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_vector3d(projectile, "scale", &scale))
	{
		slog("failed to locate scale data for projectile '%s'", projectileName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_color_value(projectile, "color", &color)) color = GFC_COLOR_WHITE;
	if (!sj_object_get_value_as_float(projectile, "speed", &speed))
	{
		slog("failed to locate speed for projectile '%s'", projectileName);
		sj_free(json);
		return NULL;
	}

	projectileData = sj_object_get_value(projectile, "data");
	if (!projectileData)
	{
		slog("failed to locate data for projectile '%s'", projectileName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_float(projectileData, "gravity", &gravity))
	{
		slog("failed to locate gravity data for projectile '%s'", projectileName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_float(projectileData, "fallSpeed", &fallSpeed))
	{
		slog("failed to locate fallSpeed data for projectile '%s'", projectileName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_float(projectileData, "distanceMax", &distanceMax))
	{
		slog("failed to locate distanceMax data for projectile '%s'", projectileName);
		sj_free(json);
		return NULL;
	}
	sj_free(json);

	self = entity_new();
	if (!self)
	{
		slog("failed to allocate memory for monster entity");
		return NULL;
	}
	gfc_line_cpy(self->name, projectileName);
	self->layer = EL_PROJECTILE;
	self->mask = PROJECTILE_MASK;
	self->model = model;
	self->position = position;
	self->bounds = bounds;
	gfc_vector3d_scale(self->velocity, dir, speed);
	self->scale = scale;

	self->bounds.w = self->bounds.w * self->scale.x;
	self->bounds.h = self->bounds.h * self->scale.y;
	self->bounds.d = self->bounds.d * self->scale.z;

	self->bounds.x = position.x - 0.5 * self->bounds.w;
	self->bounds.y = position.y - 0.5 * self->bounds.h;
	self->bounds.z = position.z - 0.5 * self->bounds.d;

	self->color = color;

	self->think = projectile_think;
	self->update = projectile_update;
	self->draw = projectile_draw;
	self->free = projectile_free;

	self->data = gfc_allocate_array(sizeof(ProjectileData), 1);
	if (self->data)
	{
		data = (ProjectileData*)self->data;
		data->owner = owner;
		data->damage = damage;
		data->gravity = gravity;
		data->fallSpeed = fallSpeed;
		data->distance = 0;
		data->distanceMax = distanceMax;
	}
	else
	{
		slog("failed to allocate projectile data for projectile");
		entity_free(self);
		return NULL;
	}

	return self;
}

static void projectile_free(Entity *self)
{
	ProjectileData *data;

	if ((!self) || (!self->data)) return;
	data = (ProjectileData*)self->data;

	if (data) free(data);
	self->data = NULL;
}

static int projectile_think(Entity *self)
{
	ProjectileData *data;

	if ((!self) || (!self->data)) return 0;
	data = (ProjectileData*)self->data;

	// gravity
	self->velocity.z -= data->gravity;
	if (self->velocity.z < -data->fallSpeed) self->velocity.z = -data->fallSpeed;

	// collision detection
	if (!entity_move_check(self)) entity_free(self);

	// handle entity touches for this frame
	projectile_handle_touches(self);

	return 1;
}

static int projectile_update(Entity *self)
{
	ProjectileData *data;

	if ((!self) || (!self->data)) return 0;
	data = (ProjectileData*)self->data;

	// update position
	gfc_vector3d_add(self->position, self->position, self->velocity);

	// update bounding box
	self->bounds.x = self->position.x - 0.5 * self->bounds.w;
	self->bounds.y = self->position.y - 0.5 * self->bounds.h;
	self->bounds.z = self->position.z - 0.5 * self->bounds.d;

	// check if max distance was reached
	data->distance += gfc_vector3d_magnitude(self->velocity);
	if (data->distance >= data->distanceMax) entity_free(self);

	return 1;
}

static int projectile_draw(Entity *self)
{
	if (!self) return 0;

	return 0;
}

static void projectile_handle_touches(Entity *self)
{
	int i, c;
	Entity *other;
	ProjectileData *data;

	if (!self || !self->data) return;
	data = (ProjectileData*) self->data;

	entity_get_touches(self); // get entities touched this frame

	c = gfc_list_get_count(self->touches);
	for (i = 0; i < c; i++)
	{
		other = gfc_list_get_nth(self->touches, i);
		if (!other) continue;

		if (other->layer == EL_PLAYER)
		{
			if (gfc_strlcmp(self->name, "monster_bullet") == 0)
			{
				player_damage(other, data->damage);
				entity_free(self);
			}
		}
		else if (other->layer == EL_MONSTER)
		{
			continue;
		}
		else if (other->layer == EL_WORLD)
		{
			continue;
		}
	}
}