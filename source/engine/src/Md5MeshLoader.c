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
    float pos[3];
    float orient[3];  /* Note MD5-orientation is stored as a quaternion with the w component reconstructed */
    str_t name;
    uint32_t parent;
} md5_joint_t;

typedef struct md5_triangle_s {
    uint32_t indices[3];
} md5_triangle_t;

typedef struct md5_mesh_s {
    dyn_array_t vertices;
    dyn_array_t weights;
    dyn_array_t triangles;
    str_t shader;
    str_t name;
} md5_mesh_t;

typedef struct md5_model_s {
    dyn_array_t joints;
    dyn_array_t meshes;
} md5_model_t;

typedef struct brace_pair_s {
    char open;
    char close;
} brace_pair_t;

typedef struct shell_vertex_s {
    vec3_t pos;
    vec3_t normal;
    vec4_t tangent;
    float texCoord[2 ];
} shell_vertex_t;

typedef struct md5Mesh_shell_s {
    md5_mesh_t * mesh;
    dyn_array_t shellVertices;
    dyn_array_t shellFaceNormals;
} md5Mesh_shell_t;

typedef struct md5_shell_s {
    md5_model_t * model;
    dyn_array_t shellMeshes;
    dyn_array_t shellJointTransforms;
    dyn_array_t shellJointTransformsInv;
} md5_shell_t;


DYN_ARRAY_DECLARE( Md5Triangle, md5_triangle_t )
DYN_ARRAY_DECLARE( Md5Vertex, md5_vertex_t )
DYN_ARRAY_DECLARE( Md5Weight, md5_weight_t )
DYN_ARRAY_DECLARE( Md5Joint, md5_joint_t )
DYN_ARRAY_DECLARE( Md5Mesh, md5_mesh_t )
DYN_ARRAY_DECLARE( ShellVertex, shell_vertex_t )
DYN_ARRAY_DECLARE( ShellMesh, md5Mesh_shell_t )
DYN_ARRAY_DECLARE( ShellFaceNormal, vec3_t )
DYN_ARRAY_DECLARE( ShellJointTransform, mat4_t )

typedef enum md5_mesh_keywords {
    MD5_MESH_COMMANDLINE,
    MD5_MESH_VERSION,
    MD5_MESH_SHADER,
    MD5_MESH_NUMVERTS,
    MD5_MESH_NUMTRIS,
    MD5_MESH_NUMWEIGHTS,
    MD5_MESH_VERT,
    MD5_MESH_TRI,
    MD5_MESH_WEIGHT,
    MD5_MESH_JOINTS,
    MD5_MESH_NAME,
    MD5_MESH_NUMJOINTS,
    MD5_MESH_NUMMESHES,
    MD5_MESH_MESH,
    MD5_MESH_KEYWORD_INVALID = 0XFFFFFFFF

} md5_mesh_keywords_t;

static const char * MD5_MESH_KEYWORDS[] = {
    "commandline",
    "version",
    "shader",
    "numverts",
    "numtris",
    "numweights",
    "vert",
    "tri",
    "weight",
    "joints",
    "name",
    "numjoints",
    "nummeshes",
    "mesh"
};

typedef struct md5_parse_context_s {
    str_t text;
    char tokenBuffer[512];
    stb_lexer lexer;

    md5_model_t *model;
    md5_mesh_t *currMesh;
    uint32_t lastJointIndex;
    const char *lastParsePoint;
    uint32_t lastMeshIndex;
    
} md5_parse_context_t;

