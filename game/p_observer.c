//===========================================================================
//
// Name:				p_observer.c
// Function:		observer mode
// Programmer:		Mr Elusive (MrElusive@demigod.demon.nl)
// Last update:	1998-01-12
// Tab Size:		3
//
// Reconstructed: the released game source lacks this file.  It is in both 1999
// game libraries, gamex86.dll (10077d50..1007c175) and gamei386.so, and this
// text compiles to the bytes of both.
//
// The function names are gamei386.so's own, from its symbol table.  No name of a
// local variable is recorded, but each one here fits: cl.exe without optimisation
// orders a stack frame by a hash of the names, so a name either lands in the slot
// gamex86.dll uses or it does not.  Where several fit, the choice follows the
// ancestors of this code:
//   * KasCam 1.7, Karel Suhajda's QuakeC camera of 1997: the modes idle, flyby,
//     follow, death and fixed, their conditions and many of the numbers (333, 700,
//     1111, 170, 2048, 59 of 60, ...) are the same in KASCAM.QC;
//   * QuakeWorld's cl_cam.c, whose InitFlyby makes the search of Cam_GetFlyBySpot;
//   * Q3's BotEntityVisible, whose variables are those of Cam_EntityVisible.
//
//===========================================================================

#include "g_local.h"
#include "p_observer.h"

#ifdef OBSERVER

extern cvar_t *ra;	/* rocketarena cvar; gates leaving observer mode */
extern void SelectSpawnPoint(edict_t *ent, vec3_t origin, vec3_t angles);

// --- sub_10077d50 -----------------------------------------------------------
// Step `from` toward `to` by at most `maxstep` degrees, the shorter way around
// the circle.
//===========================================================================
float ChangeAngle(float from, float to, float maxstep)
{
	float diff;

	from = anglemod(from);
	to   = anglemod(to);

	if (from == to)
		return from;

	diff = to - from;
	if (to > from)
	{
		if (diff >  180.0) diff -= 360.0;
	}
	else
	{
		if (diff < -180.0) diff += 360.0;
	}

	if (diff > 0)
	{
		if (diff >  maxstep) diff =  maxstep;
	}
	else
	{
		if (diff < -maxstep) diff = -maxstep;
	}

	return anglemod(from + diff);
}

void ClientToggleObserver(edict_t *ent);
void SetClientView(edict_t *ent, vec3_t origin, vec3_t ang, vec3_t realang);
void ChangeCameraAnglesSmooth(float *out, vec3_t target, float frac, float maxstep);

// --- sub_10077e29 -----------------------------------------------------------
// Step pitch and yaw toward `target`, by at most 100 and 150 * frac * maxstep
// degrees; roll is copied.  Also brings target[0] from (180, 360] down to
// (-180, 0].
//===========================================================================
void ChangeCameraAnglesSmooth(float *out, vec3_t target, float frac, float maxstep)
{
	float tmp;

	if (target[0] > 180.0f)
		target[0] -= 360.0f;

	tmp    = 100.0f * frac * maxstep;
	out[0] = ChangeAngle(out[0], target[0], tmp);

	tmp    = 150.0f * frac * maxstep;
	out[1] = ChangeAngle(out[1], target[1], tmp);

	out[2] = target[2];
}

//===========================================================================
// AngleDifference                                            sub_10077eba
//
// ang1 - ang2 the short way around, in [-180, 180].
//===========================================================================
float AngleDifference(float ang1, float ang2)
{
	float diff;

	diff = ang1 - ang2;
	if (ang1 > ang2)
	{
		if (diff >  180.0) diff -= 360.0;
	}
	else
	{
		if (diff < -180.0) diff += 360.0;
	}
	return diff;
} //end of the function AngleDifference

// --- sub_10077f15 -----------------------------------------------------------
// Move the observer.  pmove.origin takes the coordinates as they are, not times
// eight as the engine's fixed-point format wants them: so in both originals.
//===========================================================================
void SetClientOrigin(edict_t *ent, vec3_t origin)
{
	VectorCopy(origin, ent->client->ps.pmove.origin);
	VectorCopy(origin, ent->s.origin);
}

// --- sub_10077f7d -----------------------------------------------------------
// Turn the observer's view to `ang`: delta_angles is what pmove adds to the angles
// of the command (`realang`).  The parameter names are p_observer.h's.
//===========================================================================
void ClientSetViewAngles(edict_t *ent, vec3_t ang, vec3_t realang)
{
	ent->client->ps.pmove.delta_angles[0] = ANGLE2SHORT(anglemod(AngleDifference(ang[0], realang[0])));
	ent->client->ps.pmove.delta_angles[1] = ANGLE2SHORT(anglemod(AngleDifference(ang[1], realang[1])));
	ent->client->ps.pmove.delta_angles[2] = ANGLE2SHORT(anglemod(AngleDifference(ang[2], realang[2])));
}

// --- sub_10078043 -----------------------------------------------------------
void SetClientView(edict_t *ent, vec3_t origin, vec3_t ang, vec3_t realang)
{
	SetClientOrigin(ent, origin);
	ClientSetViewAngles(ent, ang, realang);
} //end of the function SetClientView

// --- sub_1007806c -----------------------------------------------------------
// Print the target's name and score, if the observer wants that (CAMFL_NAME).
//===========================================================================
void Cam_Message(edict_t *ent, edict_t *target, char *prefix)
{
	char s2[128];
	char s3[128];

	if (!(ent->client->camera.flags & CAMFL_NAME))
		return;

	sprintf(s2, "%d", target->client->resp.score);

	if (target->client->resp.score != 1 && target->client->resp.score != -11)
		strcpy(s3, "frags");
	else
		strcpy(s3, "frag");

	gi.centerprintf(ent, "%s\n\n\n%s - %s %s",
	                prefix,
	                target->client->pers.netname,
	                s2,
	                s3);
}

// --- sub_10078125 -----------------------------------------------------------
// Can the camera see `point`?  Water is looked through where its surface is
// translucent, as in Q3's BotEntityVisible.
//===========================================================================
qboolean Cam_SpotVisible(edict_t *ent, vec3_t point)
{
	vec3_t start, end, eye;
	int contents_mask;
	trace_t trace;

	VectorCopy(ent->s.origin, eye);

	if (!gi.inPVS(eye, point))
		return false;

	contents_mask = CONTENTS_SOLID;
	VectorCopy(eye, start);
	VectorCopy(point,      end);

	if (gi.pointcontents(point) & MASK_WATER)
		contents_mask |= MASK_WATER;

	if (gi.pointcontents(eye) & MASK_WATER)
	{
		if (!(contents_mask & MASK_WATER))
		{
			VectorCopy(point,      start);
			VectorCopy(eye, end);
		}
		contents_mask ^= MASK_WATER;
	}

	trace = gi.trace(start, NULL, NULL, end, ent, contents_mask);

	if (trace.contents & MASK_WATER)
	{
		if (trace.surface == NULL || (trace.surface->flags & (SURF_TRANS33|SURF_TRANS66)))
		{
			contents_mask &= ~MASK_WATER;
			trace = gi.trace(trace.endpos, NULL, NULL, end, ent, contents_mask);
		}
	}

	if (trace.fraction >= 1.0f)
		return true;
	return false;
}

