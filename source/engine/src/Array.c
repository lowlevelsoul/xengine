/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#include "xe/Array.h"
#include "xe/Mem.h"

ARRAY_IMPLEMENT( Int32, int32_t )
ARRAY_IMPLEMENT( UInt32, uint32_t )
ARRAY_IMPLEMENT( Int64, int64_t )
ARRAY_IMPLEMENT( UInt64, uint64_t )
ARRAY_IMPLEMENT( Float, float )
ARRAY_IMPLEMENT( Double, double )

/*==========================================================================================================*/
 X_API bool DynArray_Reserve( dyn_array_t * self_, size_t capacity ) {
    if ( capacity <= self_->capacity ) {
        return true;
    }
    void* newElements = Mem_Realloc( self_->elements, capacity * self_->elementSize );
    if ( !newElements ) {
        return false;
    }
    self_->elements = newElements;
    self_->capacity = capacity;
    return true;
 }  

 /*==========================================================================================================*/
 X_API bool DynArray_Resize( dyn_array_t * self_, size_t size ) {
    if ( size <= self_->count ) {
        self_->count = size;
        return true;
    }
    if ( !DynArray_EnsureCapacityForSize( self_, size ) ) {
        return false;
    }
    self_->count = size;
    return true;

 }

/*==========================================================================================================*/
 X_API bool DynArray_EnsureCapacityForSize( dyn_array_t * self_, size_t size ) {
    return DynArray_Reserve( self_, self_->count + size );
 }