static bool MD5_ParseExpectedInt( md5_parse_context_t *context, int * out );
static bool MD5_ParseExepctedNum( md5_parse_context_t *context, float * out );
static bool MD5_ParseExpectedVector( md5_parse_context_t *context, float *out, int count ); 
static bool MD5_ParseExpectedString( md5_parse_context_t *context, str_t * stringOut ); 
static bool MD5_ParseCommandLine( md5_parse_context_t * context);
static int MD5_GetNextToken( md5_parse_context_t *context );
static bool MD5_ParseVertex( md5_parse_context_t * context );
static bool MD5_ParseTriangle( md5_parse_context_t * context );
static bool MD5_ParseWeight( md5_parse_context_t * context );
static bool MD5_ParseNumVerts( md5_parse_context_t * context );
static bool MD5_ParseNumTris( md5_parse_context_t * context );
static bool MD5_ParseNumWeights( md5_parse_context_t * context );
static bool MD5_ParseNumJoints( md5_parse_context_t * context );
static bool MD5_ParseJoints( md5_parse_context_t * context );
static bool MD5_ParseMesh( md5_parse_context_t * context );
static bool MD5_ParseShader( md5_parse_context_t * context );
static bool MD5_ParseName( md5_parse_context_t * context );
static bool MD5_ParseNextToken( md5_parse_context_t * context );

/*==========================================================================================================*/
bool Mesh_Load( render_model_t *model, const char *filename ) {
    str_t text = FS_ReadTextFile( FS_OpenFile( filename, "r" ) );
    Sys_FatalErrorOn( !text, "Failed to read MD5 mesh file: %s", filename );

    md5_parse_context_t * context = Mem_Calloc( 1, sizeof( md5_parse_context_t ) );
    context->text = text;
    context->currMesh = NULL;
    context->lastJointIndex = 0;
    context->lastMeshIndex = 0;
    context->lastParsePoint = NULL;

    stb_c_lexer_init( &context->lexer, context->text, context->text + Str_Length( context->text ), context->tokenBuffer, sizeof( context->tokenBuffer ) );


    return true;
}

/*==========================================================================================================*/
void Md5_ModelDestory( md5_model_t *model ) {
    if ( !model ) {
        return;
    }

    for ( uint32_t i = 0; i < Array_Md5Mesh_GetSize( &model->meshes ); i++ ) {
        md5_mesh_t * mesh = Array_Md5Mesh_GetAtIndex( &model->meshes, i );
        Array_Md5Weight_Destroy( &mesh->weights );
        Array_Md5Triangle_Destroy( &mesh->triangles );
        Array_Md5Vertex_Destroy( &mesh->vertices );
        if ( mesh->name ) {
            Str_Destroy( &mesh->name );
        }
    }

    Array_Md5Mesh_Destroy( &model->meshes );
    Array_Md5Joint_Destroy( &model->joints );
}

/*==========================================================================================================*/
void Md5Joint_CalcBodyTransform( md5_joint_t *joint, mat4_t *transform ) {
    Mat4_SetIdentity( &transform );

    vec4_t translate = { joint->pos[ 0], joint->pos[ 1], joint->pos[ 2], 1.0f };
    quat_t rotate;
    Quat_SetXyz( &rotate, joint->orient[ 0 ], joint->orient[ 1 ], joint->orient[ 2 ] );
    
    Mat4_SetRotationQ( &transform, &rotate );
    transform->rows[3] = translate;
}

/*==========================================================================================================*/
int MD5_GetNextToken( md5_parse_context_t *context ) {
    context->lastParsePoint = context->lexer.parse_point;
    return stb_c_lexer_get_token( &context->lexer );
}

/*==========================================================================================================*/
bool MD5_RewindLexer( md5_parse_context_t *context ) {
    context->lexer.parse_point = context->lastParsePoint;
    context->lexer.string_len = 0;
    context->lexer.token = 0;
    return true;
}

/*==========================================================================================================*/
static md5_mesh_keywords_t MD5_MeshKeywordFromString( const char * str ) {
    for ( uint32_t i = 0; i < sizeof( MD5_MESH_KEYWORDS ) / sizeof( MD5_MESH_KEYWORDS[0] ); i++ ) {
        if ( strcmp( str, MD5_MESH_KEYWORDS[i] ) == 0 ) {
            return (md5_mesh_keywords_t)i;
        }
    }
    return MD5_MESH_KEYWORD_INVALID;
}

/*==========================================================================================================*/
void Md5_Parse(md5_parse_context_t * context    ) {
    bool hasToken = false;
    do {
        hasToken = MD5_ParseNextToken( context );
    } while( hasToken );
}


