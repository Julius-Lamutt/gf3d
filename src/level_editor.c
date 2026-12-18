#include "simple_logger.h"

#include "gfc_config.h"

#include "gf3d_vgraphics.h"

#include "level_editor.h"

static GFC_List *level_editor_ent_data_load();
static void level_editor_add_entity(LevelEditor *levelEditor, EntData *data);
static void level_editor_erase_entity(LevelEditor *levelEditor);
static void level_editor_update_camera(LevelEditor *levelEditor);

GFC_List *level_editor_ent_data_load()
{
	int i, c;
	SJson *json, *array, *ejson;
	GFC_List *entData;
	Model *model;
	GFC_Vector3D scale;
	GFC_Color color;

	json = sj_load("defs/ent_data.json");
	if (!json)
	{
		slog("failed to find file containing entity data");
		return NULL;
	}
	array = sj_object_get_value(json, "entities");
	if (!array)
	{
		slog("failed to find ent data array in ent_data file");
		sj_free(json);
		return NULL;
	}
	entData = gfc_list_new();
	if (!entData)
	{
		slog("failed to allocate a gfc_list for ent data");
		sj_free(json);
		return NULL;
	}

	c = sj_array_get_count(array);
	for (i = 0; i < c; i++)
	{
		EntData *data;
		const char *str1, *str2, *str3;

		ejson = sj_array_get_nth(array, i);
		if (!ejson) continue;

		str1 = sj_object_get_string(ejson, "editorName");
		if (!str1)
		{
			slog("failed to find editor name for index %d of ent_data", i);
			continue;
		}
		str2 = sj_object_get_string(ejson, "name");
		if (!str2)
		{
			slog("failed to find name for index %d of ent_data", i);
			continue;
		}
		str3 = sj_object_get_string(ejson, "model");
		if (!str3)
		{
			slog("failed to locate model for index %d of ent_data", i);
			continue;
		}
		model = model_load(str3);
		if (!model)
		{
			slog("failed to load model for index %d of ent_data", i);
			continue;
		}
		if (!sj_object_get_vector3d(ejson, "scale", &scale))
		{
			slog("failed to locate scale data for index %d of ent_data", i);
			model_free(model);
			continue;
		}
		if (!sj_object_get_color_value(ejson, "color", &color)) color = GFC_COLOR_WHITE;

		data = gfc_allocate_array(sizeof(EntData), 1);
		if (!data)
		{
			slog("failed to allocate memory for ent_data at index %d", i);
			model_free(model);
			return NULL;
		}
		gfc_line_cpy(data->editorName, str1);
		gfc_line_cpy(data->name, str2);
		data->model = model;
		data->scale = scale;
		data->color = color;
		gfc_list_append(entData, data);
	}
	return entData;
}

LevelEditor *level_editor_new()
{
	LevelEditor *levelEditor;
	GFC_List *entData, *entList;
	Model *skybox, *terrain;
	LightMap *lightMap;

	levelEditor = gfc_allocate_array(sizeof(LevelEditor), 1);
	if (!levelEditor)
	{
		slog("failed to allocate memory for level editor");
		return NULL;
	}
	entData = level_editor_ent_data_load();
	if (!entData)
	{
		slog("failed to get entData for level editor");
		return NULL;
	}
	entList = gfc_list_new();
	if (!entList)
	{
		slog("failed to allocare a gfc_list for entList");
		return NULL;
	}
	skybox = model_load("models/skyboxes/sky1.model");
	if (!skybox)
	{
		slog("failed to load skybox for level editor");
		return NULL;
	}
	terrain = model_load("models/cube.model");
	if (!terrain)
	{
		slog("failed to load terrain for level editor");
		return NULL;
	}
	lightMap = light_map_load("defs/light_maps/map1.json");
	if (!lightMap)
	{
		slog("failed to load light map for level editor");
		return NULL;
	}
	model_set_light_map(lightMap);

	// set defaults
	levelEditor->select = MSS_ENTITY;
	levelEditor->width = levelEditor->height = 50;
	levelEditor->position = gfc_vector3d(0, 0, 5);
	levelEditor->sky = 1;
	levelEditor->light = 1;
	levelEditor->ent = 0;

	levelEditor->entData = entData;
	levelEditor->entList = entList;	
	levelEditor->skybox = skybox;
	levelEditor->terrain = terrain;
	levelEditor->lightMap = lightMap;
	level_editor_update_camera(levelEditor);
	return levelEditor;
}