// --- sub_100782ad -----------------------------------------------------------
// The same for an entity: hitting it counts as seeing it.
//===========================================================================
qboolean Cam_EntityVisible(edict_t *ent, edict_t *target)
{
	vec3_t start, end, eye;
	edict_t *passent;
	edict_t *hitent;
	int contents_mask;
	trace_t trace;

	VectorCopy(ent->s.origin, eye);

	if (!gi.inPVS(eye, target->s.origin))
		return false;

	contents_mask = CONTENTS_SOLID;
	passent = ent;
	hitent = target;
	VectorCopy(eye,       start);
	VectorCopy(target->s.origin, end);

	if (gi.pointcontents(target->s.origin) & MASK_WATER)
		contents_mask |= MASK_WATER;

	if (gi.pointcontents(eye) & MASK_WATER)
	{
		if (!(contents_mask & MASK_WATER))
		{
			passent = target;
			hitent = ent;
			VectorCopy(target->s.origin, start);
			VectorCopy(eye,       end);
		}
		contents_mask ^= MASK_WATER;
	}

	trace = gi.trace(start, NULL, NULL, end, passent, contents_mask);

	if (trace.contents & MASK_WATER)
	{
		if (trace.surface == NULL || (trace.surface->flags & (SURF_TRANS33|SURF_TRANS66)))
		{
			contents_mask &= ~MASK_WATER;
			trace = gi.trace(trace.endpos, NULL, NULL, end, passent, contents_mask);
		}
	}

	if (trace.fraction >= 1.0f || trace.ent == hitent)
		return true;
	return false;
}

// --- sub_1007845f -----------------------------------------------------------
// The next client after `prev` (NULL: the first one) who plays, or NULL.
//===========================================================================
edict_t *Cam_Cycle(edict_t *prev)
{
	int i;
	edict_t *e;

	if (prev == NULL)
		i = 0;
	else
		i = (int)(prev - g_edicts);

	while (i < game.maxclients)
	{
		/* `g_edicts + 1 + i`, as in ClientCycleCamera and ClientSetCamera, is the one
		   spelling both 1999 compilers turn into the original code. */
		e = g_edicts + 1 + i;
		if (e->inuse)
		{
			if (!(e->flags & FL_OBSERVER))
			{
				if (stricmp(e->classname, "player") == 0)
					return e;
			}
		}
		i++;
	}
	return NULL;
}

//===========================================================================
// sub_100784f9 -- Cam_UpdateView
//
// Move the camera towards camera->dest, or put it there at once if speed is 0 or
// something is in the way, and turn it towards what the mode looks at.
//===========================================================================
void Cam_UpdateView(edict_t *ent, float speed, usercmd_t *ucmd)
{
	camera_t *camera;
	vec3_t vec;
	vec3_t angles;
	vec3_t realang;
	float length, frametime, movetime;
	trace_t trace;

	camera = &ent->client->camera;

	if (speed == 0.0f)
	{
		SetClientOrigin(ent, camera->dest);
		goto angles_phase;
	}

	trace = gi.trace(ent->s.origin, NULL, NULL, camera->dest,
	              ent, MASK_PLAYERSOLID);
	if (trace.fraction < 1.0)
	{
		SetClientOrigin(ent, camera->dest);
		goto angles_phase;
	}

	vec[0] = camera->dest[0] - ent->s.origin[0];
	vec[1] = camera->dest[1] - ent->s.origin[1];
	vec[2] = camera->dest[2] - ent->s.origin[2];
	length = VectorNormalize(vec);

	frametime = level.time - camera->lasttime;
	if (length < 0.0f)
		speed = -speed;
	movetime = (float)sqrt((double)(length / speed));
	if (frametime < movetime)
	{
		length = (speed * frametime) * (2.0f * movetime - frametime);
	}
	VectorScale(vec, length, vec);
	vec[0] += ent->s.origin[0];
	vec[1] += ent->s.origin[1];
	vec[2] += ent->s.origin[2];
	SetClientOrigin(ent, vec);

angles_phase:
	if (camera->state == 0)
	{
		vec[0] = camera->viewtarget[0] - camera->dest[0];
		vec[1] = camera->viewtarget[1] - camera->dest[1];
		vec[2] = camera->viewtarget[2] - camera->dest[2];
		vectoangles(vec, angles);
		ChangeCameraAnglesSmooth(camera->angles, angles, level.time - camera->lasttime, 0.2f);
	}
	else if (camera->state == 3)
	{
		ChangeCameraAnglesSmooth(camera->angles,
		             camera->ent->client->v_angle,
		             level.time - camera->lasttime,
		             0.8f);
	}
	else if (camera->state == 7)
	{
		vec[0] = camera->ent->s.origin[0] - ent->s.origin[0];
		vec[1] = camera->ent->s.origin[1] - ent->s.origin[1];
		vec[2] = camera->ent->s.origin[2] - ent->s.origin[2];
		vectoangles(vec, angles);
		ChangeCameraAnglesSmooth(camera->angles, angles, level.time - camera->lasttime, 0.2f);
	}
	else
	{
		vec[0] = camera->ent->s.origin[0] - ent->s.origin[0];
		vec[1] = camera->ent->s.origin[1] - ent->s.origin[1];
		vec[2] = camera->ent->s.origin[2] - ent->s.origin[2];
		vectoangles(vec, camera->angles);
	}

	realang[PITCH] = SHORT2ANGLE(ucmd->angles[PITCH]);
	realang[YAW]   = SHORT2ANGLE(ucmd->angles[YAW]);
	realang[ROLL]  = SHORT2ANGLE(ucmd->angles[ROLL]);
	ClientSetViewAngles(ent, camera->angles, realang);

	camera->lasttime = level.time;
} //end of the function Cam_UpdateView

// --- sub_1007886c -----------------------------------------------------------
// Make the present position and view the ones the camera wants (KasCam's
// CamSetAuto).
//===========================================================================
void Cam_SetAuto(edict_t *ent, usercmd_t *ucmd)
{
	camera_t *camera;
	vec3_t forward;

	camera = &ent->client->camera;

	camera->dest[0] = ent->s.origin[0];
	camera->dest[1] = ent->s.origin[1];
	camera->dest[2] = ent->s.origin[2];

	AngleVectors(camera->angles, forward, NULL, NULL);

	camera->viewtarget[0] = ent->s.origin[0] + forward[0];
	camera->viewtarget[1] = ent->s.origin[1] + forward[1];
	camera->viewtarget[2] = ent->s.origin[2] + forward[2];

	Cam_UpdateView(ent, 0, ucmd);
}

// --- sub_100788ff -----------------------------------------------------------
// Nobody to look at (CamGoIdle).
//===========================================================================
void Cam_EnterIdleMode(edict_t *ent, usercmd_t *ucmd)
{
	camera_t *camera = &ent->client->camera;

	Cam_SetAuto(ent, ucmd);

	camera->state       = 0;
	camera->pause_time  = level.time + 2.0f;
	camera->search_time = level.time;
	camera->dest2[0]    = camera->viewtarget[0];
	camera->dest2[1]    = camera->viewtarget[1];
	camera->dest2[2]    = camera->viewtarget[2];
	camera->ent         = ent;
}

// --- sub_1007897a -----------------------------------------------------------
// The client died: stay here and watch the corpse (CamGoDeath).
//===========================================================================
void Cam_EnterDeathMode(edict_t *ent)
{
	camera_t *camera = &ent->client->camera;

	Cam_Message(ent, camera->ent, "");

	camera->dest[0]     = ent->s.origin[0];
	camera->dest[1]     = ent->s.origin[1];
	camera->dest[2]     = ent->s.origin[2];
	camera->state       = 7;
	camera->pause_time  = level.time + 2.0f;
	camera->lastent     = NULL;
	camera->search_time = level.time + 5.0f;
}

