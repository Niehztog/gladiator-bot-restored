/*
 * be_aas_optimize.c — Gladiator Bot v0.96 botlib (Mr. Elusive, 1999), reconstructed
 * from the Windows gladiator.dll.  DLL extent 0x10010860..0x10010F2B.
 */

#include "botlib_port.h"
#include "l_libvar.h"
#include "be_ea.h"
#include "q2files.h"
#include "aasfile.h"
#include "be_aas_def.h"
#include "l_script.h"
#include "l_precomp.h"
#include "l_struct.h"
#include "l_utils.h"
#include "be_ai_def.h"
#include "be_interface.h"
#include "struct_sizes_asserts.h"
#include "be_aas_optimize.h"
#include "be_aas_bspq2.h"
#include "be_aas_main.h"
#include "be_interface.h"
#include "l_memory.h"

typedef struct optimized_s
{
  //vertexes
  int numvertexes;
  aas_vertex_t *vertexes;
  //edges
  int numedges;
  aas_edge_t *edges;
  //edge index
  int edgeindexsize;
  aas_edgeindex_t *edgeindex;
  //faces
  int numfaces;
  aas_face_t *faces;
  //face index
  int faceindexsize;
  aas_faceindex_t *faceindex;
  //convex areas
  int numareas;
  aas_area_t *areas;
  //
  int *vertexoptimizeindex;
  int *edgeoptimizeindex;
  int *faceoptimizeindex;
} optimized_t;

// gladiator.dll: 10010860..10010866
// gladi386.so:   0001D314..0001D31A
int AAS_KeepEdge(aas_edge_t *edge)
{
  return 1;
}

// gladiator.dll: 10010880..1001098D
// gladi386.so:   0001D31C..0001D4A4
int __cdecl AAS_OptimizeEdge(optimized_t *optimized, int edgenum)
{
  int i, optedgenum;
  aas_edge_t *edge, *optedge;

  edge = &aasworld.edges[abs(edgenum)];
  if (!AAS_KeepEdge(edge)) return 0;

  optedgenum = optimized->edgeoptimizeindex[abs(edgenum)];
  if (optedgenum)
  {
    //keep the edge reversed sign
    if (edgenum > 0) return optedgenum;
    else return -optedgenum;
  }

  optedge = &optimized->edges[optimized->numedges];

  for (i = 0; i < 2; i++)
  {
    if (optimized->vertexoptimizeindex[edge->v[i]])
    {
      optedge->v[i] = optimized->vertexoptimizeindex[edge->v[i]];
    }
    else
    {
      VectorCopy(aasworld.vertexes[edge->v[i]], optimized->vertexes[optimized->numvertexes]);
      optedge->v[i] = optimized->numvertexes;
      optimized->vertexoptimizeindex[edge->v[i]] = optimized->numvertexes;
      optimized->numvertexes++;
    }
  }
  optimized->edgeoptimizeindex[abs(edgenum)] = optimized->numedges;
  optedgenum = optimized->numedges;
  optimized->numedges++;
  //keep the edge reversed sign
  if (edgenum > 0) return optedgenum;
  else return -optedgenum;
}

// gladiator.dll: 100109E0..100109EE
// gladi386.so:   0001D4A4..0001D4B7
int __cdecl AAS_KeepFace(aas_face_t *face)
{
  if (!(face->faceflags & FACE_LADDER)) return 0;
  else return 1;
}

// gladiator.dll: 10010A00..10010AF4
// gladi386.so:   0001D4B8..0001D611
int __cdecl AAS_OptimizeFace(optimized_t *optimized, int facenum)
{
  int i, edgenum, optedgenum, optfacenum;
  aas_face_t *face, *optface;

  face = &aasworld.faces[abs(facenum)];
  if (!AAS_KeepFace(face)) return 0;

  optfacenum = optimized->faceoptimizeindex[abs(facenum)];
  if (optfacenum)
  {
    //keep the face side sign
    if (facenum > 0) return optfacenum;
    else return -optfacenum;
  }

  optface = &optimized->faces[optimized->numfaces];
  memcpy(optface, face, sizeof(aas_face_t));

  optface->numedges = 0;
  optface->firstedge = optimized->edgeindexsize;
  for (i = 0; i < face->numedges; i++)
  {
    edgenum = aasworld.edgeindex[face->firstedge + i];
    optedgenum = AAS_OptimizeEdge(optimized, edgenum);
    if (optedgenum)
    {
      optimized->edgeindex[optface->firstedge + optface->numedges] = optedgenum;
      optface->numedges++;
      optimized->edgeindexsize++;
    }
  }
  optimized->faceoptimizeindex[abs(facenum)] = optimized->numfaces;
  optfacenum = optimized->numfaces;
  optimized->numfaces++;
  //keep the face side sign
  if (facenum > 0) return optfacenum;
  else return -optfacenum;
}

// gladiator.dll: 10010B40..10010BD2
// gladi386.so:   0001D614..0001D6D0
void __cdecl AAS_OptimizeArea(optimized_t *optimized, int areanum)
{
  int i, facenum, optfacenum;
  aas_area_t *area, *optarea;

  area = &aasworld.areas[areanum];
  optarea = &optimized->areas[areanum];
  memcpy(optarea, area, sizeof(aas_area_t));

  optarea->numfaces = 0;
  optarea->firstface = optimized->faceindexsize;
  for (i = 0; i < area->numfaces; i++)
  {
    facenum = aasworld.faceindex[area->firstface + i];
    optfacenum = AAS_OptimizeFace(optimized, facenum);
    if (optfacenum)
    {
      optimized->faceindex[optarea->firstface + optarea->numfaces] = optfacenum;
      optarea->numfaces++;
      optimized->faceindexsize++;
    }
  }
}

