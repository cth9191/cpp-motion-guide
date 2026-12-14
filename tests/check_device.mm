#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <CoreGraphics/CoreGraphics.h>
#include <cstdio>
int main() {
    @autoreleasepool {
        auto devices=MTLCopyAllDevices();
        id<MTLDevice> device=MTLCreateSystemDefaultDevice() ?: devices.firstObject;
        printf("Metal device count: %lu\n",(unsigned long)devices.count);
        if (!device) {
            puts("Metal hardware unavailable. CPU fallback required here.");
            return 0;
        }
        printf("Metal GPU: %s\n",device.name.UTF8String);
        id<MTLCommandQueue> queue=[device newCommandQueue];
        id<MTLBuffer> buffer=[device newBufferWithLength:256 options:MTLResourceStorageModeShared];
        if(!queue || !buffer) return 1;
        id<MTLCommandBuffer> cmd=[queue commandBuffer];
        id<MTLBlitCommandEncoder> blit=[cmd blitCommandEncoder];
        [blit fillBuffer:buffer range:NSMakeRange(0,256) value:57];
        [blit endEncoding];
        [cmd commit];
        [cmd waitUntilCompleted];
        if(cmd.status!=MTLCommandBufferStatusCompleted) return 2;
        for(int i=0;i<256;i++) if(static_cast<unsigned char *>(buffer.contents)[i]!=57) return 3;
        puts("PASS: real Metal command buffer and readback.");
    }
    return 0;
}
