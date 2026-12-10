#ifndef __PARTICLES_H__
#define __PARTICLES_H__

#include <vulkan/vulkan.h>

#include "gfc_vector.h"
#include "gfc_matrix.h"
#include "gfc_primitives.h"

typedef struct
{
	GFC_Vector3D vertex;
} ParticlesVertex;

typedef struct
{
	GFC_Matrix4     model;
	GFC_Matrix4     view;
	GFC_Matrix4     proj;
	GFC_Vector4D    color;
	float			size;
} ParticlesUBO;

typedef struct
{
	Uint32          vertexCount;
	VkBuffer        vertexBuffer;
	VkDeviceMemory  vertexBufferMemory;
} ParticlesPrim;

typedef struct
{
	Uint8			_inuse;			/**<no touchy*/
	Uint8			_active;		/**<only active particle groups may be drawn*/
	Uint8			_loop;			/**<loop the particle effect*/
	float			size;			/**<size in pixels of an individual particle*/
	GFC_Color		color;
	GFC_Box			bounds;			/**<number of particles will depend on bounds and spread*/
	GFC_Vector3D	position;
	GFC_Vector3D	startPosition;
	GFC_Vector3D	velocity;
	GFC_Vector3D	startVelocity;
	GFC_Vector3D	acceleration;
	GFC_Vector3D	spread;			/**distance between each center of a particle to another per dimension*/
	Uint32			begin;			/**<time when particle was spawned*/
	Uint32			lifespan;
	ParticlesPrim	*prim;
} Particles;

/*
* @brief initialize the particles manager
* @param particlesCount the number of particle groups that can be supported
*/
void particles_init_system(Uint32 particlesCount);

/**
* @brief create a new particle group
* @return a new particle group
*/
Particles *particles_new();

/**
* @brief free a particle group
* @param particles the particle group to free
*/
void particles_free(Particles *particles);

/**
* @brief load a particle group from a json file
* @param the file to load the particle group from
* #param position where to place the particle group at
*/
Particles *particles_load(const char *filename, GFC_Vector3D position);

/*
* @brief update the particle groups
*/
void particles_system_update();

/*
* @brief draw the particle groups
*/
void particles_system_draw();

/**
* @brief get the input attribute descriptions for particle rendering
* @return a pointer to a vertex input attribute description array
*/
VkVertexInputAttributeDescription *particles_get_attribute_descriptions();

/**
* @brief get the binding description for particle rendering
* @return vertex input binding descriptions compatible with particle data
*/
VkVertexInputBindingDescription *particles_get_bind_description();

/**
* @brief given a model matrix and basic color, build the ParticlesUBO needed to render a particle group
* @param size the size of an individual particle
* @param mat the model Matrix
* @param color the color for the ParticlesUBO
*/
ParticlesUBO particles_get_ubo(float size, GFC_Matrix4 mat, GFC_Color color);

/**
* @brief queue up a render for the current draw frame
* @param particles the particle group to render
* @param mat the model matrix
* @param colorMod the color mod for the render
*/
void particles_queue_render(Particles *particles, GFC_Matrix4 mat, GFC_Color color);

#endif