// gladiator.dll: 10010C10..10010D01
// gladi386.so:   0001D6D0..0001D813
void __cdecl AAS_OptimizeAlloc(optimized_t *optimized)
{
  optimized->vertexes = (aas_vertex_t *) GetClearedMemory(aasworld.numvertexes * sizeof(aas_vertex_t));
  optimized->numvertexes = 0;
  optimized->edges = (aas_edge_t *) GetClearedMemory(aasworld.numedges * sizeof(aas_edge_t));
  optimized->numedges = 1; //edge zero is a dummy
  optimized->edgeindex = (aas_edgeindex_t *) GetClearedMemory(aasworld.edgeindexsize * sizeof(aas_edgeindex_t));
  optimized->edgeindexsize = 0;
  optimized->faces = (aas_face_t *) GetClearedMemory(aasworld.numfaces * sizeof(aas_face_t));
  optimized->numfaces = 1; //face zero is a dummy
  optimized->faceindex = (aas_faceindex_t *) GetClearedMemory(aasworld.faceindexsize * sizeof(aas_faceindex_t));
  optimized->faceindexsize = 0;
  optimized->areas = (aas_area_t *) GetClearedMemory(aasworld.numareas * sizeof(aas_area_t));
  optimized->numareas = aasworld.numareas;
  //
  optimized->vertexoptimizeindex = (int *) GetClearedMemory(aasworld.numvertexes * sizeof(int));
  optimized->edgeoptimizeindex = (int *) GetClearedMemory(aasworld.numedges * sizeof(int));
  optimized->faceoptimizeindex = (int *) GetClearedMemory(aasworld.numfaces * sizeof(int));
}

// gladiator.dll: 10010D50..10010E48
// gladi386.so:   0001D814..0001D990
void __cdecl AAS_OptimizeStore(optimized_t *optimized)
{
  //store the optimized vertexes
  if (aasworld.vertexes) FreeMemory(aasworld.vertexes);
  aasworld.vertexes = optimized->vertexes;
  aasworld.numvertexes = optimized->numvertexes;
  //store the optimized edges
  if (aasworld.edges) FreeMemory(aasworld.edges);
  aasworld.edges = optimized->edges;
  aasworld.numedges = optimized->numedges;
  //store the optimized edge index
  if (aasworld.edgeindex) FreeMemory(aasworld.edgeindex);
  aasworld.edgeindex = optimized->edgeindex;
  aasworld.edgeindexsize = optimized->edgeindexsize;
  //store the optimized faces
  if (aasworld.faces) FreeMemory(aasworld.faces);
  aasworld.faces = optimized->faces;
  aasworld.numfaces = optimized->numfaces;
  //store the optimized face index
  if (aasworld.faceindex) FreeMemory(aasworld.faceindex);
  aasworld.faceindex = optimized->faceindex;
  aasworld.faceindexsize = optimized->faceindexsize;
  //store the optimized areas
  if (aasworld.areas) FreeMemory(aasworld.areas);
  aasworld.areas = optimized->areas;
  aasworld.numareas = optimized->numareas;
  //free optimize indexes
  FreeMemory(optimized->vertexoptimizeindex);
  FreeMemory(optimized->edgeoptimizeindex);
  FreeMemory(optimized->faceoptimizeindex);
}

// gladiator.dll: 10010E90..10010F2B
// gladi386.so:   0001D990..0001DAFA
void AAS_Optimize()
{
  int i;
  optimized_t optimized;

  AAS_OptimizeAlloc(&optimized);
  for (i = 1; i < aasworld.numareas; i++)
  {
    AAS_OptimizeArea(&optimized, i);
  }
  //reset the reachability face pointers
  /* Faithful out-of-bounds read: both 1999 binaries index faceoptimizeindex with the
   * raw facenum (DLL 10010EF2, ELF 1DAB1), but AAS_Reachability_Ladder stores the
   * area's faceindex entry signed, negative for a face the area sees from its back.
   * Such a link reads before the array, and the optimized .aas saves whatever was
   * there.  GLAD_SERVERFIX(aas-optimize-signed-facenum) builds Q3's remap, which
   * indexes with abs() and restores the sign. */
  for (i = 0; i < aasworld.reachabilitysize; i++)
  {
    //NOTE: for TRAVEL_ELEVATOR the facenum is the model number of
    //		the elevator
    if (aasworld.reachability[i].traveltype == TRAVEL_ELEVATOR) continue;
    //
#if GLAD_SERVERFIX /* GLAD_SERVERFIX(aas-optimize-signed-facenum) */
    {
      int sign;

      sign = aasworld.reachability[i].facenum;
      aasworld.reachability[i].facenum = optimized.faceoptimizeindex[abs(aasworld.reachability[i].facenum)];
      if (sign < 0) aasworld.reachability[i].facenum = -aasworld.reachability[i].facenum;
    }
#else
    aasworld.reachability[i].facenum = optimized.faceoptimizeindex[aasworld.reachability[i].facenum];
#endif
  }
  //store the optimized AAS data into aasworld
  AAS_OptimizeStore(&optimized);
  //print some nice stuff :)
  botimport.Print(PRT_MESSAGE, "AAS data optimized.\n");
}
