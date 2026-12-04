/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/
#ifndef __ARRAY_H__
#define __ARRAY_H__

#include "xe/Sys.h"

typedef struct dyn_array_s {
    void* elements;
    size_t count;
    size_t capacity;
    size_t elementSize;
} dyn_array_t;

 X_API bool DynArray_Reserve( dyn_array_t * self_, size_t capacity );                                                   
 X_API bool DynArray_Resize( dyn_array_t * self_, size_t size );                                                        
 X_API bool DynArray_EnsureCapacityForSize( dyn_array_t * self_, size_t size );                                         

#define DYN_ARRAY_DECLARE( name, type )                                                                                 \
    X_API bool Array_##name##_Reserve( dyn_array_t * self_, size_t capacity );                                          \
    X_API bool Array_##name##_Resize( dyn_array_t * self_, size_t size );                                               \
    X_API bool Array_##name##_EnsureCapacityForSize( dyn_array_t * self_, size_t size );                                \
    X_API bool Array_##name##_Append( dyn_array_t * self_, const type* value );                                         \
    X_API bool Array_##name##_Insert( dyn_array_t * self_, size_t index, const type* value );                           \
    X_API bool Array_##name##_InsertSorted( dyn_array_t * self_, size_t* indexOut, const type* value );                 \
    X_API bool Array_##name##_RemoveAt( dyn_array_t * self_, size_t index );                                            \
    X_API bool Array_##name##_RemoveAtFast( dyn_array_t * self_, size_t index );                                        \
    X_API bool Array_##name##_Find( const dyn_array_t * self_, const type* value, size_t * indexOut );                  \
    X_API bool Array_##name##_FindSorted( const dyn_array_t * self_, const type* value, size_t* indexOut );             \
    X_API type * Array_##name##_GetAtIndex( dyn_array_t * self_, size_t index ); \
    X_API size_t Array_##name##_GetSize( const dyn_array_t * self_ );\
    X_API void Array_##name##_Destroy( const dyn_array_t * self_ );\
    X_API void Array_##name##_Init( const dyn_array_t * self_ );\