float level_editor_get_width(LevelEditor *levelEditor)
{
	if (!levelEditor) return -1;
	return levelEditor->width;
}

void level_editor_increase_width(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	if (!(levelEditor->width >= 500)) levelEditor->width += 10;
}

void level_editor_decrease_width(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	if (!(levelEditor->width <= 50)) levelEditor->width -= 10;
	if (abs(levelEditor->position.x) > levelEditor->width/2)
	{
		if (levelEditor->position.x < 0) levelEditor->position.x = -levelEditor->width/2;
		else if (levelEditor->position.x > 0) levelEditor->position.x = levelEditor->width/2;
		level_editor_update_camera(levelEditor);
	}
}

float level_editor_get_height(LevelEditor* levelEditor)
{
	if (!levelEditor) return -1;
	return levelEditor->height;
}

void level_editor_increase_height(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	if (!(levelEditor->height >= 500)) levelEditor->height += 10;
}

void level_editor_decrease_height(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	if (!(levelEditor->height <= 50)) levelEditor->height -= 10;
	if (abs(levelEditor->position.y) > levelEditor->height/2)
	{
		if (levelEditor->position.y < 0) levelEditor->position.y = -levelEditor->height/2;
		else if (levelEditor->position.y > 0) levelEditor->position.y = levelEditor->height/2;
		level_editor_update_camera(levelEditor);
	}
}

Uint8 level_editor_get_sky(LevelEditor *levelEditor)
{
	if (!levelEditor) return 0;
	return levelEditor->sky;
}

void level_editor_next_sky(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	if (levelEditor->sky >= 2) levelEditor->sky = 1;
	else levelEditor->sky++;

	if (levelEditor->sky == 1) levelEditor->skybox = model_load("models/skyboxes/sky1.model");
	else if (levelEditor->sky == 2) levelEditor->skybox = model_load("models/skyboxes/sky2.model");
}

void level_editor_previous_sky(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	if (levelEditor->sky <= 1) levelEditor->sky = 2;
	else levelEditor->sky--;

	if (levelEditor->sky == 1) levelEditor->skybox = model_load("models/skyboxes/sky1.model");
	else if (levelEditor->sky == 2) levelEditor->skybox = model_load("models/skyboxes/sky2.model");
}

Uint8 level_editor_get_light(LevelEditor *levelEditor)
{
	if (!levelEditor) return 0;
	return levelEditor->light;
}

void level_editor_next_light(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	if (levelEditor->light >= 5) levelEditor->light = 1;
	else levelEditor->light++;

	if (levelEditor->light == 1) levelEditor->lightMap = light_map_load("defs/light_maps/map1.json");
	else if (levelEditor->light == 2) levelEditor->lightMap = light_map_load("defs/light_maps/map2.json");
	else if (levelEditor->light == 3) levelEditor->lightMap = light_map_load("defs/light_maps/map3.json");
	else if (levelEditor->light == 4) levelEditor->lightMap = light_map_load("defs/light_maps/map4.json");
	else if (levelEditor->light == 5) levelEditor->lightMap = light_map_load("defs/light_maps/map5.json");

	model_set_light_map(levelEditor->lightMap);
}

void level_editor_previous_light(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	if (levelEditor->light <= 1) levelEditor->light = 5;
	else levelEditor->light--;

	if (levelEditor->light == 1) levelEditor->lightMap = light_map_load("defs/light_maps/map1.json");
	else if (levelEditor->light == 2) levelEditor->lightMap = light_map_load("defs/light_maps/map2.json");
	else if (levelEditor->light == 3) levelEditor->lightMap = light_map_load("defs/light_maps/map3.json");
	else if (levelEditor->light == 4) levelEditor->lightMap = light_map_load("defs/light_maps/map4.json");
	else if (levelEditor->light == 5) levelEditor->lightMap = light_map_load("defs/light_maps/map5.json");

	model_set_light_map(levelEditor->lightMap);
}

EntData *level_editor_get_entity(LevelEditor *levelEditor)
{
	EntData *data;

	if (!levelEditor || !levelEditor->entData) return NULL;

	data = gfc_list_get_nth(levelEditor->entData, levelEditor->ent);
	if (!data)
	{
		slog("failed to get current ent data");
		return NULL;
	}
	return data;
}

void level_editor_next_entity(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	if (!(levelEditor->ent >= gfc_list_get_count(levelEditor->entData) - 1)) levelEditor->ent++;
	else levelEditor->ent = 0;
}