// --- sub_10078a04 -----------------------------------------------------------
// The place 90 units behind and 16 above the eyes of the client, pulled in front
// of whatever is in between.
//===========================================================================
void Cam_GetFollowSpot(edict_t *ent, vec3_t out)
{
	vec3_t start, end, up, vec, offset, ang, v_forward;
	camera_t *camera;
	trace_t trace;

	camera = &ent->client->camera;

	ang[0] = camera->angles[0];
	ang[1] = camera->angles[1];
	ang[2] = camera->angles[2];

	AngleVectors(ang, NULL, NULL, up);

	/* `+ 0`: gamex86.dll adds the constant 0.0, where UpdateChaseCamera has the
	   offset of the chase camera; gcc folds it away */
	ang[1] = anglemod(ang[1] + 0);
	ang[0] = 0.0f;
	AngleVectors(ang, v_forward, NULL, NULL);

	/* forward without pitch, tilted until it is perpendicular to up */
	vec[0] = v_forward[0];
	vec[1] = v_forward[1];
	vec[2] = (vec[0]*up[0] + vec[1]*up[1]) * -1.0 / up[2];
	VectorNormalize(vec);

	VectorScale(vec, -90.0f, offset);
	offset[2] += 16.0f;

	start[0] = camera->ent->client->ps.viewoffset[0] + camera->ent->s.origin[0];
	start[1] = camera->ent->client->ps.viewoffset[1] + camera->ent->s.origin[1];
	start[2] = camera->ent->client->ps.viewoffset[2] + camera->ent->s.origin[2];

	end[0] = start[0] + offset[0];
	end[1] = start[1] + offset[1];
	end[2] = start[2] + offset[2];

	trace = gi.trace(start, NULL, NULL, end, camera->ent, MASK_PLAYERSOLID);

	if (trace.fraction < 1.0 && trace.ent != g_edicts)
		VectorMA(trace.endpos, 70.0f, trace.plane.normal, out);
	else
		VectorMA(trace.endpos, 20.0f, vec, out);
}

// --- sub_10078bcc -----------------------------------------------------------
// What the client looks at, or its corpse (GetFollowTrg).
//===========================================================================
void Cam_GetFollowTarget(edict_t *ent, vec3_t out)
{
	vec3_t forward;
	camera_t *camera;

	camera = &ent->client->camera;

	if (camera->ent->deadflag == 0)
	{
		AngleVectors(camera->angles, forward, NULL, NULL);
		VectorMA(camera->ent->s.origin, 2048.0f, forward, out);
	}
	else
	{
		out[0] = camera->ent->s.origin[0];
		out[1] = camera->ent->s.origin[1];
		out[2] = camera->ent->s.origin[2];
	}
}

// --- sub_10078c53 -----------------------------------------------------------
// How good is the place 700 units along `ofs` from the client, or in front of the
// wall in between (TryFlybyVector)?  0 is best, 1111 useless.  The best distance is
// 333 units; less than 50, solid, and behind an opaque water surface are no use.
// Leaves `ofs` normalised and scaled to 700.
//===========================================================================
float Cam_TryFlyByVector(edict_t *ent, vec3_t ofs, vec3_t out_endpos)
{
	vec3_t org, vec, dir, start, end;
	vec3_t mins = {-8, -8, -8}, maxs = {8, 8, 8};
	trace_t trace;
	camera_t *camera = &ent->client->camera;
	int pc1, pc2;
	float len;

	VectorNormalize(ofs);
	VectorScale(ofs, 5.0f,   vec);
	VectorScale(ofs, 700.0f, ofs);

	VectorCopy(camera->ent->s.origin, org);
	org[2] = camera->ent->absmax[2] - 8.0f;

	end[0] = org[0] + ofs[0];
	end[1] = org[1] + ofs[1];
	end[2] = org[2] + ofs[2];

	trace = gi.trace(org, mins, maxs, end, camera->ent, MASK_PLAYERSOLID);

	if (trace.ent != g_edicts)
		return 1111.0f;

	out_endpos[0] = trace.endpos[0] - vec[0];
	out_endpos[1] = trace.endpos[1] - vec[1];
	out_endpos[2] = trace.endpos[2] - vec[2];

	if (gi.pointcontents(out_endpos) & CONTENTS_SOLID)
		return 1111.0f;

	pc1 = gi.pointcontents(org) & MASK_WATER;
	pc2 = gi.pointcontents(out_endpos) & MASK_WATER;

	if (pc1 && !pc2)
	{
		VectorCopy(trace.endpos, start);
		trace = gi.trace(start, NULL, NULL, org, camera->ent,
		              MASK_PLAYERSOLID|MASK_WATER);
	}
	else if (!pc1 && pc2)
	{
		VectorCopy(trace.endpos, end);
		trace = gi.trace(org, NULL, NULL, end, camera->ent,
		              MASK_PLAYERSOLID|MASK_WATER);
	}

	if (trace.contents & MASK_WATER)
	{
		if (!trace.surface)
			return 1111.0f;
		if (!(trace.surface->flags & (SURF_TRANS33|SURF_TRANS66)))
			return 1111.0f;
	}

	dir[0] = camera->ent->s.origin[0] - out_endpos[0];
	dir[1] = camera->ent->s.origin[1] - out_endpos[1];
	dir[2] = camera->ent->s.origin[2] - out_endpos[2];
	len = VectorLength(dir);
	if (len < 50)
		return 1111;

	return fabs(333 - len);
}

// --- sub_10078f4a -----------------------------------------------------------
// Find a place to watch the client from (CamInitFlybyMode): six tiers of
// directions, each tried only if those before found nothing.  `target` is not used,
// in either original.  After tier 3 forward and right are 700 units long, because
// Cam_TryFlyByVector scales what it is given.
//===========================================================================
#define TRY_CANDIDATE(ofs_expr) { \
		ofs_expr; \
		f = Cam_TryFlyByVector(ent, dir, vec); \
		if (f < max) { \
			max = f; \
			VectorCopy(vec, vec2); \
		} \
	}

qboolean Cam_GetFlyBySpot(edict_t *ent, edict_t *target, vec3_t out)
{
	float f, max;
	vec3_t dir, vec, vec2;
	vec3_t forward, right, up;
	camera_t *camera;

	camera = &ent->client->camera;

	vec2[0] = vec2[1] = vec2[2] = 0;
	vec2[2] = camera->ent->s.angles[2];

	AngleVectors(vec2, forward, right, up);
	VectorScale(forward, 3.0f, forward);
	max = 1000.0f;

	/* Tier 0: ±3fwd ±right combined with +up */
	TRY_CANDIDATE((VectorAdd     (up, forward, dir),
	               VectorAdd     (dir, right, dir)));
	TRY_CANDIDATE((VectorSubtract(up, forward, dir),
	               VectorAdd     (dir, right, dir)));
	TRY_CANDIDATE((VectorAdd     (up, forward, dir),
	               VectorSubtract(dir, right, dir)));
	TRY_CANDIDATE((VectorSubtract(up, forward, dir),
	               VectorSubtract(dir, right, dir)));

	if (max >= 1000.0f)
	{
		/* Tier 1: ±3fwd alone or ±right alone, combined with +up */
		TRY_CANDIDATE( VectorAdd     (up, forward,   dir));
		TRY_CANDIDATE( VectorSubtract(up, forward,   dir));
		TRY_CANDIDATE( VectorAdd     (up, right, dir));
		TRY_CANDIDATE( VectorSubtract(up, right, dir));
	}

	if (max >= 1000.0f)
	{
		/* Tier 2: ±3fwd ±right at target altitude */
		TRY_CANDIDATE( VectorAdd     (forward,   right, dir));
		TRY_CANDIDATE( VectorSubtract(forward,   right, dir));
		TRY_CANDIDATE( VectorSubtract(right, forward,   dir));
		TRY_CANDIDATE((VectorClear   (dir),
		               VectorSubtract(dir, forward,   dir),
		               VectorSubtract(dir, right, dir)));
	}

	if (max >= 1000.0f)
	{
		/* Tier 3: ±forward or ±right alone */
		f = Cam_TryFlyByVector(ent, forward,   vec);
		if (f < max) { max = f; VectorCopy(vec, vec2); }
		f = Cam_TryFlyByVector(ent, right, vec);
		if (f < max) { max = f; VectorCopy(vec, vec2); }
		TRY_CANDIDATE((VectorClear(dir), VectorSubtract(dir, forward,   dir)));
		TRY_CANDIDATE((VectorClear(dir), VectorSubtract(dir, right, dir)));
	}

	if (max >= 1000.0f)
	{
		/* Tier 4: -up combined with ±forward ±right */
		TRY_CANDIDATE((VectorClear(dir),
		               VectorSubtract(dir, up,    dir),
		               VectorAdd     (dir, forward,   dir),
		               VectorAdd     (dir, right, dir)));
		TRY_CANDIDATE((VectorClear(dir),
		               VectorSubtract(dir, up,    dir),
		               VectorSubtract(dir, forward,   dir),
		               VectorAdd     (dir, right, dir)));
		TRY_CANDIDATE((VectorClear(dir),
		               VectorSubtract(dir, up,    dir),
		               VectorAdd     (dir, forward,   dir),
		               VectorSubtract(dir, right, dir)));
		TRY_CANDIDATE((VectorClear(dir),
		               VectorSubtract(dir, up,    dir),
		               VectorSubtract(dir, forward,   dir),
		               VectorSubtract(dir, right, dir)));
	}

	if (max >= 1000.0f)
	{
		/* Tier 5: -up combined with ±forward alone or ±right alone */
		TRY_CANDIDATE((VectorClear(dir),
		               VectorSubtract(dir, up,  dir),
		               VectorAdd     (dir, forward, dir)));
		TRY_CANDIDATE((VectorClear(dir),
		               VectorSubtract(dir, up,    dir),
		               VectorAdd     (dir, right, dir)));
		TRY_CANDIDATE((VectorClear(dir),
		               VectorSubtract(dir, up,  dir),
		               VectorSubtract(dir, forward, dir)));
		TRY_CANDIDATE((VectorClear(dir),
		               VectorSubtract(dir, up,    dir),
		               VectorSubtract(dir, right, dir)));
	}

	if (max >= 1000.0f)
		return false;

	VectorCopy(vec2, out);
	return true;
}
#undef TRY_CANDIDATE

