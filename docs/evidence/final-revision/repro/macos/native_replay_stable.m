// Verification only. The app uses its regular main, simulation, and renderer.
// At the end of native input polling, feed scripted Raylib keyboard/mouse states.
#import <Cocoa/Cocoa.h>
#import <OpenGL/gl3.h>
#import <ImageIO/ImageIO.h>
#import <objc/runtime.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "raylib_core_55.h"

static CoreData *core;
static FILE *script;
static char action[20], name[90];
static int frame, inputFrame, captureFrame, nextFrame, a, b;
static int recording;

static void readAction(void) {
    if (fscanf(script,"%d %19s %d %d %89s",&nextFrame,action,&a,&b,name)!=5) nextFrame=INT_MAX;
}

static void applyInput(void) {
    if (!core || frame==inputFrame || frame<1) return;
    inputFrame=frame;
    if (getenv("TBR_REPLAY_PRESERVE_FOCUS")) core->Window.flags &= ~0x00000800;
    if (!getenv("TBR_REPLAY_REAL_CLOCK")) {
        core->Time.frame=1.0/60.0;
        core->Time.target=0;
    }
    while (nextFrame==frame) {
        if (strcmp(action,"key")==0) core->Input.Keyboard.currentKeyState[a]=(char)b;
        if (strcmp(action,"pointer")==0) core->Input.Mouse.currentPosition=(Vector2){a,b};
        if (strcmp(action,"mouse")==0) core->Input.Mouse.currentButtonState[a]=(char)b;
        if (strcmp(action,"repeat")==0) core->Input.Keyboard.keyRepeatInFrame[a]=1;
        if (strcmp(action,"dpi")==0) {
            NSWindow *window=NSApp.keyWindow ?: NSApp.windows.firstObject;
            [window.contentView setWantsBestResolutionOpenGLSurface:(a != 1)];
            [NSOpenGLContext.currentContext update];
        }
        if (strcmp(action,"window")==0) {
            NSWindow *window=NSApp.keyWindow ?: NSApp.windows.firstObject;
            [window setContentSize:NSMakeSize(a,b)];
        }
        if (strcmp(action,"shot")==0) captureFrame=frame;
        if (strcmp(action,"movie")==0) recording=a;
        if (strcmp(action,"close")==0) [((NSWindow *) (NSApp.keyWindow ?: NSApp.windows.firstObject)) performClose:nil];
        if (a<0) abort();
        if (captureFrame==frame || nextFrame!=frame) return;
        readAction();
    }
}

static void shot(const char *file,int maxWidth) {
    GLint dims[4];
    glGetIntegerv(GL_VIEWPORT,dims);
    const int width=dims[2], height=dims[3];
    const int stride=(width>maxWidth && maxWidth>0) ? 2 : 1;
    if (width<=0 || height<=0 || width>4096 || height>4096) return;
    unsigned char *pixels=malloc(4ul*width*height);
    const int outWidth=width/stride, outHeight=height/stride;
    unsigned char *rgb=malloc(3ul*outWidth*outHeight);
    glReadBuffer(GL_BACK);
    glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    for (int y=0;y<outHeight;y++) for (int x=0;x<outWidth;x++)
        memcpy(rgb+3ul*(y*outWidth+x),pixels+4ul*((height-1-y*stride)*width+x*stride),3);
    CGColorSpaceRef color=CGColorSpaceCreateDeviceRGB();
    CGDataProviderRef provider=CGDataProviderCreateWithData(NULL,rgb,3ul*outWidth*outHeight,NULL);
    CGImageRef image=CGImageCreate(outWidth,outHeight,8,24,outWidth*3,color,(CGBitmapInfo)kCGImageAlphaNone,provider,NULL,false,kCGRenderingIntentDefault);
    if (image) {
        NSURL *url=[NSURL fileURLWithPath:@(file)];
        CGImageDestinationRef target=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.jpeg"),1,NULL);
        if (target) {
            NSDictionary *quality=@{(__bridge NSString*)kCGImageDestinationLossyCompressionQuality: maxWidth ? @0.70 : @0.92};
            CGImageDestinationAddImage(target,image,(__bridge CFDictionaryRef)quality);
            CGImageDestinationFinalize(target);
            CFRelease(target);
        }
    }
    if (image) CGImageRelease(image);
    CGDataProviderRelease(provider);
    CGColorSpaceRelease(color);
    free(rgb);
    free(pixels);
}

@interface NSOpenGLContext (TBRNativeReview)
- (void)tbr_flush;
@end
@implementation NSOpenGLContext (TBRNativeReview)
- (void)tbr_flush {
    @autoreleasepool {
        if (captureFrame==frame && frame>0) {
            char file[128]; snprintf(file,sizeof file,"%s.jpg",name);
            shot(file,0);
            fprintf(stderr,"NATIVE SHOT %d %s %ux%u\n",frame,file,core->Window.screen.width,core->Window.screen.height);
            readAction();
            captureFrame=0;
        }
        if (recording>0 && frame%recording==0) {
            char file[120]; snprintf(file,sizeof file,"video/f%06d.jpg",frame);
            shot(file,720);
        }
    }
    frame++;
    [self tbr_flush];
}
@end

@interface NSApplication (TBRNativeReview)
- (NSEvent *)tbr_next:(NSEventMask)mask until:(NSDate *)date mode:(NSRunLoopMode)mode dequeue:(BOOL)dequeue;
@end
@implementation NSApplication (TBRNativeReview)
- (NSEvent *)tbr_next:(NSEventMask)mask until:(NSDate *)date mode:(NSRunLoopMode)mode dequeue:(BOOL)dequeue {
    NSEvent *event=[self tbr_next:mask until:date mode:mode dequeue:dequeue];
    if (!event) applyInput();
    return event;
}
@end

__attribute__((constructor)) static void configure(void) {
    const char *path=getenv("TBR_REPLAY_SCRIPT");
    if (!path) return;
    script=fopen(path,"r");
    core=dlsym(RTLD_MAIN_ONLY,"CORE");
    if (!script || !core) { fprintf(stderr,"Native replay unavailable (script or CORE symbol)\n"); return; }
    readAction();
    fprintf(stderr,"Native replay input and capture initialized (%s clock)\n",getenv("TBR_REPLAY_REAL_CLOCK") ? "real" : "fixed");
    method_exchangeImplementations(class_getInstanceMethod([NSOpenGLContext class],@selector(flushBuffer)),
                                   class_getInstanceMethod([NSOpenGLContext class],@selector(tbr_flush)));
    method_exchangeImplementations(class_getInstanceMethod([NSApplication class],@selector(nextEventMatchingMask:untilDate:inMode:dequeue:)),
                                   class_getInstanceMethod([NSApplication class],@selector(tbr_next:until:mode:dequeue:)));
}
