#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>
#import <CoreGraphics/CoreGraphics.h>

static int topOfLavenderBody(NSString *path) {
    CFURLRef url = (__bridge CFURLRef)[NSURL fileURLWithPath:path];
    CGImageSourceRef source = CGImageSourceCreateWithURL(url, NULL);
    if (!source) return -1;
    CGImageRef image = CGImageSourceCreateImageAtIndex(source, 0, NULL);
    CFRelease(source);
    if (!image) return -1;
    const size_t width = CGImageGetWidth(image);
    const size_t height = CGImageGetHeight(image);
    unsigned char *bytes = calloc(width * height, 4);
    CGColorSpaceRef color = CGColorSpaceCreateDeviceRGB();
    CGContextRef context = CGBitmapContextCreate(bytes, width, height, 8, width * 4, color,
        (CGBitmapInfo)(kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big));
    CGContextDrawImage(context, CGRectMake(0, 0, width, height), image);
    int answer = -1;
    for (size_t y = 8; y < height / 2 && answer == -1; ++y) {
        int lavender = 0;
        for (size_t x = width / 3; x < width * 3 / 4; ++x) {
            const unsigned char *pixel = bytes + 4 * (y * width + x);
            if (pixel[0] > pixel[1] + 14 && pixel[2] > pixel[1] + 29 && pixel[0] > 90)
                ++lavender;
        }
        if (lavender >= 7) answer = (int)y;
    }
    CGContextRelease(context);
    CGColorSpaceRelease(color);
    CGImageRelease(image);
    free(bytes);
    return answer;
}

int main(int argc, const char **argv) {
    @autoreleasepool {
        if (argc != 2) return 2;
        NSString *folder = @(argv[1]);
        for (int frame = 84; frame < 114; ++frame) {
            const int y = topOfLavenderBody([folder stringByAppendingPathComponent:
                                             [NSString stringWithFormat:@"Mochi-%03d.jpg", frame]]);
            if (y < 0) return 3;
            printf("%d,%d\n", frame, y);
        }
    }
}
