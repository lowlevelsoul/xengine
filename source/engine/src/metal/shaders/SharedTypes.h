//======================================================================================================================
// This file is part of XEngine
// Copyright (C) 2026 James Steele. All rights reserved.
//======================================================================================================================

#ifndef SharedTypes_h
#define SharedTypes_h

#include "ShaderEnums.h"

#ifdef __METAL_VERSION__

typedef struct {
    simd_float4 posTexU [[attribute( 0 )]];
    simd_float4 normTexV [[attribute( 1 )]];
    simd_float4 tangent [[attribute( 2 )]];
} StaticVertex;

typedef struct {
    simd_packed_float3 pos;
    simd_packed_float3 normal;
    simd_packed_float3 tangent;
    float influence;
    uint joint;
} SSkinWeight;

typedef struct {
    simd_half4 tbnToView0;
    simd_half4 tbnToView1;
    simd_half4 tbnToView2;
    simd_half4 texCoord;
    simd_float4 clipPosition;
    simd_float4 viewPosition;
    uint material;
} TransformVertex;

#else

typedef struct {
    float posTexU[4];
    float normTexV[4];
    float tangent[4];
} StaticVertex;

typedef struct {
    short tbnToView0[ 4 ];
    short tbnToView1[ 4 ];
    short tbnToView2[ 4 ];
    short texCoord[ 4 ];
    float clipPosition[ 4 ];
    float viewPosition[ 4 ];
    uint32_t material;
    uint32_t padding[ 3 ];
} TransformVertex;

#endif

typedef struct {
    float texU;
    float texV;
    uint weightStart;
    uint weightCount;
} SSkinVertex;

typedef struct {
    matrix_float4x4 matProj;
    matrix_float4x4 matView;
    simd_float4 viewPos;
    simd_float4 globalLightDir;
    simd_float4 globalLightPos;
    simd_float4 globalLightColour;
} SceneConstants;

typedef struct {
    matrix_float4x4 matProj;
    matrix_float4x4 matView;
} TransformSceneConstants;

typedef struct {
    matrix_float4x4 modelViewMatrix;
} ModelConstants;

typedef struct {
    uint material;
} ModelSurfaceConstants;

typedef struct {
    int material;
    int pad;
} Draw3dModelPixelConstants;

#endif /* SharedTypes_h */