#define DYN_ARRAY_IMPLEMENT( name, type )                                                                               \
    X_API void Array_##name##_Destroy( const dyn_array_t * self_ ) { \
        if ( self_ ) { \
            Mem_Free( self_->elements ); \
        } \
    } \
    X_API void Array_##name##_Init( const dyn_array_t * self_ ) { \
        if ( self_ ) { \
            self_->elements = NULL; \
            self_->count = 0; \
            self_->capacity = 0; \
        } \
    } \
    X_API size_t Array_##name##_GetSize( const dyn_array_t * self_ ) { \
        return self_->count; \
    } \
    X_API type * Array_##name##_GetAtIndex( dyn_array_t * self_, size_t index ) {                                       \
        Sys_Assert( index < self_->count );                                                                             \
        return &((type *)self_->elements)[index];                                                                       \
    }                                                                                                                   \
    X_API bool Array_##name##_Reserve( dyn_array_t * self_, size_t capacity ) {                                         \
        return DynArray_Reserve( self_, capacity );                                                                     \
    }                                                                                                                   \
    X_API bool Array_##name##_Resize( dyn_array_t * self_, size_t size ) {                                              \
        return DynArray_Resize( self_, size );                                                                          \
    }                                                                                                                   \
    X_API bool Array_##name##_EnsureCapacityForSize( dyn_array_t * self_, size_t size ) {                               \
        return DynArray_EnsureCapacityForSize( self_, size );                                                           \
    }                                                                                                                   \
    X_API bool Array_##name##_Append( dyn_array_t * self_, const type* value ) {                                        \
        DynArray_EnsureCapacityForSize( self_, self_->count + 1 );                                                      \
        if ( self_->count >= self_->capacity ) {                                                                        \
            return false;                                                                                               \
        }                                                                                                               \
        ((type *)self_->elements) [self_->count] = *value;                                                              \
        self_->count++;                                                                                                 \
        return true;                                                                                                    \
    }                                                                                                                   \
    X_API bool Array_##name##_RemoveAtFast( dyn_array_t * self_, size_t index ) {                                       \
       Sys_Assert( index < self_->count );                                                                              \
       ((type *)self_->elements)[index] = ((type *)self_->elements)[self_->count - 1];                                  \
       self_->count--;                                                                                                  \
       return true;                                                                                                     \
    }                                                                                                                   \
    X_API bool Array_##name##_Find( const dyn_array_t * self_, const type* value, size_t * indexOut ) {                 \
        const type * elements = (const type *)self_->elements;                                                          \
        for ( size_t i = 0; i < self_->count; ++i ) {                                                                   \
            if ( elements[i] == *value ) {                                                                              \
                if ( indexOut ) {                                                                                       \
                    *indexOut = i;                                                                                      \
                }                                                                                                       \
                return true;                                                                                            \
            }                                                                                                           \
        }                                                                                                               \
        return false;                                                                                                   \
    }                                                                                                                   \
    X_API bool Array_##name##_FindSorted( const dyn_array_t * self_, const type* value, size_t* indexOut ) {            \
        const type * elements = (const type *)self_->elements;                                                          \
        size_t left = 0;                                                                                                \
        size_t right = self_->count;                                                                                    \
        while ( left < right ) {                                                                                        \
            size_t mid = left + ( right - left ) / 2;                                                                   \
            if ( elements[mid] == *value ) {                                                                            \
                if ( indexOut ) {                                                                                       \
                    *indexOut = mid;                                                                                    \
                }                                                                                                       \
                return true;                                                                                            \
            } else if ( elements[mid] < *value ) {                                                                      \
                left = mid + 1;                                                                                         \
            } else {                                                                                                    \
                right = mid;                                                                                            \
            }                                                                                                           \
        }  \
       if ( indexOut ) {                                                                                                \
            *indexOut = right;                                                                                          \
        }                                                                                                               \
        return false;                                                                                                   \
    }                                                                                                                   \
    X_API bool Array_##name##_Insert( dyn_array_t * self_, size_t index, const type* value ) {                          \
        DynArray_EnsureCapacity( self_, self_->count + 1 );                                                             \
        for ( size_t i = self_->count; i > index; --i ) {                                                               \
            ((type *)self_->elements)[ i ] = ((type *)self_->elements)[ i - 1 ];                                        \
        }                                                                                                               \
        ((type *)self_->elements)[ index ] = *value;                                                                    \
        self_->count++;                                                                                                 \
        return true;                                                                                                    \
    }                                                                                                                   \
    X_API bool Array_##name##_InsertSorted( dyn_array_t * self_, size_t* indexOut, const type* value ) {                \
        size_t index = 0;                                                                                               \
        bool found = Array_##name##_FindSorted( self_, &index, value );                                                 \
        if ( !found ) {                                                                                                 \
            Array_##name##_Insert( self_, index, value );                                                               \
        }                                                                                                               \
        if ( indexOut ) {                                                                                               \
            *indexOut = index;                                                                                          \
        }                                                                                                               \
        return true;                                                                                                    \
    }


