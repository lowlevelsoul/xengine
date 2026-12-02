/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#include "Render_shared.h"
#include "metal/Render_metal.h"
#include "xe/Sys.h"
#include <stdlib.h>

typedef struct ScreenVert {
    float x, y;
    float u, v;
} ScreenVert;

typedef struct render_pass_present__s {
    render_pass_t super;
    id<MTLRenderPipelineState> pipeline;
    render_gpu_buffer_t* screenVerts;
} render_pass_present_t;

RENDER_PASS_DEFINE( Present, Present, render_pass_present_t )

/*==========================================================================================================*/
void Present_Initialise( struct render_pass_s* self_ ) {
    render_pass_present_t* pass = RenderPass_Get( render_pass_present_t, self_ );

    pass->screenVerts = Render_GpuBufferCreate( sizeof( ScreenVert ) * 4, 0 );

    id<MTLLibrary> library = [renderLocal.device newDefaultLibrary];

    /* Create the render pipeline for the present pass */
    MTLRenderPipelineDescriptor* pipelineDescriptor = [[MTLRenderPipelineDescriptor alloc] init];

    pipelineDescriptor.vertexFunction = [library newFunctionWithName:@"Present_Vertex"];
    pipelineDescriptor.fragmentFunction = [library newFunctionWithName:@"Present_Fragment"];
    if ( pipelineDescriptor.vertexFunction == nil || pipelineDescriptor.fragmentFunction == nil ) {
        NSLog( @"Failed to load present shaders from the default Metal library" );
        abort();
    }

    pipelineDescriptor.colorAttachments[ 0 ].pixelFormat = renderLocal.metalLayer.pixelFormat;
    pipelineDescriptor.colorAttachments[ 0 ].blendingEnabled = NO;

    /* Setup the vertex descriptor */
    MTLVertexDescriptor* vertexDescriptor = [[MTLVertexDescriptor alloc] init];
    vertexDescriptor.attributes[ 0 ].format = MTLVertexFormatFloat2;
    vertexDescriptor.attributes[ 0 ].offset = 0;
    vertexDescriptor.attributes[ 0 ].bufferIndex = 0;
    vertexDescriptor.attributes[ 1 ].format = MTLVertexFormatFloat2;
    vertexDescriptor.attributes[ 1 ].offset = sizeof( float ) * 2;
    vertexDescriptor.attributes[ 1 ].bufferIndex = 0;
    vertexDescriptor.layouts[ 0 ].stride = sizeof( ScreenVert );
    pipelineDescriptor.vertexDescriptor = vertexDescriptor;

    NSError* error = nil;
    pass->pipeline = [renderLocal.device newRenderPipelineStateWithDescriptor:pipelineDescriptor error:&error];
    if ( pass->pipeline == nil ) {
        NSLog( @"Failed to create render pipeline state: %@", error );
        abort();
    }

    /* The quad vertices are already in clip space. */
    ScreenVert* verts = ( ScreenVert* )Render_GpuBuffer_Map( pass->screenVerts );
    verts[ 0 ] = ( ScreenVert ){ .x = -1.0f, .y = -1.0f, .u = 0.0f, .v = 1.0f };
    verts[ 1 ] = ( ScreenVert ){ .x = 1.0f, .y = -1.0f, .u = 1.0f, .v = 1.0f };
    verts[ 2 ] = ( ScreenVert ){ .x = -1.0f, .y = 1.0f, .u = 0.0f, .v = 0.0f };
    verts[ 3 ] = ( ScreenVert ){ .x = 1.0f, .y = 1.0f, .u = 1.0f, .v = 0.0f };
    Render_GpuBuffer_Unmap( pass->screenVerts );
}

/*==========================================================================================================*/
void Present_Finalise( struct render_pass_s* self_ ) {
    render_pass_present_t* pass = RenderPass_Get( render_pass_present_t, self_ );
    Render_GpuBufferDestroy( pass->screenVerts );
}

/*==========================================================================================================*/
void Present_Render( struct render_pass_s* self_, struct render_pass_s* prevPass, batch_cmd_scene3d_t* scene ) {
    render_pass_present_t* pass = RenderPass_Get( render_pass_present_t, self_ );

    @autoreleasepool {
        MTLRenderPassDescriptor* passDescriptor = [[MTLRenderPassDescriptor alloc] init];
        passDescriptor.colorAttachments[ 0 ].texture = renderLocal.presentSurface.texture;
        passDescriptor.colorAttachments[ 0 ].loadAction = MTLLoadActionClear;
        passDescriptor.colorAttachments[ 0 ].storeAction = MTLStoreActionStore;
        passDescriptor.colorAttachments[ 0 ].clearColor = MTLClearColorMake( 0.0, 0.0, 0.0, 1.0 );

        id<MTLRenderCommandEncoder> encoder =
            [renderLocal.commandBuffer renderCommandEncoderWithDescriptor:passDescriptor];

        [encoder setRenderPipelineState:pass->pipeline];
        [encoder setCullMode:MTLCullModeNone];
        [encoder setVertexBuffer:pass->screenVerts->buffer offset:0 atIndex:0];
        [encoder setFragmentTexture:renderLocal.gbuffer.targets[ GBUFFER_TARGET_COLOUR ] atIndex:0];

        [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
        [encoder endEncoding];
    }
}

/*==========================================================================================================*/
void Present_WindowResize( struct render_pass_s* self_, uint32_t width, uint32_t height ) {
    /* Does nothing for now, as the present pass does not need to handle window resize explicitly */
}
