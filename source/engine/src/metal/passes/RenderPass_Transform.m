/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#include "Render_shared.h"
#include "metal/Render_metal.h"
#include <simd/simd.h>
#include "metal/shaders/ShaderEnums.h"
#include "metal/shaders/SharedTypes.h"
#include "xe/RenderBatch.h"
#include "xe/Sys.h"
#include "xe/Mem.h"


/* This pass transform the scene models into view space ( along with the clip-space positions ) */
typedef struct render_pass_transform_s {
    render_pass_t super;
    render_gpu_fence_t* fence;
    id<MTLComputePipelineState> pipelineStateVertex;
    id<MTLComputePipelineState> pipelineStateIndex;
} render_pass_transform_t;

RENDER_PASS_DEFINE( Transform, Transform, render_pass_transform_t )

static const char * VERTEX_SHADER_NAME = "Transform_Vertex";
static const char * INDEX_SHADER_NAME = "Transform_Index";

static void Transform_Vertices( render_pass_transform_t* self_, id<MTLComputeCommandEncoder> encoder, batch_cmd_scene3d_t * scene );
static void Transform_Indices( render_pass_transform_t* self_, id<MTLComputeCommandEncoder> encoder, batch_cmd_scene3d_t * scene );

/*==========================================================================================================*/
void Transform_Initialise( struct render_pass_s* self_ ) {
    render_pass_transform_t* pass = RenderPass_Get( render_pass_transform_t, self_ );
    pass->fence = Render_GpuFenceCreate();

    @autoreleasepool {
        id<MTLLibrary> library = [ renderLocal.device newDefaultLibrary ];
        NSError * error = nil;
    
       /* Create the compute pipeline for the vertex transform */
        id <MTLFunction> functionVertex = [ library newFunctionWithName: @(VERTEX_SHADER_NAME) ];
        Sys_FatalErrorOn( functionVertex == nil, "Failed to create vertex function" );
        
        pass->pipelineStateVertex = [ renderLocal.device newComputePipelineStateWithFunction: functionVertex
                                                                                      error: &error ];
        Sys_FatalErrorOn( error != nil, "Failed to create vertex pipeline state:\n Reason %s", [[ error localizedDescription ] UTF8String] );

        /* Create the compute pipeline for the index transform */
        id <MTLFunction> functionIndex = [ library newFunctionWithName: @(INDEX_SHADER_NAME) ];
        Sys_FatalErrorOn( functionIndex == nil, "Failed to create index function" );

        pass->pipelineStateIndex = [ renderLocal.device newComputePipelineStateWithFunction: functionIndex
                                                                                      error: &error ];
        Sys_FatalErrorOn( error != nil, "Failed to create index pipeline state:\n Reason %s", [[ error localizedDescription ] UTF8String] );
    }
}

/*==========================================================================================================*/
void Transform_Finalise(struct render_pass_s* self_ ) {
    render_pass_transform_t* pass = RenderPass_Get( render_pass_transform_t, self_ );
    Render_GpuFenceDestroy( pass->fence );

    pass->pipelineStateVertex = nil;
    pass->pipelineStateIndex = nil;
}

/*==========================================================================================================*/
void Transform_Render( struct render_pass_s* self_, struct render_pass_s* prevPass, batch_cmd_scene3d_t * scene ) {
    @autoreleasepool { 
        id<MTLComputeCommandEncoder> encoder = [ renderLocal.commandBuffer computeCommandEncoder ];

        render_pass_transform_t* pass = RenderPass_Get( render_pass_transform_t, self_ );
        Transform_Vertices( pass, encoder, scene );
        Transform_Indices( pass, encoder, scene );

        [encoder endEncoding];
    }
}