#define ARRAY_IMPLEMENT( name, type )                                                                                  \
    X_API bool Array_##name##_Insert( type* elements, size_t count, size_t capacity, size_t index,                     \
                                      const type* value ) {                                                            \
        if ( count >= capacity ) {                                                                                     \
            return false;                                                                                              \
        }                                                                                                              \
                                                                                                                       \
        for ( size_t i = count; i > index; --i ) {                                                                     \
            elements[ i ] = elements[ i - 1 ];                                                                         \
        }                                                                                                              \
                                                                                                                       \
        elements[ index ] = *value;                                                                                    \
        return true;                                                                                                   \
    }                                                                                                                  \
    X_API bool Array_##name##_Append( type* elements, size_t count, size_t capacity, const type* value ) {             \
        if ( count >= capacity ) {                                                                                     \
            return false;                                                                                              \
        }                                                                                                              \
                                                                                                                       \
        elements[ count ] = *value;                                                                                    \
        return true;                                                                                                   \
    }                                                                                                                  \
    X_API bool Array_##name##_RemoveAt( type* elements, size_t count, size_t capacity, size_t index ) {                \
        if ( index >= count ) {                                                                                        \
            return false;                                                                                              \
        }                                                                                                              \
                                                                                                                       \
        for ( size_t i = index; i < count - 1; ++i ) {                                                                 \
            elements[ i ] = elements[ i + 1 ];                                                                         \
        }                                                                                                              \
                                                                                                                       \
        return true;                                                                                                   \
    }                                                                                                                  \
    X_API bool Array_##name##_RemoveAtFast( type* elements, size_t count, size_t capacity, size_t index ) {            \
        if ( index >= count ) {                                                                                        \
            return false;                                                                                              \
        }                                                                                                              \
                                                                                                                       \
        elements[ index ] = elements[ count - 1 ];                                                                     \
        return true;                                                                                                   \
    }                                                                                                                  \
    X_API bool Array_##name##_Find( const type* elements, size_t count, const type* value, size_t* indexOut ) {        \
        for ( size_t i = 0; i < count; ++i ) {                                                                         \
            if ( elements[ i ] == *value ) {                                                                           \
                if ( indexOut ) {                                                                                      \
                    *indexOut = i;                                                                                     \
                }                                                                                                      \
                                                                                                                       \
                return true;                                                                                           \
            }                                                                                                          \
        }                                                                                                              \
                                                                                                                       \
        return false;                                                                                                  \
    }                                                                                                                  \
    X_API bool Array_##name##_FindSorted( const type* elements, size_t count, const type* value, size_t* indexOut ) {  \
        size_t left = 0;                                                                                               \
        size_t right = count;                                                                                          \
        while ( left < right ) {                                                                                       \
            size_t mid = left + ( right - left ) / 2;                                                                  \
            if ( elements[ mid ] < *value ) {                                                                          \
                left = mid + 1;                                                                                        \
            } else if ( elements[ mid ] > *value ) {                                                                   \
                right = mid;                                                                                           \
            } else {                                                                                                   \
                if ( indexOut ) {                                                                                      \
                    *indexOut = mid;                                                                                   \
                }                                                                                                      \
                                                                                                                       \
                return true;                                                                                           \
            }                                                                                                          \
        }                                                                                                              \
                                                                                                                       \
        if ( indexOut ) {                                                                                              \
            *indexOut = left;                                                                                          \
        }                                                                                                              \
                                                                                                                       \
        return false;                                                                                                  \
    }                                                                                                                  \
    X_API bool Array_##name##_InsertSorted( type* elements, size_t count, size_t capacity, size_t* indexOut,           \
                                            const type* value ) {                                                      \
        size_t insertIndex = 0;                                                                                        \
        bool found = Array_##name##_FindSorted( elements, count, value, &insertIndex );                                \
        if ( found ) {                                                                                                 \
            if ( indexOut ) {                                                                                          \
                *indexOut = insertIndex;                                                                               \
            }                                                                                                          \
                                                                                                                       \
            return false;                                                                                              \
        }                                                                                                              \
                                                                                                                       \
        if ( count >= capacity ) {                                                                                     \
            return false;                                                                                              \
        }                                                                                                              \
                                                                                                                       \
        for ( size_t i = count; i > insertIndex; --i ) {                                                               \
            elements[ i ] = elements[ i - 1 ];                                                                         \
        }                                                                                                              \
                                                                                                                       \
        elements[ insertIndex ] = *value;                                                                              \
        if ( indexOut ) {                                                                                              \
            *indexOut = insertIndex;                                                                                   \
        }                                                                                                              \
                                                                                                                       \
        return true;                                                                                                   \

#define ARRAY_DECLARE( name, type ) \
    X_API bool Array_##name##_Append( type * elements, size_t count, size_t capacity, const type * value ); \
    X_API bool Array_##name##_Insert( type * elements, size_t count, size_t capacity, size_t index, const type * value ); \
    X_API bool Array_##name##_InsertSorted( type * elements, size_t count, size_t capacity, size_t * indexOut, const type * value ); \
    X_API bool Array_##name##_RemoveAt( type * elements, size_t count, size_t capacity, size_t index ); \
    X_API bool Array_##name##_RemoveAtFast( type * elements, size_t count, size_t capacity, size_t index ); \
    X_API bool Array_##name##_Find( const type * elements, size_t count, const type * value, size_t * indexOut ); \
    X_API bool Array_##name##_FindSorted( const type * elements, size_t count, const type * value, size_t * indexOut ); \

#define ARRAY_IMPLEMENT( name, type )\
    X_API bool Array_##name##_Insert( type * elements, size_t count, size_t capacity, size_t index, const type * value ) {\
        if (count >= capacity) {\
            return false;\
        }\
        for (size_t i = count; i > index; --i) {\
            elements[i] = elements[i - 1];\
        }\
        elements[index] = *value;\
        return true;\
    }\
    X_API bool Array_##name##_Append( type * elements, size_t count, size_t capacity, const type * value ) {\
        if (count >= capacity) {\
            return false;\
        }\
        elements[count] = *value;\
        return true;\
    }\
    X_API bool Array_##name##_RemoveAt( type * elements, size_t count, size_t capacity, size_t index ) {\
        if (index >= count) {\
            return false;\
        }\
        for (size_t i = index; i < count - 1; ++i) {\
            elements[i] = elements[i + 1];\
        }\
        return true;\
    }\
    X_API bool Array_##name##_RemoveAtFast( type * elements, size_t count, size_t capacity, size_t index ) {\
        if (index >= count) {\
            return false;\
        }\
        elements[index] = elements[count - 1];\
        return true;\
    }\
    X_API bool Array_##name##_Find( const type * elements, size_t count, const type * value, size_t * indexOut ) {\
        for (size_t i = 0; i < count; ++i) {\
            if (elements[i] == *value) {\
                if (indexOut) {\
                    *indexOut = i;\
                }\
                return true;\
            }\
        }\
        return false;\
    }\
    X_API bool Array_##name##_FindSorted( const type * elements, size_t count, const type * value, size_t * indexOut ) {\
        size_t left = 0;\
        size_t right = count;\
        while (left < right) {\
            size_t mid = left + (right - left) / 2;\
            if (elements[mid] < *value) {\
                left = mid + 1;\
            } else if (elements[mid] > *value) {\
                right = mid;\
            } else {\
                if (indexOut) {\
                    *indexOut = mid;\
                }\
                return true;\
            }\
        }\
        if ( indexOut ) {\
            *indexOut = left;\
        }\
        return false;\
    }\
    X_API bool Array_##name##_InsertSorted( type* elements, size_t count, size_t capacity, size_t* indexOut, const type* value ) {\
        size_t insertIndex = 0;\
        bool found = Array_##name##_FindSorted( elements, count, value, &insertIndex );\
        if ( found ) {\
            if ( indexOut ) {\
                *indexOut = insertIndex;\
            }\
            return false;\
        }\
        if ( count >= capacity ) {\
            return false;\
        }\
        for ( size_t i = count; i > insertIndex; --i ) {\
            elements[i] = elements[i - 1];\
        }\
        elements[insertIndex] = *value;\
        if ( indexOut ) {\
            *indexOut = insertIndex;\
        }\
        return true;\
    } \


