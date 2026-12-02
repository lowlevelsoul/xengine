#import "../source/engine/src/metal/Render_metal.h"
#import "../source/engine/src/metal/shaders/SharedTypes.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

render_metal_t renderLocal;
RENDER_PASS_EXTERN( Transform )

@interface TransformTestDevice : NSProxy
@property( nonatomic, strong ) id<MTLDevice> device;
@property( nonatomic, strong ) id<MTLLibrary> library;
@end

@implementation TransformTestDevice

- ( id<MTLLibrary> )newDefaultLibrary {
    return self.library;
}

- ( id )forwardingTargetForSelector:( SEL )selector {
    return self.device;
}

@end

render_gpu_fence_t* Render_GpuFenceCreate( void ) {
    return calloc( 1, sizeof( render_gpu_fence_t ) );
}

void Render_GpuFenceDestroy( render_gpu_fence_t* fence ) {
    free( fence );
}

void Mem_Copy( void* dest, const void* src, size_t size ) {
    memcpy( dest, src, size );
}

void Sys_PrintCat( const char* cat, const char* fmt, ... ) { }

static void RunTransform( id<MTLCommandQueue> queue, batch_cmd_scene3d_t* scene ) {
    renderLocal.commandBuffer = [queue commandBuffer];
    assert( renderLocal.commandBuffer );
    TransformPass->Render( TransformPass, NULL, scene );
    [renderLocal.commandBuffer commit];
    [renderLocal.commandBuffer waitUntilCompleted];
    if ( renderLocal.commandBuffer.status != MTLCommandBufferStatusCompleted ) {
        NSLog( @"Transform command failed: %@", renderLocal.commandBuffer.error );
        abort();
    }
}

