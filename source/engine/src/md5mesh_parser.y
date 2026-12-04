%{
/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#define YYPARSER
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "xe/Sys.h"
#include "xe/FileSystem.h"
#include "xe/Mem.h"
#include "xe/Literal.h"
#include "Md5MeshLoader.h"

#undef yyparse
#undef yylex
#undef yyerror
#undef yylval
#undef yychar
#undef yydebug
#undef yynerrs
#undef yytext
#define yyparse md5meshparse_parse
#define yylex   md5meshlex_lex
#define yyerror md5meshparse_error
#define yylval  md5meshparse_lval
#define yychar  md5meshparse_char
#define yydebug md5meshparse_debug
#define yynerrs md5meshparse_nerrs
#define yytext md5meshlex_text
#define YYSTYPE literal_t

typedef struct yy_buffer_state *YY_BUFFER_STATE;
YY_BUFFER_STATE md5meshlex__scan_buffer ( char *base, size_t size  );
void md5meshlex__delete_buffer ( YY_BUFFER_STATE b  );
#define yytext md5meshlex_text
extern char *yytext;

//extern int gmerror(const char * a_message);
extern int md5meshlex_lex(void);

void md5meshparse_error( const char* msg );

#define GM_BISON_DEBUG
#ifdef GM_BISON_DEBUG
#define YYDEBUG 1
#define YYERROR_VERBOSE
#endif // GM_BISON_DEBUG

md5_model_t * md5LoadModel = NULL;

%}

%token KW_VERSION
%token KW_COMMANDLINE
%token KW_NUMJOINTS
%token KW_NUMMESHES
%token KW_JOINTS
%token KW_MESH
%token KW_NAME
%token KW_SHADER
%token KW_NUMVERTS
%token KW_NUMTRIS
%token KW_NUMWEIGHTS
%token KW_VERT
%token KW_WEIGHT
%token KW_TRI
%token LITERAL_INT
%token LITERAL_HEX
%token LITERAL_FLOAT
%token LITERAL_STRING
%token IDENTIFIER
%token TOKEN_ERROR

%start item_list

%destructor { Literal_Destroy( $$ ); }

%%

item_list:
    item 
    | item_list item;

item:
    command_line | version | num_joints | num_meshes | joint_block | mesh_block;

command_line: KW_COMMANDLINE lit_string;
version: KW_VERSION lit_int;

num_joints: KW_NUMJOINTS lit_int
    {
        Md5MeshLoader_SetNumJoints( md5LoadModel, $2 );
        $2.Clear();
    }
    ;

num_meshes: KW_NUMMESHES lit_int
    {
        Md5MeshLoader_SetNumMeshes( md5LoadModel, $2 );
        $2.Clear();
    }
    ;


joint_block: KW_JOINTS '{' joint_list '}';

joint_list:
    joint 
    | joint_list joint;

joint: lit_string lit_int lit_vector3 lit_vector3
    {
        Md5MeshLoader_AddJoint( md5LoadModel, $1, $2, $3, $4 );
    }
    ;

mesh_block: mesh_header mesh_item_list '}' 
    {
        Md5MeshLoader_EndMesh( md5LoadModel );
    }
    ;

mesh_header: KW_MESH '{' 
    { 
        Md5MeshLoader_StartMesh( md5LoadModel );
    }
    ;

mesh_item_list:
    mesh_item
    | mesh_item_list mesh_item;

mesh_item: tri | weight | vertex | num_verts | num_weights | num_tris | shader | name;

tri: KW_TRI lit_int lit_int lit_int lit_int
    {
        Md5MeshLoader_AddTri( md5LoadModel, $2, $3, $4, $5 );
    }
    ;

weight: KW_WEIGHT lit_int lit_int lit_number lit_vector3 
    {
        Md5MeshLoader_AddWeight( md5LoadModel, $2, $3, $4, $5 );
    }
    ;

vertex: KW_VERT lit_int lit_vector2 lit_int lit_int
    {
        Md5MeshLoader_AddVertex( md5LoadModel, $2, $3, $4, $5 );
    }
    ;

num_verts: KW_NUMVERTS lit_int
    {
        Md5MeshLoader_SetNumVerts( md5LoadModel, $2 );
    }
    ;

num_weights: KW_NUMWEIGHTS lit_int
    {
        Md5MeshLoader_SetNumWeights( md5LoadModel, $2 );
    }
    ; 

num_tris: KW_NUMTRIS lit_int
    {
        Md5MeshLoader_SetNumTris( md5LoadModel, $2 );
    }
    ; 

name: KW_NAME lit_string
    {
        Md5MeshLoader_SetMeshName( md5LoadModel, $2 );
    }
    ;

shader: KW_SHADER lit_string
    {
        Md5MeshLoader_SetMeshShader( md5LoadModel, $2 );
    }
    ;

lit_vector4: '(' lit_number  lit_number  lit_number  lit_number ')' 
    {
        $$ = $$ = Literal_CreateVec4FromOther( $2, $3, $4 );
    }
    ;      

lit_vector3: '(' lit_number  lit_number  lit_number ')' 
    {
        $$ = $$ = Literal_CreateVec3FromOther( $2, $3, $4 );
    }
    ;    

lit_vector2: '(' lit_number  lit_number ')' 
    {
       $$ = $$ = Literal_CreateVec2FromOther( $2, $3 );
    }
    ;

lit_number: 
    lit_int { 
        $$ = Literal_CreateFloatFromOther( $1 );
    }
    | lit_float {
        $$ = Literal_CreateFloatFromOther( $1 );
    }
    ;

lit_float: LITERAL_FLOAT
    {
        $$ = Literal_CreateFloat( atof( yytext ) );
    }
    ;    

lit_int: LITERAL_INT
    {
        $$ = Literal_CreateInt( atoi( yytext ) );
    }
    ;

lit_string: LITERAL_STRING
    {
        $$ = Literal_CreateString( atoi( yytext ) );
    }
    ;
%%

/*==========================================================================================================*/
bool Md5MeshLosder_ParseFile( file_t * file, md5_model_t * model ) {

    md5LoadModel = model;

    // Get the length of the file and allocate a buffer with space for two 
    // null terminators at the end. This is a requirement for certain 
    // methods for scanning the string with flex.
    size_t fileLen = FS_FileLength( file );
    char* buffer = ( char * ) Mem_Malloc( fileLen+2 );
    Mem_Set( buffer, 0, fileLen + 2  );

    // Read in the text file
    size_t amtRead = FS_FileRead( file, buffer, fileLen );
    Sys_Assert(amtRead == fileLen);

    YY_BUFFER_STATE yyBuffer = md5meshlex__scan_buffer( buffer, fileLen + 2 );

    int32_t token;
    do {
        token = yyparse();
    } while( token != 0 );

    md5meshlex__delete_buffer( yyBuffer );
    Mem_Free( buffer );

        md5LoadModel = nullptr;

    return true;
}

/*==========================================================================================================*/
void md5meshparse_error( const char * msg ) {
    Sys_FatalError( "Md5 Mesh Load Error at line %u\n%s\nAt text %s\n", Md5MeshLoader_GetParseLine( md5LoadModel ), msg, yytext );
}