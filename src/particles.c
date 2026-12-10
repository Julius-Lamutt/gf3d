#include "simple_logger.h"
#include "simple_json.h"

#include "gfc_config.h"

#include "gf3d_buffers.h"
#include "gf3d_swapchain.h"
#include "gf3d_vgraphics.h"
#include "gf3d_pipeline.h"
#include "gf3d_commands.h"

#include "draw_3d.h"

#include "particles.h"

#define PARTICLES_ATTRIBUTE_COUNT 1

extern int __COLLISION;

typedef struct
{
	Particles	*particlesList;
	Uint32		particlesCount;
	Pipeline	*particlesPipe;
	VkDevice    device;
	VkVertexInputAttributeDescription   attributeDescriptions[PARTICLES_ATTRIBUTE_COUNT];
	VkVertexInputBindingDescription     bindingDescription;
} ParticlesManager;

static ParticlesManager particles_manager = {0};

static void particles_close();
static ParticlesPrim *particles_primitive_new();
static void particles_primitive_free(ParticlesPrim *prim);
static Uint8 particles_primitive_buffer_create(Particles *particles);
static void particles_update(Particles *particles);
static void particles_draw(Particles *particle);
static void particles_primitive_queue_render(ParticlesPrim *prim, void *uboData);

void particles_init_system(Uint32 particlesCount)
{
	if (particles_manager.particlesCount != 0)
	{
		slog("particles manager is already initialized!");
		return;
	}
	if (particlesCount == 0)
	{
		slog("cannot initialize particles system with ZERO particle groups");
		return;
	}
	particles_manager.particlesCount = particlesCount;

	particles_manager.particlesList = (Particles *)gfc_allocate_array(sizeof(Particles), particlesCount);
	if (!particles_manager.particlesList)
	{
		slog("failed to allocate list of particle groups");
		return;
	}

	particles_manager.device = gf3d_vgraphics_get_default_logical_device();

	particles_manager.particlesPipe = gf3d_pipeline_create_from_config(
		particles_manager.device,
		"config/particles_pipeline.cfg",
		gf3d_vgraphics_get_view_extent(),
		particlesCount,
		particles_get_bind_description(),
		particles_get_attribute_descriptions(),
		PARTICLES_ATTRIBUTE_COUNT,
		sizeof(ParticlesUBO),
		VK_INDEX_TYPE_NONE_KHR
	);
	if (!particles_manager.particlesPipe)
	{
		slog("failed to make particles pipeline");
		return;
	}
	slog("particles manager initialized");
	atexit(particles_close);
}

static void particles_close()
{
	int i;

	if (!particles_manager.particlesList) return;

	for (i = 0; i < particles_manager.particlesCount; i++)
	{
		if (particles_manager.particlesList[i]._inuse) particles_free(&particles_manager.particlesList[i]);
	}
	free(particles_manager.particlesList);

	if (particles_manager.particlesPipe)
	{
		gf3d_pipeline_free(particles_manager.particlesPipe);
	}
	memset(&particles_manager, 0, sizeof(ParticlesManager));
	slog("particles manager closed");
}

Particles *particles_new()
{
	int i;

	for (i = 0; i < particles_manager.particlesCount; i++)
	{
		if (particles_manager.particlesList[i]._inuse) continue;

		memset(&particles_manager.particlesList[i], 0, sizeof(Particles));
		return &particles_manager.particlesList[i];
	}
	slog("no more available particle groups");
	return NULL;
}

static ParticlesPrim *particles_primitive_new()
{
	ParticlesPrim *prim = gfc_allocate_array(sizeof(ParticlesPrim), 1);
	if (!prim)
	{
		slog("failed to allocate primitive memory for a particle group");
		return NULL;
	}
	return prim;
}

void particles_free(Particles *particles)
{
	if (!particles || !particles->_inuse) return;

	particles_primitive_free(particles->prim);
	particles->_inuse = 0;
}

static void particles_primitive_free(ParticlesPrim *prim)
{
	if (!prim) return;

	if (prim->vertexBufferMemory != VK_NULL_HANDLE)
	{
		vkFreeMemory(particles_manager.device, prim->vertexBufferMemory, NULL);
	}
	if (prim->vertexBuffer != VK_NULL_HANDLE)
	{
		vkDestroyBuffer(particles_manager.device, prim->vertexBuffer, NULL);
	}
	free(prim);
}