/*==========================================================================================================*/
bool MD5_ParseNextToken( md5_parse_context_t * context ) {
    MD5_GetNextToken( context );
    bool isEof = stb_c_is_eof( &context->lexer );
    if ( isEof == true ) {
        return false;

    }

    Sys_FatalErrorOn( context->lexer.token != CLex_Identitifer, "Failed to parse next token" );

    md5_mesh_keywords_t keyword = MD5_MeshKeywordFromString( context->lexer.string );
    Sys_FatalErrorOn( keyword == MD5_MESH_KEYWORD_INVALID, "Invalid MD5 mesh keyword" );

    MD5_HandleKeyWord( context, keyword );
    return true;
}

/*==========================================================================================================*/
bool MD5_HandleKeyWord( md5_parse_context_t *context, md5_mesh_keywords_t keyword ) {
    switch( keyword ) {
        case MD5_MESH_COMMANDLINE:
            MD5_ParseCommandLine( context );
            break;
        case MD5_MESH_VERSION:
            MD5_ParseVersion( context );
            break;
        case MD5_MESH_SHADER:
            MD5_ParseShader( context );
            break;
        case MD5_MESH_NUMVERTS:
            MD5_ParseNumVerts( context );
            break;
        case MD5_MESH_NUMTRIS:
            MD5_ParseNumTris( context );
            break;
        case MD5_MESH_NUMWEIGHTS:
            MD5_ParseNumWeights( context );
            break;
        case MD5_MESH_VERT:
            MD5_ParseVertex( context );
            break;
        case MD5_MESH_TRI:
            MD5_ParseTriangle( context );
            break;
        case MD5_MESH_WEIGHT:
            MD5_ParseWeight( context );
            break;
        case MD5_MESH_JOINTS:
            MD5_ParseJoints( context );
            break;
        case MD5_MESH_NAME:
            break;
        case MD5_MESH_NUMJOINTS:
            MD5_ParseNumJoints( context );
            break;
        case MD5_MESH_NUMMESHES:
            MD5_ParseNumMeshes( context );
            break;
        case MD5_MESH_MESH:
            MD5_ParseMesh( context );
            break;  
        default:
            return false;
    }

    return true;
}

/*==========================================================================================================*/
bool MD5_ParseExepctedNum( md5_parse_context_t *context, float * out ) {
    stb_lexer_get_token( &context->lexer );

    bool haveSign = false;
    if ( context->lexer.token == '-' ) {
        haveSign = true;
        stb_lexer_get_token( &context->lexer );
    }

    float absValue = 0;

    if ( context->lexer.token == CLEX_intlit ) {
        absValue = (float)context->lexer.int_number;
    } else if ( context->lexer.token == CLEX_floatlit ) {
        absValue = context->lexer.real_number;
    } else {
        return false;
    }


    *out = haveSign ? -absValue : absValue;
    return true;
}

/*==========================================================================================================*/
bool MD5_ParseExpectedInt( md5_parse_context_t *context, int * out ) {
    stb_lexer_get_token( &context->lexer );

    bool haveSign = false;
    if ( context->lexer.token == '-' ) {
        haveSign = true;
        stb_lexer_get_token( &context->lexer );
    }

    if ( context->lexer.token != CLEX_intlit ) {
        return false;
    }

    *out = haveSign ? -context->lexer.int_number : context->lexer.int_number;
    return true;
}

/*==========================================================================================================*/
bool MD5_ParseExpectedPunctuation( md5_parse_context_t *context, char punctuation ) {
    stb_lexer_get_token( &context->lexer );
    if ( context->lexer.token != punctuation ) {
        return false;
    }
    return true;
}

/*==========================================================================================================*/
bool MD5_ParseExpectedVector( md5_parse_context_t *context, float *out, int count, brace_pair_t braces ) {
    if ( braces.open ) {
        bool gotPunctuation = MD5_ParseExpectedPunctuation( context, braces.open );
        Sys_FatalErrorOn( !gotPunctuation, "Expected opening brace %c at line %d", braces.open, context->lexer.line );
    }

    for ( int i = 0; i < count; i++ ) {
        if ( !MD5_ParseExepctedNum( context, &out[i] ) ) {
            return false;
        }        
    }

    if ( braces.close ) {
        bool gotPunctuation = MD5_ParseExpectedPunctuation( context, braces.close );
        Sys_FatalErrorOn( !gotPunctuation, "Expected closing brace %c at line %d", braces.close, context->lexer.line );
    }   

    return true;
}

