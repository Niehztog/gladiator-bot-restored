/*
 * be_aas_cluster.c — Gladiator Bot v0.96 botlib (Mr. Elusive, 1999), reconstructed
 * from the Windows gladiator.dll.  DLL extent 0x10008620..0x10009804.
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
#include "be_aas_cluster.h"
#include "be_aas_bspq2.h"
#include "be_aas_main.h"
#include "be_interface.h"
#include "l_libvar.h"
#include "l_log.h"
#include "l_memory.h"

#define MAX_PORTALAREAS 128 /* Q3: 1024 */

// gladiator.dll: 10008620..10008650
// gladi386.so:   000111F4..0001123E
void AAS_RemoveClusterAreas(void)
{
  int i;

  for ( i = 1; i < aasworld.numareas; i++ )
    aasworld.areasettings[i].cluster = 0;
}

// gladiator.dll: 10008660..10008781
// gladi386.so:   00011240..000113C1
int __cdecl AAS_UpdatePortal(int areanum, int clusternum)
{
  int portalnum; // eax
  aas_portal_t *portal; // edx
  aas_cluster_t *cluster; // ecx

  for ( portalnum = 1; portalnum < aasworld.numportals; ++portalnum )
  {
    if ( aasworld.portals[portalnum].areanum == areanum )
      break;
  }
  if ( portalnum == aasworld.numportals )
  {
    AAS_Error("no portal of area %d", areanum);
    return 1;
  }
  portal = &aasworld.portals[portalnum];
  if ( portal->frontcluster == clusternum )
    return 1;
  if ( portal->backcluster == clusternum )
    return 1;
  if ( !portal->frontcluster )
  {
    portal->frontcluster = clusternum;
  }
  else if ( !portal->backcluster )
  {
    portal->backcluster = clusternum;
  }
  else
  {
    Log_Write("portal using area %d is seperating more than two clusters",
              areanum);
    aasworld.areasettings[areanum].contents &= ~AREACONTENTS_CLUSTERPORTAL;
    return 0;
  }
  if ( aasworld.portalindexsize >= 0x10000 )
  {
    AAS_Error("AAS_MAX_PORTALINDEXSIZE");
    return 1;
  }
  aasworld.areasettings[areanum].cluster = -portalnum;
  cluster = &aasworld.clusters[clusternum];
  aasworld.portalindex[cluster->firstportal + cluster->numreachabilityareas] = portalnum;
  ++aasworld.portalindexsize;
  ++cluster->numreachabilityareas;
  return 1;
}

// gladiator.dll: 100087E0..10008968
// gladi386.so:   000113C4..000115F4
int __cdecl AAS_FloodClusterAreas_r(int areanum, int clusternum)
{
  aas_area_t *area;
  aas_face_t *face;
  int facenum, i;

  //
  if ( areanum <= 0 || areanum >= aasworld.numareas )
  {
    AAS_Error("AAS_FloodClusterAreas_r: areanum out of range");
    return 0;
  }
  //if the area is already part of a cluster
  if ( aasworld.areasettings[areanum].cluster > 0 )
  {
    //there's a reachability going from one cluster to another only in one direction
    if ( aasworld.areasettings[areanum].cluster != clusternum )
    {
      Log_Write("cluster %d touched cluster %d at area %d", clusternum,
                aasworld.areasettings[areanum].cluster, areanum);
      return 0;
    }
    return 1;
  }
  //don't add the cluster portal areas to the clusters
  if ( aasworld.areasettings[areanum].contents & AREACONTENTS_CLUSTERPORTAL )
  {
    return AAS_UpdatePortal(areanum, clusternum);
  }
  //set the area cluster number
  aasworld.areasettings[areanum].cluster = clusternum;
  aasworld.areasettings[areanum].clusterareanum =
        aasworld.clusters[clusternum].numareas;
  //the cluster has an extra area
  aasworld.clusters[clusternum].numareas++;

  area = &aasworld.areas[areanum];
  //use area faces to flood into adjacent areas
  for ( i = 0; i < area->numfaces; i++ )
  {
    facenum = abs(aasworld.faceindex[area->firstface + i]);
    face = &aasworld.faces[facenum];
    if ( face->frontarea == areanum )
    {
      if ( face->backarea ) if ( !AAS_FloodClusterAreas_r(face->backarea, clusternum) ) return 0;
    }
    else
    {
      if ( face->frontarea ) if ( !AAS_FloodClusterAreas_r(face->frontarea, clusternum) ) return 0;
    }
  }
  //use the reachabilities to flood into other areas
  for ( i = 0; i < aasworld.areasettings[areanum].numreachableareas; i++ )
  {
    if ( !aasworld.reachability[
            aasworld.areasettings[areanum].firstreachablearea + i].areanum )
    {
      continue;
    }
    if ( !AAS_FloodClusterAreas_r(aasworld.reachability[
            aasworld.areasettings[areanum].firstreachablearea + i].areanum, clusternum) ) return 0;
  }
  return 1;
}

