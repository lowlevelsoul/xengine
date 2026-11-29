//==========================================================================================================================================
//  Fragment Engine
//  Copyright (C) 2018-2026 James Steele
//  All rights reserved.
//==========================================================================================================================================

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;
#include "SharedTypes.h"

kernel void TransformSkin(  device StaticVertex *                   vertsOut        [[ buffer( 0 ) ]],
                            const device SSkinVertex *              vertsIn         [[ buffer( 1 ) ]],
                            const device SSkinWeight *              weightsIn       [[ buffer( 2 ) ]],
                            const device matrix_float4x4 *          jointMats       [[ buffer( 3 ) ]],
                            uint                                    index           [[ thread_position_in_grid ]] ) {
    
    // Get pointers to inputs
    device StaticVertex * thisVertexOut = &vertsOut[ index ];
    const device SSkinVertex * thisVertexIn = &vertsIn[ index ];
    const device SSkinWeight * thisWeight = &weightsIn[ thisVertexIn->weightStart ];
    
    // Calculate the accumulated position, normal and tangent from the skin weights
    float3 posAccum = float3( 0 );
    float3 normAccum = float3( 0 );
    float3 tangentAccum = float3( 0 );
    
    for ( uint influenceIndex = 0; influenceIndex != thisVertexIn->weightCount; ++influenceIndex ) {
        float4 jointPos = jointMats[ thisWeight->joint ] * float4( thisWeight->pos.xyz, 1 );
        float4 jointNorm = jointMats[ thisWeight->joint ] * float4( thisWeight->normal.xyz, 0 );
        float4 jointTangent = jointMats[ thisWeight->joint ] * float4( thisWeight->tangent, 0 );
        
        posAccum += ( jointPos.xyz * thisWeight->influence );
        normAccum += ( jointNorm.xyz * thisWeight->influence );
        tangentAccum += ( jointTangent.xyz * thisWeight->influence );
    }
    
    // Average the accumulated values
    float fWeightCount = (float) thisVertexIn->weightCount;
    posAccum /= fWeightCount;
    normAccum = normalize( normAccum );
    tangentAccum = normalize( tangentAccum );
    
    // Store in the vertex
    thisVertexOut->posTexU = float4( posAccum, thisVertexIn->texU );
    thisVertexOut->normTexV = float4( normAccum, thisVertexIn->texV );
    thisVertexOut->tangent = float4( tangentAccum, 0 );
}