int main( int argc, const char* argv[] ) {
    @autoreleasepool {
        if ( argc != 2 ) {
            fprintf( stderr, "Usage: %s <transform.metallib>\n", argv[ 0 ] );
            return 1;
        }

        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        assert( device );
        NSError* error = nil;
        NSURL* libraryURL = [NSURL fileURLWithPath:@( argv[ 1 ] )];
        id<MTLLibrary> library = [device newLibraryWithURL:libraryURL error:&error];
        if ( !library ) {
            NSLog( @"Failed to compile transform shader: %@", error );
            return 1;
        }

        TransformTestDevice* testDevice = [TransformTestDevice alloc];
        testDevice.device = device;
        testDevice.library = library;
        renderLocal.device = ( id<MTLDevice> )testDevice;
        id<MTLCommandQueue> queue = [device newCommandQueue];
        TransformPass->Initialise( TransformPass );

        enum {
            total = 193,
            guard = 64
        };

        render_gpu_buffer_t sourceVertices = { 0 }, sourceIndices = { 0 }, outputVertices = { 0 },
                            outputIndices = { 0 };
        sourceVertices.buffer = [device newBufferWithLength:sizeof( StaticVertex ) * ( total + guard )
                                                    options:MTLResourceStorageModeShared];
        sourceIndices.buffer = [device newBufferWithLength:sizeof( uint32_t ) * ( total + guard )
                                                   options:MTLResourceStorageModeShared];
        outputVertices.buffer = [device newBufferWithLength:sizeof( TransformVertex ) * ( total + guard )
                                                    options:MTLResourceStorageModeShared];
        outputIndices.buffer = [device newBufferWithLength:sizeof( uint32_t ) * ( total + guard )
                                                   options:MTLResourceStorageModeShared];
        assert( sourceVertices.buffer && sourceIndices.buffer && outputVertices.buffer && outputIndices.buffer );
        sourceVertices.size = sourceVertices.buffer.length;
        sourceIndices.size = sourceIndices.buffer.length;
        renderLocal.vertexTransformBuffer = &outputVertices;
        renderLocal.indexTransformBuffer = &outputIndices;
        renderLocal.vertexTransformCapacity = total;
        renderLocal.indexTransformCapacity = total;

        StaticVertex* vertices = sourceVertices.buffer.contents;
        uint32_t* indices = sourceIndices.buffer.contents;
        for ( uint32_t i = 0; i < total + guard; ++i ) {
            vertices[ i ].posTexU[ 0 ] = ( float )i;
            vertices[ i ].normTexV[ 2 ] = 1.0f;
            vertices[ i ].tangent[ 0 ] = 1.0f;
            indices[ i ] = i;
        }

        memset( outputVertices.buffer.contents, 0x7f, sizeof( TransformVertex ) * ( total + guard ) );
        memset( outputIndices.buffer.contents, 0x7f, sizeof( uint32_t ) * ( total + guard ) );
        render_draw_surface_t surfaces[] = {
            { .vertexCount = 0, .indexCount = 0 },
            { .vertexOffset = 0, .vertexCount = 1, .indexOffset = 0, .indexCount = 1, .materialIndex = 1 },
            { .vertexOffset = 1, .vertexCount = 63, .indexOffset = 1, .indexCount = 63, .materialIndex = 2 },
            { .vertexOffset = 64, .vertexCount = 64, .indexOffset = 64, .indexCount = 64, .materialIndex = 3 },
            { .vertexOffset = 128, .vertexCount = 65, .indexOffset = 128, .indexCount = 65, .materialIndex = 4 },
        };
        batch_cmd_static_transform_t command = { .vertex_buffer = &sourceVertices,
                                                 .index_buffer = &sourceIndices,
                                                 .surfaces = surfaces,
                                                 .surfaceCount = sizeof( surfaces ) / sizeof( surfaces[ 0 ] ) };
        Mat4_SetIdentity( &command.modelViewTransform );
        batch_cmd_scene3d_t scene = { .transformListHead = &command };
        Mat4_SetIdentity( &scene.projectionMatrix );
        Mat4_SetIdentity( &scene.viewMatrixInv );
        RunTransform( queue, &scene );
        assert( renderLocal.vertexTransformSize == total && renderLocal.indexTransformSize == total );
        TransformVertex* transformed = outputVertices.buffer.contents;
        uint32_t* transformedIndices = outputIndices.buffer.contents;
        for ( uint32_t i = 0; i < total; ++i ) {
            assert( transformed[ i ].clipPosition[ 0 ] == ( float )i );
            assert( transformed[ i ].material == ( i < 1 ? 1u : i < 64 ? 2u : i < 128 ? 3u : 4u ) );
            uint32_t base = i < 1 ? 0 : i < 64 ? 1 : i < 128 ? 64 : 128;
            assert( transformedIndices[ i ] == i + base );
        }

        const uint8_t* guardVertices = ( const uint8_t* )&transformed[ total ];
        for ( size_t i = 0; i < sizeof( TransformVertex ) * guard; ++i ) {
            assert( guardVertices[ i ] == 0x7f );
        }

        for ( uint32_t i = total; i < total + guard; ++i ) {
            assert( transformedIndices[ i ] == 0x7f7f7f7f );
        }

        renderLocal.indexTransformCapacity = 63;
        RunTransform( queue, &scene );
        assert( renderLocal.vertexTransformSize == 1 && renderLocal.indexTransformSize == 1 );
        renderLocal.indexTransformCapacity = total;
        renderLocal.vertexTransformCapacity = 63;
        RunTransform( queue, &scene );
        assert( renderLocal.vertexTransformSize == 1 && renderLocal.indexTransformSize == 1 );

        renderLocal.vertexTransformCapacity = total;
        render_draw_surface_t oversized = { .vertexCount = UINT32_MAX, .indexCount = 1 };
        batch_cmd_static_transform_t nextCommand = command;
        nextCommand.surfaces = &surfaces[ 1 ];
        nextCommand.surfaceCount = 1;
        command.surfaces = &oversized;
        command.surfaceCount = 1;
        command.next = &nextCommand;
        RunTransform( queue, &scene );
        assert( renderLocal.vertexTransformSize == 0 && renderLocal.indexTransformSize == 0 );

        oversized.vertexCount = 0;
        RunTransform( queue, &scene );
        assert( renderLocal.vertexTransformSize == 0 && renderLocal.indexTransformSize == 0 );

        oversized.vertexCount = 1;
        oversized.vertexOffset = total + guard;
        RunTransform( queue, &scene );
        assert( renderLocal.vertexTransformSize == 0 && renderLocal.indexTransformSize == 0 );

        oversized.vertexOffset = 0;
        oversized.indexOffset = total + guard;
        RunTransform( queue, &scene );
        assert( renderLocal.vertexTransformSize == 0 && renderLocal.indexTransformSize == 0 );

        oversized.indexOffset = 0;
        oversized.vertexCount = 65;
        oversized.indexCount = 0;
        command.next = NULL;
        RunTransform( queue, &scene );
        assert( renderLocal.vertexTransformSize == 65 && renderLocal.indexTransformSize == 0 );

        RunTransform( queue, NULL );
        assert( renderLocal.vertexTransformSize == 0 && renderLocal.indexTransformSize == 0 );
        TransformPass->Finalise( TransformPass );
    }

    return 0;
}