#define ARRAY_DECLARE( name, type )                                                                                    \
    X_API bool Array_##name##_Append( type* elements, size_t count, size_t capacity, const type* value );              \
    X_API bool Array_##name##_Insert( type* elements, size_t count, size_t capacity, size_t index,                     \
                                      const type* value );                                                             \
    X_API bool Array_##name##_InsertSorted( type* elements, size_t count, size_t capacity, size_t* indexOut,           \
                                            const type* value );                                                       \
    X_API bool Array_##name##_RemoveAt( type* elements, size_t count, size_t capacity, size_t index );                 \
    X_API bool Array_##name##_RemoveAtFast( type* elements, size_t count, size_t capacity, size_t index );             \
    X_API bool Array_##name##_Find( const type* elements, size_t count, const type* value, size_t* indexOut );         \
    X_API bool Array_##name##_FindSorted( const type* elements, size_t count, const type* value, size_t* indexOut );

#define ARRAY_IMPLEMENT( name, type )                                                                                  \
    X_API bool Array_##name##_Insert( type* elements, size_t count, size_t capacity, size_t index,                     \
                                      const type* value ) {                                                            \
        if ( count >= capacity ) {                                                                                     \
            return false;                                                                                              \
        }                                                                                                              \
                                                                                                                       \
        for ( size_t i = count; i > index; --i ) {                                                                     \
            elements[ i ] = elements[ i - 1 ];                                                                         \
        }                                                                                                              \
                                                                                                                       \
        elements[ index ] = *value;                                                                                    \
        return true;                                                                                                   \
    }                                                                                                                  \
    X_API bool Array_##name##_Append( type* elements, size_t count, size_t capacity, const type* value ) {             \
        if ( count >= capacity ) {                                                                                     \
            return false;                                                                                              \
        }                                                                                                              \
                                                                                                                       \
        elements[ count ] = *value;                                                                                    \
        return true;                                                                                                   \
    }                                                                                                                  \
    X_API bool Array_##name##_RemoveAt( type* elements, size_t count, size_t capacity, size_t index ) {                \
        if ( index >= count ) {                                                                                        \
            return false;                                                                                              \
        }                                                                                                              \
                                                                                                                       \
        for ( size_t i = index; i < count - 1; ++i ) {                                                                 \
            elements[ i ] = elements[ i + 1 ];                                                                         \
        }                                                                                                              \
                                                                                                                       \
        return true;                                                                                                   \
    }                                                                                                                  \
    X_API bool Array_##name##_RemoveAtFast( type* elements, size_t count, size_t capacity, size_t index ) {            \
        if ( index >= count ) {                                                                                        \
            return false;                                                                                              \
        }                                                                                                              \
                                                                                                                       \
        elements[ index ] = elements[ count - 1 ];                                                                     \
        return true;                                                                                                   \
    }                                                                                                                  \
    X_API bool Array_##name##_Find( const type* elements, size_t count, const type* value, size_t* indexOut ) {        \
        for ( size_t i = 0; i < count; ++i ) {                                                                         \
            if ( elements[ i ] == *value ) {                                                                           \
                if ( indexOut ) {                                                                                      \
                    *indexOut = i;                                                                                     \
                }                                                                                                      \
                                                                                                                       \
                return true;                                                                                           \
            }                                                                                                          \
        }                                                                                                              \
                                                                                                                       \
        return false;                                                                                                  \
    }                                                                                                                  \
    X_API bool Array_##name##_FindSorted( const type* elements, size_t count, const type* value, size_t* indexOut ) {  \
        size_t left = 0;                                                                                               \
        size_t right = count;                                                                                          \
        while ( left < right ) {                                                                                       \
            size_t mid = left + ( right - left ) / 2;                                                                  \
            if ( elements[ mid ] < *value ) {                                                                          \
                left = mid + 1;                                                                                        \
            } else if ( elements[ mid ] > *value ) {                                                                   \
                right = mid;                                                                                           \
            } else {                                                                                                   \
                if ( indexOut ) {                                                                                      \
                    *indexOut = mid;                                                                                   \
                }                                                                                                      \
                                                                                                                       \
                return true;                                                                                           \
            }                                                                                                          \
        }                                                                                                              \
                                                                                                                       \
        if ( indexOut ) {                                                                                              \
            *indexOut = left;                                                                                          \
        }                                                                                                              \
                                                                                                                       \
        return false;                                                                                                  \
    }                                                                                                                  \
    X_API bool Array_##name##_InsertSorted( type* elements, size_t count, size_t capacity, size_t* indexOut,           \
                                            const type* value ) {                                                      \
        size_t insertIndex = 0;                                                                                        \
        bool found = Array_##name##_FindSorted( elements, count, value, &insertIndex );                                \
        if ( found ) {                                                                                                 \
            if ( indexOut ) {                                                                                          \
                *indexOut = insertIndex;                                                                               \
            }                                                                                                          \
                                                                                                                       \
            return false;                                                                                              \
        }                                                                                                              \
                                                                                                                       \
        if ( count >= capacity ) {                                                                                     \
            return false;                                                                                              \
        }                                                                                                              \
                                                                                                                       \
        for ( size_t i = count; i > insertIndex; --i ) {                                                               \
            elements[ i ] = elements[ i - 1 ];                                                                         \
        }                                                                                                              \
                                                                                                                       \
        elements[ insertIndex ] = *value;                                                                              \
        if ( indexOut ) {                                                                                              \
            *indexOut = insertIndex;                                                                                   \
        }                                                                                                              \
                                                                                                                       \
        return true;                                                                                                   \
    }

ARRAY_DECLARE( Int32, int32_t )
ARRAY_DECLARE( UInt32, uint32_t )
ARRAY_DECLARE( Int64, int64_t )
ARRAY_DECLARE( UInt64, uint64_t )
ARRAY_DECLARE( Float, float )
ARRAY_DECLARE( Double, double )

#endif /* __ARRAY_H__ */
