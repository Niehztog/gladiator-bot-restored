/* be_aas_entity.h — interface of be_aas_entity.c, an original Gladiator Bot v0.96
 * translation unit (Mr. Elusive, 1999). */
#ifndef BOTLIB_BE_AAS_ENTITY_H
#define BOTLIB_BE_AAS_ENTITY_H

/* Declarations for what this TU defines — last, so the types above are in scope. */
int __cdecl AAS_DropToFloor(vec3_t origin, vec3_t mins, vec3_t maxs);  // 5-param: matches call sites

int __cdecl AAS_BestReachableArea(vec3_t origin, vec3_t mins, vec3_t maxs, vec3_t goalorigin);
int __cdecl AAS_BestReachableEntityArea(int entnum);
int __cdecl AAS_BestReachableLinkArea(aas_link_t *areas);
int __cdecl AAS_DropToFloor(vec3_t origin, vec3_t mins, vec3_t maxs);
int __cdecl AAS_EntityBSPData(int entnum, bsp_entdata_t *entdata);
aas_entityinfo_t __cdecl AAS_EntityInfo(int entnum);
int __cdecl AAS_EntityModelNum(int entnum);
int __cdecl AAS_EntityModelindex(int entnum);
void __cdecl AAS_EntityOrigin(int entnum, vec3_t origin);
int __cdecl AAS_EntityRenderFX(int entnum);
void __cdecl AAS_EntitySize(int entnum, vec3_t mins, vec3_t maxs);
void AAS_InvalidateEntities();
int __cdecl AAS_NextEntity(int entnum);
int __cdecl AAS_OriginOfEntityWithModelNum(int modelnum, vec3_t origin);
void AAS_ResetEntityLinks();
int __cdecl AAS_UpdateEntity(int entnum, bot_updateentity_t *state);
int __cdecl AAS_EntityVisible(int, float *, float *, float, int);
int AAS_InFieldOfVision(float *, float, float *);
int __cdecl AAS_NearestEntity(vec3_t origin, int modelindex);
int __cdecl sub_1000BAA0(int, float *, float *, float, int, int *);

#endif /* BOTLIB_BE_AAS_ENTITY_H */
