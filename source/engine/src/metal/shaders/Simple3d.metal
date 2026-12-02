//==========================================================================================================================================
//  Fragment Engine
//  Copyright (C) 2018-2026 James Steele
//  All rights reserved.
//==========================================================================================================================================

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;
#include "SharedTypes.h"

#define kMaterialHasDiffuse 1
#define kMaterialHasSpecular 2
#define kMaterialHasGlow 4
#define kMaterialHasNormal 8
#define kMaterialTranspDiffuse 16
#define kMaterialTranspAlpha 32

typedef struct {
    float4  position_texu       [[ attribute( 0 ) ]];
    float4  normal_texv         [[ attribute( 1 ) ]];
    float4  tangent             [[ attribute( 2 ) ]];
} Vertex;

typedef struct {
    float4      position       [[ position ]];
    float3      positionView;
    float2       texcoord;
    // TNB matrix
    float3      n;
    float3      t;
    float3      b;
} VertexInOut;

typedef struct {
    float4      position       [[ position ]];
    float3      positionView;
    half2       texcoord;
    // TNB matrix
    half3      n;
    half3      t;
    half3      b;
    uint       material;
} VertexOut;

typedef struct {
    matrix_float4x4 matProj;
    matrix_float4x4 matView;
    float4          viewPos;
    float4          globalLightDir;
    float4          globalLightPos;
    float4          globalLightColour;
} Draw3dSceneConstants;

typedef struct {
    matrix_float4x4 modelMatrix;
    matrix_float4x4 modelViewMatrix;
} Draw3dModelConstants;

typedef struct {
    texture2d<half> texDiffuse;
    texture2d<half> texSpecular;
    texture2d<half> texGlow;
    texture2d<half> texNormal;
    uint            flags;
    float           alpha;
    float           specularPower;
    float           specularScale;
} MaterialInfo;

typedef struct {
    float4      colour [ [ color( 0 ) ] ];
    float4      normal [ [ color( 1 ) ] ];
    uint        material [ [ color( 2 ) ] ];
} FragmentOut;


//==========================================================================================================================================
vertex VertexOut Simple3d_VertexTransformed( device const TransformVertex * verts [ [ buffer( 0 ) ] ],
                                                  uint vertexId [[vertex_id]] ){
    
    device const TransformVertex * in = &verts[ vertexId ];
    // Vertex shader is just a pass-through for the transformed vertex
    VertexOut out;
    out.position            = in->clipPosition;
    out.positionView        = in->viewPosition.xyz;
    out.t                   = in->tbnToView0.xyz;
    out.b                   = in->tbnToView1.xyz;
    out.n                   = in->tbnToView2.xyz;
    out.texcoord            = in->texCoord.xy;
    out.material            = in->material;
    
    return out;
}


//==========================================================================================================================================
float4 Simple3d_CalculateGlobalLightContrib( half4 diff, half4 spec, float3 surfaceNormal, float3 lightDir, float4 lightColour, float3 viewDir, half specularPower, half specularScale ) {
    half diffD = half( max( -dot( surfaceNormal, lightDir ), 0.0 ) );
    float3 halfV = normalize( viewDir + lightDir );
    half specD = half( max( -dot( surfaceNormal, halfV ), 0.0 ) );
    if ( diffD <= 0.0 ) {
        specD = 0.0;
    }
    
    half4 res = ( diff * diffD * half4( lightColour ) ) + ( spec * half4( lightColour ) * ( specularScale * pow( specD, specularPower ) ) );
    return float4( res );
}

//==========================================================================================================================================
fragment float4 Simple3d_FragmentBasic( const VertexOut in [[ stage_in ] ] ) {
    return float4(1, 1, 1, 1);
}


//==========================================================================================================================================
fragment float4 Simple3d_FragmentTransformedMaterialArray(  const VertexOut in [ [ stage_in ] ],
                                                            constant Draw3dSceneConstants & sceneConst [[ buffer( 0 ) ] ],
                                                            const device MaterialInfo * materials [ [ buffer( 1 ) ] ] ) {
    
    constexpr sampler textureSampler (mag_filter::linear,
                                      min_filter::linear,
                                      s_address::repeat,
                                      t_address::repeat);
    
    const device MaterialInfo * material = &materials[ in.material ];

    float2 texCoordF = float2( in.texcoord );

    half3 local = material->texNormal.sample( textureSampler, texCoordF ).xyz * 2.0h - 1.0h;
    matrix_half3x3 tbn( normalize( in.t ), normalize( in.b ), normalize( in.n ) );
    
    half3 norm = normalize( tbn * half3( local.xyz ) );
    
    half4 texColour = material->texDiffuse.sample(textureSampler, texCoordF );
    half4 specColour = material->texSpecular.sample( textureSampler, texCoordF );
    
    float3 viewDir = normalize( in.positionView - sceneConst.viewPos.xyz );
    float4 colour = Simple3d_CalculateGlobalLightContrib( texColour, specColour,
                                                          float3( norm ),
                                                          sceneConst.globalLightDir.xyz, sceneConst.globalLightColour,
                                                          viewDir,
                                                          half( material->specularPower ),
                                                          half( material->specularScale ) );
    
    return colour;
}



