
LEVEL EDITOR INFO

This simple level editor allows the creator to change the world dimensions, cycle through different skyboxes and lighting maps,
and place any of the supported entities at a selected location.

Components:

   1. Modes: There are two modes, add mode and delete mode, which can be changed by selecting the colored boxes on the right side
      of the screen (green for add, red for delete). If you add an entity at a location where another exists, the old entity will
      be deleted and the new one will be placed.

   2. Dimensions: The length and width of the terrain on which the world resides can be changed using the arrows in the top right
      corner. Note that if the current position is outside the level bounds, it will automatically adjust to the position at the
      new bound location.

   3. Position: The current position can be changed using the arrows for the xyz coordinates on the top left corner. Notice that the
      camera moves as the position changes, allowing the creator to see what they are placing and where.

   4. Skyboxes/Light Maps: The different skyboxes and lighting settings can be cycled using the arrows in the middle-right portion of
      the screen. They are labeled accordingly.

   5. Save Button: Make sure you click this! It saves the file so that it can be tested in the main menu by selecting "load level."
      Moreover, the level can be accessed in your file system by going to gf3d/levels/level_editor.json. You can copy this file, change
      its name, and store for future use.

This editor relies on the entities that it supports. The data for these specific entities can be modified by accessing them in the file
system through the path gf3d/defs/entities. However, it is imperative that you do not change the name of the entity since it is used by
the level editor when placing them.

Enjoy :)