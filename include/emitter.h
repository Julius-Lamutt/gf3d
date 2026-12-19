#ifndef __EMITTER_H__
#define __EMITTER_H__

#include "gfc_list.h"

#include "particles.h"

typedef enum
{
	EAT_ONCE,
	EAT_LOOP
} EmitterActivationType;

typedef struct
{
	Uint8		_inuse;				/**<no touchy*/
	GFC_List	*particlesList;
} Emitter;

/**
* @brief initialize the emitter system
* @param emitterMax the number of emitters to support
*/
void emitter_init(Uint32 emitterMax);

/**
* @brief create a new emitter
* @return NULL on error, a pointer to a new emitter otherwise
*/
Emitter *emitter_new();

/*
* @brief load an emitter from a json file
* @param filename the file to load the emitter from
* @return NULL on error, a pointer to a loaded emitter otherwise
*/
Emitter *emitter_load(const char *filename);

/*
* @brief free an emitter from memory
* @param emitter the emitter to free
*/
void emitter_free(Emitter *emitter);

void emitter_change_position(Emitter *emitter, GFC_Vector3D position);

/*
* @brief activate all particle groups the emitter has access to
* @param emitter the emitter to activate the particle groups for
* @param actType whether to emit once or in a loop
*/
void emitter_activate_particles(Emitter *emitter, Uint8 actType);

/*
* @brief deactivate all particle groups the emitter has access to (for looped groups only)
* @param emitter the emitter to deactive the particle groups for
*/
void emitter_deactivate_particles(Emitter *emitter);

#endif