// --- sub_10079a92 -----------------------------------------------------------
// What the flyby camera looks at.  maxs is relative to the entity, so the height is
// wrong: absmax must have been meant, as in Cam_TryFlyByVector.  So in both
// originals.
//===========================================================================
void Cam_GetFlyByTarget(edict_t *src, vec3_t spot)
{
	spot[0] = src->s.origin[0];
	spot[1] = src->s.origin[1];
	spot[2] = src->s.origin[2];
	spot[2] = src->maxs[2] - 8.0f;
}

// --- sub_10079acf -----------------------------------------------------------
// Go to a place from which `target` can be watched (CamInitFlybyMode).
//===========================================================================
void Cam_EnterFlyByMode(edict_t *ent, edict_t *target, usercmd_t *ucmd)
{
	camera_t *camera;
	vec3_t dir;
	vec3_t vec;

	camera = &ent->client->camera;

	camera->pause_time = level.time + 0.4;

	if (camera->ent != target)
	{
		camera->ent = target;
		if (camera->lastent != camera->ent)
		{
			Cam_Message(ent, camera->ent, "looking at");
			camera->lastent = target;
		}
	}

	if (!Cam_GetFlyBySpot(ent, target, vec))
	{
		Cam_EnterIdleMode(ent, ucmd);
		camera->pause_time = level.time + 2.0f;
		return;
	}

	Cam_GetFlyByTarget(camera->ent, camera->viewtarget);

	camera->dest[0] = vec[0];
	camera->dest[1] = vec[1];
	camera->dest[2] = vec[2];
	camera->state   = 2;

	dir[0] = camera->dest[0] - camera->viewtarget[0];
	dir[1] = camera->dest[1] - camera->viewtarget[1];
	dir[2] = camera->dest[2] - camera->viewtarget[2];

	camera->maxflybydist = VectorLength(dir) * 1.5;
	if (camera->maxflybydist < 500.0f) camera->maxflybydist = 500.0f;

	Cam_UpdateView(ent, 0, ucmd);
}

//===========================================================================
// sub_10079c26 -- Cam_DeathThink
//
// Watch the corpse until it lies still.
//===========================================================================
void Cam_DeathThink(edict_t *ent, usercmd_t *ucmd)
{
	float f;
	vec3_t dir;
	camera_t *camera;

	camera = &ent->client->camera;

	if (camera->search_time < level.time)
	{
		Cam_EnterIdleMode(ent, ucmd);
		return;
	}

	if (strcmp(camera->ent->classname, "bodyque") != 0
	    && camera->ent->deadflag == 0)
	{
		if (camera->ent->goalentity != NULL)
			camera->ent = camera->ent->goalentity;
		else
		{
			Cam_EnterIdleMode(ent, ucmd);
			return;
		}
	}

	if (camera->ent->inuse && camera->ent != ent)
	{
		dir[0] = ent->s.origin[0] - camera->dest[0];
		dir[1] = ent->s.origin[1] - camera->dest[1];
		dir[2] = ent->s.origin[2] - camera->dest[2];
		f = VectorLength(dir);
		if (f > 10.0f)
		{
			f = level.time + 1.5;
			if (camera->pause_time < f)
				camera->pause_time = f;
		}
	}

	if (level.time > camera->pause_time)
	{
		Cam_EnterIdleMode(ent, ucmd);
		return;
	}

	if (camera->ent->inuse && camera->ent != ent)
	{
		camera->viewtarget[0] = camera->ent->s.origin[0];
		camera->viewtarget[1] = camera->ent->s.origin[1];
		camera->viewtarget[2] = camera->ent->s.origin[2];
		camera->viewtarget[2] += 8.0f;

		if (!Cam_SpotVisible(ent, camera->viewtarget))
		{
			if (camera->ent->velocity[0] == 0.0f && camera->ent->velocity[1] == 0.0f)
			{
				Cam_EnterIdleMode(ent, ucmd);
				return;
			}
			Cam_EnterFlyByMode(ent, camera->ent, ucmd);
			camera->state = 7;
			camera->pause_time = level.time + 2.0f;
		}

		if (camera->ent->velocity[0] != 0.0f || camera->ent->velocity[1] != 0.0f)
			camera->pause_time = level.time + 2.0f;
	}

	// not more than 60 units away
	dir[0] = camera->dest[0] - camera->viewtarget[0];
	dir[1] = camera->dest[1] - camera->viewtarget[1];
	dir[2] = camera->dest[2] - camera->viewtarget[2];
	if (VectorLength(dir) > 60.0f)
	{
		camera->dest[0] = camera->dest[0] - camera->viewtarget[0];
		camera->dest[1] = camera->dest[1] - camera->viewtarget[1];
		camera->dest[2] = camera->dest[2] - camera->viewtarget[2];
		VectorNormalize(camera->dest);
		VectorMA(camera->viewtarget, 59.0f, camera->dest, camera->dest);
	}
} //end of the function Cam_DeathThink

//===========================================================================
// sub_10079f4d -- Cam_FixedThink
//
// All that is left of KasCam's fixed mode; nothing sets state 1.
//===========================================================================
void Cam_FixedThink(edict_t *ent, usercmd_t *ucmd)
{
	gi.centerprintf(ent, "fixed mode");
} //end of the function Cam_FixedThink

