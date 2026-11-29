//======================================================================================================================
// This file is part of XEngine
// Copyright (C) 2026 James Steele. All rights reserved.
//======================================================================================================================

#ifndef __SHADER_ENUMS_H__
#define __SHADER_ENUMS_H__

#ifdef __METAL_VERSION__
#include <metal_stdlib>
using namespace metal;

#define NS_ENUM( _type, _name )                                                                                        \
    enum _name : _type _name;                                                                                          \
    enum _name : _type
#define NSInteger metal::int32_t
#else
#import <Foundation/Foundation.h>
#include <simd/simd.h>
#endif

typedef NS_ENUM( NSInteger, BITransformVertex ) {
    BITransformVertex_VertexOut = 0,
    BITransformVertex_SceneConst = 1,
    BITransformVertex_VertexSrc = 2,
    BITransformVertex_ModelConst = 3,
    BITransformVertex_SurfConst = 4
};

typedef NS_ENUM( NSInteger, BITransformIndex ) {
    BITransformIndex_IndexOut = 0,
    BITransformIndex_IndexSrc = 1,
    BITransformIndex_VertexOffset = 2,
};

#endif