Particles *particles_load(const char *filename, GFC_Vector3D position)
{
	Particles *particles;
	SJson *json, *pjson = NULL;
	float size;
	GFC_Color color;
	GFC_Box bounds;
	GFC_Vector3D velocity, acceleration, spread;
	Uint32 lifespan;

	if (!filename) return NULL;

	json = sj_load(filename);
	if (!json)
	{
		slog("failed to find particles file '%s'", filename);
		return NULL;
	}
	pjson = sj_object_get_value(json, "particles");
	if (!pjson)
	{
		slog("failed to find particles object");
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_float(pjson, "size", &size))
	{
		slog("failed to load size from particles file '%s'", filename);
		sj_free(json);
		return NULL;
	}
	bounds = gfc_box_from_config(sj_object_get_value(pjson, "bounds"));
	if (bounds.w == 0 && bounds.h == 0 && bounds.d == 0)
	{
		slog("failed to load bounds from particles file '%s'", filename);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_vector3d(pjson, "velocity", &velocity))
	{
		slog("failed to load velocity from particles file '%s'", filename);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_vector3d(pjson, "acceleration", &acceleration))
	{
		slog("failed to load acceleration from particles file '%s'", filename);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_vector3d(pjson, "spread", &spread))
	{
		slog("failed to load spread from particles file '%s'", filename);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_value_as_uint32(pjson, "lifespan", &lifespan))
	{
		slog("failed to load lifespan from particles file '%s'", filename);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_color_value(pjson, "color", &color)) color = GFC_COLOR_WHITE;
	sj_free(json);

	particles = particles_new();
	if (!particles)
	{
		slog("failed to get an empty space in memory for particle group '%s", filename);
		return NULL;
	}
	particles->_inuse = 1;
	particles->_active = 0;
	particles->_loop = 0;
	particles->size = size;
	particles->color = color;
	particles->position = particles->startPosition = position;
	particles->bounds = bounds;
	particles->bounds.x = position.x - 0.5 * particles->bounds.w;
	particles->bounds.y = position.y - 0.5 * particles->bounds.h;
	particles->bounds.z = position.z - 0.5 * particles->bounds.d;
	particles->velocity = particles->startVelocity = velocity;
	particles->acceleration = acceleration;
	particles->spread = spread;
	particles->begin = 0;
	particles->lifespan = lifespan;

	particles->prim = particles_primitive_new();
	if (!particles->prim)
	{
		slog("failed to create primitive for loaded particle group");
		particles_free(particles);
		return NULL;
	}
	if (!particles_primitive_buffer_create(particles))
	{
		slog("failed to creater buffer memory for loaded particle group's primitive");
		particles_free(particles);
		return NULL;
	}
	return particles;
}

static Uint8 particles_primitive_buffer_create(Particles *particles)
{
	void *data;
	Uint32 i, j, k, l, w, h, index, vertexCount, bufferSize;
	ParticlesVertex *vertexList;
	VkBuffer stagingBuffer;
	VkDeviceMemory stagingBufferMemory;

	// Creating the vertexList

	vertexCount = 0;
	l = (Uint32)(particles->bounds.w / particles->spread.x) + 1; // adding 1 allows vertices to be directly at bounds
	w = (Uint32)(particles->bounds.h / particles->spread.y) + 1;
	h = (Uint32)(particles->bounds.d / particles->spread.z) + 1;
	vertexCount = l * w * h;
	
	vertexList = gfc_allocate_array(sizeof(GFC_Vector3D), vertexCount);
	if (!vertexList)
	{
		slog("failed to allocate memory for primitive vertexList");
		return 0;
	}

	for (i = 0; i < l; i++)
	{
		for (j = 0; j < w; j++)
		{
			for (k = 0; k < h; k++)
			{
				index = k + (j * h) + (i * h * w);
				vertexList[index].vertex.x = i * particles->spread.x - 0.5 * particles->bounds.w; // center vertices in model space
				vertexList[index].vertex.y = j * particles->spread.y - 0.5 * particles->bounds.h;
				vertexList[index].vertex.z = k * particles->spread.z - 0.5 * particles->bounds.d;
				//slog("vertex list index %d: x: %f, y: %f, z: %f", index, vertexList[index].vertex.x, vertexList[index].vertex.y, vertexList[index].vertex.z);
			}
		}
	}
	
	// Vertex Buffer

	data = NULL;
	bufferSize = sizeof(ParticlesVertex) * vertexCount;

	gf3d_buffer_create(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &stagingBuffer, &stagingBufferMemory);

	vkMapMemory(particles_manager.device, stagingBufferMemory, 0, bufferSize, 0, &data);
	memcpy(data, vertexList, (size_t) bufferSize);
	vkUnmapMemory(particles_manager.device, stagingBufferMemory);

	gf3d_buffer_create(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &particles->prim->vertexBuffer, &particles->prim->vertexBufferMemory);

	gf3d_buffer_copy(stagingBuffer, particles->prim->vertexBuffer, bufferSize);

	vkDestroyBuffer(particles_manager.device, stagingBuffer, NULL);
	vkFreeMemory(particles_manager.device, stagingBufferMemory, NULL);
	free(vertexList);

	particles->prim->vertexCount = vertexCount;

	return 1;
}