//===========================================================================
// sub_10079f64 -- Cam_FlyByThink
//
// Watch the client from one place, find another place once it is out of sight, and
// follow it when it comes close and looks away (CamFlyByThink).
//===========================================================================
void Cam_FlyByThink(edict_t *ent, usercmd_t *ucmd)
{
	camera_t *camera = &ent->client->camera;
	vec3_t vec;
	vec3_t dir;
	float p1, grad;

	if (camera->ent->deadflag != 0)
	{
		if (level.time < 31.0f)
		{
			Cam_EnterIdleMode(ent, ucmd);
			return;
		}
		Cam_EnterDeathMode(ent);
		return;
	}

	// the client stands on something other than the world
	if (camera->ent->groundentity != NULL && camera->ent->groundentity != g_edicts)
	{
		Cam_GetFollowSpot(ent, vec);
		if (Cam_SpotVisible(ent, vec))
		{
			camera->state = 3;
			camera->pause_time = level.time + 10.0f;
			return;
		}
	}

	dir[0] = camera->dest[0] - camera->ent->s.origin[0];
	dir[1] = camera->dest[1] - camera->ent->s.origin[1];
	dir[2] = camera->dest[2] - camera->ent->s.origin[2];
	p1 = VectorLength(dir);

	if ((Cam_EntityVisible(ent, camera->ent) && camera->maxflybydist > p1)
	    || camera->pause_time > level.time)
	{
		Cam_GetFlyByTarget(camera->ent, camera->viewtarget);
	}
	else
	{
		Cam_EnterFlyByMode(ent, camera->ent, ucmd);
	}

	dir[0] = camera->ent->s.origin[0] - ent->s.origin[0];
	dir[1] = camera->ent->s.origin[1] - ent->s.origin[1];
	dir[2] = camera->ent->s.origin[2] - ent->s.origin[2];
	p1 = VectorLength(dir);

	if (p1 < 170.0f)
	{
		grad = (float)fabs((double)
		           (camera->ent->s.angles[YAW] - ent->s.angles[YAW]));
		if (grad > 180.0f)
			grad = 360.0f - grad;

		if (grad < 30.0f)
		{
			Cam_GetFollowSpot(ent, vec);
			if (Cam_SpotVisible(ent, vec))
			{
				camera->state = 3;
				camera->pause_time = level.time + 10.0f;
				return;
			}
		}
	}

	if (camera->search_time < level.time)
		Cam_EnterIdleMode(ent, ucmd);
} //end of the function Cam_FlyByThink

//===========================================================================
// sub_1007a1d2 -- Cam_FollowThink
//
// Stay behind the client (CamFollowThink).
//===========================================================================
void Cam_FollowThink(edict_t *ent, usercmd_t *ucmd)
{
	camera_t *camera = &ent->client->camera;

	if (camera->ent->deadflag != 0)
	{
		if (level.time < 31.0f)
		{
			Cam_EnterIdleMode(ent, ucmd);
			return;
		}
		Cam_EnterDeathMode(ent);
		return;
	}

	if (Cam_EntityVisible(ent, camera->ent))
	{
		Cam_GetFollowSpot(ent, camera->dest);
		Cam_GetFollowTarget(ent, camera->viewtarget);
		if ((gi.pointcontents(camera->dest) & CONTENTS_SOLID)
		    || camera->pause_time < level.time)
		{
			Cam_EnterFlyByMode(ent, camera->ent, ucmd);
		}
	}
	else
	{
		Cam_EnterFlyByMode(ent, camera->ent, ucmd);
	}

	if (camera->search_time < level.time)
		Cam_EnterIdleMode(ent, ucmd);
} //end of the function Cam_FollowThink

//===========================================================================
// sub_1007a2e7 -- Cam_IdleThink
//
// Pick a client: the one the user asked for, else the healthiest, the best or any
// (CamIdleThink).  With nobody there, look around and wander about.
//===========================================================================
void Cam_IdleThink(edict_t *ent, usercmd_t *ucmd)
{
	float p1, p2, t1, t2;
	vec3_t dir, vec, vec2, angles, forward;
	edict_t *ent2, *e;
	camera_t *camera;
	trace_t trace;

	camera = &ent->client->camera;
	ent2 = ent;
	if (camera->lastent && !camera->lastent->deadflag) ent2 = camera->lastent;
	p2 = -1;
	p1 = random() * 5;
	//if there is a goal entity
	if (camera->goalent)
	{
		if (!camera->goalent->deadflag) ent2 = camera->goalent;
		else ent2 = ent;
	} //end if
	//the client with the most health
	else if (p1 < 1)
	{
		e = Cam_Cycle(NULL);
		while (e)
		{
			if (e != camera->lastent && !e->deadflag)
			{
				p1 = e->health;
				if (p2 < p1)
				{
					ent2 = e;
					p2 = p1;
				} //end if
			} //end if
			e = Cam_Cycle(e);
		} //end while
	} //end else if
	//the client with the highest score
	else if (p1 < 2)
	{
		e = Cam_Cycle(NULL);
		while (e)
		{
			if (e != camera->lastent && !e->deadflag)
			{
				p1 = e->client->resp.score;
				if (p1 < 0) p1 = 0;
				if (p2 < p1)
				{
					ent2 = e;
					p2 = p1;
				} //end if
			} //end if
			e = Cam_Cycle(e);
		} //end while
	} //end else if
	//a random client
	else
	{
		p2 = 0;
		e = Cam_Cycle(NULL);
		while (e)
		{
			if (e != camera->lastent && !e->deadflag) p2 = p2 + 1;
			e = Cam_Cycle(e);
		} //end while
		if (p2 > 0)
		{
			p2 = p2 * random();
			e = NULL;
			do
			{
				do
				{
					e = Cam_Cycle(e);
				} while (e == camera->lastent || e->deadflag);
				p2 = p2 - 1;
			} while (p2 > 0);
			if (e) ent2 = e;
		} //end if
	} //end else
	//if an interesting client was found
	if (ent2 != ent)
	{
		Cam_EnterFlyByMode(ent, ent2, ucmd);
		camera->delay = level.time + 10;
		camera->search_time = level.time + 60;
	} //end if
	//idle moves
	else
	{
		camera->ent = ent;
		trace = gi.trace(camera->dest, NULL, NULL, camera->viewtarget, ent, MASK_PLAYERSOLID);
		VectorCopy(trace.endpos, camera->viewtarget);
		vec[PITCH] = random() * 40 - 20;
		vec[YAW] = random() * 360;
		vec[ROLL] = 0;
		t1 = vec[YAW];
		if (!VectorCompare(ent->s.origin, camera->dest))
		{
			VectorSubtract(ent->s.origin, camera->dest, vec2);
			vectoangles(vec2, angles);
			VectorCopy(angles, vec2);
			t2 = vec2[YAW];
		} //end if
		else
		{
			t2 = 0;
		} //end else
		t1 = anglemod(t1);
		AngleVectors(vec, forward, NULL, NULL);
		VectorScale(forward, 2000, vec);
		VectorSubtract(camera->dest2, camera->dest, dir);
		p2 = VectorLength(dir);
		if (fabs(anglemod(t1 - t2)) > 60)
		{
			VectorAdd(camera->dest, vec2, vec);
			trace = gi.trace(camera->dest, NULL, NULL, vec2, ent, MASK_PLAYERSOLID);
			VectorCopy(trace.endpos, vec2);
			VectorSubtract(vec2, camera->dest, dir);
			p1 = VectorLength(dir);
			if (p1 > p2)
			{
				VectorCopy(vec2, camera->dest2);
				p2 = p1;
			} //end if
		} //end if
		t1 = t1 + 180;
		t1 = anglemod(t1);
		if (fabs(anglemod(t1 - t2)) > 60)
		{
			VectorSubtract(camera->dest, vec, vec2);
			trace = gi.trace(camera->dest, NULL, NULL, vec2, ent, MASK_PLAYERSOLID);
			VectorCopy(trace.endpos, vec2);
			VectorSubtract(vec2, camera->dest, dir);
			p1 = VectorLength(dir);
			if (p1 > p2)
			{
				VectorCopy(vec2, camera->dest2);
				p2 = p1;
			} //end if
		} //end if
		if (camera->pause_time < level.time)
		{
			camera->pause_time = level.time + 3 + 2 * random();
			VectorCopy(camera->dest2, camera->viewtarget);
		} //end if
		if (camera->search_time < level.time)
		{
			VectorSubtract(camera->dest, camera->viewtarget, vec);
			VectorNormalize(vec);
			VectorScale(vec, random() * 50 + 5, vec);
			VectorAdd(vec, camera->viewtarget, vec);
			trace = gi.trace(ent->s.origin, NULL, NULL, vec, ent, MASK_PLAYERSOLID);
			if (trace.fraction >= 1)
			{
				VectorCopy(vec, camera->dest);
				VectorCopy(camera->viewtarget, camera->dest2);
				camera->search_time = level.time + 8 + random() * 5;
			} //end if
			else
			{
				VectorCopy(camera->dest, camera->dest2);
				camera->search_time = level.time + 1 + random();
			} //end else
		} //end if
	} //end else
} //end of the function Cam_IdleThink

