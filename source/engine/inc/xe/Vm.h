/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#ifndef _XE_VM_H
#define _XE_VM_H

#include "xe/Platform.h"    
#include "xe/MathLinear.h"

typedef enum vm_variable_type_e {
    VM_VARIABLE_TYPE_NIL,
    VM_VARIABLE_TYPE_INT,
    VM_VARIABLE_TYPE_FLOAT,
    VM_VARIABLE_TYPE_VEC2,
    VM_VARIABLE_TYPE_VEC3,
    VM_VARIABLE_TYPE_VEC4,
    VM_VARIABLE_TYPE_QUAT,
    VM_VARIABLE_TYPE_MAT3,
    VM_VARIABLE_TYPE_MAT4,
    VM_VARIABLE_TYPE_STRING,
    VM_VARIABLE_TYPE_FUNCTION,
    VM_VARIABLE_TYPE_USER,
} vm_variable_type_t;

typedef struct vm_variable_s {
    vm_variable_type_t type;
    union {
        int32_t i;
        float f;
        vec2_t v2;
        vec3_t v3;
        vec4_t v4;        
        quat_t q;
        void * ptr;
    } value;
} vm_variable_t;

#define VM_STACK_SIZE 4096

typedef struct vm_thread_s {
    vm_variable_t       stack[VM_STACK_SIZE];
    int32_t sp;         
} vm_thread_t;




#endif // _XE_VM_H