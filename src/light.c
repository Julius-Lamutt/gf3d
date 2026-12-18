#include "simple_logger.h"
#include "simple_json.h"

#include "gfc_config.h"

#include "light.h"

DirLight light_dir(GFC_Vector4D direction, GFC_Vector4D ambient, GFC_Vector4D diffuse, GFC_Vector4D specular)
{
	DirLight dirLight = {0};

	dirLight.direction = direction;
	dirLight.ambient = ambient;
	dirLight.diffuse = diffuse;
	dirLight.specular = specular;
	return dirLight;
}

PointLight light_point(GFC_Vector4D position, GFC_Vector4D ambient, GFC_Vector4D diffuse, GFC_Vector4D specular, Uint8 intensity)
{
	PointLight pointLight = {0};

	pointLight.position = position;
	pointLight.ambient = ambient;
	pointLight.diffuse = diffuse;
	pointLight.specular = specular;
	light_point_set_attenuation(&pointLight, intensity);
	return pointLight;
}

LightMap *light_map_load(const char *filename)
{
	int i, c;
	SJson *json, *mjson, *djson, *arr, *pjson;
	GFC_Vector4D direction, dirAmbient, dirDiffuse, dirSpecular, position, pointAmbient, pointDiffuse, pointSpecular;
	Uint32 intensity;
	LightMap *lightMap;

	if (!filename) return NULL;

	json = sj_load(filename);
	if (!json)
	{
		slog("failed to load light map file '%s'", filename);
		return NULL;
	}
	mjson = sj_object_get_value(json, "lightMap");
	if (!mjson)
	{
		slog("failed to find light map data for light map '%s'", filename);
		sj_free(json);
		return NULL;
	}
	djson = sj_object_get_value(mjson, "dirLight");
	if (!djson)
	{
		slog("failed to find dirLight data for light map '%s'", filename);
		sj_free(json);
		return NULL;
	}
	arr = sj_object_get_value(mjson, "pointLights");
	if (!arr)
	{
		slog("failed to find pointLights array for light map '%s'", filename);
		sj_free(json);
		return NULL;
	}

	if (!sj_object_get_vector4d(djson, "direction", &direction))
	{
		slog("failed to locate dirLight direction data for light map '%s'", filename);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_vector4d(djson, "ambient", &dirAmbient))
	{
		slog("failed to locate dirLight ambient data for light map '%s'", filename);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_vector4d(djson, "diffuse", &dirDiffuse))
	{
		slog("failed to locate dirLight diffuse data for light map '%s'", filename);
		sj_free(json);
		return NULL;
	}
	if (!sj_object_get_vector4d(djson, "specular", &dirSpecular))
	{
		slog("failed to locate dirLight specular data for light map '%s'", filename);
		sj_free(json);
		return NULL;
	}

	lightMap = gfc_allocate_array(sizeof(LightMap), 1);
	if (!lightMap)
	{
		slog("failed to allocate memory for lightMap");
		return NULL;
	}
	lightMap->dirLight = light_dir(direction, dirAmbient, dirDiffuse, dirSpecular);

	c = sj_array_get_count(arr);
	if (c > POINT_LIGHT_MAX)
	{
		slog("too many point lights for lightMap '%s'", filename);
		sj_free(json);
		free(lightMap);
		return NULL;
	}
	lightMap->pointLightCount = c;

	for (i = 0; i < c; i++)
	{
		pjson = sj_array_get_nth(arr, i);
		if (!pjson)
		{
			slog("failed to find pointLight at index %d for lightMap '%s'", i, filename);
			sj_free(json);
			free(lightMap);
			return NULL;
		}

		if (!sj_object_get_vector4d(pjson, "position", &position))
		{
			slog("failed to locate pointLight position data at index %d for light map '%s'", i, filename);
			sj_free(json);
			free(lightMap);
			return NULL;
		}
		if (!sj_object_get_vector4d(pjson, "ambient", &pointAmbient))
		{
			slog("failed to locate pointLight ambient data at index %d for light map '%s'", i, filename);
			sj_free(json);
			free(lightMap);
			return NULL;
		}
		if (!sj_object_get_vector4d(pjson, "diffuse", &pointDiffuse))
		{
			slog("failed to locate pointLight diffuse data at index %d for light map '%s'", i, filename);
			sj_free(json);
			free(lightMap);
			return NULL;
		}
		if (!sj_object_get_vector4d(pjson, "specular", &pointSpecular))
		{
			slog("failed to locate pointLight specular data at index %d for light map '%s'", i, filename);
			sj_free(json);
			free(lightMap);
			return NULL;
		}
		if (!sj_object_get_value_as_uint32(pjson, "intensity", &intensity))
		{
			slog("failed to locate pointLight intensity data at index %d for light map '%s'", i, filename);
			sj_free(json);
			free(lightMap);
			return NULL;
		}
		lightMap->pointLightList[i] = light_point(position, pointAmbient, pointDiffuse, pointSpecular, intensity);
	}
	return lightMap;
}

void light_point_set_attenuation(PointLight *pointLight, Uint8 intensity)
{
	if (!pointLight) return;

	pointLight->intensity.x = 1;	// constant is always 1
	pointLight->intensity.w = 0;	// padding is always 0
	switch (intensity)
	{
		case LIGHT_INT_1:
			pointLight->intensity.y = 0.14;
			pointLight->intensity.z = 0.07;
			break;
		case LIGHT_INT_2:
			pointLight->intensity.y = 0.09;
			pointLight->intensity.z = 0.032;
			break;
		case LIGHT_INT_3:
			pointLight->intensity.y = 0.07;
			pointLight->intensity.z = 0.017;
			break;
		case LIGHT_INT_4:
			pointLight->intensity.y = 0.045;
			pointLight->intensity.z = 0.0075;
			break;
		case LIGHT_INT_5:
			pointLight->intensity.y = 0.027;
			pointLight->intensity.z = 0.0028;
			break;
		case LIGHT_INT_6:
			pointLight->intensity.y = 0.022;
			pointLight->intensity.z = 0.0019;
			break;
		case LIGHT_INT_7:
			pointLight->intensity.y = 0.014;
			pointLight->intensity.z = 0.0007;
			break;
		default:
			pointLight->intensity.y = 0.7;
			pointLight->intensity.z = 1.8;
	}
}