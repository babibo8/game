#include "journey.hpp"
#include <iostream>
#include <cassert>
using namespace train;
static void reload(Game &g) {
    assert(g.write("build/roundtrip.sav"));
    Game b;
    assert(b.read("build/roundtrip.sav"));
    assert(b.mode == g.mode && b.km == g.km && b.seed == g.seed && b.taken == g.taken && b.crew == g.crew &&
           b.incident == g.incident && b.note == g.note);
    if (b.mode == Running) {
        assert(b.paused);
        b.paused = g.paused;
    }
    g = b;
}
static int campaign(int route, unsigned seed, bool checkSave) {
    Game g;
    g.seed = seed;
    int steps = 0;
    auto search = [&](int pos) {
        g.mode = Walking;
        g.spend(11 * fabs(g.walk - (.135 + .244 * pos)));
        g.walk = .135 + .244 * pos;
        if (g.mode == End)
            return;
        assert(g.explore(pos));
        if (g.mode == End)
            return;
        if (checkSave)
            reload(g);
        g.mode = Stopped;
    };
    while (g.mode != End) {
        assert(++steps < 4000);
        if (g.mode == Stopped) {
            switch (g.station) {
            case 0:
                search(0);
                search(1);
                search(3);
                g.dest = route == 2 ? 2 : 1;
                break;
            case 1:
                if (route == 3)
                    search(1);
                search(2);
                break;
            case 2:
                search(0);
                if (route != 1)
                    search(2);
                break;
            case 3:
                search(0);
                if (route != 1)
                    search(1);
                break;
            case 4:
                search(2);
                search(3);
                break;
            case 5:
                if (!g.bridgeOpen && route == 3)
                    search(1);
                break;
            }
            if (g.mode == End)
                break;
            g.speed = g.lead() < 15 ? 2 : 1;
            if (g.required(g.dest) > g.oil)
                g.speed = 0;
            if (g.required(g.dest) > g.oil) {
                g.service(2);
                continue;
            }
            g.start();
        } else if (g.mode == Bridge) {
            assert(g.decide(g.parts >= 2));
        } else if (g.mode == Incident) {
            if (checkSave)
                reload(g);
            auto e = events[g.incident];
            int pick = e.a.minutes <= e.b.minutes ? 0 : 1;
            if (!g.decide(pick))
                assert(g.decide(!pick));
        } else if (g.mode == Running) {
            if (checkSave && steps % 30 == 0)
                reload(g);
            g.tick(.55);
        } else
            assert(false);
    }
    if (!g.ending)
        std::cerr << g.note << " at " << g.km << " lead " << g.lead() << " oil " << g.oil << " hope "
                  << g.hope << "\n";
    return g.ending;
}
int main() {
    for (int route = 1; route <= 3; route++)
        for (int i = 0; i < 100; i++)
            assert(campaign(route, i, i == 0) == route);
    std::cout << "300 trips completed with all three endings.\n";
    Game g;
    g.parts = 22;
    for (int i = 0; i < 5; i++) {
        g.build(i);
        auto before = g.parts;
        g.build(i);
        assert(g.parts == before);
    }
    assert(g.gear == 31 && g.capacity() == 11);
    g = Game{};
    g.mode = Walking;
    assert(g.explore(0) && !g.explore(0));
    assert(g.explore(1) && g.explore(3));
    assert(!g.explore(2));
    g = Game{};
    g.duty(2);
    assert(!g.active(2));
    g.duty(0);
    g.duty(2);
    assert(g.active(2));
    g = Game{};
    g.start();
    g.paused = true;
    g.tick(20);
    assert(g.km == 0);
    g.paused = false;
    g.tick(100);
    assert(g.mode == Incident);
    reload(g);
    g = Game{};
    g.fog = 0;
    g.filters = 1;
    g.spend(22);
    assert(g.filters == 0 && g.mask == 2);
    g.spend(3);
    assert(g.mode == End && g.ending == 0);
    g = Game{};
    g.oil = 0;
    g.start();
    assert(g.mode == Stopped);
    g.service(2);
    g.service(2);
    g.start();
    assert(g.mode == Running);
    g = Game{};
    g.hull = 0;
    g.check();
    assert(g.mode == End);
    g = Game{};
    g.food = 0;
    g.hope = 1;
    g.spend(100);
    assert(g.mode == End);
    for (int j = 0; j < 15; j++) {
        for (int i = 0; i < 2; i++) {
            g = Game{};
            g.mode = Incident;
            g.incident = j;
            assert(g.decide(i));
            assert(g.mode == Running);
        }
    }
    g = Game{};
    std::ofstream("build/invalid.sav") << "LT3 7 55";
    assert(!g.read("build/invalid.sav") && g.km == 0);
    std::cout << "Supplies, upgrades, duty, save/load, fog, failures and 30 event choices passed.\n";
}
