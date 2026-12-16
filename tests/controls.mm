#import <Cocoa/Cocoa.h>
#include "game_ui.hpp"
#include <cassert>
#include <iostream>
int main() {
    @autoreleasepool {
        [NSApplication sharedApplication];
        Renderer r(MTLCreateSystemDefaultDevice(), "assets");
        Play p(r, "build/smoke");
        p.manual = p.autosave = false;
        auto press = [&](int k) {
            p.paint();
            p.key(k, true);
            p.key(k, false);
        };
        auto run = [&](int count) {
            for (int j = 0; j < count; j++)
                p.tick(.05);
        };
        press(36);
        assert(!p.title && p.story == 1);
        press(14);
        press(14);
        press(14);
        assert(!p.story && p.g.mode == Walking);
        p.g.seed = 32;
        press(14);
        run(20);
        assert(p.g.got(0));
        p.paint();
        p.click(818, 468);
        run(100);
        assert(p.g.got(1));
        press(34);
        assert(p.tab == 4);
        press(53);
        press(15);
        assert(p.g.mode == Stopped);
        press(11);
        press(125);
        press(36);
        assert(p.g.gear > 0);
        press(53);
        press(8);
        press(14);
        assert(!p.g.active(0));
        press(14);
        press(53);
        press(46);
        press(125);
        press(36);
        assert(p.g.dest == 2);
        press(126);
        press(36);
        assert(p.g.dest == 1);
        press(53);
        press(53);
        press(125);
        press(36);
        assert(p.manual);
        press(49);
        assert(p.g.mode == Running);
        press(49);
        assert(p.g.paused);
        press(49);
        press(9);
        assert(!p.pan);
        press(9);
        int steps = 0, brakes = 0, events = 0;
        while (p.g.mode != End) {
            assert(++steps < 13000);
            if (p.g.mode == Running) {
                if (p.g.approaching() && !p.g.brake && p.g.distanceLeft() <= p.g.brakePoint() + .1) {
                    press(6);
                    assert(p.g.brake == 1);
                    ++brakes;
                }
                run(1);
            } else if (p.g.mode == Incident) {
                ++events;
                auto &ev = train::events[p.g.incident];
                if (ev.b.minutes < ev.a.minutes)
                    press(125);
                press(36);
                assert(p.g.mode == Running || p.g.mode == End);
            } else if (p.g.mode == Stopped) {
                int st = p.g.station;
                if (st == 5 && p.g.bridgeOpen) {
                    press(49);
                    continue;
                }
                press(15);
                assert(p.g.mode == Walking);
                for (int j = 0; j < 4; j++) {
                    if (!((st == 1 && j == 1) || (st == 2 && (j == 0 || j == 2 || j == 3)) ||
                          (st == 3 && (j == 0 || j == 1)) || (st == 4 && (j == 2 || j == 3)) ||
                          (st == 5 && j == 1)))
                        continue;
                    // Start through the same marker hit region as a mouse click.
                    p.paint();
                    float x = p.sitePos(j) * 2160 - clamp(float(p.g.walk * 2160 - 720), 0.f, 720.f);
                    if (x > 1426 || x < 14)
                        p.walkTo(j);
                    else
                        p.click(x, 442 + 27 * (j % 2));
                    run(200);
                    if (p.speaker >= 0)
                        press(36);
                    assert(p.g.got(j));
                }
                press(15);
                press(49);
                assert(p.g.mode != Stopped);
            } else if (p.g.mode == Bridge) {
                press(36);
                assert(p.g.bridgeOpen);
            } else
                assert(false);
        }
        assert(p.g.ending == 3 && brakes == 6 && events >= 8);
        p.paint();
        r.snapshot("build/smoke/ending.png");
        std::cout << "Passed controls from title to ending " << p.g.ending << " with " << events
                  << " events, " << brakes << " manual stops and " << p.g.count() << " aboard.\n";
        p.load(true);
        assert(p.g.station == 0 && p.g.km == 0 && p.g.gear > 0);
    }
}