// gladiator.dll: 100089E0..10008A8A
// gladi386.so:   000115F4..000116F2
int __cdecl AAS_FloodClusterAreasUsingReachabilities(int clusternum)
{
  int i;
  int j;
  int areanum;

  for ( i = 1; i < aasworld.numareas; ++i )
  {
    if ( aasworld.areasettings[i].cluster )
      continue;
    if ( aasworld.areasettings[i].contents & AREACONTENTS_CLUSTERPORTAL )
      continue;
    for ( j = 0; j < aasworld.areasettings[i].numreachableareas; ++j )
    {
      areanum = aasworld.reachability[aasworld.areasettings[i].firstreachablearea + j].areanum;
      if ( aasworld.areasettings[areanum].contents & AREACONTENTS_CLUSTERPORTAL )
        continue;
      if ( aasworld.areasettings[areanum].cluster )
      {
        if ( !AAS_FloodClusterAreas_r(i, clusternum) )
          return 0;
        i = 0;
        break;
      }
    }
  }
  return 1;
}

// gladiator.dll: 10008AC0..10008B16
// gladi386.so:   000116F4..00011762
void __cdecl AAS_NumberClusterPortals(int clusternum)
{
  int i;
  int portalnum;
  aas_cluster_t *cluster;
  aas_portal_t *portal;

  cluster = &aasworld.clusters[clusternum];
  for ( i = 0; i < cluster->numreachabilityareas; i++ )
  {
    portalnum = aasworld.portalindex[cluster->firstportal + i];
    portal = &aasworld.portals[portalnum];
    if ( portal->frontcluster == clusternum )
      portal->clusterareanum[0] = cluster->numareas++;
    else
      portal->clusterareanum[1] = cluster->numareas++;
  }
}

// gladiator.dll: 10008B40..10008C35
// gladi386.so:   00011764..00011932
int AAS_FindClusters()
{
  int i; // ebx
  aas_cluster_t *cluster; // esi

  AAS_RemoveClusterAreas();
  for ( i = 1; i < aasworld.numareas; i++ )
  {
    if ( aasworld.areasettings[i].cluster == 0 && (aasworld.areasettings[i].contents & AREACONTENTS_CLUSTERPORTAL) == 0 )
    {
      if ( aasworld.numclusters >= 0x10000 )
      {
        AAS_Error("AAS_MAX_CLUSTERS");
        return 0;
      }
      cluster = &aasworld.clusters[aasworld.numclusters];
      cluster->numareas = 0;
      cluster->firstportal = aasworld.portalindexsize;
      cluster->numreachabilityareas = 0;
      if ( !AAS_FloodClusterAreas_r(i, aasworld.numclusters) )
        return 0;
      if ( !AAS_FloodClusterAreasUsingReachabilities(aasworld.numclusters) )
        return 0;
      AAS_NumberClusterPortals(aasworld.numclusters);
      Log_Write("cluster %d has %d areas", aasworld.numclusters, cluster->numareas);
      aasworld.numclusters++;
    }
  }
  return 1;
}