//===========================================================================
// sub_1007abd5 -- Cam_Think
//
// Every frame while the autocam is on (CamThink).
//===========================================================================
void Cam_Think(edict_t *ent, usercmd_t *ucmd)
{
	camera_t *camera;

	camera = &ent->client->camera;
	if (camera->state == 0)
	{
		Cam_IdleThink(ent, ucmd);
		Cam_UpdateView(ent, 1.0, ucmd);
	} //end if
	else if (camera->state == 2)
	{
		Cam_FlyByThink(ent, ucmd);
		Cam_UpdateView(ent, 0.0, ucmd);
	} //end else if
	else if (camera->state == 3)
	{
		Cam_FollowThink(ent, ucmd);
		Cam_UpdateView(ent, 0.0, ucmd);
	} //end else if
	else if (camera->state == 7)
	{
		Cam_DeathThink(ent, ucmd);
		Cam_UpdateView(ent, 100.0, ucmd);
	} //end else if
	else if (camera->state == 1)
	{
		Cam_FixedThink(ent, ucmd);
		Cam_UpdateView(ent, 0.0, ucmd);
	} //end else if
	else
	{
		camera->state = 0;
	} //end else
} //end of the function Cam_Think

//===========================================================================
// sub_1007ace3 -- ChangeChaseCamOffset
//
// FAITHFUL 1999 BUG, do NOT "fix": the second threshold of each pair tests
// the SAME constant, `> 3` then `< 3` (and `> 10` then `< 10`), not -3 / -10,
// so the offsets move whenever the difference is not exactly 3 (or 10).  Both
// originals prove it: gamex86.dll compares against one .rdata constant twice
// (ds:0x10092140 for 3, ds:0x10092168 for 10) where the +-20 and +-48 clamps
// use two, and gamei386.so keeps the one 3.0 on the x87 stack for both tests.
//===========================================================================
void ChangeChaseCamOffset(edict_t *ent, usercmd_t *ucmd)
{
	vec3_t diff, ang;
	camera_t *camera;
	cvar_t *m_pitch;
	float mpitch, pitchfactor;

	camera = &ent->client->camera;
	ang[PITCH] = anglemod(SHORT2ANGLE(ucmd->angles[PITCH]) + SHORT2ANGLE(ent->client->ps.pmove.delta_angles[PITCH]));
	ang[YAW] = anglemod(SHORT2ANGLE(ucmd->angles[YAW]) + SHORT2ANGLE(ent->client->ps.pmove.delta_angles[YAW]));
	ang[ROLL] = anglemod(SHORT2ANGLE(ucmd->angles[ROLL]) + SHORT2ANGLE(ent->client->ps.pmove.delta_angles[ROLL]));
	camera->angles[0] = anglemod(camera->angles[0]);
	camera->angles[1] = anglemod(camera->angles[1]);
	camera->angles[2] = anglemod(camera->angles[2]);
	diff[PITCH] = AngleDifference(ang[PITCH], camera->angles[PITCH]);
	diff[YAW]   = AngleDifference(ang[YAW],   camera->angles[YAW]);
	diff[ROLL]  = AngleDifference(ang[ROLL],  camera->angles[ROLL]);

	if (diff[PITCH] >  20.0f) diff[PITCH] =  20.0f;
	else if (diff[PITCH] < -20.0f) diff[PITCH] = -20.0f;

	// the offset moves with m_pitch, -0.022 being the default
	m_pitch = gi.cvar("m_pitch", 0, 0);
	mpitch = -0.022f;
	if (m_pitch && m_pitch->value != 0.0f)
		mpitch = m_pitch->value;
	pitchfactor = -0.022 / mpitch;

	// chaseoffset: [PITCH] is the distance, [YAW] the angle, [ROLL] the height
	if (ucmd->buttons & BUTTON_ATTACK)
	{
		if (diff[PITCH] >  3.0f)
			camera->chaseoffset[ROLL] += pitchfactor * diff[PITCH] * 0.5;
		else if (diff[PITCH] < 3.0f)
			camera->chaseoffset[ROLL] += pitchfactor * diff[PITCH] * 0.5;
	}
	else
	{
		if (diff[PITCH] >  3.0f)
			camera->chaseoffset[PITCH] -= pitchfactor * diff[PITCH] * 0.5;
		else if (diff[PITCH] < 3.0f)
			camera->chaseoffset[PITCH] -= pitchfactor * diff[PITCH] * 0.5;
	}

	if (diff[YAW] >  10.0f)
	{
		camera->chaseoffset[YAW] += diff[YAW] * 0.2;
		camera->chaseoffset[YAW]  = anglemod(camera->chaseoffset[YAW]);
	}
	else if (diff[YAW] < 10.0f)
	{
		camera->chaseoffset[YAW] += diff[YAW] * 0.2;
		camera->chaseoffset[YAW]  = anglemod(camera->chaseoffset[YAW]);
	}

	if (camera->chaseoffset[PITCH] >  100.0f) camera->chaseoffset[PITCH] = 100.0f;
	else if (camera->chaseoffset[PITCH] < 32.0f) camera->chaseoffset[PITCH] = 32.0f;

	if (camera->chaseoffset[ROLL] >  48.0f) camera->chaseoffset[ROLL] =  48.0f;
	else if (camera->chaseoffset[ROLL] < -48.0f) camera->chaseoffset[ROLL] = -48.0f;
} //end of the function ChangeChaseCamOffset

//===========================================================================
// UpdateChaseCamera                                       sub_1007b05d
//
// Every frame while the chasecam is on: stay at chaseoffset from the client's
// eyes, 5 units in front of a wall.
//===========================================================================
void UpdateChaseCamera(edict_t *ent, usercmd_t *ucmd)
{
	camera_t *camera;
	vec3_t ang, up, vec, v_forward, offset, vec2, realang;
	trace_t trace;

	if (!(ent->client->camera.flags & CAMFL_FIXED))
		ChangeChaseCamOffset(ent, ucmd);

	camera = &ent->client->camera;
	if (camera->flags & CAMFL_NOSMOOTHING)
	{
		VectorCopy(camera->ent->client->v_angle, camera->ent_angles);
	} //end if
	else
	{
		ChangeCameraAnglesSmooth(camera->ent_angles,
		             camera->ent->client->v_angle,
		             level.time - camera->lasttime,
		             1.0f);
	} //end else
	camera->lasttime = level.time;

	VectorCopy(camera->ent_angles, ang);
	AngleVectors(ang, NULL, NULL, up);

	ang[YAW] = anglemod(ang[YAW] + camera->chaseoffset[YAW]);
	ang[PITCH] = 0;
	AngleVectors(ang, v_forward, NULL, NULL);

	/* forward without pitch, tilted until it is perpendicular to up */
	vec[0] = v_forward[0];
	vec[1] = v_forward[1];
	vec[2] = (vec[0] * up[0] + vec[1] * up[1]) * -1.0 / up[2];
	VectorNormalize(vec);

	VectorScale(vec, -camera->chaseoffset[PITCH], offset);
	offset[2] += camera->chaseoffset[ROLL];

	camera->origin[0] = camera->ent->client->ps.viewoffset[0] + camera->ent->s.origin[0];
	camera->origin[1] = camera->ent->client->ps.viewoffset[1] + camera->ent->s.origin[1];
	camera->origin[2] = camera->ent->client->ps.viewoffset[2] + camera->ent->s.origin[2];

	vec2[0] = camera->origin[0] + offset[0];
	vec2[1] = camera->origin[1] + offset[1];
	vec2[2] = camera->origin[2] + offset[2];

	trace = gi.trace(camera->origin, vec3_origin, vec3_origin, vec2, camera->ent, MASK_OPAQUE);

	vectoangles(vec, ang);
	VectorScale(vec, 5.0, vec);
	vec2[0] = trace.endpos[0] + vec[0];
	vec2[1] = trace.endpos[1] + vec[1];
	vec2[2] = trace.endpos[2] + vec[2];

	realang[0] = SHORT2ANGLE(ucmd->angles[0]);
	realang[1] = SHORT2ANGLE(ucmd->angles[1]);
	realang[2] = SHORT2ANGLE(ucmd->angles[2]);

	SetClientView(ent, vec2, ang, realang);

	VectorCopy(ang, camera->angles);
} //end of the function UpdateChaseCamera