/*==========================================================================================================*/
bool MD5_ParseExpectedString( md5_parse_context_t *context, str_t * stringOut ) {
    stb_lexer_get_token( &context->lexer );
    bool isQuotedString = context->lexer.token == CLEX_dqstring || context->lexer.token == CLEX_sqstring;
    Sys_FatalErrorOn( !isQuotedString, "Expected quoted string at line %d", context->lexer.line );

    /* Length of string is length -2 due to quotes and we want to strip them out */
    size_t length = context->lexer.string_len - 2;
    Str_Resize( &context->lexer.string, length );
    strncpy( *stringOut, context->lexer.string + 1, length );

    return true;
}

/*==========================================================================================================*/
bool MD5_ParseCommandLine( md5_parse_context_t * context) {
    stb_lexer_get_token( &context->lexer );   
    bool isQuotedString = context->lexer.token == CLEX_dqstring || context->lexer.token == CLEX_sqstring;
    Sys_FatalErrorOn( !isQuotedString, "Expected quoted string at line %d", context->lexer.line );
    return true;
}

/*==========================================================================================================*/
bool MD5_ParseVersion( md5_parse_context_t * context) {
    stb_lexer_get_token( &context->lexer );   
    int version = MD5_ParseExpectedInt( context );
    Sys_FatalErrorOn( version != 10, "Expected MD5 version 10 at line %d", context->lexer.line );
    return true;
}

/*==========================================================================================================*/
bool MD5_ParseNumJoints( md5_parse_context_t * context) {
    int numJoints = MD5_ParseExpectedInt( context );
    Sys_FatalErrorOn( numJoints <= 0, "Expected non-zero/positive number of joints at line %d", context->lexer.line );

    Array_Md5Joint_Resize( &context->model->joints, numJoints );

    return true;
}

/*==========================================================================================================*/
bool MD5_ParseNumMeshes( md5_parse_context_t * context) {
    int numMeshes = MD5_ParseExpectedInt( context );
    Sys_FatalErrorOn( numMeshes <= 0, "Expected non-zero/positive number of meshes at line %d", context->lexer.line );

    Array_Md5Mesh_Resize( &context->model->meshes, numMeshes );

    return true;
}

/*==========================================================================================================*/
bool MD5_ParseJoints( md5_parse_context_t * context) {
    Parse_ExpectedPunctuation( context, '{' );

    do {
        /* Get next token */
        MD5_GetNextToken( context );
        if ( stb_lexer_is_eof( &context->lexer ) || context->lexer.token == '}' ) {
            break;
        }

        md5_joint_t * joint = Array_Md5Joint_Get( &context->model->joints, context->lastJointIndex++ );

        MD5_RewindLexer( context );

        MD5_ParseExpectedString( context, &joint->name );
        MD5_ParseExpectedInt( context, &joint->parent );

        MD5_ParseExpectedVec3( context, &joint->pos );
        MD5_ParseExpectedVec3( context, &joint->orient );

    } while( true );

    return true;
}

/*==========================================================================================================*/
bool MD5_ParseMesh( md5_parse_context_t * context ) {
    Parse_ExpectedPunctuation( context, '{' );

     context->currMesh = Array_Md5Mesh_Get( &context->model->meshes, context->lastMeshIndex++ );

    do {
        MD5_GetNextToken( context );
        if ( stb_lexer_is_eof( &context->lexer ) || context->lexer.token == '}' ) {
            break;
        }

        MD5_RewindLexer( context );       

        MD5_ParseNextToken( context );
    } while( true );

    return true;
}

/*==========================================================================================================*/
bool MD5_ParseVertex( md5_parse_context_t * context ) {
    int32_t index;
    MD5_ParseExpectedInt( context, &index );
    Sys_FatalErrorOn( index < 0 || index >= Array_Md5Vertex_Size( &context->currMesh->vertices ), "Vertex index out of bounds" );
    md5_vertex_t * vertex = Array_Md5Vertex_Get( &context->currMesh->vertices, index );
    MD5_ParseExpectedVec2( context, &vertex->texCoord );
    MD5_ParseExpectedInt( context, &vertex->weightStart );
    MD5_ParseExpectedInt( context, &vertex->weightCount );


    return true;
}