//==========================================================================================================================================
vertex VertexInOut Simple3d_Vertex( Vertex in [ [ stage_in ] ],
                                            constant Draw3dModelConstants & modelConst [ [ buffer( 1 ) ] ],
                                            constant Draw3dSceneConstants & sceneConst [ [ buffer( 2 ) ] ] ) {
    
    VertexInOut vert;
    float4 posView = modelConst.modelViewMatrix * float4( in.position_texu.xyz, 1 );
    
    vert.positionView = posView.xyz;
    vert.position = sceneConst.matProj * posView;
    vert.texcoord = float2( in.position_texu.w,  in.normal_texv.w );
    
    vert.n = in.normal_texv.xyz;
    vert.t = in.tangent.xyz;
    vert.b = cross( vert.t, vert.n );
    
    return vert;
}

//==========================================================================================================================================
fragment float4 Simple3d_Fragment( const VertexInOut in [ [ stage_in ] ],
                                   texture2d<float> colorTexture [ [ texture( 0 ) ] ] ) {
    
    constexpr sampler textureSampler (mag_filter::linear,
                                      min_filter::linear,
                                      s_address::repeat,
                                      t_address::repeat);
    
    float4 texColor = colorTexture.sample(textureSampler, in.texcoord );
    return texColor;
}

//==========================================================================================================================================
fragment float4 Simple3d_FragmentMaterialArray( const VertexInOut in [ [ stage_in ] ],
                                                constant Draw3dModelConstants & modelVertexConst [[ buffer( 4 ) ] ],
                                                constant Draw3dSceneConstants & sceneConst [[ buffer( 3 ) ] ],
                                                const device MaterialInfo * materials [ [ buffer( 1 ) ] ],
                                                constant Draw3dModelPixelConstants & modelConst [ [ buffer( 2 ) ] ] ) {
    
    constexpr sampler textureSampler (mag_filter::linear,
                                      min_filter::linear,
                                      s_address::repeat,
                                      t_address::repeat);
    
    const device MaterialInfo * material = &materials[ modelConst.material ];

    float4 local = normalize( float4( material->texNormal.sample( textureSampler, in.texcoord ) ) );
    matrix_float3x3 tbn( normalize( in.t.xyz ), normalize( in.b.xyz ), normalize( in.n.xyz ) );
                                   
    //matrix_float3x3 tbnFinal = localToViewRot * tbn;
    float3 norm = normalize(tbn * local.xyz);
        
    half4 texColour = material->texDiffuse.sample(textureSampler, in.texcoord );
    half4 specColour = material->texSpecular.sample( textureSampler, in.texcoord );
    
    float3 viewDir = normalize( in.positionView - sceneConst.viewPos.xyz );
    float4 colour = Simple3d_CalculateGlobalLightContrib( texColour, specColour,
                                                          norm,
                                                          sceneConst.globalLightDir.xyz, sceneConst.globalLightColour,
                                                          viewDir,
                                                          half( material->specularPower ),
                                                         half( materials->specularScale ) );
    
    
    return colour;
}

#if 0
//==========================================================================================================================================
vertex VertexInOut Draw3dTransformed_Pbr_VertexShader( TransformedVertex in [ [ stage_in ] ],
                                            constant Draw3dModelConstants & modelConst [ [ buffer( 1 ) ] ],
                                            constant Draw3dSceneConstants & sceneConst [ [ buffer( 2 ) ] ] ) {
    
    // Vertex shader just passes data through to the fragment.
    VertexInOut out;

    out.position = in.clipPosition;
    out.positionWorld = in.worldPosTexU.xyz;
    out.normalWorld = in.worldNormTexV.xyz;
    out.texcoord = float2( in.worldPosTexU.w, in.worldNormTexV.w );
    out.textureIds = in.textureIds;
    out.tintColour = in.tintColour;
    
    return out;
}
#endif
