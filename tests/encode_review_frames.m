// macOS ImageIO utility for turning ordered Raylib captures into an animated GIF.
#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>

int main(int argc, const char *argv[]) {
    @autoreleasepool {
        if (argc < 5 || atof(argv[2]) <= 0) {
            fprintf(stderr, "Usage: encode_review_frames OUTPUT.gif SECONDS_PER_FRAME FRAME...\n");
            return 2;
        }
        NSURL *output = [NSURL fileURLWithPath:@(argv[1])];
        CGImageDestinationRef animation = CGImageDestinationCreateWithURL(
            (__bridge CFURLRef)output, CFSTR("com.compuserve.gif"), argc - 3, NULL);
        if (!animation) return 1;
        NSDictionary *properties = @{(__bridge NSString *)kCGImagePropertyGIFDictionary:
            @{(__bridge NSString *)kCGImagePropertyGIFLoopCount: @0}};
        CGImageDestinationSetProperties(animation, (__bridge CFDictionaryRef)properties);
        const double interval = atof(argv[2]);
        NSDictionary *timing = @{(__bridge NSString *)kCGImagePropertyGIFDictionary:
            @{(__bridge NSString *)kCGImagePropertyGIFUnclampedDelayTime: @(interval),
              (__bridge NSString *)kCGImagePropertyGIFDelayTime: @(interval)}};
        NSDictionary *thumbnail = @{(__bridge NSString *)kCGImageSourceCreateThumbnailFromImageAlways: @(YES),
            (__bridge NSString *)kCGImageSourceThumbnailMaxPixelSize: @720};
        for (int i = 3; i < argc; ++i) {
            @autoreleasepool {
                NSURL *url = [NSURL fileURLWithPath:@(argv[i])];
                CGImageSourceRef source = CGImageSourceCreateWithURL((__bridge CFURLRef)url, NULL);
                CGImageRef frame = source ? CGImageSourceCreateThumbnailAtIndex(
                    source, 0, (__bridge CFDictionaryRef)thumbnail) : NULL;
                if (source) CFRelease(source);
                if (!frame) {
                    fprintf(stderr, "Could not decode %s\n", argv[i]);
                    CFRelease(animation);
                    return 1;
                }
                CGImageDestinationAddImage(animation, frame, (__bridge CFDictionaryRef)timing);
                CGImageRelease(frame);
            }
        }
        bool saved = CGImageDestinationFinalize(animation);
        CFRelease(animation);
        if (saved) printf("%d rendered frames at %.3f s each: %s\n", argc - 3, interval, argv[1]);
        return !saved;
    }
}
