//======================================================================================================================
// CONFIDENTIAL AND PROPRIETARY INFORMATION / NOT FOR DISCLOSURE WITHOUT WRITTEN PERMISSION
// Copyright (C) 2020 - 2026 James Steele. All Rights Reserved.
//======================================================================================================================

#include <metal_stdlib>
#include <simd/simd.h>
using namespace metal;

struct Vertex {
    float2 pos          [[ attribute( 0 ) ]];
    float2 texCoord     [[ attribute( 1 ) ]];
};

struct VertexInOut {
    float4       posClip     [[ position ]];
    float2       texCoord;
};

struct VertexSceneConstants {
    matrix_float4x4 matProj;
};

//==========================================================================================================================================
vertex VertexInOut Present_Vertex( Vertex in [[ stage_in ]],
                                  constant VertexSceneConstants & sceneConst [[ buffer( 1 ) ]] ) {
    
    VertexInOut out;
    out.posClip = sceneConst.matProj * float4( in.pos, 1, 1 );
    out.texCoord = in.texCoord;
    
    return out;
}

//==========================================================================================================================================
fragment float4 Present_Fragment( Vertex in [[ stage_in ]],
                                  texture2d<float> colour [ [ texture( 0 ) ] ] ) {
    
    constexpr sampler textureSampler (mag_filter::nearest,
                                      min_filter::nearest,
                                      mip_filter::nearest,
                                      s_address::clamp_to_edge,
                                      t_address::clamp_to_edge);
    
    return colour.sample( textureSampler, in.texCoord );
}