// gladiator.dll: 10008C80..10008D06
// gladi386.so:   00011934..000119E2
void AAS_CreatePortals()
{
  int i;
  aas_portal_t *portal;

  for ( i = 1; i < aasworld.numareas; i++ )
  {
    if ( (aasworld.areasettings[i].contents & AREACONTENTS_CLUSTERPORTAL) != 0 )
    {
      if ( aasworld.numportals >= 0x10000 )
      {
        AAS_Error("AAS_MAX_PORTALS");
        return;
      }
      portal = &aasworld.portals[aasworld.numportals];
      portal->areanum = i;
      portal->frontcluster = 0;
      portal->backcluster = 0;
      Log_Write("portal %d: area %d", aasworld.numportals, portal->areanum);
      aasworld.numportals++;
    }
  }
}

// gladiator.dll: 10008D40..10008DEE
// gladi386.so:   000119E4..00011AD5
void __cdecl AAS_ConnectedAreas_r(int *areanums, int numareas, int *connectedareas, int curarea)
{
  int i, j, otherareanum, facenum;
  aas_area_t *area;
  aas_face_t *face;

  connectedareas[curarea] = 1;
  area = &aasworld.areas[areanums[curarea]];
  for ( i = 0; i < area->numfaces; i++ )
  {
    facenum = abs(aasworld.faceindex[area->firstface + i]);
    face = &aasworld.faces[facenum];
    if ( (face->faceflags & FACE_SOLID) != 0 )
      continue;
    if ( face->frontarea != areanums[curarea] )
      otherareanum = face->frontarea;
    else
      otherareanum = face->backarea;
    for ( j = 0; j < numareas; j++ )
    {
      if ( areanums[j] == otherareanum )
        break;
    }
    if ( j == numareas )
      continue;
    if ( connectedareas[j] )
      continue;
    AAS_ConnectedAreas_r(areanums, numareas, connectedareas, j);
  }
}

// gladiator.dll: 10008E20..10008E8B
// gladi386.so:   00011AD8..00011C1C
qboolean __cdecl AAS_ConnectedAreas(_DWORD *areanums, int numareas)
{
  int connectedareas[MAX_PORTALAREAS]; // [esp+8h] [ebp-200h] BYREF
  int i;

  memset(connectedareas, 0, sizeof(connectedareas));
  if ( numareas < 1 )
    return 0;
  if ( numareas == 1 )
    return 1;
  AAS_ConnectedAreas_r(areanums, numareas, connectedareas, 0);
  for ( i = 0; i < numareas; i++ )
  {
    if ( !connectedareas[i] )
      return 0;
  }
  return 1;
}

// gladiator.dll: 10008EB0..10008FAF
// gladi386.so:   00011C1C..00011D7C
int __cdecl AAS_GetAdjacentAreasWithLessPresenceTypes_r(int *areanums, int numareas, int curareanum)
{
  aas_area_t *area;
  aas_face_t *face;
  int presencetype, otherpresencetype;
  int i, j, otherareanum, facenum;

  areanums[numareas++] = curareanum;
  area = &aasworld.areas[curareanum];
  presencetype = aasworld.areasettings[curareanum].presencetype;
  for ( i = 0; i < area->numfaces; i++ )
  {
    facenum = abs(aasworld.faceindex[area->firstface + i]);
    face = &aasworld.faces[facenum];
    if ( face->faceflags & FACE_SOLID )
      continue;
    if ( face->frontarea != curareanum )
      otherareanum = face->frontarea;
    else
      otherareanum = face->backarea;
    otherpresencetype = aasworld.areasettings[otherareanum].presencetype;
    if ( (presencetype & ~otherpresencetype) && !(otherpresencetype & ~presencetype) )
    {
      for ( j = 0; j < numareas; j++ )
      {
        if ( otherareanum == areanums[j] )
          break;
      }
      if ( j == numareas )
      {
        if ( numareas >= MAX_PORTALAREAS )
        {
          AAS_Error("MAX_PORTALAREAS");
          return numareas;
        }
        numareas = AAS_GetAdjacentAreasWithLessPresenceTypes_r(areanums, numareas, otherareanum);
      }
    }
  }
  return numareas;
}

