/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#ifndef __MD5MESHLOADER_H__
#define __MD5MESHLOADER_H__

#include "xe/Platform.h"
#include "xe/Literal.h"

typedef struct render_model_s render_model_t;
typedef struct md5_model_s md5_model_t;

X_API void Md5MeshLoader_SetParseLine( md5_model_t * model, int32_t line );
X_API void Md5MeshLoader_IncrementParseLine( md5_model_t * model, int32_t line );
X_API int32_t Md5MeshLoader_GetParseLine( md5_model_t * model, int32_t line );

X_API void Md5MeshLoader_BeginMesh( md5_model_t * model );
X_API void Md5MeshLoader_EndMesh( md5_model_t * model );
X_API void Md5MeshLoader_SetNumJoints( md5_model_t * model, const literal_t* numJoints );
X_API void Md5MeshLoader_SetNumMeshes( md5_model_t * model, const literal_t* numMeshes );
X_API void Md5MeshLoader_SetNumVerts( md5_model_t * model, const literal_t* numVerts );
X_API void Md5MeshLoader_SetNumTris( md5_model_t * model, const literal_t* numTris );
X_API void Md5MeshLoader_SetNumWeights( md5_model_t * model, const literal_t* numWeights );
X_API void Md5MeshLoader_AddJoint( md5_model_t * model, const literal_t* name, const literal_t* parentIndex, const literal_t* position, const literal_t* orientation );
X_API void Md5MeshLoader_AddVertex( md5_model_t * model, const literal_t* index, const literal_t* uv, const literal_t* startWeight, const literal_t* countWeight );
X_API void Md5MeshLoader_AddTriangle( md5_model_t * model, const literal_t* index, const literal_t* v0, const literal_t* v1, const literal_t* v2 );
X_API void Md5MeshLoader_AddWeight( md5_model_t * model, const literal_t* index, const literal_t* joint, const literal_t* bias, const literal_t* position );
X_API void Md5MeshLoader_SetShader( md5_model_t * model, const literal_t* shader );
X_API void Md5MeshLoader_SetName( md5_model_t * model, const literal_t* name );


#endif // MD5MESHLOADER_H