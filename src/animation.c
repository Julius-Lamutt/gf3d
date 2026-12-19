#include "simple_logger.h"

#include "animation.h"

typedef struct
{
	Model	*human1;
	Model	*human2;
	Model	*human3;
	Model	*human4;
	Model	*human5;
	Model	*human6;
	Model	*human7;
	Model	*human8;
	Model	*human9;
	Model	*human10;
	Model	*human11;
	Model	*human12;
	Model	*human13;
	Model	*human14;
	Model	*human15;
	Model	*human16;
	Model	*human17;
	Model	*human18;
	Model	*human19;
	Model	*human20;
	Model	*human21;
	Model	*human22;
	Model	*human23;
	Model	*human24;
	Model	*human25;
} AnimationManager;

static AnimationManager animation_manager = {0};

void animation_init()
{
	animation_manager.human1 = model_load("models/human/human1.model");
	animation_manager.human2 = model_load("models/human/human2.model");
	animation_manager.human3 = model_load("models/human/human3.model");
	animation_manager.human4 = model_load("models/human/human4.model");
	animation_manager.human5 = model_load("models/human/human5.model");
	animation_manager.human6 = model_load("models/human/human6.model");
	animation_manager.human7 = model_load("models/human/human7.model");
	animation_manager.human8 = model_load("models/human/human8.model");
	animation_manager.human9 = model_load("models/human/human9.model");
	animation_manager.human10 = model_load("models/human/human10.model");
	animation_manager.human11 = model_load("models/human/human11.model");
	animation_manager.human12 = model_load("models/human/human12.model");
	animation_manager.human13 = model_load("models/human/human13.model");
	animation_manager.human14 = model_load("models/human/human14.model");
	animation_manager.human15 = model_load("models/human/human15.model");
	animation_manager.human16 = model_load("models/human/human16.model");
	animation_manager.human17 = model_load("models/human/human17.model");
	animation_manager.human18 = model_load("models/human/human18.model");
	animation_manager.human19 = model_load("models/human/human19.model");
	animation_manager.human20 = model_load("models/human/human20.model");
	animation_manager.human21 = model_load("models/human/human21.model");
	animation_manager.human22 = model_load("models/human/human22.model");
	animation_manager.human23 = model_load("models/human/human23.model");
	animation_manager.human24 = model_load("models/human/human24.model");
	animation_manager.human25 = model_load("models/human/human25.model");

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
		case 5:
			return animation_manager.human5;
		case 6:
			return animation_manager.human6;
		case 7:
			return animation_manager.human7;
		case 8:
			return animation_manager.human8;
		case 9:
			return animation_manager.human9;
		case 10:
			return animation_manager.human10;
		case 11:
			return animation_manager.human11;
		case 12:
			return animation_manager.human12;
		case 13:
			return animation_manager.human13;
		case 14:
			return animation_manager.human14;
		case 15:
			return animation_manager.human15;
		case 16:
			return animation_manager.human16;
		case 17:
			return animation_manager.human17;
		case 18:
			return animation_manager.human18;
		case 19:
			return animation_manager.human19;
		case 20:
			return animation_manager.human20;
		case 21:
			return animation_manager.human21;
		case 22:
			return animation_manager.human22;
		case 23:
			return animation_manager.human23;
		case 24:
			return animation_manager.human24;
		case 25:
			return animation_manager.human25;
		default:
			return animation_manager.human1;
	}
}