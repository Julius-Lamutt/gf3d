#ifndef __ANIMATION_H__
#define __ANIMATION_H__

#include "model.h"

/**
* @brief initialize the animation file
*/
void animation_init();

/**
* @brief get the model needed for the current animation frame (uses models/human obj files)
* @return a human model
*/
Model *animation_get_frame(int frame);

#endif
