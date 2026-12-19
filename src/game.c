#include <SDL.h>            

#include "simple_json.h"
#include "simple_logger.h"

#include "gfc_input.h"
#include "gfc_config_def.h"
#include "gfc_vector.h"
#include "gfc_matrix.h"
#include "gfc_audio.h"
#include "gfc_string.h"
#include "gfc_actions.h"

#include "gf2d_sprite.h"
#include "gf2d_font.h"
#include "gf2d_actor.h"
#include "gf2d_mouse.h"

#include "gf3d_vgraphics.h"
#include "gf3d_pipeline.h"
#include "gf3d_swapchain.h"
#include "gf3d_mesh.h"

#include "window_system.h"
#include "main_menu.h"
#include "editor_menu.h"
#include "hud_menu.h"

#include "animation.h"
#include "light.h"
#include "items.h"
#include "model.h"
#include "emitter.h"
#include "draw_2d.h"
#include "draw_3d.h"
#include "level.h"
#include "entity.h"
#include "player.h"
#include "item_pickup.h"
#include "monster.h"
#include "ai.h"

extern int __DEBUG;
extern int __COLLISION;

void game_exit();
void game_start();
void game_load();
void game_quit();
void game_editor_start();
void game_editor_quit();

static int _done = 0;
static int _game = 0;
static Uint32 frame_delay = 33;
static float fps = 0;
static Window *mainMenu = NULL, *editorMenu = NULL, *hudMenu = NULL;
static Mix_Music *menuMusic;
static Level *level;

static void parse_arguments(int argc,char *argv[]);
static void game_frame_delay();

void game_exit()
{
    _done = 1;
}

void game_start()
{
    if (_game == 1) return;

    _game = 1;
    window_free(mainMenu);
    mainMenu = NULL;
    hudMenu = hud_menu();
    level = level_load("levels/level_demo.json");
    entity_system_set_level(level);
    ai_init();
    ai_set_player(entity_get_player());
}

void game_load()
{
    if (_game == 1) return;

    _game = 1;
    window_free(mainMenu);
    mainMenu = NULL;
    hudMenu = hud_menu();
    level = level_load("levels/level_editor.json");
    entity_system_set_level(level);
    ai_init();
    ai_set_player(entity_get_player());
}

void game_quit()
{
    if (_game == 0) return;

    _game = 0;
    window_free(hudMenu);
    hudMenu = NULL;
    mainMenu = main_menu();
    entity_system_clear(NULL);
    ai_cleanup();
    level_free(level);
    level = NULL;
    Mix_PlayMusic(menuMusic, -1);
}

void game_editor_start()
{
    window_free(mainMenu);
    mainMenu = NULL;
    editorMenu = editor_menu();

    return;
}

void game_editor_quit()
{
    window_free(editorMenu);
    editorMenu = NULL;
    mainMenu = main_menu();

    return;
}

int main(int argc,char *argv[])
{
    // initializtion    
    parse_arguments(argc,argv);
    init_logger("gf3d.log",0);
    slog("gf3d begin");

    // gfc init
    gfc_input_init("config/input.cfg");
    gfc_config_def_init();
    gfc_action_init(1024);
    gfc_sound_init_config("config/audio.cfg");

    // gf3d init
    gf3d_mesh_init(2000);
    gf3d_vgraphics_init("config/setup.cfg");
    gf2d_font_init("config/font.cfg");
    gf2d_actor_init(1000);

    // resource manager init
    animation_init();
    draw_2d_init();
    draw_3d_init();
    window_system_init(64);
    emitter_init(40);
    entity_system_init(1024);
    items_init("defs/items.json");
    
    // game init
    srand(SDL_GetTicks());
    slog_sync();
    gf2d_mouse_load("actors/mouse.actor");

    // main menu
    mainMenu = main_menu();
    menuMusic = gfc_sound_load_music("defs/audio/music/music2.mp3");
    Mix_PlayMusic(menuMusic, -1);

    // main game loop    
    while(!_done)
    {
        // UI updates
        window_system_update();
        gfc_input_update();
        gf2d_mouse_update();
        gf2d_font_update();

        // entity updates
        if (_game)
        {
            ai_update();
            entity_system_think();
            entity_system_update();
        }

        // particle updates
        particles_system_update();

        //camera updates
        gf3d_vgraphics_render_start();
            
            //3D draws
            if (_game)
            {
                level_draw(level);
                entity_system_draw();
                particles_system_draw();
            }

            if (editorMenu) editor_menu_render_screen(editorMenu);

            //2D draws
            window_system_draw();
            gf2d_mouse_draw();

        gf3d_vgraphics_render_end();

        if (gfc_input_command_down("quit")) game_quit(); // return to main menu
        if (gfc_input_command_down("exit"))_done = 1; // exit condition
        game_frame_delay();
    }    
    vkDeviceWaitIdle(gf3d_vgraphics_get_default_logical_device());    
    //cleanup
    slog("gf3d program end");
    exit(0);
    slog_sync();
    Mix_FreeMusic(menuMusic);
    return 0;
}

void parse_arguments(int argc, char *argv[])
{
    int a;

    for (a = 1; a < argc; a++)
    {
        if (strcmp(argv[a], "--debug") == 0) __DEBUG = 1;
        else if (strcmp(argv[a], "--collision") == 0) __COLLISION = 1;
    }
}

void game_frame_delay()
{
    Uint32 diff;
    static Uint32 now;
    static Uint32 then;
    then = now;
    slog_sync();// make sure logs get written when we have time to write it
    now = SDL_GetTicks();
    diff = (now - then);
    if (diff < frame_delay)
    {
        SDL_Delay(frame_delay - diff);
    }
    fps = 1000.0/MAX(SDL_GetTicks() - then,0.001);
    //slog("fps: %f",fps);
}
/*eol@eof*/
