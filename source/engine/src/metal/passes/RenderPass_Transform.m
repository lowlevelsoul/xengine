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

static const char* VERTEX_SHADER_NAME = "Transform_Vertex";
static const char* INDEX_SHADER_NAME = "Transform_Index";

static bool Transform_SourceRangeValid( const render_gpu_buffer_t* buffer, uint32_t offset, uint32_t count,
                                        size_t stride ) {
    if ( count == 0 ) {
        return true;
    }

    if ( buffer == NULL || buffer->buffer == nil ) {
        return false;
    }

    size_t capacity = buffer->size / stride;
    return offset <= capacity && count <= capacity - offset;
}

/*==========================================================================================================*/
void Transform_Initialise( struct render_pass_s* self_ ) {
    render_pass_transform_t* pass = RenderPass_Get( render_pass_transform_t, self_ );
    pass->fence = Render_GpuFenceCreate();

    @autoreleasepool {
        id<MTLLibrary> library = [renderLocal.device newDefaultLibrary];
        NSError* error = nil;

        /* Create the compute pipeline for the vertex transform */
        id<MTLFunction> functionVertex = [library newFunctionWithName:@( VERTEX_SHADER_NAME )];
        Sys_FatalErrorOn( functionVertex == nil, "Failed to create vertex function" );

        pass->pipelineStateVertex = [renderLocal.device newComputePipelineStateWithFunction:functionVertex
                                                                                      error:&error];
        Sys_FatalErrorOn( error != nil, "Failed to create vertex pipeline state:\n Reason %s",
                          [[error localizedDescription] UTF8String] );

        /* Create the compute pipeline for the index transform */
        id<MTLFunction> functionIndex = [library newFunctionWithName:@( INDEX_SHADER_NAME )];
        Sys_FatalErrorOn( functionIndex == nil, "Failed to create index function" );

        pass->pipelineStateIndex = [renderLocal.device newComputePipelineStateWithFunction:functionIndex error:&error];
        Sys_FatalErrorOn( error != nil, "Failed to create index pipeline state:\n Reason %s",
                          [[error localizedDescription] UTF8String] );
    }
}

/*==========================================================================================================*/
void Transform_Finalise( struct render_pass_s* self_ ) {
    render_pass_transform_t* pass = RenderPass_Get( render_pass_transform_t, self_ );
    Render_GpuFenceDestroy( pass->fence );

    pass->pipelineStateVertex = nil;
    pass->pipelineStateIndex = nil;
}

