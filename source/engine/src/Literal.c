/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#include "xe/Literal.h"
#include "xe/Mem.h"
#include "xe/Sys.h"

/*==========================================================================================================*/
literal_t* Literal_Create() {
    literal_t* lit = Mem_Alloc( sizeof( literal_t ) );
    Mem_Zero( lit, sizeof( literal_t ) );
    return lit;
}

/*==========================================================================================================*/
void Literal_Destroy( literal_t* self_ ) {
    Literal_SetNil( self_ );
    Mem_Free( self_ );
}

/*==========================================================================================================*/
X_API literal_t * Literal_CreateInt( int value ) {
    literal_t* lit = Literal_Create();
    Literal_SetInt( lit, value );
    return lit;
}

/*==========================================================================================================*/
X_API literal_t * Literal_CreateFloat( float value ) {
    literal_t* lit = Literal_Create();
    Literal_SetFloat( lit, value );
    return lit;
}

/*==========================================================================================================*/
X_API literal_t * Literal_CreateFloatFromOther( const literal_t* other ) {
    literal_t* lit = Literal_Create();
    Literal_SetFloatFromOther( lit, other );
    return lit;
}

/*==========================================================================================================*/
X_API literal_t * Literal_CreateString( const char* value ) {
    literal_t* lit = Literal_Create();
    Literal_SetString( lit, value );
    return lit;
}

/*==========================================================================================================*/
X_API literal_t * Literal_CreateVec2( float x, float y ) {
    literal_t* lit = Literal_Create();
    Literal_SetVec2( lit, x, y );
    return lit;
}

/*==========================================================================================================*/
X_API literal_t * Literal_CreateVec3( float x, float y, float z ) {
    literal_t* lit = Literal_Create();
    Literal_SetVec3( lit, x, y, z );
    return lit;
}

/*==========================================================================================================*/
X_API literal_t * Literal_CreateVec4( float x, float y, float z, float w ) {
    literal_t* lit = Literal_Create();
    Literal_SetVec4( lit, x, y, z, w );
    return lit;
}

    /*==========================================================================================================*/
X_API literal_t * Literal_CreateVec2FromLiteral( const literal_t* x, const literal_t* y ) {
    literal_t* lit = Literal_Create();
    literal_t nummberX;
    literal_t nummberY;

    Literal_SetFloatFromOther( &nummberX, x );
    Literal_SetFloatFromOther( &nummberY, y );

    Literal_SetVec2( lit, nummberX.f, nummberY.f );

    return lit;
}

/*==========================================================================================================*/
X_API literal_t * Literal_CreateVec3FromLiteral( const literal_t* x, const literal_t* y, const literal_t* z ) {
 literal_t* lit = Literal_Create();
    literal_t nummberX;
    literal_t nummberY;
    literal_t nummberZ;

    Literal_SetFloatFromOther( &nummberX, x );
    Literal_SetFloatFromOther( &nummberY, y );
    Literal_SetFloatFromOther( &nummberZ, z );

    Literal_SetVec3( lit, nummberX.f, nummberY.f, nummberZ.f );

    return lit;
}

/*==========================================================================================================*/
X_API literal_t * Literal_CreateVec4FromLiteral( const literal_t* x, const literal_t* y, const literal_t* z, const literal_t* w ) {
    literal_t* lit = Literal_Create();
    literal_t nummberX;
    literal_t nummberY;
    literal_t nummberZ;
    literal_t nummberW;

    Literal_SetFloatFromOther( &nummberX, x );
    Literal_SetFloatFromOther( &nummberY, y );
    Literal_SetFloatFromOther( &nummberZ, z );
    Literal_SetFloatFromOther( &nummberW, w );

    Literal_SetVec4( lit, nummberX.f, nummberY.f, nummberZ.f, nummberW.f );

    return lit;
}

/*==========================================================================================================*/
X_API void Literal_SetNil( literal_t* self_ ) {
    if ( self_->type == LITERAL_STRING && self_->s ) {
        // Free the string if necessary
        // Assuming strings are dynamically allocated
        Mem_Free( ( void * ) self_->s );
    }
    self_->type = LITERAL_NIL;
}

/*==========================================================================================================*/
X_API void Literal_SetInt( literal_t* self_, int i ) {
    Literal_SetNil( self_ );
    self_->type = LITERAL_INT;
    self_->i = i;
}

/*==========================================================================================================*/
X_API void Literal_SetFloat( literal_t* self_, float f ) {
    Literal_SetNil( self_ );
    self_->type = LITERAL_FLOAT;
    self_->f = f;
}

/*==========================================================================================================*/
X_API void Literal_SetString( literal_t* self_, const char* s ) {
    Literal_SetNil( self_ );
    self_->type = LITERAL_STRING;

    /* Get size of string and remove any enclosing quotes */
    size_t len = strlen( s );
    if ( len > 0 && s[0] == '\"' && s[len - 1] == '\"') {        
        s++;
        len -= 2;
    }

    self_->s = Mem_Alloc( len + 1 );
    memcpy( self_->s, s, len );
    self_->s[len] = '\0';
}

/*==========================================================================================================*/
X_API void Literal_SetVec2( literal_t* self_, float x, float y ) {
    Literal_SetNil( self_ );
    self_->type = LITERAL_VEC2;
    self_->vec[0] = x;
    self_->vec[1] = y;
}

/*==========================================================================================================*/
X_API void Literal_SetVec3( literal_t* self_, float x, float y, float z ) {
    Literal_SetNil( self_ );
    self_->type = LITERAL_VEC3;
    self_->vec[0] = x;
    self_->vec[1] = y;
    self_->vec[2] = z;
}

/*==========================================================================================================*/
X_API void Literal_SetVec4( literal_t* self_, float x, float y, float z, float w ) {
    Literal_SetNil( self_ );
    self_->type = LITERAL_VEC4;
    self_->vec[0] = x;
    self_->vec[1] = y;
    self_->vec[2] = z;
    self_->vec[3] = w;
}

/*==========================================================================================================*/
X_API void Literal_SetIntFromOther( literal_t* self_, const literal_t* other ) {
    if ( other->type == LITERAL_INT ) {
        Literal_SetInt( self_, other->i );
    } else if ( other->type == LITERAL_FLOAT ) {
        Literal_SetInt( self_, ( int ) other->f );
    } else {
        Literal_SetNil( self_ );
    }
}

/*==========================================================================================================*/
X_API void Literal_SetFloatFromOther( literal_t* self_, const literal_t* other ) {
    if ( other->type == LITERAL_FLOAT ) {
        Literal_SetFloat( self_, other->f );
    } else if ( other->type == LITERAL_INT ) {
        Literal_SetFloat( self_, ( float ) other->i );
    } else {
        Literal_SetNil( self_ );
    }
}

/*==========================================================================================================*/