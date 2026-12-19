#include "simple_logger.h"

#include "gfc_actions.h"
#include "gfc_text.h"
#include "gfc_input.h"
#include "gfc_config.h"

#include "gf3d_vgraphics.h"

#include "draw_3d.h"
#include "animation.h"
#include "hud_menu.h"
#include "inventory.h"
#include "level.h"
#include "monster.h"
#include "player.h"

extern int __COLLISION;

typedef enum
{
	PCI_NONE,
	PCI_JAB,
	PCI_CROSS,
	PCI_KNEE,
	PCI_HOOK,
	PCI_RIGHTKICKCOMBO,
	PCI_LEFTKICK,
	PCI_LEFTKICKCOMBO
} PlayerComboInput;

typedef struct
{
	// hud/basic data

	Uint8			damage;
	float			walkSpeed;
	float			runSpeed;
	Sint32			health;
	Uint32			healthMax;
	Sint32			armor;
	Uint32			armorMax;
	Sint32			heat;
	Uint32			heatMax;
	Inventory		inventory;

	// status effects/timers

	Uint8			damage_boost;
	Uint32			damage_boost_start;
	Uint8			speed_boost;
	Uint32			speed_boost_start;
	Uint8			freeze;
	Uint32			freeze_start;

	// actions

	GFC_ActionList	*actions;
	Uint32			combo;
	Uint32			last_combo_input;
	Uint8			attack_disabled;
	Uint32			attack_start;
	Uint8			punch;
	Uint8			special_punch;

	// camera

	float			cameraFollowDistance;
	GFC_Vector2D	cameraRotation;
} PlayerData;

// player entity functions

static int player_think(Entity *self);
static int player_update(Entity *self);
static int player_draw(Entity *self);
static void player_free(Entity *self);

// player actions

static void player_punch(Entity *self);
static void player_cross(Entity *self);
static void player_hook(Entity *self);
static void player_kick(Entity *self);
static void player_knee(Entity *self);
static void player_kick_right(Entity *self);
static void player_special_punch(Entity *self);
static void player_attack(Entity *self);

// player collision detection

static void player_handle_touches(Entity *self);

// misc.

static void player_handle_inputs(Entity *self);

