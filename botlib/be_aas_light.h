/* be_aas_light.h — interface of be_aas_light.c, an original Gladiator Bot v0.96
 * translation unit (Mr. Elusive, 1999). */
#ifndef BOTLIB_BE_AAS_LIGHT_H
#define BOTLIB_BE_AAS_LIGHT_H

int __cdecl AAS_TraceLight(vec3_t start, vec3_t end, vec3_t endpos, int *red, int *green, int *blue);
int __cdecl AAS_PointLight(float *origin, int *red, int *green, int *blue);
int __cdecl AAS_AddPointLight(vec3_t origin, int ent, float radius, float r, float g, float b, float time, float decay);
void AAS_InitLightHeap(void);
bsp_pointlight_t *AAS_AllocLight();
void __cdecl AAS_FreeLight(bsp_pointlight_t *a1);
void __cdecl AAS_UpdateLights(float a1);

#endif /* BOTLIB_BE_AAS_LIGHT_H */