// gladiator.dll: 10008FF0..1000944F
// gladi386.so:   00011D7C..000123E3
int __cdecl AAS_CheckAreaForPossiblePortals(int areanum)
{
  int i;
  int j;
  int k;
  int fen;
  int ben;
  int frontedgenum;
  int backedgenum;
  int facenum;
  int areanums[MAX_PORTALAREAS];
  int numareas;
  int otherareanum;
  int numareafrontfaces[MAX_PORTALAREAS];
  int numareabackfaces[MAX_PORTALAREAS];
  int frontfacenums[MAX_PORTALAREAS];
  int backfacenums[MAX_PORTALAREAS];
  int numfrontfaces;
  int numbackfaces;
  int frontareanums[MAX_PORTALAREAS];
  int backareanums[MAX_PORTALAREAS];
  int numfrontareas;
  int numbackareas;
  int frontplanenum;
  int backplanenum;
  int faceplanenum;
  aas_area_t *area;
  aas_face_t *frontface;
  aas_face_t *backface;
  aas_face_t *face;

  if ( aasworld.areasettings[areanum].contents & AREACONTENTS_CLUSTERPORTAL )
    return 0;
  if ( !(aasworld.areasettings[areanum].areaflags & AREA_GROUNDED) )
    return 0;
  memset(numareafrontfaces, 0, sizeof(numareafrontfaces));
  memset(numareabackfaces, 0, sizeof(numareabackfaces));
  numareas = numfrontfaces = numbackfaces = 0;
  numfrontareas = numbackareas = 0;
  frontplanenum = backplanenum = -1;
  numareas = AAS_GetAdjacentAreasWithLessPresenceTypes_r(areanums, 0, areanum);
  for ( i = 0; i < numareas; i++ )
  {
    area = &aasworld.areas[areanums[i]];
    for ( j = 0; j < area->numfaces; j++ )
    {
      facenum = abs(aasworld.faceindex[area->firstface + j]);
      face = &aasworld.faces[facenum];
      if ( face->faceflags & FACE_SOLID )
        continue;
      for ( k = 0; k < numareas; k++ )
      {
        if ( k == i )
          continue;
        if ( face->frontarea == areanums[k] || face->backarea == areanums[k] )
          break;
      }
      if ( k != numareas )
        continue;
      if ( face->frontarea == areanums[i] )
        otherareanum = face->backarea;
      else
        otherareanum = face->frontarea;
      if ( aasworld.areasettings[otherareanum].contents & AREACONTENTS_CLUSTERPORTAL )
        return 0;
      faceplanenum = face->planenum & ~1;
      if ( frontplanenum < 0 || faceplanenum == frontplanenum )
      {
        frontplanenum = faceplanenum;
        frontfacenums[numfrontfaces++] = facenum;
        for ( k = 0; k < numfrontareas; k++ )
        {
          if ( frontareanums[k] == otherareanum )
            break;
        }
        if ( k == numfrontareas )
          frontareanums[numfrontareas++] = otherareanum;
        numareafrontfaces[i]++;
      }
      else if ( backplanenum < 0 || faceplanenum == backplanenum )
      {
        backplanenum = faceplanenum;
        backfacenums[numbackfaces++] = facenum;
        for ( k = 0; k < numbackareas; k++ )
        {
          if ( backareanums[k] == otherareanum )
            break;
        }
        if ( k == numbackareas )
          backareanums[numbackareas++] = otherareanum;
        numareabackfaces[i]++;
      }
      else
      {
        return 0;
      }
    }
  }
  for ( i = 0; i < numareas; i++ )
  {
    if ( !numareafrontfaces[i] || !numareabackfaces[i] )
      return 0;
  }
  if ( !AAS_ConnectedAreas(frontareanums, numfrontareas) )
    return 0;
  if ( !AAS_ConnectedAreas(backareanums, numbackareas) )
    return 0;
  for ( i = 0; i < numfrontfaces; i++ )
  {
    frontface = &aasworld.faces[frontfacenums[i]];
    for ( fen = 0; fen < frontface->numedges; fen++ )
    {
      frontedgenum = abs(aasworld.edgeindex[frontface->firstedge + fen]);
      for ( j = 0; j < numbackfaces; j++ )
      {
        backface = &aasworld.faces[backfacenums[j]];
        for ( ben = 0; ben < backface->numedges; ben++ )
        {
          backedgenum = abs(aasworld.edgeindex[backface->firstedge + ben]);
          if ( frontedgenum == backedgenum )
            break;
        }
        if ( ben != backface->numedges )
          break;
      }
      if ( j != numbackfaces )
        break;
    }
    if ( fen != frontface->numedges )
      break;
  }
  if ( i != numfrontfaces )
    return 0;
  for ( i = 0; i < numareas; i++ )
  {
    aasworld.areasettings[areanums[i]].contents |= AREACONTENTS_CLUSTERPORTAL;
    aasworld.areasettings[areanums[i]].contents |= AREACONTENTS_ROUTEPORTAL;
    Log_Write("possible portal: %d", areanums[i]);
  }
  return numareas;
}