void level_editor_previous_entity(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	if (!(levelEditor->ent <= 0)) levelEditor->ent--;
	else levelEditor->ent = gfc_list_get_count(levelEditor->entData) - 1;
}

void level_editor_pos_left(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	levelEditor->position.x -= 5;
	if (abs(levelEditor->position.x) > levelEditor->width/2) levelEditor->position.x = -levelEditor->width/2;
	level_editor_update_camera(levelEditor);
}

void level_editor_pos_right(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	levelEditor->position.x += 5;
	if (abs(levelEditor->position.x) > levelEditor->width/2) levelEditor->position.x = levelEditor->width/2;
	level_editor_update_camera(levelEditor);
}

void level_editor_pos_back(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	levelEditor->position.y -= 5;
	if (abs(levelEditor->position.y) > levelEditor->height/2) levelEditor->position.y = -levelEditor->height/2;
	level_editor_update_camera(levelEditor);
}

void level_editor_pos_front(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	levelEditor->position.y += 5;
	if (abs(levelEditor->position.y) > levelEditor->height/2) levelEditor->position.y = levelEditor->height/2;
	level_editor_update_camera(levelEditor);
}

void level_editor_pos_down(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	levelEditor->position.z -= 5;
	if (abs(levelEditor->position.z) > 40) levelEditor->position.z = -40;
	level_editor_update_camera(levelEditor);
}

void level_editor_pos_up(LevelEditor *levelEditor)
{
	if (!levelEditor) return;
	levelEditor->position.z += 5;
	if (abs(levelEditor->position.z) > 40) levelEditor->position.z = 40;
	level_editor_update_camera(levelEditor);
}

static void level_editor_update_camera(LevelEditor *levelEditor)
{
	GFC_Matrix4 *view;

	view = gf3d_vgraphics_get_view_matrix();
	gfc_matrix4_view(
		*view,
		gfc_vector3d(levelEditor->position.x, levelEditor->position.y - 10, levelEditor->position.z + 3),
		levelEditor->position,
		gfc_vector3d(0, 0, 1)
	);
}

void level_editor_change_select(LevelEditor *levelEditor, Uint32 select)
{
	if (!levelEditor) return;
	if (!(select < MSS_NONE) && !(select > MSS_MAX - 1))
	{
		levelEditor->select = select;
	}
}

void level_editor_apply_select(LevelEditor *levelEditor)
{
	EntData *data;

	if (!levelEditor) return;

	switch (levelEditor->select)
	{
	case MSS_NONE:
		return;

	case MSS_ENTITY:
		data = gfc_list_get_nth(levelEditor->entData, levelEditor->ent);
		level_editor_add_entity(levelEditor, data);
		break;

	case MSS_ERASE:
		level_editor_erase_entity(levelEditor);
		break;
	}
}

static void level_editor_add_entity(LevelEditor *levelEditor, EntData *data)
{
	LevelEnt *ent;

	if (!levelEditor || !data) return;

	ent = gfc_allocate_array(sizeof(LevelEnt), 1);
	if (!ent)
	{
		slog("failed to allocate space for addition ent in entList");
		return;
	}
	gfc_line_cpy(ent->name, data->name);
	ent->position = levelEditor->position;
	ent->id = levelEditor->ent;

	level_editor_erase_entity(levelEditor);
	gfc_list_append(levelEditor->entList, ent);
}

static void level_editor_erase_entity(LevelEditor *levelEditor)
{
	int i, c;
	LevelEnt *ent;

	if (!levelEditor) return;

	c = gfc_list_get_count(levelEditor->entList);
	for (i = 0; i < c; i++)
	{
		ent = gfc_list_get_nth(levelEditor->entList, i);
		if (!ent) continue;
		if (gfc_vector3d_compare(ent->position, levelEditor->position))
		{
			gfc_list_delete_nth(levelEditor->entList, i);
		}
	}
}

