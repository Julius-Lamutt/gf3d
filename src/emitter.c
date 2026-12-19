#include <string.h>

#include "gfc_config.h"

#include "simple_logger.h"

#include "emitter.h"

typedef struct
{
	Emitter		*emitterList;
	Uint32		emitterMax;
} EmitterManager;

static EmitterManager emitter_manager = {0};

static void emitter_close();

void emitter_init(Uint32 emitterMax)
{
	if (emitter_manager.emitterMax != 0)
	{
		slog("emitter manager is already initialized!");
		return;
	}
	if (emitterMax == 0)
	{
		slog("cannot initialize emitter manager with 0 emitters!");
		return;
	}
	emitter_manager.emitterMax = emitterMax;

	emitter_manager.emitterList = (Emitter *)gfc_allocate_array(sizeof(Emitter), emitterMax);
	if (!emitter_manager.emitterList)
	{
		slog("failed to allocate list of emitters");
		return;
	}

	slog("emitter manager initialized");
	atexit(emitter_close);
}

static void emitter_close()
{
	int i;

	if (!emitter_manager.emitterList) return;

	for (i = 0; i < emitter_manager.emitterMax; i++)
	{
		if (emitter_manager.emitterList[i]._inuse) emitter_free(&emitter_manager.emitterList[i]);
	}
	free(emitter_manager.emitterList);
	memset(&emitter_manager, 0, sizeof(EmitterManager));
	slog("emitter manager closed");
}

Emitter *emitter_new()
{
	int i;

	for (i = 0; i < emitter_manager.emitterMax; i++)
	{
		if (emitter_manager.emitterList[i]._inuse) continue;

		memset(&emitter_manager.emitterList[i], 0, sizeof(Emitter));
		return &emitter_manager.emitterList[i];
	}
	slog("no more available emitters");
	return NULL;
}

Emitter *emitter_load(const char *filename)
{
	int i, c;
	SJson *json, *ejson, *array, *pjson;
	GFC_List *particlesList;
	Emitter *emitter;

	json = sj_load(filename);
	if (!json)
	{
		slog("failed to load emitter file '%s'", filename);
		return NULL;
	}
	ejson = sj_object_get_value(json, "emitter");
	if (!ejson)
	{
		sj_free(json);
		slog("failed to find emitter object for emitter '%s'", filename);
		return NULL;
	}
	array = sj_object_get_value(ejson, "particlesList");
	if (!array)
	{
		sj_free(json);
		slog("failed to find particles list data for emitter '%s'", filename);
		return NULL;
	}
	particlesList = gfc_list_new();
	if (!particlesList)
	{
		sj_free(json);
		slog("failed to allocate memory for particles list for emitter '%s'", filename);
		return NULL;
	}
	c = sj_array_get_count(array);
	for (i = 0; i < c; i++)
	{
		Particles *particles;
		GFC_Vector3D position;
		const char *str;

		pjson = sj_array_get_nth(array, i);
		if (!pjson)
		{
			slog("failed to find particle group data for index %d of particles list for emitter '%s'", i, filename);
			continue;
		}
		if (!sj_object_get_vector3d(pjson, "position", &position))
		{
			slog("failed to find position data for index %d of particles list for emitter '%s'", i, filename);
			continue;
		}
		str = sj_object_get_value_as_string(pjson, "particles");
		if (!str)
		{
			slog("failed to find filename data for index %d of particles list for emitter '%s'", i, filename);
			continue;
		}
		particles = particles_load(str, position);
		if (!particles)
		{
			slog("failed to create particle group for index %d of particles list for emitter '%s'", i, filename);
			continue;
		}
		gfc_list_append(particlesList, particles);
	}
	sj_free(json);

	if (gfc_list_get_count(particlesList) == 0)
	{
		gfc_list_delete(particlesList);
		slog("failed to create any particles for emitter '%s'", filename);
		return NULL;
	}
	emitter = emitter_new();
	if (!emitter)
	{
		gfc_list_delete(particlesList);
		slog("failed to find space for emitter '%s'", filename);
		return NULL;
	}
	emitter->_inuse = 1;
	emitter->particlesList = particlesList;
	return emitter;
}

void emitter_free(Emitter *emitter)
{
	if (!emitter || !emitter->_inuse) return;

	gfc_list_foreach(emitter->particlesList, (gfc_work_func*)particles_free);
	gfc_list_delete(emitter->particlesList);
	emitter->_inuse = 0;
}

void emitter_change_position(Emitter *emitter, GFC_Vector3D position)
{
	int i, c;
	Particles *particles;

	if (!emitter || !emitter->particlesList) return;

	c = gfc_list_get_count(emitter->particlesList);
	for (i = 0; i < c; i++)
	{
		particles = gfc_list_get_nth(emitter->particlesList, i);
		if (!particles) continue;

		particles->startPosition = particles->position = position;
	}
}

void emitter_activate_particles(Emitter *emitter, Uint8 actType)
{
	int i, c;
	Particles *particles;

	if (!emitter || !emitter->particlesList) return;

	c = gfc_list_get_count(emitter->particlesList);
	for (i = 0; i < c; i++)
	{
		particles = gfc_list_get_nth(emitter->particlesList, i);
		if (!particles) continue;
		if (actType == EAT_ONCE) particles->_active = 1;
		else if (actType == EAT_LOOP) particles->_active = particles->_loop = 1;
		else return; // invalid actType, just terminate here
	}
}

void emitter_deactivate_particles(Emitter *emitter)
{
	int i, c;
	Particles *particles;

	if (!emitter || !emitter->particlesList) return;

	c = gfc_list_get_count(emitter->particlesList);
	for (i = 0; i < c; i++)
	{
		particles = gfc_list_get_nth(emitter->particlesList, i);
		if (!particles) continue;
		particles->_loop = 0;
	}
}