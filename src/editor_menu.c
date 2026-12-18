#include "simple_logger.h"

#include "gfc_input.h"

#include "elements.h"
#include "level_editor.h"
#include "editor_menu.h"

typedef struct
{
	Window			*win;		/**<the current window*/
	Uint8			selected;	/**<true if window is currently selected*/
	LevelEditor		*editor;
} EditorMenuData;

extern void game_editor_quit();

static int editor_menu_update(Window *win, GFC_List *updates);
static int editor_menu_draw(Window *win);
static int editor_menu_free(Window *win);

Window *editor_menu()
{
	Window *win;
	EditorMenuData *data;
	win = window_load("defs/menus/editor_menu.json");
	if (!win)
	{
		slog("failed to load editor_menu");
		return NULL;
	}
	win->update = editor_menu_update;
	win->draw = editor_menu_draw;
	win->free = editor_menu_free;
	data = (EditorMenuData*)gfc_allocate_array(sizeof(EditorMenuData), 1);
	win->data = data;
	data->win = win;
	data->selected = 1;
	data->editor = level_editor_new();
	return win;
}

static int editor_menu_update(Window *win, GFC_List *updates)
{
	Element *element;
	EditorMenuData *data;
	int i, c;

	if (!win) return 0;
	if (!updates) return 0;
	data = (EditorMenuData*)win->data;
	if (!data) return 0;

	// update labels/actors
	c = gfc_list_get_count(win->elements);
	for (i = 0; i < c; i++)
	{
		element = gfc_list_get_nth(win->elements, i);
		if (!element) continue;
		if (gfc_strlcmp(element->name, "label_x_val") == 0)
		{
			GFC_TextWord buffer;
			_itoa((int)data->editor->position.x, &buffer, 10);
			element_update_label(element, buffer, NULL);
		}
		else if (gfc_strlcmp(element->name, "label_y_val") == 0)
		{
			GFC_TextWord buffer;
			_itoa((int)data->editor->position.y, &buffer, 10);
			element_update_label(element, buffer, NULL);
		}
		else if (gfc_strlcmp(element->name, "label_z_val") == 0)
		{
			GFC_TextWord buffer;
			_itoa((int)data->editor->position.z, &buffer, 10);
			element_update_label(element, buffer, NULL);
		}
		else if (gfc_strlcmp(element->name, "label_width_val") == 0)
		{
			GFC_TextWord buffer;
			_itoa(level_editor_get_width(data->editor), &buffer, 10);
			element_update_label(element, buffer, NULL);
		}
		else if (gfc_strlcmp(element->name, "label_height_val") == 0)
		{
			GFC_TextWord buffer;
			_itoa(level_editor_get_height(data->editor), &buffer, 10);
			element_update_label(element, buffer, NULL);
		}
		else if (gfc_strlcmp(element->name, "label_entity_val") == 0)
		{
			EntData *entData;

			entData = level_editor_get_entity(data->editor);
			element_update_label(element, entData->editorName, NULL);
		}
		else if (gfc_strlcmp(element->name, "label_mode") == 0)
		{
			GFC_Color color;

			if (data->editor->select == MSS_ENTITY)
			{
				color = GFC_COLOR_GREEN;
				element_update_label(element, "ADD", &color);
			}
			else if (data->editor->select == MSS_ERASE)
			{
				color = GFC_COLOR_MAGENTA;
				element_update_label(element, "DELETE", &color);
			}
		}
	}

	c = gfc_list_get_count(updates);
	for (i = 0; i < c; i++)
	{
		element = gfc_list_get_nth(updates, i);
		if (!element) continue;
		if (gfc_strlcmp(element->name, "button_quit") == 0)
		{
			game_editor_quit();
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_save") == 0)
		{
			//level_save(data->editor->level, "levels/editor.json");
			game_editor_quit();
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_level_left") == 0)
		{
			level_editor_pos_left(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_level_right") == 0)
		{
			level_editor_pos_right(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_level_back") == 0)
		{
			level_editor_pos_back(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_level_front") == 0)
		{
			level_editor_pos_front(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_level_down") == 0)
		{
			level_editor_pos_down(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_level_up") == 0)
		{
			level_editor_pos_up(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_decrease_width") == 0)
		{
			level_editor_decrease_width(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_increase_width") == 0)
		{
			level_editor_increase_width(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_decrease_height") == 0)
		{
			level_editor_decrease_height(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_increase_height") == 0)
		{
			level_editor_increase_height(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_previous_sky") == 0)
		{
			level_editor_previous_sky(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_next_sky") == 0)
		{
			level_editor_next_sky(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_previous_light") == 0)
		{
			level_editor_previous_light(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_next_light") == 0)
		{
			level_editor_next_light(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_previous_entity") == 0)
		{
			level_editor_previous_entity(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_next_entity") == 0)
		{
			level_editor_next_entity(data->editor);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_entity") == 0)
		{
			level_editor_change_select(data->editor, MSS_ENTITY);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_eraser") == 0)
		{
			level_editor_change_select(data->editor, MSS_ERASE);
			return 1;
		}
		else if (gfc_strlcmp(element->name, "button_selection") == 0)
		{
			level_editor_apply_select(data->editor);
			return 1;
		}
	}
	return 1;
}

static int editor_menu_draw(Window *win)
{
	EditorMenuData *data;

	if (!win) return 0;
	if (!win->data) return 0;
	data = win->data;
	return 1;
}

static int editor_menu_free(Window *win)
{
	EditorMenuData *data;

	if ((!win) || (!win->data)) return 0;
	data = (EditorMenuData*) win->data;
	level_editor_free(data->editor);
	free(data);
	return 0;
}

void editor_menu_render_screen(Window *win)
{
	EditorMenuData *data;

	if ((!win) || (!win->data)) return;
	data = (EditorMenuData*) win->data;
	level_editor_draw(data->editor);
}