//===========================================================================
// UpdateEyeCamera                                        sub_1007b363
//
// The client's own view, from 15 units in front of its eyes.  Nothing calls this,
// in either original.
//===========================================================================
void UpdateEyeCamera(edict_t *ent, usercmd_t *ucmd)
{
	camera_t *camera;
	vec3_t dir;
	vec3_t realang;

	camera = &ent->client->camera;
	if (camera->flags & CAMFL_NOSMOOTHING)
	{
		camera->ent_angles[0] = camera->ent->client->v_angle[0];
		camera->ent_angles[1] = camera->ent->client->v_angle[1];
		camera->ent_angles[2] = camera->ent->client->v_angle[2];
	} //end if
	else
	{
		ChangeCameraAnglesSmooth(camera->ent_angles, camera->ent->client->v_angle,
		             level.time - camera->lasttime, 1.0f);
	} //end else
	camera->lasttime = level.time;

	camera->origin[0] = camera->ent->client->ps.viewoffset[0] + camera->ent->s.origin[0];
	camera->origin[1] = camera->ent->client->ps.viewoffset[1] + camera->ent->s.origin[1];
	camera->origin[2] = camera->ent->client->ps.viewoffset[2] + camera->ent->s.origin[2];

	AngleVectors(camera->ent_angles, dir, NULL, NULL);
	dir[2] = 0;
	VectorNormalize(dir);
	dir[0] *= 15.0f;
	dir[1] *= 15.0f;

	camera->origin[0] += dir[0];
	camera->origin[1] += dir[1];
	camera->origin[2] += dir[2];

	// done again after SetClientView: so in both originals
	camera->angles[0] = camera->ent_angles[0];
	camera->angles[1] = camera->ent_angles[1];
	camera->angles[2] = camera->ent_angles[2];

	realang[0] = SHORT2ANGLE(ucmd->angles[0]);
	realang[1] = SHORT2ANGLE(ucmd->angles[1]);
	realang[2] = SHORT2ANGLE(ucmd->angles[2]);

	SetClientView(ent, camera->origin, camera->ent_angles, realang);

	camera->angles[0] = camera->ent_angles[0];
	camera->angles[1] = camera->ent_angles[1];
	camera->angles[2] = camera->ent_angles[2];
} //end of the function UpdateEyeCamera

//===========================================================================
// CheckValidCamera                                          sub_1007b56a
//
// While the camera is with the observer, remember its place; return there once the
// client it watches is gone.
//===========================================================================
void CheckValidCamera(edict_t *ent)
{
	camera_t *camera;

	camera = &ent->client->camera;
	if (camera->ent == ent)
	{
		camera->clientangles[0] = ent->client->ps.viewangles[0];
		camera->clientangles[1] = ent->client->ps.viewangles[1];
		camera->clientangles[2] = ent->client->ps.viewangles[2];
		camera->clientorigin[0] = ent->s.origin[0];
		camera->clientorigin[1] = ent->s.origin[1];
		camera->clientorigin[2] = ent->s.origin[2];
	} //end if
	else if (!camera->ent || !camera->ent->inuse || (camera->ent->flags & FL_OBSERVER))
	{
		ent->client->camera.ent = ent;
		SetClientView(ent,
			camera->clientorigin,
			camera->clientangles,
			ent->client->resp.cmd_angles);
	} //end else if
} //end of the function CheckValidCamera

//===========================================================================
// ClientCycleCamera                                          sub_1007b652
//
// "cyclecam": on to the next client.
//===========================================================================
void ClientCycleCamera(edict_t *ent)
{
	edict_t *e;
	int i;
	int num;

	if (!(ent->flags & FL_OBSERVER))
		ClientToggleObserver(ent);

	if (ent->client->camera.flags & CAMFL_AUTOCAM)
	{
		gi.cprintf(ent, PRINT_HIGH, "cyclecam not available in autocam mode\n");
		return;
	} //end if

	CheckValidCamera(ent);

	num = (ent->client->camera.ent - g_edicts) - 1;
	for (i = 0; i < game.maxclients; i++)
	{
		num++;
		if (num >= game.maxclients) num = 0;
		e = g_edicts + 1 + num;
		if (e->inuse)
		{
			if (!(e->flags & FL_OBSERVER) || e == ent)
			{
				ent->client->camera.ent = e;
				break;
			}
		}
	} //end for

	if (i == game.maxclients)
		gi.cprintf(ent, PRINT_HIGH, "no valid client found to observe\n");

	if (ent->client->camera.ent == ent)
		SetClientView(ent,
			ent->client->camera.clientorigin,
			ent->client->camera.clientangles,
			ent->client->resp.cmd_angles);
} //end of the function ClientCycleCamera

//===========================================================================
// ClientSetCamera                                            sub_1007b7bd
//
// "setcam <name>": to the client of that name.
//===========================================================================
void ClientSetCamera(edict_t *ent)
{
	char *name;
	int i;
	edict_t *e;

	if (!(ent->flags & FL_OBSERVER))
		ClientToggleObserver(ent);

	if (ent->client->camera.flags & CAMFL_AUTOCAM)
	{
		gi.cprintf(ent, PRINT_HIGH, "setcam not available in autocam mode\n");
		return;
	} //end if

	if (gi.argc() <= 1)
	{
		gi.cprintf(ent, PRINT_HIGH, "usage: setcam <client name>\n");
		return;
	} //end if

	CheckValidCamera(ent);
	name = gi.argv(1);

	for (i = 0; i < game.maxclients; i++)
	{
		e = g_edicts + 1 + i;
		if (!e->inuse) continue;
		if (!Q_strcasecmp(e->client->pers.netname, name))
		{
			ent->client->camera.ent = e;
			break;
		} //end if
	} //end for

	if (i == game.maxclients)
		gi.cprintf(ent, PRINT_HIGH, "no valid client found with the name %s\n", name);

	if (ent->client->camera.ent == ent)
		SetClientView(ent,
			ent->client->camera.clientorigin,
			ent->client->camera.clientangles,
			ent->client->resp.cmd_angles);
} //end of the function ClientSetCamera

//===========================================================================
// DoObserver                                                 sub_1007b926
//
// Called by ClientThink; returns 0 if `ent` is not an observer.
//===========================================================================
int DoObserver(edict_t *ent, usercmd_t *ucmd)
{
	edict_t *next;

	if (!(ent->flags & FL_OBSERVER)) return 0;
	if (!ent->client) return 0;

	if (!(ent->client->camera.flags & CAMFL_AUTOCAM))
		CheckValidCamera(ent);

	// jump: next client, twice a second at most
	if (ucmd->upmove > 100 && ent->client->camera.lastcycle < level.time - 0.5)
	{
		ent->client->camera.lastcycle = level.time;
		if (ent->client->camera.flags & CAMFL_AUTOCAM)
		{
			next = Cam_Cycle(ent->client->camera.ent);
			if (!next || next == ent)
				next = Cam_Cycle(next);
			if (next && next != ent)
				Cam_EnterFlyByMode(ent, next, ucmd);
		} //end if
		else if (ent->client->camera.flags & CAMFL_CHASECAM)
		{
			ClientCycleCamera(ent);
		} //end else if
	} //end if

	ent->client->ps.gunindex = 0;

	if (!(ent->client->camera.flags & (CAMFL_AUTOCAM | CAMFL_CHASECAM)) ||
	    (ent->client->camera.ent == ent && (ent->client->camera.flags & CAMFL_CHASECAM)))
	{
		// plain spectator (no autocam/chasecam, or chasecam targeting self)
		ent->movetype = MOVETYPE_NOCLIP;
		ent->client->ps.pmove.pm_type = PM_SPECTATOR;
		ucmd->buttons &= ~(BUTTON_ATTACK | BUTTON_USE);
		return 1;
	} //end if
	else
	{
		// tracking some other client: drive the camera and silence input
		ent->client->ps.pmove.pm_type = PM_DEAD;
		if (ent->client->camera.flags & CAMFL_AUTOCAM)
			Cam_Think(ent, ucmd);
		else if (ent->client->camera.flags & CAMFL_CHASECAM)
			UpdateChaseCamera(ent, ucmd);
		ucmd->buttons &= ~(BUTTON_ATTACK | BUTTON_USE);
		ucmd->forwardmove = 0;
		ucmd->sidemove = 0;
		ucmd->upmove = 0;
		ent->client->ps.pmove.gravity = 0;
		return 1;
	} //end else
} //end of the function DoObserver