// gladiator.dll: 10009570..100095AB
// gladi386.so:   000123E4..00012432
int AAS_FindPossiblePortals()
{
  int i; // esi
  int numpossibleportals; // edi

  numpossibleportals = 0;
  for ( i = 1; i < aasworld.numareas; ++i )
    numpossibleportals += AAS_CheckAreaForPossiblePortals(i);
  return botimport.Print(PRT_MESSAGE, "\r%6d possible portals\n", numpossibleportals);
}

// gladiator.dll: 100095C0..100095F5
// gladi386.so:   00012434..0001247A
void AAS_RemoveAllPortals()
{
  int i;

  for ( i = 1; i < aasworld.numareas; i++ )
  {
    aasworld.areasettings[i].contents &= ~AREACONTENTS_CLUSTERPORTAL;
  }
}

// gladiator.dll: 10009610..100096A5
// gladi386.so:   0001247C..00012520
int AAS_TestPortals()
{
  int i;
  aas_portal_t *portal;

  for ( i = 1; i < aasworld.numportals; i++ )
  {
    portal = &((aas_portal_t *)aasworld.portals)[i];
    if ( !portal->frontcluster )
    {
      ((aas_areasettings_t *)aasworld.areasettings)[portal->areanum].contents &= ~AREACONTENTS_CLUSTERPORTAL;
      Log_Write("portal area %d has no front cluster\n", portal->areanum);
      return 0;
    }
    if ( !portal->backcluster )
    {
      ((aas_areasettings_t *)aasworld.areasettings)[portal->areanum].contents &= ~AREACONTENTS_CLUSTERPORTAL;
      Log_Write("portal area %d has no back cluster\n", portal->areanum);
      return 0;
    }
  }
  return 1;
}

// gladiator.dll: 100096E0..10009804
// gladi386.so:   00012520..00012827
void AAS_InitClustering()
{
  if ( !aasworld.loaded )
    return;
  if ( aasworld.numclusters >= 1
    && !(int)LibVarGetValue("forceclustering")
    && !(int)LibVarGetValue("forcereachability") )
  {
    return;
  }
  AAS_RemoveAllPortals();
  AAS_RemoveClusterAreas();
  AAS_FindPossiblePortals();
  if ( aasworld.portals )
    FreeMemory(aasworld.portals);
  aasworld.portals = GetClearedMemory(1310720);
  if ( aasworld.portalindex )
    FreeMemory(aasworld.portalindex);
  aasworld.portalindex = (int *)GetClearedMemory(0x40000);
  if ( aasworld.clusters )
    FreeMemory(aasworld.clusters);
  aasworld.clusters = GetClearedMemory(786432);
  while ( 1 )
  {
    aasworld.numportals = 1;
    aasworld.portalindexsize = 0;
    aasworld.numclusters = 1;
    AAS_CreatePortals();
    if ( !AAS_FindClusters() )
      continue;
    if ( AAS_TestPortals() )
      break;
  }
  aasworld.savefile = 1;
  botimport.Print(PRT_MESSAGE, "\r%6d portals created\n", aasworld.numportals);
  botimport.Print(PRT_MESSAGE, "\r%6d clusters created\n", aasworld.numclusters);
}
