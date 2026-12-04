/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#include "Md5MeshLoader.h"
#include "xe/Render.h"
#include "xe/Array.h"
#include "xe/Str.h"
#include "xe/Fs.h"
#include "xe/Sys.h"
#include "xe/MathLinear.h"
#include "xe/Mem.h"
#include "stb_c_lexer.h"

typedef struct md5_vertex_s {
    float texCoord[2];
    uint32_t weightStart;
    uint32_t weightCount;
} md5_vertex_t;

typedef struct md5_weight_s {
    float bias;
    uint32_t joint;
    float pos[3];
} md5_weight_t;

typedef struct md5_joint_s {
    vec3_t pos;
    vec4_t orient;  
    str_t name;
    uint32_t parent;
} md5_joint_t;

typedef struct md5_triangle_s {
    uint32_t indices[3];
} md5_triangle_t;

typedef struct md5_mesh_s {
    md5_vertex_t * vertices;
    md5_weight_t * weights;
    md5_triangle_t * triangles;
    uint32_t numVertices;
    uint32_t numWeights;
    uint32_t numTriangles;
    str_t shader;
    str_t name;
} md5_mesh_t;

typedef struct md5_model_s {
    md5_joint_t * joints;
    md5_mesh_t * meshes;
    uint32_t numJoints;
    uint32_t numMeshes;

    /* All the stuff below here is used during parsing */
    int32_t parseLine;
    md5_mesh_t * currentMesh;
    uint32_t currentMeshIndex;
    uint32_t currentJointIndex;
    uint32_t currentVertIndex;
    uint32_t currentTriIndex;
    uint32_t currentWeightIndex;
} md5_model_t;

typedef struct shell_vertex_s {
    vec3_t pos;
    vec3_t normal;
    vec4_t tangent;
    float texCoord[2 ];
} shell_vertex_t;


/*==========================================================================================================*/
X_API void Md5MeshLoader_SetParseLine( md5_model_t * model, int32_t line ) {
    if ( model ) {
        model->parseLine = line;
    }
}

/*==========================================================================================================*/
X_API void Md5MeshLoader_IncrementParseLine( md5_model_t * model, int32_t line ) {
    if ( model ) {
        model->parseLine += line;
    }
}

/*==========================================================================================================*/
X_API int32_t Md5MeshLoader_GetParseLine( md5_model_t * model, int32_t line ) {
    if ( model ) {
        return model->parseLine;
    }
    return -1;
}

/*==========================================================================================================*/
X_API void Md5MeshLoader_BeginMesh( md5_model_t * model ) {
    Sys_Assert( model != NULL );
    model->currentMesh = Array_Md5Mesh_GetAtIndex( &model->meshes, model->currentMeshIndex++ );
    model->currentVertIndex = 0;
    model->currentTriIndex = 0;
    model->currentWeightIndex = 0;
}

/*==========================================================================================================*/
X_API void Md5MeshLoader_EndMesh( md5_model_t * model ) {
    model->currentMesh = NULL;
    model->currentVertIndex = 0;
    model->currentTriIndex = 0;
    model->currentWeightIndex = 0;
}

/*==========================================================================================================*/
X_API void Md5MeshLoader_SetNumJoints( md5_model_t * model, const literal_t* numJoints ) {
    Sys_Assert( model != NULL );
    Sys_Assert( numJoints != NULL );
    Sys_Assert( numJoints->type == LITERAL_INT );
    Sys_Assert( atoi( numJoints->i ) > 0 );

    model->joints = Mem_CallocType( md5_joint_t, atoi( numJoints->i ) );
    model->numJoints = numJoints->i;
    model->currentJointIndex = 0;
}

/*==========================================================================================================*/
X_API void Md5MeshLoader_SetNumMeshes( md5_model_t * model, const literal_t* numMeshes ) {
    Sys_Assert( model != NULL );
    Sys_Assert( numMeshes != NULL );
    Sys_Assert( numMeshes->type == LITERAL_INT );
    Sys_Assert( atoi( numMeshes->i ) > 0 );

    model->meshes = Mem_CallocType( md5_mesh_t, atoi( numMeshes->i ) );
    model->numMeshes = numMeshes->i;
    model->currentMeshIndex = 0;
}

/*==========================================================================================================*/
X_API void Md5MeshLoader_SetNumVerts( md5_model_t * model, const literal_t* numVerts ) {
    Sys_Assert( model != NULL );
    Sys_Assert( numVerts != NULL );
    Sys_Assert( numVerts->type == LITERAL_INT );
    Sys_Assert( numVerts->i > 0 );
    Sys_Assert( model->currentMesh != NULL );

    model->currentMesh->vertices = Mem_CallocType( md5_vertex_t, numVerts->i );
    model->currentMesh->numVertices = numVerts->i;
    model->currentVertIndex = 0;
}