/*==========================================================================================================*/
bool MD5_ParseWeight( md5_parse_context_t * context ) {
    int32_t index;
    MD5_ParseExpectedInt( context, &index );
    Sys_FatalErrorOn( index < 0 || index >= Array_Md5Weight_Size( &context->currMesh->weights ), "Weight index out of bounds" );
    md5_weight_t * weight = Array_Md5Weight_Get( &context->currMesh->weights, index );

    MD5_ParseExpectedInt( context, &weight->joint );
    MD5_ParseExpectedFloat( context, &weight->bias );
    MD5_ParseExpectedVec3( context, &weight->pos );

    return true;
}

/*==========================================================================================================*/
bool MD5_ParseTriangle( md5_parse_context_t * context ) {
    int32_t index;
    MD5_ParseExpectedInt( context, &index );
    Sys_FatalErrorOn( index < 0 || index >= Array_Md5Triangle_Size( &context->currMesh->triangles ), "Triangle index out of bounds" );
    md5_triangle_t * triangle = Array_Md5Triangle_Get( &context->currMesh->triangles, index );
    MD5_ParseExpectedInt( context, &triangle->indices[0] );
    MD5_ParseExpectedInt( context, &triangle->indices[1] );
    MD5_ParseExpectedInt( context, &triangle->indices[2] );

    return true;
}

/*==========================================================================================================*/
bool MD5_ParseNumVerts( md5_parse_context_t * context ) {   
    int32_t numVerts;
    MD5_ParseExpectedInt( context, &numVerts );
    Array_Md5Vertex_Resize( &context->currMesh->vertices, numVerts );

    return true;
}

/*==========================================================================================================*/
bool MD5_ParseNumTris( md5_parse_context_t * context ) {   
    int32_t numTris;
    MD5_ParseExpectedInt( context, &numTris );
    Array_Md5Triangle_Resize( &context->currMesh->triangles, numTris );

    return true;
}

/*==========================================================================================================*/
bool MD5_ParseName( md5_parse_context_t * context ) {
    MD5_ParseExpectedString( context, &context->currMesh->name );

    return true;
}

/*==========================================================================================================*/
bool MD5_ParseNumWeights( md5_parse_context_t * context ) {   
    int32_t numWeights;
    MD5_ParseExpectedInt( context, &numWeights );
    Array_Md5Weight_Resize( &context->currMesh->weights, numWeights );

    return true;
}

/*==========================================================================================================*/
bool MD5_ParseShader( md5_parse_context_t * context ) {
    MD5_ParseExpectedString( context, &context->currMesh->shader );

    return true;
}


/*
==============================================================================================================
    Shell model building
==============================================================================================================
*/
void Md5ShellModel_Build( md5_shell_t * shell, md5_model_t * model ) {
    shell->model = model;
    Array_ShellMesh_Init( &shell->shellMeshes );

    /* Build the body space vjoint transforms */
    Array_ShellJointTransform_Init( &shell->shellJointTransforms );
    Array_ShellJointTransform_Init( &shell->shellJointTransformsInv );

    Array_ShellJointTransform_Reserve( &shell->shellJointTransforms, model->joints.count );
    Array_ShellJointTransform_Reserve( &shell->shellJointTransformsInv, model->joints.count );

    for (int i = 0; i < Array_Md5Joint_Size( &model->joints ); i++) {
        mat4_t transform;
        md5_joint_t * joint = Array_Md5Joint_Get( &model->joints, i );

        Md5Joint_CalcBodyTransform( joint, &transform );
        Array_ShellJointTransform_Append( &shell->shellJointTransforms, &transform );

        mat4_t transformInv;
        Mat4_Inverse( &transform, &transformInv );
        Array_ShellJointTransform_Append( &shell->shellJointTransformsInv, &transformInv );
    }

    /* Build the shell meshes */
    
}