void particles_system_update()
{
	int i;

	for (i = 0; i < particles_manager.particlesCount; i++)
	{
		if (!particles_manager.particlesList[i]._inuse) continue;
		if (!particles_manager.particlesList[i]._active) continue;
		particles_update(&particles_manager.particlesList[i]);
	}
}

static void particles_update(Particles *particles)
{
	if (!particles || !particles->_inuse) return;

	// reset particle group if lifespan is reached
	if (particles->begin == 0) particles->begin = SDL_GetTicks();
	else if (SDL_GetTicks() - particles->begin > particles->lifespan)
	{
		particles->begin = 0;
		particles->position = particles->startPosition;
		particles->velocity = particles->startVelocity;
		if (!particles->_loop) particles->_active = 0; // deactivate if loop is off
	}

	// update physics
	gfc_vector3d_add(particles->velocity, particles->velocity, particles->acceleration);
	gfc_vector3d_add(particles->position, particles->position, particles->velocity);

	// update bounding box
	particles->bounds.x = particles->position.x - 0.5 * particles->bounds.w;
	particles->bounds.y = particles->position.y - 0.5 * particles->bounds.h;
	particles->bounds.z = particles->position.z - 0.5 * particles->bounds.d;
}

void particles_system_draw()
{
	int i;

	for (i = 0; i < particles_manager.particlesCount; i++)
	{
		if (!particles_manager.particlesList[i]._inuse) continue;
		if (!particles_manager.particlesList[i]._active) continue;
		particles_draw(&particles_manager.particlesList[i]);
	}
}

static void particles_draw(Particles *particles)
{
	GFC_Matrix4 mat = {0};

	if (!particles || !particles->_inuse) return;

	if (__COLLISION) draw_3d_cube_outline(particles->bounds, GFC_COLOR_MAGENTA);

	gfc_matrix4_from_vectors(
		mat,
		particles->position,
		gfc_vector3d(0, 0, 0),
		gfc_vector3d(1, 1, 1)
	);

	particles_queue_render(particles, mat, particles->color);
}

VkVertexInputAttributeDescription *particles_get_attribute_descriptions()
{
	particles_manager.attributeDescriptions[0].binding = 0;
	particles_manager.attributeDescriptions[0].location = 0;
	particles_manager.attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT;
	particles_manager.attributeDescriptions[0].offset = offsetof(ParticlesVertex, vertex);

	return particles_manager.attributeDescriptions;
}

VkVertexInputBindingDescription *particles_get_bind_description()
{
	particles_manager.bindingDescription.binding = 0;
	particles_manager.bindingDescription.stride = sizeof(ParticlesVertex);
	particles_manager.bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

	return &particles_manager.bindingDescription;
}

ParticlesUBO particles_get_ubo(float size, GFC_Matrix4 mat, GFC_Color color)
{
	ParticlesUBO ubo = {0};
	GFC_Matrix4 *view = NULL, proj;

	ubo.size = size;
	gfc_matrix4_copy(ubo.model, mat);
	view = gf3d_vgraphics_get_view_matrix();
	gfc_matrix4_copy(ubo.view, *view);
	gf3d_vgraphics_get_projection_matrix(&proj);
	gfc_matrix4_copy(ubo.proj, proj);
	ubo.color = gfc_color_to_vector4f(color);

	return ubo;
}

void particles_queue_render(Particles *particles, GFC_Matrix4 mat, GFC_Color color)
{
	ParticlesUBO ubo;

	if (!particles || !particles->prim) return;

	ubo = particles_get_ubo(particles->size, mat, color);
	particles_primitive_queue_render(particles->prim, &ubo);
}

static void particles_primitive_queue_render(ParticlesPrim *prim, void *uboData)
{
	if (!prim) return;
	if (!uboData) return;

	gf3d_pipeline_queue_render(
		particles_manager.particlesPipe,
		prim->vertexBuffer,
		prim->vertexCount,
		VK_NULL_HANDLE,
		uboData,
		NULL
	);
}