/*==========================================================================================================*/
X_API void Md5MeshLoader_SetNumTris( md5_model_t * model, const literal_t* numTris ) {
    Sys_Assert( model != NULL );
    Sys_Assert( numTris != NULL );
    Sys_Assert( numTris->type == LITERAL_INT );
    Sys_Assert( numTris->i > 0 );
    Sys_Assert( model->currentMesh != NULL );

    model->currentMesh->triangles = Mem_CallocType( md5_triangle_t, numTris->i );
    model->currentMesh->numTriangles = numTris->i;
    model->currentTriIndex = 0;
}

/*==========================================================================================================*/
X_API void Md5MeshLoader_SetNumWeights( md5_model_t * model, const literal_t* numWeights ) {
    Sys_Assert( model != NULL );
    Sys_Assert( numWeights != NULL );
    Sys_Assert( numWeights->type == LITERAL_INT );
    Sys_Assert( numWeights->i > 0 );
    Sys_Assert( model->currentMesh != NULL );

    model->currentMesh->weights = Mem_CallocType( md5_weight_t, numWeights->i );
    model->currentMesh->numWeights = numWeights->i;
    model->currentWeightIndex = 0;
}

/*==========================================================================================================*/
X_API void Md5MeshLoader_AddJoint( md5_model_t * model, const literal_t* name, const literal_t* parentIndex, const literal_t* position, const literal_t* orientation ) {
    md5_joint_t * joint = &model->joints[ model->currentJointIndex++ ];
    joint->name = name->s;
    joint->parent = parentIndex->i;
    Vec3_SetXyz( &joint->pos, position->vec[ 0 ], position->vec[ 1 ], position->vec[ 2 ] );    
    Quat_SetXyz( &joint->orient, orientation->vec[ 0 ], orientation->vec[ 1 ], orientation->vec[ 2 ] );
}

/*==========================================================================================================*/
X_API void Md5MeshLoader_AddVertex( md5_model_t * model, const literal_t* index, const literal_t* uv, const literal_t* startWeight, const literal_t* countWeight ) {
    md5_vertex_t * vertex = &model->currentMesh->vertices[ model->currentVertexIndex++ ];
    vertex->texCoord[ 0 ] = uv->vec[ 0 ];
    vertex->texCoord[ 1 ] = 1.0f - uv->vec[ 1 ];
    vertex->weightStart = startWeight->i;
    vertex->weightCount = countWeight->i;
}

/*==========================================================================================================*/
X_API void Md5MeshLoader_AddTriangle( md5_model_t * model, const literal_t* index, const literal_t* v0, const literal_t* v1, const literal_t* v2 ) {
    md5_triangle_t * tri = &model->currentMesh->triangles[ model->currentTriIndex++ ];
    tri->indices[ 0 ] = v0->i;
    tri->indices[ 1 ] = v1->i;
    tri->indices[ 2 ] = v2->i;
}

/*==========================================================================================================*/
X_API void Md5MeshLoader_AddWeight( md5_model_t * model, const literal_t* index, const literal_t* joint, const literal_t* bias, const literal_t* position ) {
    Sys_Assert( model != NULL );
    Sys_Assert( index != NULL && index->i >= 0 );
    Sys_Assert( joint != NULL && joint->i >= 0 );   
    Sys_Assert( bias != NULL && bias->f >= 0.0f && bias->f <= 1.0f );
    Sys_Assert( position != NULL && position->vec != NULL );


    Sys_Assert( model->currentMesh != NULL );
    Sys_Assert( model->currentWeightIndex < model->currentMesh->numWeights );
    Sys_Assert( joint->i >= 0 && joint->i < model->numJoints );
    Sys_Assert( bias->f >= 0.0f && bias->f <= 1.0f );
    Sys_Assert( position->vec != NULL );
    Sys_Assert( model->currentMesh->weights != NULL );

    md5_weight_t * weight = &model->currentMesh->weights[ model->currentWeightIndex++ ];

    weight->joint = joint->i;
    weight->bias = bias->f;
    Vec3_SetXyz( &weight->pos, position->vec[ 0 ], position->vec[ 1 ], position->vec[ 2 ] );
}

/*==========================================================================================================*/
X_API void Md5MeshLoader_SetShader( md5_model_t * model, const literal_t* shader ) {
    Sys_Assert( model != NULL );
    Sys_Assert( shader != NULL && shader->s != NULL );

    if( model->currentMesh != NULL ) {
        model->currentMesh->shader = shader->s;
    }
}

/*==========================================================================================================*/
X_API void Md5MeshLoader_SetName( md5_model_t * model, const literal_t* name ) {
    Sys_Assert( model != NULL );
    Sys_Assert( name != NULL && name->s != NULL );

    if( model->currentMesh != NULL ) {
        model->currentMesh->name = name->s;
    }
}