/*==========================================================================================================*/
void Transform_Vertices( render_pass_transform_t* self_, id<MTLComputeCommandEncoder> encoder, batch_cmd_scene3d_t * scene ) {

    /* Set the pipeline and buffers/constants used for all of the model transforms */
    [encoder setComputePipelineState: self_->pipelineStateVertex ];

    TransformSceneConstants sceneConst;
    Mem_Copy( &sceneConst.matProj, &scene->projectionMatrix, sizeof( sceneConst.matProj ) );
    Mem_Copy( &sceneConst.matView, &scene->viewMatrixInv, sizeof( sceneConst.matView ) );

    [encoder setBuffer: renderLocal.vertexTransformBuffer->buffer offset: 0 atIndex: BITransformVertex_VertexOut];
    [encoder setBytes: &sceneConst length: sizeof(sceneConst) atIndex: BITransformVertex_SceneConst];

    uint32_t currVertexCount = 0;
    uint32_t currDestVertexOffset = 0;
    uint32_t nextVertexCount = 0;
    const uint32_t destVertexStride = sizeof( TransformVertex );
    const uint32_t srcVertexStride = sizeof( StaticVertex );

    const uint32_t threadgroupSize = 64; // Example value, adjust as needed    

    for ( batch_cmd_static_transform_t * cmd = scene->transformListHead; cmd != NULL; cmd = cmd->next ) {

        /* Model constants needed to transform the verts for the model */
        ModelConstants modelConst;
        Mem_Copy( &modelConst.modelViewMatrix, &cmd->modelViewTransform, sizeof( modelConst.modelViewMatrix ) );
        [encoder setBytes: &modelConst length: sizeof(modelConst) atIndex: BITransformVertex_ModelConst];

        /* This is our source vertex buffer */
        [encoder setBuffer: cmd->vertex_buffer->buffer  offset: 0 atIndex: BITransformVertex_VertexSrc ];

        /* We have to run seperate dispatches for each surface because we'll probably
           use different materials on each surface */
        for ( uint32_t surfaceIndex = 0; surfaceIndex < cmd->surfaceCount; ++surfaceIndex ) {

            const render_draw_surface_t * surf = &cmd->surfaces[surfaceIndex];
            nextVertexCount += surf->vertexCount;

            /* If we're transforming too many vertices, we'll break out of the loop */
            if ( nextVertexCount > renderLocal.vertexTransformCapacity ) {
                break;
            }

            ModelSurfaceConstants surfaceConst;
            surfaceConst.material  = surf->materialIndex;

             int32_t srcVertexOffset = surf->vertexOffset * srcVertexStride;
              currDestVertexOffset += ( uint32_t )( surf->vertexCount * destVertexStride );

            /* Write surface constants to shader */
            [encoder setBytes: &surfaceConst 
                       length: sizeof(surfaceConst) 
                      atIndex: BITransformVertex_SurfConst ];

            /* Set the destination offset */
            [ encoder setBufferOffset: currDestVertexOffset 
                              atIndex: BITransformVertex_VertexOut ];

            /* Set the source offset */
            [encoder setBufferOffset: srcVertexOffset 
                             atIndex: BITransformVertex_VertexSrc ];

            /* Run the compute shader for this surface */
            const uint32_t gridSize = (surf->vertexCount + threadgroupSize - 1) / threadgroupSize * threadgroupSize;
            [ encoder dispatchThreads: MTLSizeMake(gridSize, 1, 1)
                      threadsPerThreadgroup: MTLSizeMake(threadgroupSize, 1, 1) ];

            currVertexCount = nextVertexCount;
        }
    }

    /* Update the total number of transformed vertices */
    renderLocal.vertexTransformSize = currVertexCount;
}

/*==========================================================================================================*/
void Transform_Indices( render_pass_transform_t* self_, id<MTLComputeCommandEncoder> encoder, batch_cmd_scene3d_t * scene ) {
    [encoder setComputePipelineState: self_->pipelineStateIndex ];
    [encoder setBuffer: renderLocal.indexTransformBuffer->buffer offset: 0 atIndex: BITransformIndex_IndexOut  ];

    uint32_t currVertexCount = 0;
    uint32_t currIndexCount = 0;
    const uint32_t threadgroupSize = 64;        /* May need to tune this value */

    for ( batch_cmd_static_transform_t * cmd = scene->transformListHead; cmd != NULL; cmd = cmd->next ) {
        
        /* Set the source index buffer */
        [encoder setBuffer: cmd->index_buffer->buffer
                    offset: 0
                   atIndex: BITransformIndex_IndexSrc ];

        /* We have to run seperate dispatches for each surface because we'll probably
           use different materials on each surface */
        for ( uint32_t surfaceIndex = 0; surfaceIndex < cmd->surfaceCount; ++surfaceIndex ) {

            const render_draw_surface_t * surf = &cmd->surfaces[surfaceIndex];
            uint32_t nextVertexCount = currVertexCount + surf->vertexCount;
            uint32_t nextIndexCount = currIndexCount + surf->indexCount;

            /* If we're transforming too many vertices, we need to bail */
            if ( nextVertexCount > renderLocal.vertexTransformCapacity ) {
                break;
            }

            /* If we're transforming too many indices, we need to bail */
            if ( nextIndexCount > renderLocal.indexTransformCapacity ) {
                break;
            }

            uint32_t srcIndexOffset = surf->indexOffset * sizeof(uint32_t);

            [encoder setBufferOffset: srcIndexOffset
                             atIndex: BITransformIndex_IndexSrc ];

            [encoder setBytes: &currVertexCount 
                       length: sizeof(uint32_t) 
                       atIndex: BITransformIndex_VertexOffset ];

            [encoder setBufferOffset: currIndexCount * sizeof(uint32_t) 
                             atIndex: BITransformIndex_IndexOut ];

            /* Dispatch the compute shader for this surface */
            [encoder dispatchThreadgroups: MTLSizeMake((surf->indexCount + threadgroupSize - 1) / threadgroupSize, 1, 1)
                        threadsPerThreadgroup: MTLSizeMake(threadgroupSize, 1, 1)];

            currVertexCount = nextVertexCount;
            currIndexCount = nextIndexCount;
        }
    }

    renderLocal.indexTransformSize = currIndexCount;
}

/*==========================================================================================================*/
void Transform_WindowResize( struct render_pass_s* self_, uint32_t width, uint32_t height ) {
    /* We only handle compute here - no need to worry about window resize */

}
