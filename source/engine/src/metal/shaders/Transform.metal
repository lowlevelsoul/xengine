//==========================================================================================================================================
//  Fragment Engine
//  Copyright (C) 2018-2026 James Steele
//  All rights reserved.
//==========================================================================================================================================

#include <metal_stdlib>
#include <simd/simd.h>
#include "SharedTypes.h"
using namespace metal;

typedef struct {
    uint        offset;
} VertexOffset;


//==========================================================================================================================================
kernel void Transform_Vertex( device TransformVertex *               vertsOut        [[ buffer( BITransformVertex_VertexOut ) ]],
                             const device StaticVertex *             vertsIn         [[ buffer( BITransformVertex_VertexSrc ) ]],
                             constant TransformSceneConstants &      sceneConst      [[ buffer( BITransformVertex_SceneConst ) ]],
                             constant ModelConstants &               modelConst      [[ buffer( BITransformVertex_ModelConst ) ]],
                             constant ModelSurfaceConstants &        surfaceConst    [[ buffer( BITransformVertex_SurfConst) ]],
                             uint                                    index           [[ thread_position_in_grid ]] ) {
    
    const device StaticVertex * inputVert = &vertsIn[ index ];
    device TransformVertex * outVertex = &vertsOut[ index ];
    
    // Calculate position in view-space
    float4 posView = modelConst.modelViewMatrix * float4( inputVert->posTexU.xyz, 1 );
    
    // Calculate tangent->view space transform for this vertex    
    float3 nLocal = normalize( inputVert->normTexV.xyz );
    float3 tLocal = inputVert->tangent.xyz;
    tLocal = normalize( tLocal - nLocal * dot( nLocal, tLocal ) );
    float3 bLocal = cross( tLocal, nLocal );

    half3 t = half3( tLocal );
    half3 b = half3( bLocal );
    half3 n = half3( nLocal );
    
    matrix_half3x3 tbn(  t, b, n  );
                       
    matrix_half3x3 localToViewRot( half3( modelConst.modelViewMatrix[0].xyz ),
                                   half3( modelConst.modelViewMatrix[1].xyz ),
                                   half3( modelConst.modelViewMatrix[2].xyz ) );
    
    matrix_half3x3 tbnToView = localToViewRot * tbn;
    
    // Populate the transformed vertex
    outVertex->viewPosition     = posView;
    outVertex->tbnToView0       = half4( tbnToView[0], 0 );
    outVertex->tbnToView1       = half4( tbnToView[1], 0 );
    outVertex->tbnToView2       = half4( tbnToView[2], 0 );
    outVertex->texCoord         = half4( inputVert->posTexU.w, inputVert->normTexV.w, 0, 0 );
    outVertex->clipPosition     = sceneConst.matProj * float4( outVertex->viewPosition.xyz, 1 );
    outVertex->material         = surfaceConst.material;

}


//==========================================================================================================================================
kernel void Transform_Index( device uint *                           indicesOut        [[ buffer( BITransformIndex_IndexOut ) ]],
                             const device uint *                     indicesIn         [[ buffer( BITransformIndex_IndexSrc ) ]],
                             constant VertexOffset &                 vertexOffset      [[ buffer( BITransformIndex_VertexOffset ) ]],
                             uint                                    index             [[ thread_position_in_grid ]] ) {
    
    indicesOut[ index ] = indicesIn[ index ] + vertexOffset.offset;
}
     
