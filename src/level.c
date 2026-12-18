#include "simple_logger.h"

#include "gfc_config.h"

#include "gf3d_obj_load.h"

#include "draw_3d.h"
#include "player.h"
#include "item_pickup.h"
#include "monster.h"
#include "level.h"

extern int __COLLISION;

static void level_entity_load(Level *level, SJson *ejson);

Level *level_new()
{
	Level *level;
	level = gfc_allocate_array(sizeof(Level), 1);
	if (!level)
	{
		slog("failed to allocate space for level");
		return NULL;
	}
	return level;
}

Level *level_load(const char *filename)
{
	SJson *json, *ejson;
	const char *str;
	Level *level;

	json = sj_load(filename);
	if (!json)
	{
		slog("failed to open level file %s", filename);
		return NULL;
	}

	level = level_new();
	if (!level)
	{
		slog("failed to make level to load");
		free(json);
		return NULL;
	}

	str = sj_object_get_string(json, "sky");
	if (str)
	{
		level->sky = model_load(str);
		if (level->sky) gfc_line_cpy(level->skyFile, str);
		else
		{
			slog("failed to load skybox for level file %s", filename);
			sj_free(json);
			return NULL;
		}
	}
	else
	{
		slog("failed to find skybox for level file %s", filename);
		sj_free(json);
		return NULL;
	}
	str = sj_object_get_string(json, "terrain");
	if (str)
	{
		level->terrain = model_load(str);
		if (level->terrain) gfc_line_cpy(level->terrainFile, str);
		else
		{
			slog("failed to load terrain for level file %s", filename);
			sj_free(json);
			return NULL;
		}
	}
	else
	{
		slog("failed to find terrain for level file %s", filename);
		sj_free(json);
		return NULL;
	}
	str = sj_object_get_string(json, "lightMap");
	if (str)
	{
		level->lightMap = light_map_load(str);
		if (level->lightMap) gfc_line_cpy(level->lightMapFile, str);
		else
		{
			slog("failed to load light map for level file %s", filename);
			sj_free(json);
			return NULL;
		}
	}
	else
	{
		slog("failed to find light map for level file %s", filename);
		sj_free(json);
		return NULL;
	}
	level->bounds = gfc_box_from_config(sj_object_get_value(json, "bounds"));
	str = sj_object_get_string(json, "bgMusic");
	if (str)
	{
		level->bgMusic = gfc_sound_load_music(str);
		if (level->bgMusic) Mix_PlayMusic(level->bgMusic, -1);
	}
	ejson = sj_object_get_value(json, "entities");
	if (!ejson)
	{
		slog("failed to find list of entities to spawn for level file %s", filename);
		sj_free(json);
		return NULL;
	}
	model_set_light_map(level->lightMap);
	level_entity_load(level, ejson);
	sj_free(json);
	return level;
}

static void level_entity_load(Level *level, SJson *ejson)
{
	int i, c;
	GFC_Vector3D position;
	SJson *object;

	if (!level) return;
	if (!ejson) return;

	c = sj_array_get_count(ejson);
	for (i = 0; i < c; i++)
	{
		const char *name;

		object = sj_array_get_nth(ejson, i);
		if (!object) continue;

		name = sj_object_get_string(object, "name");
		if (!name)
		{
			slog("failed to find name for entity at index %d", i);
			continue;
		}
		if (!sj_object_get_vector3d(object, "position", &position))
		{
			slog("failed to find position for entity at index %d", i);
			continue;
		}

		if (strncmp("player", name, 6) == 0) player_spawn(name, position);
		else if (strncmp("pickup", name, 6) == 0) item_pickup_spawn(name, position);
		else if (strncmp("monster", name, 7) == 0) monster_spawn(name, position);
		else
		{
			slog("invalid name for entity at index %d", i);
			continue;
		}
	}
}

void level_free(Level *level)
{
	if (!level) return;

	if (level->sky) model_free(level->sky);
	if (level->terrain) model_free(level->terrain);
	if (level->lightMap)
	{
		model_remove_light_map();
		free(level->lightMap);
	}
	if (level->bgMusic)
	{
		Mix_HaltMusic();
		Mix_FreeMusic(level->bgMusic);
	}
	free(level);
}

void level_draw(Level *level)
{
	GFC_Matrix4 mat, mat2;

	if (!level) return;

	if (__COLLISION) draw_3d_cube_outline(level->bounds, GFC_COLOR_MAGENTA);

	gfc_matrix4_identity(mat);
	gfc_matrix4_from_vectors(
		mat2,
		gfc_vector3d(0, 0, 0),
		gfc_vector3d(0, 0, 0),
		gfc_vector3d(level->bounds.w/2, level->bounds.h/2, 1)
	);
	model_queue_render(level->sky, mat, GFC_COLOR_WHITE);
	model_queue_render(level->terrain, mat2, gfc_color8(120, 120, 120, 255));
}

Uint8 level_line_test(Level *level, GFC_Edge3D edge, GFC_Vector3D *contact)
{
	MeshPrimitive *prim;
	GFC_Triangle3D t;
	GFC_Vector4D vec4;
	GFC_Vector3D out = {-1};
	GFC_Matrix4 mat;
	int i, j, c;

	if ((!level) || (!level->terrain->mesh) || (!level->sky->mesh)) return 0;

	c = gfc_list_count(level->terrain->mesh->primitives);
	for (i = 0; i < c; i++)
	{
		prim = gfc_list_get_nth(level->terrain->mesh->primitives, i);
		if (!prim) continue;
		if (!prim->objData) continue;
		for (j = 0; j < prim->objData->face_count; j++)
		{
			t.a = prim->objData->faceVertices[prim->objData->outFace[j].verts[0]].vertex;
			t.b = prim->objData->faceVertices[prim->objData->outFace[j].verts[1]].vertex;
			t.c = prim->objData->faceVertices[prim->objData->outFace[j].verts[2]].vertex;

			// apply transformations to triangle to match transformations to mesh
			gfc_matrix4_from_vectors(
				mat,
				gfc_vector3d(0, 0, 0),
				gfc_vector3d(0, 0, 0),
				gfc_vector3d(100, 100, 1)
			);

			gfc_matrix4_v_multiply(&vec4, gfc_vector3dw(t.a, 1.0), mat);
			gfc_vector3d_copy(t.a, vec4);

			gfc_matrix4_v_multiply(&vec4, gfc_vector3dw(t.b, 1.0), mat);
			gfc_vector3d_copy(t.b, vec4);

			gfc_matrix4_v_multiply(&vec4, gfc_vector3dw(t.c, 1.0), mat);
			gfc_vector3d_copy(t.c, vec4);

			if (gfc_triangle_edge_test(edge, t, &out))
			{
				if (contact) *contact = out;
				return 1;
			}
		}
	}
	return 0;
}

Uint8 level_bounds_test(Level *level, GFC_Box aabb)
{
	if (!level) return 0;

	if (aabb.x < level->bounds.x) return 1;
	if (aabb.y < level->bounds.y) return 1;
	if (aabb.z < level->bounds.z) return 1;

	if (aabb.x + aabb.w > level->bounds.x + level->bounds.w) return 1;
	if (aabb.y + aabb.h > level->bounds.y + level->bounds.h) return 1;
	if (aabb.z + aabb.d > level->bounds.z + level->bounds.d) return 1;

	return 0;
}