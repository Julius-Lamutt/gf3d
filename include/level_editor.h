#ifndef __LEVEL_EDITOR_H__
#define __LEVEL_EDITOR_H__

#include "level.h"
#include "model.h"

typedef enum
{
	MSS_NONE,
	MSS_ENTITY,
	MSS_ERASE,
	MSS_MAX
} MouseSelectState;

typedef struct
{
	GFC_TextLine	name;
	GFC_Vector3D	position;
	Uint8			id;			/*number corresponding to entity's ent data*/
} LevelEnt;

typedef struct
{
	GFC_TextLine	editorName;
	GFC_TextLine	name;
	Model			*model;
	GFC_Vector3D	scale;
	GFC_Color		color;
} EntData;

typedef struct
{
	Uint32			select;			/**the operation currently selected*/
	float			width;			/**width of the level*/
	float			height;			/**height of the level*/
	GFC_Vector3D	position;		/**current placing position*/
	Uint8			sky;			/**number corresponding to skybox*/
	Uint8			light;			/**number corresponding to lightMap*/
	Uint8			ent;			/**number corresponding to entity*/
	GFC_List		*entData;		/**basic data used for placing entities in editor*/
	GFC_List		*entList;		/**list of entities to place in the level*/
	Model			*skybox;		/**current skybox to be used in editor*/
	Model			*terrain;		/**will always be a rectangular prism :( */
	LightMap		*lightMap;		/**current lighting map to be used in editor*/
} LevelEditor;

/*
* @brief creates a collection of level editor data to be used by the editor menu
* @return NULL on error, a level editor otherwise
*/
LevelEditor *level_editor_new();

/*
* @brief get the width data from the level editor
* @param leveleditor the editor to get the data from
* @return the current level width
*/
float level_editor_get_width(LevelEditor *levelEditor);

/*
* @brief increase the width for the level editor
* @param levelEditor the level editor to modify
*/
void level_editor_increase_width(LevelEditor *levelEditor);

/*
* @brief decrease the width for the level editor
* @param levelEditor the level editor to modify
*/
void level_editor_decrease_width(LevelEditor *levelEditor);

/*
* @brief get the height data from the level editor
* @param levelEditor the editor to get the data from
* @return the current level height
*/
float level_editor_get_height(LevelEditor *levelEditor);

/*
* @brief increase the height for the level editor
* @param levelEditor the level editor to modify
*/
void level_editor_increase_height(LevelEditor *levelEditor);

/*
* @brief decrease the height for the level editor
* @param levelEditor the level editor to modify
*/
void level_editor_decrease_height(LevelEditor *levelEditor);

/*
* @brief get the current skybox from the level editor
* @param levelEditor the editor to get the data from
* @return the current skybox
*/
Uint8 level_editor_get_sky(LevelEditor *levelEditor);

/*
* @brief get the next skybox for the level editor
* @param levelEditor the level editor to modify
*/
void level_editor_next_sky(LevelEditor *levelEditor);

/*
* @brief get the previous skybox for the level editor
* @param levelEditor the level editor to modify
*/
void level_editor_previous_sky(LevelEditor *levelEditor);

/*
* @brief get the current light map from the level editor
* @param levelEditor the editor to get the data from
* @return the current light map
*/
Uint8 level_editor_get_light(LevelEditor *levelEditor);

/*
* @brief get the next light map for the level editor
* @param levelEditor the level editor to modify
*/
void level_editor_next_light(LevelEditor *levelEditor);

/*
* @brief get the previous light map for the level editor
* @param levelEditor the level editor to modify
*/
void level_editor_previous_light(LevelEditor *levelEditor);

/*
* @brief get the ent data from the level editor
* @param levelEditor the editor to get the data from
* @return the entData for the current ent
*/
EntData *level_editor_get_entity(LevelEditor *levelEditor);

/*
* @brief select the next entity for the level editor
* @param leveleditor the level editor to modify
*/
void level_editor_next_entity(LevelEditor *levelEditor);

/*
* @brief select the previous entity for the level editor
* @param levelEditor the level editor to modify
*/
void level_editor_previous_entity(LevelEditor *levelEditor);

/*
* @brief move the current placing position to the left
* @param levelEditor the level editor to modify
*/
void level_editor_pos_left(LevelEditor *levelEditor);

/*
* @brief move the current placing position to the right
* @param levelEditor the level editor to modify
*/
void level_editor_pos_right(LevelEditor *levelEditor);

/*
* @brief move the current placing position backward
* @param levelEditor the level editor to modify
*/
void level_editor_pos_back(LevelEditor *levelEditor);

/*
* @brief move the current placing position forward
* @param levelEditor the level editor to modify
*/
void level_editor_pos_front(LevelEditor *levelEditor);

/*
* @brief move the current placing position downard
* @param levelEditor the level editor to modify
*/
void level_editor_pos_down(LevelEditor *levelEditor);

/*
* @brief move the current placing position upward
* @param levelEditor the level editor to modify
*/
void level_editor_pos_up(LevelEditor *levelEditor);

/*
* @brief change the selected mouse operation
* @param levelEditor the level editor to modify
*/
void level_editor_change_select(LevelEditor *levelEditor, Uint32 select);

/*
* brief add to the level based on the current mouse selection
* @param levelEditor the level editor to add to
*/
void level_editor_apply_select(LevelEditor *levelEditor);

/*
* @brief draw the current level state for the level editor
*/
void level_editor_draw(LevelEditor *levelEditor);

/*
* @brief save a level json file
* @param levelEditor the level editor to get the level information from
*/
void level_editor_save(LevelEditor *level_editor);

/*
* @brief free level editor data
* @param levelEditor the level editor to free
*/
void level_editor_free(LevelEditor *level_editor);

#endif