void level_editor_draw(LevelEditor *levelEditor)
{
	int i, c;
	GFC_Matrix4 mat, mat2, mat3;
	LevelEnt *ent;
	EntData *data;

	if (!levelEditor || !levelEditor->entList) return;

	// skybox/terrain
	gfc_matrix4_identity(mat);
	gfc_matrix4_from_vectors(
		mat2,
		gfc_vector3d(0, 0, 0),
		gfc_vector3d(0, 0, 0),
		gfc_vector3d(levelEditor->width/2, levelEditor->height/2, 1)
	);
	model_queue_render(levelEditor->skybox, mat, GFC_COLOR_WHITE);
	model_queue_render(levelEditor->terrain, mat2, gfc_color8(120, 120, 120, 255));

	// entities
	c = gfc_list_get_count(levelEditor->entList);
	for (i = 0; i < c; i++)
	{
		ent = gfc_list_get_nth(levelEditor->entList, i);
		if (!ent) continue;

		data = gfc_list_get_nth(levelEditor->entData, ent->id);
		if (!data) return;

		gfc_matrix4_from_vectors(
			mat3,
			ent->position,
			gfc_vector3d(0, 0, 0),
			data->scale);

		model_queue_render(data->model, mat3, data->color);
	}
}

void level_editor_save(LevelEditor *levelEditor)
{
	int i, c;
	SJson *json, *array, *ejson, *temp, *box, *vec1, *vec2, *vec3;
	LevelEnt *ent;

	if (!levelEditor || !levelEditor->entList) return;

	json = sj_object_new();
	box = sj_object_new();

	// skybox
	temp = sj_new_str(levelEditor->skybox->filename);
	sj_object_insert(json, "sky", temp);

	// terrain (once again, always a cube :[
	temp = sj_new_str("models/cube.model");
	sj_object_insert(json, "terrain", temp);

	// gfc_box to json, this is a SLOG ( get it? :] )
	vec1 = sj_array_new();
	temp = sj_new_int(-levelEditor->width/2);
	sj_array_append(vec1, temp);
	temp = sj_new_int(-levelEditor->height/2);
	sj_array_append(vec1, temp);
	temp = sj_new_int(-40);
	sj_array_append(vec1, temp);
	sj_object_insert(box, "m", vec1);

	vec2 = sj_array_new();
	temp = sj_new_int(levelEditor->width);
	sj_array_append(vec2, temp);
	temp = sj_new_int(levelEditor->height);
	sj_array_append(vec2, temp);
	temp = sj_new_int(80);
	sj_array_append(vec2, temp);
	sj_object_insert(box, "s", vec2);

	sj_object_insert(json, "bounds", box);

	// background music
	temp = sj_new_str("defs/audio/music/music1.mp3");
	sj_object_insert(json, "bgMusic", temp);

	// light map
	if (levelEditor->light == 1) temp = sj_new_str("defs/light_maps/map1.json");
	else if (levelEditor->light == 2) temp = sj_new_str("defs/light_maps/map2.json");
	else if (levelEditor->light == 3) temp = sj_new_str("defs/light_maps/map3.json");
	else if (levelEditor->light == 4) temp = sj_new_str("defs/light_maps/map4.json");
	else if (levelEditor->light == 5) temp = sj_new_str("defs/light_maps/map5.json");
	sj_object_insert(json, "lightMap", temp);

	// entity array
	array = sj_array_new();
	c = gfc_list_get_count(levelEditor->entList);
	for (i = 0; i < c; i++)
	{
		ent = gfc_list_get_nth(levelEditor->entList, i);
		if (!ent) continue;

		ejson = sj_object_new();

		temp = sj_new_str(ent->name);
		sj_object_insert(ejson, "name", temp);

		vec3 = sj_array_new();
		temp = sj_new_int(ent->position.x);
		sj_array_append(vec3, temp);
		temp = sj_new_int(ent->position.y);
		sj_array_append(vec3, temp);
		temp = sj_new_int(ent->position.z);
		sj_array_append(vec3, temp);
		sj_object_insert(ejson, "position", vec3);

		sj_array_append(array, ejson);
	}
	sj_object_insert(json, "entities", array);

	// save file to editor world file
	sj_save(json, "levels/level_editor.json");
	sj_free(json);
}

void level_editor_free(LevelEditor *levelEditor)
{
	if (!levelEditor) return;

	if (levelEditor->entData)
	{
		gfc_list_foreach(levelEditor->entData, (gfc_work_func*)free);
		gfc_list_delete(levelEditor->entData);
	}
	if (levelEditor->entList)
	{
		gfc_list_foreach(levelEditor->entList, (gfc_work_func*)free);
		gfc_list_delete(levelEditor->entList);
	}
	if (levelEditor->skybox) model_free(levelEditor->skybox);
	if (levelEditor->terrain) model_free(levelEditor->terrain);
	if (levelEditor->lightMap) free(levelEditor->lightMap);
	free(levelEditor);
}