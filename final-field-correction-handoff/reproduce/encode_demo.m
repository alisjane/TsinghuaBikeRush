#import <Foundation/Foundation.h>
#import <AVFoundation/AVFoundation.h>
#import <ImageIO/ImageIO.h>

int main(int argc, const char *argv[]) {
    @autoreleasepool {
        if (argc != 3) return 2;
        NSString *folder = @(argv[1]);
        NSArray *names = [[[NSFileManager defaultManager] contentsOfDirectoryAtPath:folder error:NULL]
                            sortedArrayUsingSelector:@selector(compare:)];
        if (!names.count) return 3;
        const int width = 960, height = 540, fps = 12;
        NSURL *destination = [NSURL fileURLWithPath:@(argv[2])];
        NSError *error = nil;
        AVAssetWriter *writer = [AVAssetWriter assetWriterWithURL:destination fileType:AVFileTypeMPEG4 error:&error];
        if (!writer) { NSLog(@"%@",error); return 4; }
        NSDictionary *settings = @{AVVideoCodecKey:AVVideoCodecTypeH264, AVVideoWidthKey:@(width),
            AVVideoHeightKey:@(height),AVVideoCompressionPropertiesKey:@{AVVideoAverageBitRateKey:@800000}};
        AVAssetWriterInput *input = [AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeVideo outputSettings:settings];
        NSDictionary *attributes = @{(__bridge NSString *)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_32BGRA),
                                    (__bridge NSString *)kCVPixelBufferWidthKey:@(width),(__bridge NSString *)kCVPixelBufferHeightKey:@(height)};
        AVAssetWriterInputPixelBufferAdaptor *adaptor = [AVAssetWriterInputPixelBufferAdaptor
                                       assetWriterInputPixelBufferAdaptorWithAssetWriterInput:input sourcePixelBufferAttributes:attributes];
        [writer addInput:input];
        if (![writer startWriting]) { NSLog(@"%@",writer.error); return 5; }
        [writer startSessionAtSourceTime:kCMTimeZero];
        CGColorSpaceRef color = CGColorSpaceCreateDeviceRGB();
        int frame = 0;
        for (NSString *name in names) {
            @autoreleasepool {
                if (![name hasSuffix:@".jpg"]) continue;
                while (!input.readyForMoreMediaData && writer.status==AVAssetWriterStatusWriting)
                    [NSThread sleepForTimeInterval:.004];
                if (writer.status!=AVAssetWriterStatusWriting) { NSLog(@"%@",writer.error); return 6; }
                NSURL *path = [NSURL fileURLWithPath:[folder stringByAppendingPathComponent:name]];
                CGImageSourceRef source = CGImageSourceCreateWithURL((__bridge CFURLRef)path,NULL);
                CGImageRef image = source ? CGImageSourceCreateImageAtIndex(source,0,NULL) : NULL;
                if (!image) return 7;
                CVPixelBufferRef buffer = NULL;
                if (CVPixelBufferPoolCreatePixelBuffer(NULL,adaptor.pixelBufferPool,&buffer) != kCVReturnSuccess) return 8;
                CVPixelBufferLockBaseAddress(buffer,0);
                CGContextRef frameContext = CGBitmapContextCreate(CVPixelBufferGetBaseAddress(buffer),width,height,8,
                    CVPixelBufferGetBytesPerRow(buffer),color,kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);
                if (!frameContext) return 9;
                CGContextDrawImage(frameContext,CGRectMake(0,0,width,height),image);
                CGContextRelease(frameContext);
                CVPixelBufferUnlockBaseAddress(buffer,0);
                const BOOL appended=[adaptor appendPixelBuffer:buffer withPresentationTime:CMTimeMake(frame,fps)];
                CVPixelBufferRelease(buffer);
                CGImageRelease(image);
                CFRelease(source);
                if (!appended) return 10;
                ++frame;
            }
        }
        CGColorSpaceRelease(color);
        [input markAsFinished];
        dispatch_semaphore_t done=dispatch_semaphore_create(0);
        [writer finishWritingWithCompletionHandler:^{dispatch_semaphore_signal(done);}];
        dispatch_semaphore_wait(done,DISPATCH_TIME_FOREVER);
        if (writer.status!=AVAssetWriterStatusCompleted) { NSLog(@"%@",writer.error); return 11; }
        printf("%d native frames, %d fps, %.2f s, %d x %d\n",frame,fps,(double)frame/fps,width,height);
    }
}
