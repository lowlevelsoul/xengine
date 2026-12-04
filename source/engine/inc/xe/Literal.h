/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#ifndef XE_LITERAL_H    
#define XE_LITERAL_H

#include "xe/Platform.h"

enum literal_type_e {
    LITERAL_NIL,
    LITERAL_INT,
    LITERAL_FLOAT,
    LITERAL_STRING,
    LITERAL_VEC2,
    LITERAL_VEC3,
    LITERAL_VEC4
};

typedef struct literal_s {
    enum literal_type_e type;
    union {
        int i;
        float f;
        const char* s;
        float vec[4];
    };
} literal_t;

X_API literal_t * Literal_CreateInt( int value );
X_API literal_t * Literal_CreateFloat( float value );
X_API literal_t * Literal_CreateFloatFromOther( const literal_t* other );
X_API literal_t * Literal_CreateString( const char* value );
X_API literal_t * Literal_CreateVec2( float x, float y );
X_API literal_t * Literal_CreateVec3( float x, float y, float z );
X_API literal_t * Literal_CreateVec4( float x, float y, float z, float w );
X_API literal_t * Literal_CreateVec2FromLiteral( const literal_t* x, const literal_t* y );
X_API literal_t * Literal_CreateVec3FromLiteral( const literal_t* x, const literal_t* y, const literal_t* z );
X_API literal_t * Literal_CreateVec4FromLiteral( const literal_t* x, const literal_t* y, const literal_t* z, const literal_t* w );

X_API void Literal_SetNil( literal_t* self_ );
X_API void Literal_SetInt( literal_t* self_, int i );
X_API void Literal_SetFloat( literal_t* self_, float f );
X_API void Literal_SetString( literal_t* self_, const char* s );
X_API void Literal_SetVec2( literal_t* self_, float x, float y );
X_API void Literal_SetVec3( literal_t* self_, float x, float y, float z );
X_API void Literal_SetVec4( literal_t* self_, float x, float y, float z, float w );
X_API void Literal_SetIntFromOther( literal_t* self_, const literal_t* other );
X_API void Literal_SetFloatFromOther( literal_t* self_, const literal_t* other );

#endif // XE_LITERAL_H