Entity *player_spawn(const char *playerName, GFC_Vector3D position)
{
	int i, c;
	SJson *json, *playerList, *player = NULL, *playerData;
	Entity *self;
	PlayerData *data;
	Model *model;
	GFC_Box bounds;
	GFC_Vector3D scale;
	GFC_Color color;
	const char *str1, *str2;
	Uint8 damage;
	float walkSpeed, runSpeed, cameraFollowDistance;
	Sint32 health, armor, heat;
	Uint32 healthMax, armorMax, heatMax;
	GFC_Vector2D cameraRotation;

	if (!playerName) return NULL;

	json = sj_load("defs/entities/player.json");
	if (!json)
	{
		slog("failed to load player file");
		return NULL;
	}
	playerList = sj_object_get_value(json, "player");
	if (!playerList)
	{
		slog("cannot load player names from player file");
		sj_free(json);
		return NULL;
	}
	c = sj_array_get_count(playerList);
	for (i = 0; i < c; i++)
	{
		player = sj_array_get_nth(playerList, i);
		if (!player) continue;
		str1 = sj_object_get_string(player, "name");
		if (gfc_strlcmp(str1, playerName) == 0) break;
	}
	if (i == c || player == NULL)
	{
		slog("failed to find player '%s' in player file", playerName);
		sj_free(json);
		return NULL;
	}
	str2 = sj_object_get_string(player, "model");
	if (!str2)
	{
		slog("failed to locate model for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	model = model_load(str2);
	if (!model)
	{
		slog("failed to load model for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	bounds = gfc_box_from_config(sj_object_get_value(player, "bounds"));
	if (bounds.w == 0 && bounds.h == 0 && bounds.d == 0)
	{
		slog("failed to load bounds for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_vector3d(player, "scale", &scale))
	{
		slog("failed to locate scale data for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_color_value(player, "color", &color)) color = GFC_COLOR_WHITE;

	playerData = sj_object_get_value(player, "data");
	if (!playerData)
	{
		slog("failed to locate data for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_uint8(playerData, "damage", &damage))
	{
		slog("failed to locate damage data for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_float(playerData, "walkSpeed", &walkSpeed))
	{
		slog("failed to locate walkSpeed data for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_float(playerData, "runSpeed", &runSpeed))
	{
		slog("failed to locate runSpeed data for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_int32(playerData, "health", &health))
	{
		slog("failed to locate health data for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_uint32(playerData, "healthMax", &healthMax))
	{
		slog("failed to locate healthMax data for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_int32(playerData, "armor", &armor))
	{
		slog("failed to locate armor data for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_uint32(playerData, "armorMax", &armorMax))
	{
		slog("failed to locate armorMax data for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_int32(playerData, "heat", &heat))
	{
		slog("failed to locate heat data for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_uint32(playerData, "heatMax", &heatMax))
	{
		slog("failed to locate heatMax data for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_float(playerData, "cameraFollowDistance", &cameraFollowDistance))
	{
		slog("failed to locate cameraFollowDistance data for player '%s'", playerName);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_vector2d(playerData, "cameraRotation", &cameraRotation))
	{
		slog("failed to locate cameraRotation data for player '%s'", playerName);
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
	gfc_line_cpy(self->name, playerName);
	self->layer = EL_PLAYER;
	self->mask = PLAYER_MASK;
	self->model = model;
	self->position = position;
	self->bounds = bounds;
	self->velocity = gfc_vector3d(0, 0, 0);
	self->rotation = gfc_vector3d(0, 0, 3.14);
	self->scale = scale;

	self->bounds.w = self->bounds.w * self->scale.x;
	self->bounds.h = self->bounds.h * self->scale.y;
	self->bounds.d = self->bounds.d * self->scale.z;

	self->bounds.x = position.x - 0.5 * self->bounds.w;
	self->bounds.y = position.y - 0.5 * self->bounds.h;
	self->bounds.z = position.z - 0.5 * self->bounds.d;

	self->color = color;

	self->think = player_think;
	self->update = player_update;
	self->draw = player_draw;
	self->free = player_free;

	self->data = gfc_allocate_array(sizeof(PlayerData), 1);
	if (self->data)
	{
		data = (PlayerData*)self->data;
		data->damage = damage;
		data->walkSpeed = walkSpeed;
		data->runSpeed = runSpeed;
		data->health = health;
		data->healthMax = healthMax;
		data->armor = armor;
		data->armorMax = armorMax;
		data->heat = heat;
		data->heatMax = heatMax;
		data->cameraFollowDistance = cameraFollowDistance;
		data->cameraRotation = cameraRotation;
		data->combo = PCI_NONE;

		data->actions = gfc_action_list_load("defs/actions/player_actions.json");

		inventory_init(&data->inventory);
		inventory_load_data(&data->inventory, "defs/inventory_data.json");
	}
	else
	{
		slog("failed to allocate player data for player");
		entity_free(self);
		return NULL;
	}

	return self;
}

static void player_free(Entity *self)
{
	PlayerData *data;

	if ((!self) || (!self->data)) return;
	data = (PlayerData*)self->data;
	if (data)
	{
		if (data->actions) gfc_action_list_free(data->actions);
		if (&data->inventory)
		{
			inventory_purge_data("defs/inventory_data.json");
			inventory_close(&data->inventory);
		}
		free(data);
	}
	self->data = NULL;
}

static int player_think(Entity *self)
{
	PlayerData *data;
	GFC_Vector3D move = {0};

	if ((!self) || (!self->data)) return 0;
	data = (PlayerData*) self->data;

	// check punching
	data->punch = 0;
	data->special_punch = 0;
	if (data->attack_disabled)
	{
		if (SDL_GetTicks() - data->attack_start > 500)
		{
			data->attack_disabled = 0;
		}
	}

	// check damage boost
	if (data->damage_boost)
	{
		if (SDL_GetTicks() - data->damage_boost_start > 7000)
		{
			data->damage_boost = 0;
		}
	}
	// check speed boost
	if (data->speed_boost)
	{
		if (SDL_GetTicks() - data->speed_boost_start > 5000)
		{
			data->speed_boost = 0;
		}
	}
	// check freeze
	if (data->freeze)
	{
		if (SDL_GetTicks() - data->freeze_start > 750)
		{
			data->freeze = 0;
		}
	}

	// handle player inputs
	player_handle_inputs(self);

	// gravity
	self->velocity.z = -0.125;

	// check freeze
	if (data->freeze) self->velocity = gfc_vector3d(0, 0, 0);

	// collision detection
	if (!entity_move_check(self)) self->velocity = gfc_vector3d(0, 0, 0);

	// handle entity touches for this frame
	player_handle_touches(self);

	// execute an attack
	player_attack(self);

	return 1;
}

static int player_update(Entity *self)
{
	PlayerData *data;
	GFC_Matrix4 *view;
	GFC_Vector3D offset;
	Window *win;

	if ((!self) || (!self->data)) return 0;
	data = (PlayerData*) self->data;

	// update position
	gfc_vector3d_add(self->position, self->position, self->velocity);

	// update bounding box
	self->bounds.x = self->position.x - 0.5 * self->bounds.w;
	self->bounds.y = self->position.y - 0.5 * self->bounds.h;
	self->bounds.z = self->position.z - 0.5 * self->bounds.d;
	//slog("x: %f, y: %f, z: %f", self->bounds.x, self->bounds.y, self->bounds.z);

	// update camera
	offset = gfc_vector3d(0, -1, 0);
	gfc_vector3d_scale(offset, offset, data->cameraFollowDistance);
	gfc_vector3d_rotate_about_x(&offset, data->cameraRotation.y);
	gfc_vector3d_rotate_about_z(&offset, data->cameraRotation.x);
	gfc_vector3d_add(offset, offset, self->position);
	offset.z += 2;
	view = gf3d_vgraphics_get_view_matrix();
	gfc_matrix4_view(
		*view,
		offset,
		self->position,
		gfc_vector3d(0, 0, 1)
	);

	// update hud
	if (data->health < 0) data->health = 0;
	if (data->armor < 0) data->armor = 0;
	if (data->heat < 0) data->heat = 0;

	win = window_find_by_name("hud_menu");
	hud_menu_update_health(win, data->health);
	hud_menu_update_armor(win, data->armor);
	hud_menu_update_heat(win, data->heat);

	return 1;
}

static int player_draw(Entity *self)
{
	GFC_Matrix4 mat = {0};

	if (!self) return 0;

	if (__COLLISION) draw_3d_cube_outline(self->bounds, GFC_COLOR_MAGENTA);

	gfc_matrix4_from_vectors(
		mat,
		self->position,
		self->rotation,
		self->scale);

	model_queue_render(animation_get_frame((int)self->frame), mat, self->color);
	return 1;
}

void player_damage(Entity *self, Uint32 damage)
{
	PlayerData *data;

	if ((!self) || (!self->data) || (self->layer != EL_PLAYER)) return;
	data = (PlayerData*) self->data;

	if (data->armor)
	{
		data->armor -= damage;
		data->health -= (int)(damage/5);
	}
	else data->health -= damage;

	if (data->health < 0) data->health = 0;
}

void player_freeze(Entity *self)
{
	PlayerData *data;

	if ((!self) || !(self->data)) return;
	data = (PlayerData*) self->data;

	if (data->freeze) return;

	data->freeze = 1;
	data->freeze_start = SDL_GetTicks();
}

static void player_punch(Entity *self)
{
	PlayerData *data;
	GFC_Sound *sound;
	GFC_Action *action;

	if ((!self) || !(self->data)) return;
	data = (PlayerData*) self->data;

	action = gfc_action_list_get_action(data->actions, "jab");
	gfc_action_next_frame(action, &self->frame);

	sound = gfc_sound_load("defs/audio/punch.mp3", 0.4, 2);
	gfc_sound_play(sound, 0, 15, -1);
	gfc_sound_free(sound);
}

static void player_cross(Entity *self)
{
	PlayerData *data;
	GFC_Sound *sound;
	GFC_Action *action;

	if ((!self) || !(self->data)) return;
	data = (PlayerData*) self->data;

	action = gfc_action_list_get_action(data->actions, "cross");
	gfc_action_next_frame(action, &self->frame);

	sound = gfc_sound_load("defs/audio/punch.mp3", 0.4, 2);
	gfc_sound_play(sound, 0, 15, -1);
	gfc_sound_free(sound);
}

static void player_hook(Entity *self)
{
	PlayerData *data;
	GFC_Sound *sound;
	GFC_Action *action;

	if ((!self) || !(self->data)) return;
	data = (PlayerData*) self->data;

	action = gfc_action_list_get_action(data->actions, "hook");
	gfc_action_next_frame(action, &self->frame);

	sound = gfc_sound_load("defs/audio/punch.mp3", 0.4, 2);
	gfc_sound_play(sound, 0, 15, -1);
	gfc_sound_free(sound);
}

static void player_kick(Entity *self)
{
	PlayerData *data;
	GFC_Sound *sound;
	GFC_Action *action;

	if ((!self) || !(self->data)) return;
	data = (PlayerData*) self->data;

	action = gfc_action_list_get_action(data->actions, "leftKick");
	gfc_action_next_frame(action, &self->frame);

	sound = gfc_sound_load("defs/audio/punch.mp3", 0.4, 2);
	gfc_sound_play(sound, 0, 15, -1);
	gfc_sound_free(sound);
}

static void player_knee(Entity *self)
{
	PlayerData *data;
	GFC_Sound *sound;
	GFC_Action *action;

	if ((!self) || !(self->data)) return;
	data = (PlayerData*) self->data;

	action = gfc_action_list_get_action(data->actions, "knee");
	gfc_action_next_frame(action, &self->frame);

	sound = gfc_sound_load("defs/audio/punch.mp3", 0.4, 2);
	gfc_sound_play(sound, 0, 15, -1);
	gfc_sound_free(sound);
}

static void player_kick_right(Entity *self)
{
	PlayerData *data;
	GFC_Sound *sound;
	GFC_Action *action;

	if ((!self) || !(self->data)) return;
	data = (PlayerData*) self->data;

	action = gfc_action_list_get_action(data->actions, "rightKick");
	gfc_action_next_frame(action, &self->frame);

	sound = gfc_sound_load("defs/audio/punch.mp3", 0.4, 2);
	gfc_sound_play(sound, 0, 15, -1);
	gfc_sound_free(sound);
}

static void player_special_punch(Entity *self)
{
	PlayerData *data;
	GFC_Sound *sound;
	GFC_Action *action;

	if ((!self) || !(self->data)) return;
	data = (PlayerData*) self->data;

	action = gfc_action_list_get_action(data->actions, "hook");
	gfc_action_next_frame(action, &self->frame);

	sound = gfc_sound_load("defs/audio/punch.mp3", 0.8, 2);
	gfc_sound_play(sound, 0, 30, -1);
	gfc_sound_free(sound);
}

static void player_attack(Entity *self)
{
	PlayerData *data;
	Entity *other = NULL;

	if ((!self) || (!self->data)) return;
	data = (PlayerData*) self->data;

	other = entity_get_closest_monster(self);
	if (other == NULL) return;

	if (data->punch)
	{
		if (data->damage_boost) monster_damage(other, 40);
		else monster_damage(other, 20);
	}
	else if (data->special_punch)
	{
		monster_damage(other, 100);
		data->heat -= 50;
	}
}

static void player_handle_touches(Entity *self)
{
	int i, c;
	Entity *other;
	PlayerData *data;

	if ((!self) || !(self->data)) return;
	data = (PlayerData*) self->data;

	entity_get_touches(self);

	c = gfc_list_get_count(self->touches);
	for (i = 0; i < c; i++)
	{
		other = gfc_list_get_nth(self->touches, i);
		if (!other) continue;

		if (other->layer == EL_MONSTER)
		{
			self->velocity.x = 0;
			self->velocity.y = 0;
		}
		else if (other->layer == EL_ITEM)
		{
			if (gfc_strlcmp(other->name, "pickup_health") == 0)
			{
				if (inventory_add_item(&data->inventory, "health")) entity_free(other);
			}
			else if (gfc_strlcmp(other->name, "pickup_armor") == 0)
			{
				if (inventory_add_item(&data->inventory, "armor")) entity_free(other);
			}
			else if (gfc_strlcmp(other->name, "pickup_damage") == 0)
			{
				if (inventory_add_item(&data->inventory, "damage")) entity_free(other);
			}
			else if (gfc_strlcmp(other->name, "pickup_speed") == 0)
			{
				if (inventory_add_item(&data->inventory, "speed")) entity_free(other);
			}
			else if (gfc_strlcmp(other->name, "pickup_heat") == 0)
			{
				if (inventory_add_item(&data->inventory, "heat")) entity_free(other);
			}
		}
		else if (other->layer == EL_PROJECTILE)
		{
			continue;
		}
		else if (other->layer == EL_WORLD)
		{
			continue;
		}
	}
}

static void player_handle_inputs(Entity *self)
{
	PlayerData *data;
	GFC_Vector3D move = {0};
	GFC_Action *action;

	if ((!self) || (!self->data)) return;
	data = (PlayerData*) self->data;

	// check movement input
	if (gfc_input_command_down("item_up")) move.y += 1;
	if (gfc_input_command_down("item_down")) move.y -= 1;
	if (gfc_input_command_down("item_left")) move.x -= 1;
	if (gfc_input_command_down("item_right")) move.x += 1;

	if (data->combo == PCI_NONE && gfc_vector3d_compare(move, gfc_vector3d(0, 0, 0)))
	{
		action = gfc_action_list_get_action(data->actions, "idle");
		gfc_action_next_frame(action, &self->frame);
	}
	else if (data->combo == PCI_NONE)
	{
		action = gfc_action_list_get_action(data->actions, "walk");
		gfc_action_next_frame(action, &self->frame);
	}

	if (move.x == 1)
	{
		if (move.y == 1) self->rotation = gfc_vector3d(0, 0, 2.355);
		else if (move.y == -1) self->rotation = gfc_vector3d(0, 0, 0.785);
		else self->rotation = gfc_vector3d(0, 0, 1.57);
	}
	else if (move.x == -1)
	{
		if (move.y == 1) self->rotation = gfc_vector3d(0, 0, 3.925);
		else if (move.y == -1) self->rotation = gfc_vector3d(0, 0, 5.495);
		else self->rotation = gfc_vector3d(0, 0, 4.71);
	}
	else
	{
		if (move.y == 1) self->rotation = gfc_vector3d(0, 0, 3.14);
		else if (move.y == -1) self->rotation = gfc_vector3d(0, 0, 0);
	}

	gfc_vector3d_normalize(&move);
	if (data->speed_boost) gfc_vector3d_scale(move, move, 2);
	else gfc_vector3d_scale(move, move, 0.6);
	self->velocity = move;

	// check camera input
	if (gfc_input_command_down("panup"))
	{
		data->cameraRotation.y += 0.03;
		if (data->cameraRotation.y > 0.2) data->cameraRotation.y = 0.2;
	}
	if (gfc_input_command_down("pandown"))
	{
		data->cameraRotation.y -= 0.03;
		if (data->cameraRotation.y < -0.4) data->cameraRotation.y = -0.4;
	}
	if (gfc_input_command_down("panleft")) data->cameraRotation.x += 0.03;
	if (gfc_input_command_down("panright")) data->cameraRotation.x -= 0.03;

	// check item use input
	if (gfc_input_command_down("health"))
	{
		if (inventory_get_item_by_name(&data->inventory, "health"))
		{
			inventory_remove_item(&data->inventory, "health");
			data->health += 75;
			if (data->health > data->healthMax) data->health = data->healthMax;
		}
	}
	if (gfc_input_command_down("armor"))
	{
		if (inventory_get_item_by_name(&data->inventory, "armor"))
		{
			inventory_remove_item(&data->inventory, "armor");
			data->armor += 75;
			if (data->armor > data->armorMax) data->armor = data->armorMax;
		}
	}
	if (gfc_input_command_down("damage"))
	{
		if (inventory_get_item_by_name(&data->inventory, "damage"))
		{
			inventory_remove_item(&data->inventory, "damage");
			data->damage_boost = 1;
			data->damage_boost_start = SDL_GetTicks();
		}
	}
	if (gfc_input_command_down("speed"))
	{
		if (inventory_get_item_by_name(&data->inventory, "speed"))
		{
			inventory_remove_item(&data->inventory, "speed");
			data->speed_boost = 1;
			data->speed_boost_start = SDL_GetTicks();
		}
	}
	if (gfc_input_command_down("heat"))
	{
		if (inventory_get_item_by_name(&data->inventory, "heat"))
		{
			inventory_remove_item(&data->inventory, "heat");
			data->heat += 75;
			if (data->heat > data->heatMax) data->heat = data->heatMax;
		}
	}

	// check attack
	if (gfc_input_command_pressed("punch") && !data->attack_disabled)
	{
		if (SDL_GetTicks() - data->last_combo_input < 400)
		{
			if (data->combo == PCI_JAB) data->combo = PCI_CROSS;
			else if (data->combo == PCI_CROSS) data->combo = PCI_HOOK;
		}
		else data->combo = PCI_JAB;

		data->last_combo_input = SDL_GetTicks();

		if (data->combo == PCI_JAB)
		{
			data->punch = 1;
			player_punch(self);
		}
		else if (data->combo == PCI_CROSS)
		{
			data->punch = 1;
			player_cross(self);
		}
		else if (data->combo == PCI_HOOK)
		{
			data->punch = 1;
			player_hook(self);
		}
	}
	if (gfc_input_command_pressed("kick") && !data->attack_disabled)
	{
		if (SDL_GetTicks() - data->last_combo_input < 400)
		{
			if (data->combo == PCI_LEFTKICK) data->combo = PCI_LEFTKICKCOMBO;
			else if (data->combo == PCI_CROSS) data->combo = PCI_KNEE;
			else if (data->combo == PCI_HOOK) data->combo = PCI_RIGHTKICKCOMBO;
		}
		else data->combo = PCI_LEFTKICK;

		data->last_combo_input = SDL_GetTicks();

		if (data->combo == PCI_LEFTKICK)
		{
			player_kick(self);
			data->punch = 1;
		}
		else if (data->combo == PCI_LEFTKICKCOMBO)
		{
			player_kick_right(self);
			data->punch = 1;
		}
		else if (data->combo == PCI_KNEE)
		{
			player_knee(self);
			data->punch = 1;
		}
		else if (data->combo == PCI_RIGHTKICKCOMBO)
		{
			player_kick_right(self);
			data->punch = 1;
		}
	}

	if (SDL_GetTicks() - data->last_combo_input > 400 || data->combo == PCI_LEFTKICKCOMBO || data->combo == PCI_RIGHTKICKCOMBO)
	{
		data->combo = PCI_NONE;
		data->attack_start = SDL_GetTicks();
		data->attack_disabled;
	}

	if (gfc_input_command_down("special_punch") && data->heat >= 50)
	{
		if (!data->attack_disabled)
		{
			data->attack_start = SDL_GetTicks();
			data->attack_disabled = 1;
			data->special_punch = 1;
			player_special_punch(self);
		}
	}
}