#include "simple_logger.h"

#include "animation.h"

typedef struct
{
	Model	*human1;
	Model	*human2;
	Model	*human3;
	Model	*human4;
} AnimationManager;

static AnimationManager animation_manager = {0};

void animation_init()
{
	animation_manager.human1 = model_load("models/human/human1.model");
	animation_manager.human2 = model_load("models/human/human2.model");
	animation_manager.human3 = model_load("models/human/human3.model");
	animation_manager.human4 = model_load("models/human/human4.model");

	//slog("animation manager initialized");
}

Model *animation_get_frame(int frame)
{
	switch (frame)
	{
		case 1:
			return animation_manager.human1;
		case 2:
			return animation_manager.human2;
		case 3:
			return animation_manager.human3;
		case 4:
			return animation_manager.human4;
		default:
			return animation_manager.human1;
	}
}