/*==========================================================================================================*/
void Transform_Render( struct render_pass_s* self_, struct render_pass_s* prevPass, batch_cmd_scene3d_t* scene ) {
    render_pass_transform_t* pass = RenderPass_Get( render_pass_transform_t, self_ );
    uint32_t currVertexCount = 0;
    uint32_t currIndexCount = 0;
    renderLocal.vertexTransformSize = 0;
    renderLocal.indexTransformSize = 0;

    if ( scene == NULL ) {
        return;
    }

    @autoreleasepool {
        id<MTLComputeCommandEncoder> encoder = [renderLocal.commandBuffer computeCommandEncoder];
        TransformSceneConstants sceneConst;
        Mem_Copy( &sceneConst.matProj, &scene->projectionMatrix, sizeof( sceneConst.matProj ) );
        Mem_Copy( &sceneConst.matView, &scene->viewMatrixInv, sizeof( sceneConst.matView ) );

        for ( batch_cmd_static_transform_t* cmd = scene->transformListHead; cmd != NULL; cmd = cmd->next ) {
            ModelConstants modelConst;
            Mem_Copy( &modelConst.modelViewMatrix, &cmd->modelViewTransform, sizeof( modelConst.modelViewMatrix ) );

            for ( uint32_t surfaceIndex = 0; surfaceIndex < cmd->surfaceCount; ++surfaceIndex ) {
                const render_draw_surface_t* surf = &cmd->surfaces[ surfaceIndex ];
                if ( surf->vertexCount > renderLocal.vertexTransformCapacity - currVertexCount ||
                     surf->indexCount > renderLocal.indexTransformCapacity - currIndexCount ) {
                    Sys_PrintCat( "Render", "Transform buffer capacity exceeded; remaining surfaces omitted" );
                    goto finished;
                }

                if ( surf->indexCount > 0 && surf->vertexCount == 0 ) {
                    Sys_PrintCat( "Render",
                                  "Transform surface has indices but no vertices; remaining surfaces omitted" );
                    goto finished;
                }

                if ( !Transform_SourceRangeValid( cmd->vertex_buffer, surf->vertexOffset, surf->vertexCount,
                                                  sizeof( StaticVertex ) ) ||
                     !Transform_SourceRangeValid( cmd->index_buffer, surf->indexOffset, surf->indexCount,
                                                  sizeof( uint32_t ) ) ) {
                    Sys_PrintCat( "Render",
                                  "Transform surface exceeds its source buffers; remaining surfaces omitted" );
                    goto finished;
                }

                if ( surf->vertexCount > 0 ) {
                    ModelSurfaceConstants surfaceConst = { .material = surf->materialIndex };
                    [encoder setComputePipelineState:pass->pipelineStateVertex];
                    [encoder setBuffer:renderLocal.vertexTransformBuffer->buffer
                                offset:( size_t )currVertexCount * sizeof( TransformVertex )
                               atIndex:BITransformVertex_VertexOut];
                    [encoder setBuffer:cmd->vertex_buffer->buffer
                                offset:( size_t )surf->vertexOffset * sizeof( StaticVertex )
                               atIndex:BITransformVertex_VertexSrc];
                    [encoder setBytes:&sceneConst length:sizeof( sceneConst ) atIndex:BITransformVertex_SceneConst];
                    [encoder setBytes:&modelConst length:sizeof( modelConst ) atIndex:BITransformVertex_ModelConst];
                    [encoder setBytes:&surfaceConst length:sizeof( surfaceConst ) atIndex:BITransformVertex_SurfConst];
                    NSUInteger groupSize =
                        MIN( ( NSUInteger )64, pass->pipelineStateVertex.maxTotalThreadsPerThreadgroup );
                    [encoder dispatchThreads:MTLSizeMake( surf->vertexCount, 1, 1 )
                        threadsPerThreadgroup:MTLSizeMake( groupSize, 1, 1 )];
                }

                if ( surf->indexCount > 0 ) {
                    [encoder setComputePipelineState:pass->pipelineStateIndex];
                    [encoder setBuffer:renderLocal.indexTransformBuffer->buffer
                                offset:( size_t )currIndexCount * sizeof( uint32_t )
                               atIndex:BITransformIndex_IndexOut];
                    [encoder setBuffer:cmd->index_buffer->buffer
                                offset:( size_t )surf->indexOffset * sizeof( uint32_t )
                               atIndex:BITransformIndex_IndexSrc];
                    [encoder setBytes:&currVertexCount
                               length:sizeof( currVertexCount )
                              atIndex:BITransformIndex_VertexOffset];
                    NSUInteger groupSize =
                        MIN( ( NSUInteger )64, pass->pipelineStateIndex.maxTotalThreadsPerThreadgroup );
                    [encoder dispatchThreads:MTLSizeMake( surf->indexCount, 1, 1 )
                        threadsPerThreadgroup:MTLSizeMake( groupSize, 1, 1 )];
                }

                currVertexCount += surf->vertexCount;
                currIndexCount += surf->indexCount;
            }
        }

    finished:
        [encoder endEncoding];
        renderLocal.vertexTransformSize = currVertexCount;
        renderLocal.indexTransformSize = currIndexCount;
    }
}

/*==========================================================================================================*/
void Transform_WindowResize( struct render_pass_s* self_, uint32_t width, uint32_t height ) {
    /* We only handle compute here - no need to worry about window resize */
}
