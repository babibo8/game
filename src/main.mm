#import <Cocoa/Cocoa.h>
#import <MetalKit/MetalKit.h>
#import <AVFoundation/AVFoundation.h>
#include "game_ui.hpp"
#include <memory>
#include <chrono>
using std::make_unique;
using std::unique_ptr;

// Small procedural audio bank. Generate once, then let Core Audio mix it.
class Audio {
    int lastStep = 0;
    AVAudioEngine *engine;
    AVAudioPlayerNode *tone, *track, *weather, *music, *steps;
    AVAudioPCMBuffer *clips[8];

  public:
    Audio() {
        engine = [AVAudioEngine new];
        tone = [AVAudioPlayerNode new];
        track = [AVAudioPlayerNode new];
        weather = [AVAudioPlayerNode new];
        music = [AVAudioPlayerNode new];
        steps = [AVAudioPlayerNode new];
        auto format = [[AVAudioFormat alloc] initStandardFormatWithSampleRate:24000 channels:1];
        for (AVAudioPlayerNode *node in @[ tone, track, weather, music, steps ]) {
            [engine attachNode:node];
            if (@available(macOS 27.0, *)) {
                [engine connect:node to:engine.mainMixerNode format:format error:nil];
            } else
                [engine connect:node to:engine.mainMixerNode format:format];
        }
        for (int j = 0; j < 6; j++) {
            int len = j == 0 ? 2400 : j <= 2 ? 36000 : 96000;
            auto b = [[AVAudioPCMBuffer alloc] initWithPCMFormat:format frameCapacity:len];
            b.frameLength = len;
            float low = 0;
            for (int i = 0; i < len; i++) {
                float t = i / 24000.f, noise = random01(i + 172) * 2 - 1, env = fminf(t * 140, 1);
                low = .95f * low + .05f * noise;
                float a = 0;
                if (j == 0)
                    a = (sinf(3900 * t) + .52 * noise) * expf(-65 * t) * .12;
                if (j == 1 || j == 2)
                    for (int h = 0; h < 3; h++) {
                        float u = t - h * .17f;
                        if (u > 0)
                            a += sinf(6.283185f * u * (j == 1 ? 392 : 294) *
                                      (h == 0   ? 1
                                       : h == 1 ? 1.25
                                                : 1.5)) *
                                 expf(-4 * u) * .078f * fminf(1, u * 70);
                    }
                if (j == 3) {
                    float phase = wrap(t, .8f),
                          strike = expf(-28 * phase) + expf(-33 * wrap(phase - .13, .8));
                    a = .075 * sinf(2 * M_PI * 47 * t) + .03 * sinf(2 * M_PI * 72 * t) +
                        low * (.38 + 1.55 * strike) + strike * .11 * sinf(690 * t);
                }
                if (j == 4)
                    a = low * .5f + noise * .12f;
                if (j == 5) {
                    float envHorn = std::min(1.f, t * 7) * expf(-2.6f * std::max(0.f, t - .77f));
                    float w = 2 * M_PI * (t - .0018f * sinf(19 * t) * expf(-4 * t));
                    a = (sinf(w * 202) + sinf(w * 246) + .7f * sinf(w * 301) + .42f * sinf(w * 404) + low) *
                        .075f * envHorn;
                }
                b.floatChannelData[0][i] = a * env * fminf((len - i) / 200.f, 1);
            }
            clips[j] = b;
        }
        // A sparse original four-voice nocturne, synthesized into a seamless loop.
        constexpr int frames = 48 * 24000;
        auto score = [[AVAudioPCMBuffer alloc] initWithPCMFormat:format frameCapacity:frames];
        score.frameLength = frames;
        auto samples = score.floatChannelData[0];
        std::fill(samples, samples + frames, 0.f);
        auto note = [&](float start, int key, float gain, bool pad) {
            float f = 440 * exp2f((key - 69) / 12.f);
            int len = (pad ? 9 : 6) * 24000;
            for (int i = 0; i < len; i++) {
                float t = i / 24000.f, phi = 2 * M_PI * f * t;
                float env =
                    pad ? (1 - expf(-t * 1.3f)) * expf(-t * .4f) : min(1.f, t * 180) * expf(-t * 1.18f);
                float a = pad ? (sinf(phi) + .54f * sinf(phi * 1.003f))
                              : (sinf(phi) + .45f * sinf(2.003f * phi) * expf(-t * 2) +
                                 .2f * sinf(3.008f * phi) * expf(-t * 3));
                samples[(i + int(start * 24000)) % frames] += gain * a * env * min(1.f, (len - i) / 3200.f);
            }
        };
        int chords[8][5] = {{38, 45, 53, 64, 65}, {34, 41, 50, 57, 62}, {41, 48, 57, 60, 67},
                            {36, 43, 52, 55, 64}, {38, 45, 53, 57, 69}, {34, 41, 50, 65, 69},
                            {31, 38, 46, 57, 62}, {33, 40, 48, 55, 64}};
        for (int i = 0; i < 8; i++) {
            auto c = chords[i];
            float t = i * 6;
            note(t, c[0], .057, true);
            note(t, c[1], .035, true);
            note(t + .02, c[2], .089, false);
            note(t + .9, c[3], .071, false);
            note(t + 2.4, c[4], .078, false);
            if (i % 2 == 0)
                note(t + 4.2, c[3] + 7, .044, false);
        }
        clips[6] = score;
        auto boots = [[AVAudioPCMBuffer alloc] initWithPCMFormat:format frameCapacity:4800];
        boots.frameLength = 4800;
        float last = 0;
        for (int i = 0; i < 4800; i++) {
            float t = i / 24000.f;
            last = .75f * last + .25f * (random01(i + 51) * 2 - 1);
            boots.floatChannelData[0][i] = (.21f * last + .08f * sinf(540 * t)) * expf(-23 * t);
        }
        clips[7] = boots;
        NSError *err = nil;
        if (![engine startAndReturnError:&err]) {
            NSLog(@"Audio unavailable: %@", err);
            return;
        }
        track.volume = weather.volume = music.volume = 0;
        [music scheduleBuffer:clips[6]
                       atTime:nil
                      options:AVAudioPlayerNodeBufferLoops
            completionHandler:nil];
        if (@available(macOS 27.0, *))
            [music playAndReturnError:nil];
        else
            [music play];
        [track scheduleBuffer:clips[3]
                       atTime:nil
                      options:AVAudioPlayerNodeBufferLoops
            completionHandler:nil];
        [weather scheduleBuffer:clips[4]
                         atTime:nil
                        options:AVAudioPlayerNodeBufferLoops
              completionHandler:nil];
        if (@available(macOS 27.0, *)) {
            [track playAndReturnError:nil];
            [weather playAndReturnError:nil];
        } else {
            [track play];
            [weather play];
        }
    }
    void effect(int j) {
        if (!engine.running)
            return;
        [tone scheduleBuffer:clips[j == 3 ? 5 : j]
                       atTime:nil
                      options:AVAudioPlayerNodeBufferInterrupts
            completionHandler:nil];
        if (@available(macOS 27.0, *))
            [tone playAndReturnError:nil];
        else
            [tone play];
    }
    void environment(const Play &p) {
        float target = p.quiet || !NSApp.active ? 0.f : p.title ? .68f : p.g.mode == Running ? .27f : .40f;
        music.volume += (target - music.volume) * .04f;
        bool live = !p.quiet && !p.title && !p.menu && !p.help && !p.tab && NSApp.active;
        int foot = int(p.stride * .5f);
        if (foot != lastStep && live && engine.running) {
            [steps scheduleBuffer:clips[7]
                           atTime:nil
                          options:AVAudioPlayerNodeBufferInterrupts
                completionHandler:nil];
            if (@available(macOS 27.0, *))
                [steps playAndReturnError:nil];
            else
                [steps play];
        }
        lastStep = foot;
        track.volume = live && p.g.mode == Running && !p.g.paused ? .36 : 0;
        weather.volume = live && p.g.km > 46 && p.g.km < 119 ? .19 : 0;
    }
};
static string resources() {
    NSString *dir = NSBundle.mainBundle.resourcePath;
    if (![NSFileManager.defaultManager fileExistsAtPath:[dir stringByAppendingPathComponent:@"city.png"]])
        return "assets";
    return dir.UTF8String;
}
static string savePath() {
    auto url = [NSFileManager.defaultManager URLsForDirectory:NSApplicationSupportDirectory
                                                    inDomains:NSUserDomainMask]
                   .firstObject;
    auto folder = [url URLByAppendingPathComponent:@"TheLastTrain"];
    [NSFileManager.defaultManager createDirectoryAtURL:folder
                           withIntermediateDirectories:YES
                                            attributes:nil
                                                 error:nil];
    return folder.path.UTF8String;
}
@interface RailView : MTKView <MTKViewDelegate, NSWindowDelegate>
- (void)persist;
@end
@implementation RailView {
    unique_ptr<Renderer> renderer;
    unique_ptr<Play> play;
    unique_ptr<Audio> audio;
    double then;
}
- (id)initWithFrame:(NSRect)frame device:(id<MTLDevice>)device {
    if ((self = [super initWithFrame:frame device:device])) {
        renderer = make_unique<Renderer>(device, resources());
        play = make_unique<Play>(*renderer, savePath());
        audio = make_unique<Audio>();
        auto bank = audio.get();
        play->sound = [bank](int j) { bank->effect(j); };
        self.colorPixelFormat = MTLPixelFormatBGRA8Unorm;
        self.preferredFramesPerSecond = 60;
        self.delegate = self;
        then = CACurrentMediaTime();
    }
    return self;
}
- (BOOL)acceptsFirstResponder {
    return YES;
}
- (void)keyDown:(NSEvent *)e {
    if (!e.isARepeat)
        play->key(e.keyCode, true);
}
- (void)keyUp:(NSEvent *)e {
    play->key(e.keyCode, false);
}
- (void)persist {
    if (play)
        play->save();
}
- (void)windowDidResignKey:(NSNotification *)n {
    play->held = 0;
    if (play->g.mode == Running)
        play->g.paused = true;
    if (play->g.mode == Walking)
        play->aim = -1;
    play->searching = -1;
    [self persist];
    audio->environment(*play);
}
- (void)mouseAt:(NSPoint)pt {
    NSPoint p = [self convertPoint:pt fromView:nil];
    NSSize s = self.bounds.size;
    double k = std::min(s.width / 1440., s.height / 900.);
    if (k > 0) {
        play->mx = (p.x - s.width / 2) / k + 720;
        play->my = (s.height / 2 - p.y) / k + 450;
    }
}
- (void)mouseDown:(NSEvent *)e {
    [self mouseAt:e.locationInWindow];
    play->click(play->mx, play->my);
}
- (void)mtkView:(MTKView *)v drawableSizeWillChange:(CGSize)s {
}
- (void)drawInMTKView:(MTKView *)v {
    @autoreleasepool {
        double t = CACurrentMediaTime(), dt = std::min(.08, t - then);
        then = t;
        auto drawable = v.currentDrawable;
        if (!drawable || !play)
            return;
        [self mouseAt:self.window.mouseLocationOutsideOfEventStream];
        play->tick(dt);
        play->paint();
        audio->environment(*play);
        renderer->submit(drawable.texture, drawable);
    }
}
@end
@interface RailApp : NSObject <NSApplicationDelegate>
@property(strong) NSWindow *window;
@property(strong) RailView *rail;
@end
@implementation RailApp
- (void)applicationDidFinishLaunching:(NSNotification *)n {
    auto device = MTLCreateSystemDefaultDevice();
    if (!device) {
        NSLog(@"Metal unavailable");
        [NSApp terminate:nil];
        return;
    }
    NSRect screen = NSScreen.mainScreen.visibleFrame;
    CGFloat w = std::min({1440., screen.size.width * .92, (screen.size.height - 65) * 1.6});
    NSRect frame = NSMakeRect(0, 0, w, w * .625);
    self.window =
        [[NSWindow alloc] initWithContentRect:frame
                                    styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                                              NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable
                                      backing:NSBackingStoreBuffered
                                        defer:NO];
    self.window.title = @"最后一班列车  ·  序章「最后的车站」";
    self.window.appearance = [NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    self.window.releasedWhenClosed = NO;
    self.window.contentMinSize = NSMakeSize(864, 540);
    self.window.contentAspectRatio = NSMakeSize(16, 10);
    self.window.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary;
    self.rail = [[RailView alloc] initWithFrame:frame device:device];
    self.window.contentView = self.rail;
    self.window.delegate = self.rail;
    [self.window makeFirstResponder:self.rail];
    NSMenu *bar = [NSMenu new];
    NSMenuItem *item = [NSMenuItem new];
    [bar addItem:item];
    NSMenu *app = [NSMenu new];
    [app addItemWithTitle:@"退出最后一班列车" action:@selector(terminate:) keyEquivalent:@"q"];
    item.submenu = app;
    NSMenuItem *display = [NSMenuItem new];
    [bar addItem:display];
    NSMenu *view = [[NSMenu alloc] initWithTitle:@"显示"];
    auto full = [view addItemWithTitle:@"切换全屏" action:@selector(toggleFullScreen:) keyEquivalent:@"f"];
    full.keyEquivalentModifierMask = NSEventModifierFlagControl | NSEventModifierFlagCommand;
    display.submenu = view;
    NSApp.mainMenu = bar;
    [self.window center];
    [self.window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender {
    return YES;
}
- (void)applicationWillTerminate:(NSNotification *)n {
    [self.rail persist];
}
@end

static int previews(const string &path) {
    Renderer r(MTLCreateSystemDefaultDevice(), resources());
    Play p(r, path);
    auto snap = [&](string f) {
        p.paint();
        r.snapshot(path + "/" + f + ".png");
    };
    p.autosave = false;
    p.manual = false;
    snap("title");
    p.beginGame();
    p.inTime = 3;
    snap("intro");
    p.story = 0;
    p.modeSwitch();
    p.doorFade = 0;
    snap("station");
    p.travel = 1.48;
    snap("bunks");
    p.travel = .21;
    p.tab = 3;
    snap("map");
    p.tab = 0;
    p.g.mode = Walking;
    p.g.walk = .38;
    snap("explore");
    p.modeSwitch();
    p.doorFade = 0;
    p.tab = 1;
    snap("build");
    p.tab = 2;
    snap("crew");
    p.tab = 0;
    p.g.start();
    p.pan = true;
    p.scene.zoom = 0;
    p.displaySpeed = 60;
    p.g.tick(11);
    snap("drive");
    p.g.tick(35);
    snap("event");
    p.g.mode = Running;
    p.g.km = 71;
    p.g.station = 2;
    p.g.dest = 3;
    p.scene.scroll = 13285;
    p.g.minutes = 1050;
    snap("rain");
    p.g.km = 135;
    p.g.minutes = 1135;
    p.g.station = 4;
    p.g.dest = 5;
    snap("night");
    p.g.km = 28;
    p.g.fog = -7;
    p.g.station = 1;
    p.g.dest = 2;
    p.g.mode = Walking;
    p.g.walk = .379;
    p.speaker = 1;
    snap("rescue");
    p.speaker = -1;
    p.g.crew = 63;
    p.g.km = 112;
    p.g.fog = 75;
    p.g.station = 4;
    p.g.dest = 5;
    p.g.mode = Stopped;
    p.pan = false;
    p.scene.zoom = 1;
    p.travel = 1.35;
    snap("aboard");
    p.pan = true;
    p.scene.zoom = 0;
    p.g.mode = Running;
    p.g.km = 145.5;
    p.g.eventsLeft = 0;
    snap("brake");
    p.g.km = 178;
    p.g.mode = End;
    p.g.ending = 3;
    p.g.note = "铁轨的另一端，灯还亮着。";
    snap("end");
    return 0;
}
int main(int argc, const char **argv) {
    @autoreleasepool {
        auto app = [NSApplication sharedApplication];
        if (argc == 3 && string(argv[1]) == "--preview")
            return previews(argv[2]);
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        RailApp *delegate = [RailApp new];
        app.delegate = delegate;
        [app run];
    }
    return 0;
}
