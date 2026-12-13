#ifndef __LIGHT_H__
#define __LIGHT_H__

#define POINT_LIGHT_MAX 50

#include "gfc_vector.h"

typedef enum
{
	LIGHT_INT_1,
	LIGHT_INT_2,
	LIGHT_INT_3,
	LIGHT_INT_4,
	LIGHT_INT_5,
	LIGHT_INT_6,
	LIGHT_INT_7
} LightIntensity;

typedef struct
{
	GFC_Vector4D	direction;

	GFC_Vector4D	ambient;
	GFC_Vector4D	diffuse;
	GFC_Vector4D	specular;
} DirLight;

typedef struct
{
	GFC_Vector4D	position;

	GFC_Vector4D	ambient;
	GFC_Vector4D	diffuse;
	GFC_Vector4D	specular;

	float			constant;
	float			linear;
	float			quadratic;
	float			padding;		/**<gross disgusting hack to avoid alignment issues for ModelUBO*/
} PointLight;

typedef struct
{
	DirLight		dirLight;
	PointLight		pointLightList[POINT_LIGHT_MAX];
	int				pointLightCount;
} LightMap;

/**
* @brief create a directional light. NOTE w components are ignored, treat 4D vectors like 3D vectors with an extra 0
* @param direction direction of the light
* @param ambient ambient light color as a 4D vector (alpha is ignored)
* @param diffuse diffuse light color as a 4D vector (alpha is ignored)
* @param specular specular light color as a 4D vector (alpha is ignored)
* @return a directional light
*/
DirLight light_dir(GFC_Vector4D direction, GFC_Vector4D ambient, GFC_Vector4D diffuse, GFC_Vector4D specular);

/*
* @brief create a point light. NOTE: w components are ignored, treat 4D vectors like 3D vectors with an extra 0.
* Also, use LightIntensity enums for intensity. If an invalid intensity is given, it will default to the minimum value.
* @param position position of the light 
* @param ambient ambient light color as a 4D vector (alpha is ignored)
* @param diffuse diffuse light color as a 4D vector (alpha is ignored)
* @param specular specular light color as a 4D vector (alpha is ignored)
* @param intensity how far light shines
* @return a point light
*/
PointLight light_point(GFC_Vector4D position, GFC_Vector4D ambient, GFC_Vector4D diffuse, GFC_Vector4D specular, Uint8 intensity);

/**
* @brief load a light map from a json file
* @param filename the file to load the light map from
* @return NULL on error, a pointer a light map otherwise
*/
LightMap *light_map_load(const char *filename);

/**
* @brief set attenuation values (constant, linear, quadratic) for point light based on intensity. 
* NOTE: use LightIntensity enums for intensity. If an invalid intensity is given, it will default to the minimum value.
* @param pointLight address to the point light to set attenuation values for
* @param intensity the new light intensity for the point light
*/
void light_point_set_attenuation(PointLight *pointLight, Uint8 intensity);

#endif
