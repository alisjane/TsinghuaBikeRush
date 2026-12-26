#import <Foundation/Foundation.h>
#import <AVFoundation/AVFoundation.h>
#import <ImageIO/ImageIO.h>

int main(int argc, char **argv) {
    @autoreleasepool {
        if (argc != 3) return 2;
        AVURLAsset *asset = [AVURLAsset URLAssetWithURL:[NSURL fileURLWithPath:@(argv[1])] options:nil];
        AVAssetTrack *video = [asset tracksWithMediaType:AVMediaTypeVideo].firstObject;
        if (!video) return 3;
        printf("Decoded track %.2f seconds, %.0f x %.0f, %.2f FPS, %lu audio tracks\n",
               CMTimeGetSeconds(asset.duration), video.naturalSize.width, video.naturalSize.height,
               video.nominalFrameRate, (unsigned long)[asset tracksWithMediaType:AVMediaTypeAudio].count);
        AVAssetImageGenerator *generator = [AVAssetImageGenerator assetImageGeneratorWithAsset:asset];
        generator.requestedTimeToleranceBefore = CMTimeMake(1, 12);
        generator.requestedTimeToleranceAfter = CMTimeMake(1, 12);
        double duration = CMTimeGetSeconds(asset.duration);
        double times[] = {.05 * duration, .18 * duration, .32 * duration, .5 * duration,
                          .66 * duration, .84 * duration, .96 * duration};
        for (int i = 0; i < sizeof(times)/sizeof(times[0]); ++i) {
            CMTime actual;
            NSError *error;
            CGImageRef image = [generator copyCGImageAtTime:CMTimeMakeWithSeconds(times[i],600) actualTime:&actual error:&error];
            if (!image) { NSLog(@"%@", error); return 4; }
            NSURL *url = [NSURL fileURLWithPath:[NSString stringWithFormat:@"%@/frame-%02d.jpg",@(argv[2]),i]];
            CGImageDestinationRef dest = CGImageDestinationCreateWithURL((__bridge CFURLRef)url, CFSTR("public.jpeg"),1,NULL);
            if (!dest) return 5;
            CGImageDestinationAddImage(dest,image,NULL);
            if (!CGImageDestinationFinalize(dest)) return 6;
            CFRelease(dest);
            CGImageRelease(image);
            printf("Frame %d at %.3f seconds\n", i,CMTimeGetSeconds(actual));
        }
    }
}
