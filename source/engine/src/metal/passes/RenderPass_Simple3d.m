/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#include "Render_shared.h"
#include "metal/Render_metal.h"
#include "xe/Sys.h"

typedef struct render_pass_simple3d_s {
    render_pass_t super;
    id<MTLRenderPipelineState> pipelineState;
    MTLRenderPassDescriptor* passDescriptor;
    render_gpu_fence_t* fence;
    id<MTLDepthStencilState> depthStencilState;

} render_pass_simple3d_t;

RENDER_PASS_DEFINE( Simple3d, Simple3d, render_pass_simple3d_t )

static void Simple3d_CreateRenderPass( render_pass_t* self_ );

static const char * VERTEX_SHADER_NAME = "Simple3d_VertexTransformed";
static const char * FRAGMENT_SHADER_NAME = "Simple3d_FragmentBasic";
//static const char * FRAGMENT_SHADER_NAME = "Simple3d_Fragment";

/*==========================================================================================================*/
void Simple3d_Initialise( struct render_pass_s* self_ ) {

    @autoreleasepool {
        render_pass_simple3d_t* pass = RenderPass_Get( render_pass_simple3d_t, self_ );
        pass->fence = Render_GpuFenceCreate();

        Simple3d_CreateRenderPass( self_ );
        
        id<MTLLibrary> library = [ renderLocal.device newDefaultLibrary ];
        NSError * error = nil;
    
        id <MTLFunction> functionVertex = [ library newFunctionWithName: @(VERTEX_SHADER_NAME) ];
        Sys_FatalErrorOn( functionVertex == nil, "Failed to create vertex function" );
        
        id <MTLFunction> functionFragment = [ library newFunctionWithName: @(FRAGMENT_SHADER_NAME) ];
        Sys_FatalErrorOn( functionFragment == nil, "Failed to create fragment function" );

        /* Note: the vertex shader assumes device memory so we don;t need to worry about memory layout here. */
        MTLRenderPipelineDescriptor * pipelineDesc = [ [ MTLRenderPipelineDescriptor alloc ] init ];
        pipelineDesc.vertexFunction = functionVertex;
        pipelineDesc.fragmentFunction = functionFragment;

        pipelineDesc.colorAttachments[0].pixelFormat = pass->passDescriptor.colorAttachments[0].texture.pixelFormat;
        pipelineDesc.depthAttachmentPixelFormat = pass->passDescriptor.depthAttachment.texture.pixelFormat;

        pass->pipelineState = [ renderLocal.device newRenderPipelineStateWithDescriptor:pipelineDesc error:&error ];
        if ( error ) {
            NSLog( @"Failed to create pipeline state: %@", error );
        }

        /* Create depth stencil state for the render pass. */
        MTLDepthStencilDescriptor * depthDesc = [ [ MTLDepthStencilDescriptor alloc ] init ];
        depthDesc.depthCompareFunction = MTLCompareFunctionLess;
        depthDesc.depthWriteEnabled = YES;

        pass->depthStencilState = [ renderLocal.device newDepthStencilStateWithDescriptor: depthDesc ];
    }
}

/*==========================================================================================================*/
void Simple3d_Finalise(struct render_pass_s* self_ ) {
    render_pass_simple3d_t* pass = RenderPass_Get( render_pass_simple3d_t, self_ );
    Render_GpuFenceDestroy( pass->fence );
}

/*==========================================================================================================*/
void Simple3d_Render( struct render_pass_s* self_, struct render_pass_s* prevPass, batch_cmd_scene3d_t * scene ) {
    render_pass_simple3d_t* pass = RenderPass_Get( render_pass_simple3d_t, self_ );

    @autoreleasepool {
        id<MTLRenderCommandEncoder> encoder = [ renderLocal.commandBuffer renderCommandEncoderWithDescriptor:pass->passDescriptor ];
        [ encoder setRenderPipelineState:pass->pipelineState ];
        [ encoder setVertexBuffer:renderLocal.vertexTransformBuffer->buffer offset:0 atIndex:0 ];
        [ encoder setCullMode: MTLCullModeBack ];
        [ encoder setFrontFacingWinding: MTLWindingCounterClockwise ];
        [ encoder setDepthStencilState:pass->depthStencilState ];

        [ encoder drawIndexedPrimitives: MTLPrimitiveTypeTriangle 
                             indexCount: renderLocal.indexTransformSize 
                              indexType: MTLIndexTypeUInt32 
                            indexBuffer: renderLocal.indexTransformBuffer->buffer indexBufferOffset:0 ];

        [ encoder endEncoding ];
    }

}

/*==========================================================================================================*/
void Simple3d_WindowResize( struct render_pass_s* self_, uint32_t width, uint32_t height ) {
    Simple3d_CreateRenderPass( self_ );
}

/*==========================================================================================================*/
static void Simple3d_CreateRenderPass( render_pass_t* self_ ) {
    render_pass_simple3d_t* pass = RenderPass_Get( render_pass_simple3d_t, self_ );

    pass->passDescriptor = NULL;
    pass->passDescriptor = [ [ MTLRenderPassDescriptor alloc ] init ];

    pass->passDescriptor.colorAttachments[ 0 ].texture      = renderLocal.gbuffer.targets[ GBUFFER_TARGET_COLOUR ];
    pass->passDescriptor.colorAttachments[ 0 ].loadAction   = MTLLoadActionClear;
    pass->passDescriptor.colorAttachments[ 0 ].storeAction  = MTLStoreActionStore;
    pass->passDescriptor.colorAttachments[ 0 ].clearColor   = MTLClearColorMake( 0.0, 0.0, 0.0, 1.0 );

    pass->passDescriptor.depthAttachment.texture      = renderLocal.gbuffer.targets[ GBUFFER_TARGET_DEPTH ];
    pass->passDescriptor.depthAttachment.loadAction   = MTLLoadActionClear;
    pass->passDescriptor.depthAttachment.storeAction  = MTLStoreActionStore;
    pass->passDescriptor.depthAttachment.clearDepth   = 1.0f;
}