//===========================================================================
// ClientToggleObserver                                       sub_1007bb4c
//
// "observer".  With CTF the way out is the join menu, in the Rocket Arena there is
// none.
//===========================================================================
void ClientToggleObserver(edict_t *ent)
{
	if (ent->flags & FL_OBSERVER)
	{
		if (ctf->value)
		{
			CTFOpenJoinMenu(ent);
			return;
		} //end if
		if (ra->value)
		{
			gi.cprintf(ent, PRINT_HIGH, "can't leave observer mode\n");
			return;
		} //end if
		ent->classname = "player";
		ent->flags &= ~FL_OBSERVER;
		ent->solid = SOLID_BBOX;
		ent->takedamage = DAMAGE_AIM;
		ent->svflags &= ~SVF_NOCLIENT;
		PutClientInServer(ent);
		// teleport-style spawn-in effect
		ent->client->ps.pmove.pm_flags = PMF_TIME_TELEPORT;
		ent->client->ps.pmove.pm_time = 14;
		ent->client->ps.gunindex = gi.modelindex(ent->client->pers.weapon->view_model);
		ent->movetype = MOVETYPE_WALK;
		gi.WriteByte(svc_muzzleflash);
		gi.WriteShort(ent - g_edicts);
		gi.WriteByte(MZ_LOGIN);
		gi.multicast(ent->s.origin, MULTICAST_PVS);
		gi.bprintf(PRINT_HIGH, "%s left observer mode\n", ent->client->pers.netname);
	} //end if
	else
	{
		ent->classname = "observer";
		ent->flags |= FL_OBSERVER;
		ent->solid = SOLID_NOT;
		ent->takedamage = DAMAGE_NO;
		ent->movetype = MOVETYPE_NOCLIP;
		ent->health = 100;
		ent->client->ps.stats[STAT_HEALTH] = ent->health;
		ent->svflags |= SVF_NOCLIENT;
		ent->client->camera.ent = ent;
		CheckValidCamera(ent);
		if (ctf->value)
			ent->client->resp.ctf_team = 0;
		gi.bprintf(PRINT_HIGH, "%s entered observer mode\n", ent->client->pers.netname);
	} //end else
} //end of the function ClientToggleObserver

//===========================================================================
// ClientToggleCameraFixed                                    sub_1007bda4
//
// "camfixed".
//===========================================================================
void ClientToggleCameraFixed(edict_t *ent)
{
	ent->client->camera.flags ^= CAMFL_FIXED;
	gi.cprintf(ent, PRINT_HIGH, "camera offsets are ");
	if (ent->client->camera.flags & CAMFL_FIXED)
		gi.cprintf(ent, PRINT_HIGH, "fixed\n");
	else
		gi.cprintf(ent, PRINT_HIGH, "variable\n");
} //end of the function ClientToggleCameraFixed

//===========================================================================
// ClientToggleCameraName                                     sub_1007be15
//
// "camname".
//===========================================================================
void ClientToggleCameraName(edict_t *ent)
{
	ent->client->camera.flags ^= CAMFL_NAME;
	gi.cprintf(ent, PRINT_HIGH, "camera player names ");
	if (ent->client->camera.flags & CAMFL_NAME)
		gi.cprintf(ent, PRINT_HIGH, "on\n");
	else
		gi.cprintf(ent, PRINT_HIGH, "off\n");
} //end of the function ClientToggleCameraName

//===========================================================================
// ClientToggleAutoCam                                        sub_1007be86
//
// "autocam".
//===========================================================================
void ClientToggleAutoCam(edict_t *ent)
{
	camera_t *camera;
	vec3_t forward;

	if (!(ent->flags & FL_OBSERVER))
		ClientToggleObserver(ent);

	ent->client->camera.flags ^= CAMFL_AUTOCAM;
	gi.cprintf(ent, PRINT_HIGH, "autocam ");
	if (ent->client->camera.flags & CAMFL_AUTOCAM)
	{
		camera = &ent->client->camera;
		camera->dest[0] = ent->s.origin[0];
		camera->dest[1] = ent->s.origin[1];
		camera->dest[2] = ent->s.origin[2];
		AngleVectors(ent->client->v_angle, forward, NULL, NULL);
		VectorMA(camera->dest, 100.0, forward, camera->viewtarget);
		camera->ent = ent;
		camera->pause_time = level.time;
		camera->delay = level.time;
		gi.cprintf(ent, PRINT_HIGH, "on\n");
	} //end if
	else
	{
		gi.cprintf(ent, PRINT_HIGH, "off\n");
	} //end else
} //end of the function ClientToggleAutoCam

//===========================================================================
// ClientToggleChaseCam                                       sub_1007bfae
//
// "chasecam".
//===========================================================================
void ClientToggleChaseCam(edict_t *ent)
{
	if (!(ent->flags & FL_OBSERVER))
		ClientToggleObserver(ent);

	ent->client->camera.flags ^= CAMFL_CHASECAM;
	if (ent->client->camera.flags & CAMFL_CHASECAM)
		gi.cprintf(ent, PRINT_HIGH, "chasecam on\n");
	else
		gi.cprintf(ent, PRINT_HIGH, "chasecam off\n");
} //end of the function ClientToggleChaseCam

//===========================================================================
// ClientObserverHelp                                         sub_1007c02a
//
// "observerhelp".
//===========================================================================
void ClientObserverHelp(edict_t *ent)
{
	gi.cprintf(ent, PRINT_HIGH,
		"observer        toggles observer mode\n"
		"autocam         toggle auto targeting camera mode\n"
		"chasecam        toggle manually positioned chase cam\n"
		"cyclecam        cycles camera to next player\n"
		"setcam <name>   set camera to player with name\n"
		"camfixed        toggle chase camera offset fixed\n"
		"camname         toggle showing name of tracked player\n"
		"observerhelp    this help message\n");
} //end of the function ClientObserverHelp

//===========================================================================
// ClientObserverCmd                                          sub_1007c043
//
// Returns false if cmd is none of the commands above.
//===========================================================================
qboolean ClientObserverCmd(char *cmd, edict_t *ent)
{
	if (!Q_stricmp(cmd, "observer"))          ClientToggleObserver(ent);
	else if (!Q_stricmp(cmd, "autocam"))      ClientToggleAutoCam(ent);
	else if (!Q_stricmp(cmd, "chasecam"))     ClientToggleChaseCam(ent);
	else if (!Q_stricmp(cmd, "cyclecam"))     ClientCycleCamera(ent);
	else if (!Q_stricmp(cmd, "setcam"))       ClientSetCamera(ent);
	else if (!Q_stricmp(cmd, "camfixed"))     ClientToggleCameraFixed(ent);
	else if (!Q_stricmp(cmd, "camname"))      ClientToggleCameraName(ent);
	else if (!Q_stricmp(cmd, "observerhelp")) ClientObserverHelp(ent);
	else return false;
	return true;
} //end of the function ClientObserverCmd

#endif //OBSERVER
