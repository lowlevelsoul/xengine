#import "../source/engine/src/metal/Render_metal.h"
#import <Foundation/Foundation.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>

render_metal_t renderLocal;
RENDER_PASS_EXTERN( Present )

@interface TestDevice : NSProxy
@property( nonatomic, strong ) id<MTLDevice> device;
@property( nonatomic, strong ) id<MTLLibrary> library;
@end

@implementation TestDevice

- ( id<MTLLibrary> )newDefaultLibrary {
    return self.library;
}

- ( id )forwardingTargetForSelector:( SEL )selector {
    return self.device;
}

@end

@interface TestDrawable : NSObject
@property( nonatomic, strong ) id<MTLTexture> texture;
@end

@implementation TestDrawable
@end

render_gpu_buffer_t* Render_GpuBufferCreate( size_t size, uint64_t flags ) {
    render_gpu_buffer_t* buffer = calloc( 1, sizeof( *buffer ) );
    assert( buffer );
    buffer->buffer = [renderLocal.device newBufferWithLength:size options:MTLResourceStorageModeShared];
    assert( buffer->buffer );
    return buffer;
}

void Render_GpuBufferDestroy( render_gpu_buffer_t* buffer ) {
    buffer->buffer = nil;
    free( buffer );
}

void* Render_GpuBuffer_Map( render_gpu_buffer_t* buffer ) {
    return buffer->buffer.contents;
}

void Render_GpuBuffer_Unmap( render_gpu_buffer_t* buffer ) { }

int main( void ) {
    @autoreleasepool {
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        assert( device );
        NSError* error = nil;
        NSString* source = [NSString stringWithContentsOfFile:@"source/engine/src/metal/shaders/Present.metal"
                                                     encoding:NSUTF8StringEncoding
                                                        error:&error];
        assert( source && !error );
        id<MTLLibrary> library = [device newLibraryWithSource:source options:nil error:&error];
        if ( !library ) {
            NSLog( @"Failed to compile present shader: %@", error );
            return 1;
        }

        TestDevice* testDevice = [TestDevice alloc];
        testDevice.device = device;
        testDevice.library = library;
        renderLocal.device = ( id<MTLDevice> )testDevice;
        renderLocal.metalLayer = [CAMetalLayer layer];
        renderLocal.metalLayer.pixelFormat = MTLPixelFormatRGBA8Unorm;

        MTLTextureDescriptor* textureDescriptor =
            [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                               width:2
                                                              height:2
                                                           mipmapped:NO];
        textureDescriptor.storageMode = MTLStorageModeShared;
        textureDescriptor.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
        id<MTLTexture> input = [device newTextureWithDescriptor:textureDescriptor];
        id<MTLTexture> output = [device newTextureWithDescriptor:textureDescriptor];
        assert( input && output );
        const uint8_t expected[] = { 255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 255, 255, 255, 255 };
        [input replaceRegion:MTLRegionMake2D( 0, 0, 2, 2 ) mipmapLevel:0 withBytes:expected bytesPerRow:8];
        renderLocal.gbuffer.targets[ GBUFFER_TARGET_COLOUR ] = input;

        TestDrawable* drawable = [TestDrawable new];
        drawable.texture = output;
        renderLocal.presentSurface = ( id<CAMetalDrawable> )drawable;
        id<MTLCommandQueue> queue = [device newCommandQueue];
        renderLocal.commandBuffer = [queue commandBuffer];
        assert( renderLocal.commandBuffer );

        PresentPass->Initialise( PresentPass );
        PresentPass->Render( PresentPass, NULL, NULL );
        [renderLocal.commandBuffer commit];
        [renderLocal.commandBuffer waitUntilCompleted];
        if ( renderLocal.commandBuffer.status != MTLCommandBufferStatusCompleted ) {
            NSLog( @"Present command failed: %@", renderLocal.commandBuffer.error );
            return 1;
        }

        uint8_t actual[ sizeof( expected ) ];
        [output getBytes:actual bytesPerRow:8 fromRegion:MTLRegionMake2D( 0, 0, 2, 2 ) mipmapLevel:0];
        assert( memcmp( actual, expected, sizeof( expected ) ) == 0 );
        PresentPass->Finalise( PresentPass );
    }

    return 0;
}
