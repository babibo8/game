#pragma once
#include "scene.hpp"
#include <functional>

struct Action {
    Area bounds;
    std::function<void()> run;
};
struct Play {
    Renderer &r;
    Scene scene;
    Game g;
    string saveDir;
    bool title = true, help = false, menu = false, confirm = false, manual = false, autosave = false,
         quiet = false;
    int tab = 0, fast = 1, dir = 1, held = 0, aim = -1, focus = 0;
    float mx = -10, my = -10, stride = 0, notifyTime = 0, saveTimer = 0;
    string notify;
    vector<Action> actions;
    std::function<void(int)> sound = [](int) {};
    Play(Renderer &renderer, string path) : r(renderer), scene{r}, saveDir(path) {
        Game saved;
        manual = saved.read(path + "/manual.sav");
        autosave = saved.read(path + "/auto.sav");
    }
    void toast(string s) {
        notify = s;
        notifyTime = 3;
    }
    void save(bool slot = false) {
        if (g.mode == End || title)
            return;
        if (!g.write(saveDir + (slot ? "/manual.sav" : "/auto.sav"))) {
            toast("存档失败，请检查磁盘空间");
            return;
        }
        if (slot) {
            manual = true;
            toast("手动存档已保存");
        } else
            autosave = true;
        saveTimer = 0;
    }
    void enter() {
        reset();
        scene.lamp = true;
        speaker = -1;
        displaySpeed = 0;
        doorFade = showNote = 0;
        menu = title = confirm = help = false;
        aim = -1;
        held = tab = 0;
        fast = 1;
        travel = .21f;
        pan = false;
        scene.zoom = 1;
        focus = 0;
        story = 0;
        inTime = 0;
        scene.scroll = g.km * 290;
        notifyTime = 0;
    }
    void start() {
        g = Game{};
        g.seed = arc4random();
        enter();
        save();
    }
    void load(bool slot) {
        if (!g.read(saveDir + (slot ? "/manual.sav" : "/auto.sav"))) {
            toast("没有可用的存档");
            return;
        }
        enter();
        toast(g.paused ? "已读档 · 按空格继续行驶" : "已恢复旅程");
    }
    void click(float x, float y) {
        for (auto it = actions.rbegin(); it != actions.rend(); ++it)
            if (it->bounds.contains(x, y)) {
                auto f = it->run;
                actions.clear();
                options.clear();
                if (!quiet)
                    sound(0);
                f();
                if (!title && !menu && !help)
                    save();
                return;
            }
    }
    void hit(Area b, std::function<void()> f) { actions.push_back({b, f}); }
    bool over(Area b) const { return b.contains(mx, my); }
    void txt(string s, float x, float y, int sz, unsigned col = ivory, int style = 0, float align = 0,
             float width = 2000) {
        r.label(s, x, y, sz, col, style, align, width);
    }
    using Fn = std::function<void()>;
    bool pan = false, hidden = false;
    float travel = .21, story = 0, inTime = 0, doorFade = 0, search = 0, showNote = 0;
    int chosen = 0, searching = -1, speaker = -1;
    vector<Fn> options;
    void shade(float x, float y, float w, float h, float a = 1) {
        r.rect(x, y, w, h, {0x030e11, a}, 5, 0, {1, 0, -1, 1});
    }
    void diamond(float x, float y, float s, unsigned c, bool solid = false) {
        if (solid) {
            r.quad({x, y - s}, {x + s, y}, {x, y + s}, {x - s, y}, c);
            return;
        }
        for (int i : {-1, 1})
            for (int j : {-1, 1})
                r.line(x + i * s, y, x, y + j * s, 1.6, c);
    }
    void label(string s, float x, float y, int size, unsigned c = ivory, int weight = 1, float align = 0,
               float maxWidth = 1800) {
        r.label(s, x + 1, y + 2, size, {0x010609, .85}, weight, align, maxWidth);
        txt(s, x, y, size, c, weight, align, maxWidth);
    }
    float hintsIdle = 0;
    void hint(float x, float y, string key, string s, Fn fn, float w = 136) {
        if (!title && !menu && !tab && !help && !story && !confirm && y >= 840 && hintsIdle > 7)
            return;
        float k = max(29.f, 12.f + key.size() * 10.f);
        Area a = {x - 5, y - 23, w, 46};
        auto c = over(a) ? amber : ivory;
        r.rect(x, y - 14, k, 28, {0x061113, .7});
        r.box({x, y - 14, k, 28}, {c, .8f}, 1.2);
        txt(key, x + k / 2, y, 16, c, 3, .5);
        label(s, x + k + 11, y, 18, c, 1, 0, w - k - 12);
        hit(a, fn);
    }
    void option(float x, float y, string s, Fn fn, bool enabled = true, float width = 402, int size = 27) {
        int idx = options.size();
        options.push_back(enabled ? fn : Fn{});
        Area a = {x - 36, y - 25, width, 50};
        bool on = enabled && chosen == idx;
        if (on) {
            diamond(x - 19, y, 8, amber);
            diamond(x - 19, y, 3, amber, true);
            r.rect(x - 103, y, 69, 1, {amber, .8f});
        }
        label(s, x + (on ? 6 : 0), y, size, !enabled ? 0x798481 : on ? amber : ivory, 2, 0, width - 43);
        if (enabled)
            hit(a, fn);
        if (enabled && over(a) && mouseMoved)
            chosen = idx;
    }
    bool mouseMoved = false;
    float oldX = 0, oldY = 0;
    void reset() {
        hintsIdle = 0;
        chosen = 0;
        held = 0;
        aim = -1;
        searching = -1;
        search = 0;
        hidden = false;
    }
    void modal(int p) {
        reset();
        tab = p;
    }
    void intro() {
        float a = .5f + .5f * sinf(scene.clock * .21), k = 1 + .026 * a;
        r.sprite(Renderer::Cover, {720 - 720 * k, 450 - 450 * k, 1440 * k, 900 * k});
        r.glow(1266 + 14 * a, 339 - 3 * a, 282, 277, {0xffb349, .37f + .11f * sinf(scene.clock * 2)});
        r.rect(-60, 426, 1600, 420, {0xabb6b6, .30f}, 3);
        scene.particles(900, false);
        r.rect(0, 0, 1440, 900, {0x030a0e, .81f}, 7);
        shade(0, 0, 967, 900, .69);
        r.rect(0, 691, 1440, 210, {0x02090d, .73}, 4);
        r.rect(0, 0, 1440, 900, {0x110607, .08f}, 6);
        label("序   章     /     最 后 的 车 站", 107, 176, 19, amber, 1);
        label("最后一班列车", 95, 263, 99, ivory, 2);
        r.rect(108, 343, 78, 1.4, amber);
        txt("T H E    L A S T    T R A I N", 207, 343, 19, 0xe4bd87, 3);
        float y = 506;
        if (autosave) {
            option(135, y, "继续旅程", [this] { load(false); });
            y += 63;
        }
        option(135, y, autosave ? "新的旅程" : "开始旅程", [this] {
            if (autosave) {
                confirm = true;
                reset();
            } else
                beginGame();
        });
        y += 63;
        if (manual) {
            option(135, y, "读取存档", [this] { load(true); });
            y += 63;
        }
        option(135, y, "乘务手册", [this] {
            help = true;
            reset();
        });
        y += 63;
        option(135, y, "离开游戏", [] { [NSApp terminate:nil]; });
        label("↑ ↓   选择        ↵   确认", 105, 844, 17, 0xd6d4c7, 0);
        label("南 陵    ·    末 班 车    0 0 1", 1350, 844, 16, 0xd6d4c7, 1, 1);
    }
    void beginGame() {
        reset();
        start();
        scene.scroll = 0;
        g.mode = Walking;
        g.walk = .088;
        story = 1;
        save();
    }
    void narrate() {
        r.rect(0, 0, 1440, 900, {0x050c10, .47});
        r.rect(0, 0, 1440, 96, 0x030709);
        r.rect(0, 569, 1440, 331, {0x02090c, .98}, 4);
        r.rect(0, 799, 1440, 101, 0x030709);
        string lines[] = {"", "南陵总站，最后一趟北行列车即将出发。",
                          "……这里是北岸。听到广播的列车，请在白雾抵达前越过北桥。",
                          "司机，咱们只有三个人了。去站里找点吃的和柴油，我在车上等你。"};
        int step = std::clamp(int(story), 1, 3);
        label(step == 1   ? "车站广播"
              : step == 2 ? "陌生的声音    /    91.7 MHz"
                          : "老周    /    铁路工程师",
              125, 667, 21, amber);
        NSString *str = ns(lines[step]);
        int count = std::min<int>(str.length, inTime * 24 + 1);
        label([[str substringToIndex:count] UTF8String], 124, 728, 29, ivory, 2);
        hint(1164, 847, "E", "继续", [this] { nextLine(); });
        hint(1310, 847, "Esc", "跳过", [this] { story = 0; }, 116);
    }
    void nextLine() {
        if (++story > 3)
            story = 0;
        inTime = 0;
    }
    void brake() {
        if (!g.applyBrake())
            return;
        if (!quiet)
            sound(0);
        toast(g.brake == 1 ? "平稳制动    ·    到站士气 +5" : "辅助制动已接管");
        save();
    }
    void changeSpeed(int i) {
        if (g.mode == Running && g.brake)
            return;
        int old = g.speed;
        g.speed = clamp(i, 0, 2);
        if (g.mode == Running && g.oil + .00001 < g.required(g.dest)) {
            g.speed = old;
            toast("余油不足以用这个档位抵达下一站");
        }
    }
    void departure() {
        if (g.mode == Running) {
            if (tab)
                modal(0);
            g.paused = !g.paused;
            return;
        }
        if (g.mode != Stopped)
            return;
        g.start();
        reset();
        tab = 0;
        if (g.mode == Running) {
            pan = true;
            fast = 1;
            if (!quiet)
                sound(3);
            showNote = 3;
        } else if (g.mode == Stopped)
            toast(g.note);
        save();
    }
    void modeSwitch() {
        if (g.mode == Stopped) {
            reset();
            g.mode = Walking;
            aim = -1;
            dir = 1;
            held = 0;
            doorFade = 1;
            showNote = 0;
        } else if (g.mode == Walking) {
            g.mode = Stopped;
            reset();
            doorFade = 1;
            tab = 0;
            pan = false;
            travel = .21;
            showNote = 0;
        }
        save();
    }
    void header() {
        string loc = stations[g.station].name;
        bool ride = g.mode == Running || g.mode == Incident;
        float x = 51;
        label("第 " + n(int(g.minutes / 1440) + 1) + " 天    /    " + timeLabel(g.minutes), x, 50, 18,
              amber, 1);
        label(ride ? "前往" + stations[g.dest].name : loc, x - 1, 97, 35, ivory, 2);
        if (ride)
            label("剩余  " + n(int(ceil(stations[g.dest].km - g.km))) + " km    ·    " +
                      (g.paused   ? "暂停"
                       : fast > 1 ? "四倍速"
                                  : "行驶中"),
                  x, 147, 18, ivory, 1);
        else
            label(g.mode == Walking ? "寻找物资，带上幸存者" : "停靠中   /   " + n(int(g.km)) + " km", x,
                  145, 18, ivory, 1);
        float end = 1385;
        label(g.lead() <= 0 ? "白雾中    滤芯 " + n(ceil(g.mask)) + " 分"
                            : "雾抵此处还需 " + n(g.fogETA()) + " 分",
              end, 51, 20, g.lead() < 16 ? red : ivory, 1, 1);
        if (g.mode == Walking)
            label("负重   " + n(g.load) + " / " + n(g.capacity()) + " kg", end, 94, 19, amber, 1, 1);
        else
            label("柴油 " + n(int(g.oil)) + " L    ·    车况 " + n(int(ceil(g.hull))) + "%", end, 94, 18,
                  g.oil < 12 ? red : ivory, 1, 1);
    }
    void marker(float x, float y, bool near, string name, Fn use, float width = 158) {
        Area area = {x - 50, y - 55, 100, 138};
        bool on = near || over(area);
        r.glow(x, y, 102, 98, {0x060908, .97});
        diamond(x, y, 14 + 2 * sinf(scene.clock * 3), on ? amber : ivory);
        diamond(x, y, 5, on ? amber : ivory, true);
        r.line(x, y + 19, x, y + 47, 1.4, {ivory, .77f});
        if (on) {
            float xx = clamp(x, 120.f, 1320.f);
            r.glow(xx, y - 48, width * 2.0, 95, {0x040b0e, .97});
            label(name, xx, y - 49, 21, ivory, 1, .5, width);
        }
        hit(area, use);
    }
    float sitePos(int i) const { return .135f + i * .244f; }
    int closeSite() const {
        for (int i = 0; i < 4; i++)
            if (!g.got(i) && fabs(g.walk - sitePos(i)) < .065)
                return i;
        return -1;
    }
    void walkTo(int i) {
        if (g.got(i) || searching >= 0)
            return;
        if (g.load + sites[g.station][i].weight > g.capacity()) {
            toast("负重不足。返车改装仓库车，或带走更轻的物资。");
            return;
        }
        if (fabs(g.walk - sitePos(i)) < .065) {
            aim = -1;
            held = 0;
            searching = i;
            search = 0;
        } else {
            aim = i;
            held = 0;
        }
    }
    void exploreKey() {
        int j = closeSite();
        if (j != -1)
            walkTo(j);
        else
            toast("靠近菱形标记再按 E，或直接点击标记");
    }
    void survivor(int id, float x, float floor, float height) {
        float w = height * .53;
        r.glow(x, floor, w, 18, {0x000000, .83});
        r.sprite(Renderer::Survivors, {x - w / 2, floor - height, w, height},
                 {(id - 3) / 3.f, 0, 1 / 3.f, 1});
    }
    void take(int j) {
        g.explore(j);
        speaker = -1;
        showNote = 4;
        if (!quiet)
            sound(1);
        save();
    }
    void conversation() {
        actions.clear();
        options.clear();
        r.rect(0, 220, 1440, 680, {0x020b10, .97}, 4);
        int id = sites[g.station][speaker].d.crew;
        string lines[] = {"我给后来的病人留了字条。能带我走吗？车上有人受伤，我可以照看。",
                          "爸爸说，听到火车响，就跟着穿制服的人走。你们也去北方吗？",
                          "这箱种子只剩一点了。如果你们能给它一扇窗，我就能让它发芽。"};
        r.sprite(Renderer::Faces, {101, 548, 225, 225}, Scene::face(id));
        label(people[id].name + "    /    " + people[id].job, 372, 573, 24, amber, 2);
        label(lines[id - 3], 372, 646, 26, ivory, 2, 0, 940);
        option(
            397, 730, "让她上车     ·     " + n(g.searchTime(speaker)) + " 分钟",
            [this] {
                int j = speaker;
                reset();
                take(j);
            },
            true, 560, 23);
        option(
            397, 797, "我还会回来",
            [this] {
                speaker = -1;
                reset();
            },
            true, 400, 23);
    }
    void exploring() {
        float width = 2160, offset = clamp(float(g.walk * width - 720), 0.f, width - 1440);
        r.sprite(Renderer::Station + g.station, {-offset, 0, width, 900});
        r.rect(-20, 429, 1520, 382, {0xc9dfd8, .16f}, 3);
        if (g.station == 5)
            r.rect(0, 0, 1440, 900, {0xbfd9da, .12});
        if (g.lead() < 26)
            r.rect(0, 40, 1440, 900, {0xe0eee9, clamp(.6f - float(g.lead()) / 50.f, 0.f, .75f)}, 3);
        for (int i = 0; i < 4; i++) {
            int who = sites[g.station][i].d.crew;
            if (who >= 3 && !g.got(i))
                survivor(who, sitePos(i) * width - offset + 92, 735, 225);
        }
        float x = g.walk * width - offset;
        scene.actor(x, 735, 222, held || aim >= 0 ? int(stride) % 4 : 1, dir);
        scene.particles(900, false);
        scene.grade(.98);
        if (story || hidden || speaker >= 0 || menu || tab)
            return;
        int near = closeSite();
        for (int i = 0; i < 4; i++) {
            if (g.got(i))
                continue;
            auto &s = sites[g.station][i];
            float xx = sitePos(i) * width - offset;
            if (xx < 14 || xx > 1426) {
                int side = xx < 14 ? -1 : 1;
                float q = 720 + side * 675;
                if ((side < 0 && i == 0) || (side > 0 && i == 3)) {
                    r.line(q - 8 * side, 427, q, 435, 2, ivory);
                    r.line(q - 8 * side, 443, q, 435, 2, ivory);
                    hit({q - 27, 401, 54, 68}, [this, i] { walkTo(i); });
                }
                continue;
            }
            float y = 442 + 27 * (i % 2);
            marker(xx, y, near == i || aim == i, s.name, [this, i] { walkTo(i); });
        }
        header();
        if (searching >= 0) {
            r.rect(x - 80, 479, 160, 5, {ink, .88});
            r.rect(x - 80, 479, 160 * search, 5, amber);
        }
        if (showNote > 0)
            label(g.note, 720, 772, 24, ivory, 2, .5, 1120);
        else if (near >= 0) {
            auto &s = sites[g.station][near];
            label(s.name + "    /    " + describe(s.d) + "     ·     " + n(s.weight) + " kg     ·     " +
                      n(g.searchTime(near)) + " 分钟",
                  720, 778, 21, amber, 1, .5);
        } else if (aim < 0)
            label("沿站台前行，靠近菱形标记搜寻", 720, 778, 20, ivory, 1, .5);
        hint(51, 848, "A D", "移动", [this] { toast("按住 A 或 D 沿站台移动"); }, 142);
        hint(211, 848, "E", "搜寻", [this] { exploreKey(); }, 130);
        hint(359, 848, "I", "行囊", [this] { modal(4); }, 138);
        hint(1110, 848, "R", "返回列车", [this] { modeSwitch(); }, 158);
        hint(
            1286, 848, "Esc", "菜单",
            [this] {
                menu = true;
                reset();
            },
            128);
    }
    int cars() const { return 3 + __builtin_popcount((unsigned)(g.gear & 24)); }
    void interact() {
        if (travel < .42f) {
            modal(3);
            return;
        }
        if (travel > .99f && travel < 1.92f) {
            modal(2);
            return;
        }
        modal(1);
    }
    void dial() {
        float x = 1305, y = 717;
        r.glow(x, y, 424, 384, {0x01090b, .99});
        for (int i = 0; i <= 60; i++) {
            float a = (143 + i * 4.22f) * .0174533f, c = cosf(a), s = sinf(a), l = (i % 5) ? 79 : 70;
            r.line(x + c * l, y + s * l, x + c * 85, y + s * 85, i % 5 ? 1.4 : 3,
                   i <= displaySpeed * .6f ? amber : 0x98aaa7);
        }
        label(n(int(round(displaySpeed))), x, y - 7, 43, ivory, 3, .5);
        label("KM/H", x, y + 32, 15, muted, 3, .5);
    }
    float displaySpeed = 0;
    void trainView() {
        float z = scene.zoom;
        scene.width = (1 - z) * min(670.f, 1930.f / cars()) + z * 1340;
        float wide = 1260 + 27 * sinf(scene.clock * .26f);
        scene.railX = (1 - z) * wide + z * (720 + travel * scene.width);
        scene.landscape(g);
        if (z > .87) {
            float x = scene.railX - travel * scene.width;
            int idx = min(cars() - 1, int(travel / .978f));
            float floor = scene.baseY - scene.width * (idx == 0 ? .052f : idx == 1 ? .045f : .036f);
            for (int j = 3; j <= 5; j++)
                if (g.flag(g.crew, j)) {
                    float sx = scene.railX - (1.17f + (j - 3) * .31f) * scene.width;
                    if (sx > -100 && sx < 1540)
                        survivor(j, sx, scene.baseY - .044f * scene.width, scene.width * .091);
                }
            scene.actor(x, floor, scene.width * .091, held ? int(stride) % 4 : 1, dir);
            if (!hidden && tab == 0 && !menu && !help) {
                float spots[] = {.19, .68, 1.47, 2.49};
                for (int i = 0; i < 4; i++) {
                    float xx = scene.railX - spots[i] * scene.width;
                    if (xx < 32 || xx > 1408)
                        continue;
                    string labels[] = {"驾驶台", "引擎室", "乘客铺位", "工作台"};
                    marker(xx, scene.baseY - 264, fabs(travel - spots[i]) < .16f, labels[i], [this, i] {
                        modal(i == 0 ? 3 : i == 2 ? 2 : 1);
                    });
                }
            }
        }
        if (hidden || tab || menu || help || g.mode == End || g.mode == Incident || g.mode == Bridge)
            return;
        header();
        if (g.mode == Running) {
            dial();
            if (g.approaching() && !g.paused && !g.brake) {
                float x = 484, y = 709, w = 472, k = w / 6;
                r.glow(720, y, 1120, 245, {0x030608, .97});
                r.rect(x, y, w, 4, {ivory, .6});
                r.rect(x + w - (g.brakePoint() + .65f) * k, y - 3, k * 1.3f, 10, amber);
                float q = x + w - g.distanceLeft() * k;
                diamond(q, y + 2, 11, ivory, true);
                hint(570, 759, "Z", "指针进入金色区时制动", [this] { brake(); }, 319);
            }
            string speed = std::array<string, 3>{"经济", "巡航", "高速"}[g.speed];
            hint(50, 845, "W S", speed + "档", [this] { changeSpeed((g.speed + 1) % 3); }, 154);
            hint(223, 845, "Space", g.paused ? "继续" : "暂停", [this] { departure(); }, 151);
            hint(388, 845, "F", fast == 1 ? "四倍速" : "正常速度", [this] { fast = 5 - fast; }, 153);
            hint(563, 845, "V", pan ? "进入车厢" : "车外视角", [this] { pan = !pan; }, 157);
            hint(
                751, 845, "H", "鸣笛",
                [this] {
                    if (!quiet)
                        sound(3);
                },
                117);
        } else {
            string dest = stations[g.dest].name;
            if (showNote <= 0)
                label("下一站   " + dest + "      " + n(stations[g.dest].km - g.km) +
                          " km     /     预计耗油 " + n(g.required(g.dest)) + " L",
                      720, 760, 21, ivory, 1, .5);
            hint(50, 845, "R", "下车", [this] { modeSwitch(); }, 110);
            hint(174, 845, "M", "线路", [this] { modal(3); }, 109);
            hint(295, 845, "B", "整备", [this] { modal(1); }, 111);
            hint(421, 845, "C", "乘客", [this] { modal(2); }, 110);
            hint(544, 845, "V", pan ? "进入车厢" : "车外视角", [this] { pan = !pan; }, 157);
            if (!pan)
                hint(736, 845, "A D", "走动  /  E 互动", [this] { interact(); }, 198);
            hint(
                992, 845, "Space", g.station == 5 && !g.bridgeOpen ? "落桥" : "发车",
                [this] { departure(); }, 177);
        }
        hint(
            1255, 845, "Esc", "菜单",
            [this] {
                menu = true;
                reset();
            },
            136);
        if (showNote > 0 && !g.approaching())
            label(g.note, 720, 765, 22, ivory, 2, .5, 945);
    }
    void glass(float alpha = .7) {
        actions.clear();
        options.clear();
        r.rect(0, 0, 1440, 900, {0x040d10, alpha});
        shade(0, 0, 1180, 900, .85);
    }
    void closePage() {
        modal(0);
        help = false;
        menu = false;
        confirm = false;
    }
    void subhead(string titleText, string eyebrow) {
        label(eyebrow, 112, 94, 18, amber, 1);
        label(titleText, 108, 163, 49, ivory, 2);
        r.rect(112, 220, 71, 2, amber);
        hint(1224, 829, "Esc", "返回", [this] { closePage(); }, 154);
    }
    void statusLine() {
        string s = "柴油 " + n(g.oil) + " L     口粮 " + n(g.food) + "     零件 " + n(g.parts) +
                   "     滤芯 " + n(g.filters) + "     士气 " + n(g.hope) + "     车况 " + n(ceil(g.hull)) +
                   "%";
        label(s, 112, 827, 19, ivory, 1, 0, 1003);
    }
    void map() {
        glass(.85);
        subhead("北行线路", "南 陵   ─   北 岸      /      178 KM");
        float x[] = {143, 334, 451, 667, 880, 1088, 1292}, y[] = {412, 304, 513, 408, 358, 473, 372};
        auto lines = [&](int a, int b, bool active) {
            float dx = x[b] - x[a], dy = y[b] - y[a], len = hypotf(dx, dy);
            unsigned c = active ? amber : 0x778781;
            r.line(x[a], y[a], x[b], y[b], active ? 4 : 2, c);
            for (float s = 0; s < len; s += 13) {
                float xx = x[a] + dx * s / len, yy = y[a] + dy * s / len;
                r.line(xx + 5 * dy / len, yy - 5 * dx / len, xx - 5 * dy / len, yy + 5 * dx / len, 1.5, c);
            }
        };
        for (int i = 0; i < 6; i++)
            lines(i, i + 1, false);
        lines(0, 2, false);
        lines(1, 3, false);
        lines(g.station, g.dest, true);
        auto choices = g.routes();
        for (int i = 0; i < 7; i++) {
            unsigned c = i == g.station || i == g.dest ? amber : ivory;
            r.rect(x[i] - 12, y[i] - 12, 24, 24, ink, 8);
            diamond(x[i], y[i], i == g.station ? 17 : 12, c, true);
            label(stations[i].name, x[i], y[i] + (i == 2 || i == 5 ? 39 : -41), 20, c, 1, .5);
            if (g.mode == Stopped && std::find(choices.begin(), choices.end(), i) != choices.end())
                hit({x[i] - 69, y[i] - 61, 138, 122}, [this, i] { g.dest = i; });
        }
        if (g.mode == Stopped) {
            for (int i = 0; i < (int)choices.size(); i++) {
                int j = choices[i];
                option(
                    138, 629 + i * 60,
                    (g.dest == j ? "◆  " : "◇  ") + stations[j].name + "    " + n(g.required(j)) + " L",
                    [this, j] { g.dest = j; }, true, 363, 23);
            }
        }
        label(stations[g.dest].note, 536, 630, 20, ivory, 0, 0, 777);
        label("余程 " + n(ceil(stations[g.dest].km - g.km)) + " km    /    " + n(g.velocity()) +
                  " km/h    /    柴油 " + n(int(g.oil)) + " L",
              536, 688, 19, amber);
        hint(536, 754, "W S", "换档", [this] { changeSpeed((g.speed + 1) % 3); }, 145);
        if (g.mode == Stopped)
            hint(758, 754, "Space", "发车", [this] { departure(); }, 179);
        label("每次只能向前开，跳过的车站将不能返回。", 113, 827, 18, muted);
    }
    void workshop() {
        glass();
        subhead("机务整备", "工 作 台     /     每项改装耗时 18 分钟");
        bool idle = g.mode == Stopped;
        for (int i = 0; i < 5; i++) {
            bool built = g.flag(g.gear, i);
            float y = 281 + i * 59;
            option(
                137, y, modules[i].name,
                [this, i] {
                    g.build(i);
                    toast(g.note);
                    save();
                },
                !built && idle && g.parts >= modules[i].cost, 304, 25);
            label(built ? "已安装" : n(modules[i].cost) + " 零件", 443, y, 19, built ? sea : amber);
            label(modules[i].desc, 610, y, 20, ivory, 0);
        }
        r.rect(112, 562, 600, 1, {muted, .45});
        string services[] = {"检修车身     +22 车况  /  消耗 1 零件，14 分钟",
                             "热食加餐     +14 士气  /  消耗 3 口粮，10 分钟",
                             g.parts ? "沿线换油     +10 L  /  消耗 1 零件，16 分钟"
                                     : "应急抽油     +8 L  /  车况 −8，士气 −6，27 分钟"};
        for (int i = 0; i < 3; i++)
            option(
                137, 613 + i * 54, services[i],
                [this, i] {
                    g.service(i);
                    toast(g.note);
                    save();
                },
                idle && (i == 2 || (i == 0 ? g.parts > 0 && g.hull < 100 : g.food >= 3 && g.hope < 100)),
                883, 22);
        statusLine();
        if (!idle)
            label("请在到站后整备", 967, 145, 24, amber);
        if (chosen >= 0 && chosen < (int)options.size() && !options[chosen]) {
            for (int i = 0; i < (int)options.size(); i++)
                if (options[i]) {
                    chosen = i;
                    break;
                }
        }
    }
    void crewPage() {
        glass();
        subhead("随车人员", "值 班    " + n(__builtin_popcount((unsigned)g.working)) +
                                " / 2     ·     选择姓名查看，按 E 调整值班");
        for (int i = 0; i < 6; i++) {
            bool aboard = g.flag(g.crew, i);
            option(
                140, 299 + i * 73,
                aboard ? people[i].name + "    " +
                             (i == 4        ? "随行"
                              : g.active(i) ? "值班"
                                            : "休息")
                       : "尚未登车",
                [this, i] {
                    focus = i;
                    chosen = i;
                },
                aboard, 310, 25);
        }
        if (chosen >= 0 && chosen < 6 && g.flag(g.crew, chosen))
            focus = chosen;
        auto &p = people[focus];
        r.sprite(Renderer::Faces, {595, 166, 346, 346}, Scene::face(focus));
        r.rect(595, 419, 346, 93, {0x061318, .74}, 4);
        label(p.name + "   /   " + p.job, 612, 480, 23, ivory, 2);
        label(p.effect, 596, 571, 21, amber);
        label("「" + p.line + "」", 582, 636, 22, ivory, 2, 0, 750);
        if (focus != 4)
            hint(596, 723, "E", g.active(focus) ? "结束值班" : "安排值班", [this] { assign(); }, 166);
        statusLine();
    }
    void assign() {
        if (focus != 4) {
            g.duty(focus);
            toast(g.note);
            save();
        }
    }
    void inventory() {
        glass();
        subhead("随身记录",
                "第 " + n(int(g.minutes / 1440) + 1) + " 天     /     " + stations[g.station].name);
        string lines[] = {"燃油剩余     " + n(int(g.oil)) + " 升", "食物储备     " + n(g.food) + " 份",
                          "车用零件     " + n(g.parts) + " 份",    "空气滤芯     " + n(g.filters) + " 枚",
                          "乘客人数     " + n(g.count()) + " 人",  "士气水平     " + n(g.hope)};
        for (int i = 0; i < 6; i++)
            label(lines[i], 115, 289 + i * 65, 24, ivory, 2);
        label("本站搜寻记录", 672, 280, 26, amber, 2);
        for (int i = 0; i < 4; i++)
            label(sites[g.station][i].name + (g.got(i) ? "    已搜寻" : "    尚未搜寻"), 672, 356 + i * 63,
                  21, g.got(i) ? sea : ivory);
        label("本站负重   " + n(g.load) + " / " + n(g.capacity()) + " kg", 672, 646, 20, amber);
        label("搜寻到的物资直接入库。升级仓库车可提高本站负重上限。", 112, 829, 18, muted);
    }
    void encounter() {
        bool bridge = g.mode == Bridge;
        auto &e = events[max(0, g.incident)];
        r.rect(0, 0, 1440, 900, {0x030b10, .38});
        r.rect(0, 235, 1440, 665, {0x02090d, .99}, 4);
        shade(0, 390, 1100, 510, .56);
        label(bridge ? "北 桥 信 号 所" : "途 中 事 件     /     " + timeLabel(g.minutes), 108, 440, 18,
              amber);
        label(bridge ? "白雾之前" : e.name, 106, 510, 49, ivory, 2);
        label(bridge ? "桥梁电机已经损坏。可以用零件修复，也可以让大家轮流手摇落桥。" : e.body, 109, 581,
              24, ivory, 2, 0, 1180);
        for (int i = 0; i < 2; i++) {
            Choice c = bridge ? (i ? Choice{"修复电机", 10, {0, 0, -2}} : Choice{"手摇落桥", 42, {}})
                              : (i ? e.b : e.a);
            bool ok = g.afford(c.d) && (bridge || c.d.oil >= 0 || g.oil + c.d.oil >= g.required(g.dest));
            float y = 679 + i * 63;
            option(
                138, y, c.name,
                [this, i] {
                    g.decide(i);
                    reset();
                    showNote = 4;
                    save();
                },
                ok, 338, 25);
            label(ok ? n(c.minutes) + " 分钟    /    " + describe(c.d) : "物资不足或余油不足以到站", 493, y,
                  19, ok ? amber : red, 1);
            if (!ok && chosen == i)
                chosen = 1 - i;
        }
        label("白雾还需 " + n(g.fogETA()) + " 分钟抵达    ·    剩余 " + n(g.filters) +
                  " 枚滤芯    ·    零件 " + n(g.parts),
              108, 837, 18, muted);
        if (bridge)
            hint(
                1192, 837, "Esc", "返回整备",
                [this] {
                    g.mode = Stopped;
                    reset();
                    save();
                },
                187);
        else
            label("↑ ↓   选择        ↵   确认", 1332, 837, 17, ivory, 1, 1);
    }
    void finish() {
        int end = g.ending;
        r.sprite(end ? Renderer::Alps : Renderer::Forest, {-315, 0, 2160, 900});
        r.rect(0, 318, 1440, 582, {0xc5d3cb, .56}, 3);
        scene.particles(900, false);
        scene.grade();
        glass(.41);
        string names[] = {"白雾尽头", "北方的回声", "灯火未熄", "第一班列车"};
        label(end ? "序 章 终    /    北 岸" : "旅 程 中 断", 109, 147, 20, amber);
        label(names[end], 105, 254, 71, ivory, 2);
        label(n(g.km) + " 公里     /     " + n(g.count()) + " 名乘客     /     士气 " + n(g.hope) +
                  "     /     " + timeLabel(g.minutes),
              107, 348, 20, amber);
        NSString *line = ns(g.note);
        NSUInteger m = std::min<NSUInteger>(line.length, 30);
        label([[line substringToIndex:m] UTF8String], 106, 442, 25, ivory, 2);
        label([[line substringFromIndex:m] UTF8String], 106, 489, 25, ivory, 2);
        if (!end)
            option(139, 626, "重试最近存档", [this] { load(false); });
        option(139, 697, "重新出发", [this] {
            confirm = true;
            reset();
        });
        option(139, 768, "回到标题", [this] { returnHome(); });
    }
    void returnHome() {
        save();
        reset();
        title = true;
        menu = false;
        tab = 0;
        story = 0;
        g = Game{};
        notifyTime = 0;
    }
    void popups() {
        if (menu) {
            glass(.48);
            subhead("暂  停", "最 后 一 班 列 车");
            option(139, 313, "继续旅程", [this] { closePage(); });
            option(139, 381, "手动存档", [this] {
                save(true);
                closePage();
            });
            option(139, 449, "读取手动存档", [this] { load(true); }, manual);
            option(139, 517, "乘务手册", [this] {
                help = true;
                reset();
            });
            option(139, 585, quiet ? "音效     关" : "音效     开", [this] { quiet = !quiet; });
            option(139, 653, "保存并回到标题", [this] { returnHome(); });
            option(139, 721, "退出游戏", [] { [NSApp terminate:nil]; });
            statusLine();
        }
        if (help) {
            glass(.84);
            subhead("乘务手册", "操 作 与 生 存");
            string rows[][2] = {
                {"站内搜寻", "A / D 左右走，靠近标记按 E，或直接点标记。I 查看行囊，R 回到列车。"},
                {"车厢漫游", "V 切换车内外。在车里用 A / D 走动，E 操作驾驶台、铺位或工作台。"},
                {"驾驶", "M 选线路，空格发车或暂停。W / S 换档，F 四倍速。进站时金色区内按 Z 可获得士气。"},
                {"旅途", "H 鸣笛，L 切换车灯，Tab 隐藏界面。行驶与搜寻会消耗时间和食物。"},
                {"白雾", "雾追上列车后，每枚滤芯保护 24 分钟。高速行车能更快脱离白雾。"},
                {"整备", "B 改装、检修、换油。C 调整两位值班乘客。缺粮减士气，车况或士气归零则失败。"},
                {"过桥", "预留 2 个零件能快速落桥。检查北桥信号台，或许能解开广播的秘密。"},
                {"存档", "行动和抵站后自动保存。Esc 菜单可独立手动存档。失去窗口焦点后列车会暂停。"}};
            for (int i = 0; i < 8; i++) {
                label(rows[i][0], 112, 288 + i * 62, 21, amber);
                label(rows[i][1], 296, 288 + i * 62, 21, ivory, 0, 0, 1052);
            }
        }
        if (confirm) {
            glass(.85);
            label("要重新出发吗？", 108, 300, 48, ivory, 2);
            label("将替换自动存档，保留手动存档。", 110, 398, 22, ivory);
            option(138, 549, "取消", [this] {
                confirm = false;
                reset();
            });
            option(138, 626, "开始新的旅程", [this] { beginGame(); });
        }
        if (notifyTime > 0) {
            r.glow(720, 184, 1170, 115, {0x010607, .97});
            label(notify, 720, 184, 23, amber, 1, .5, 963);
        }
    }
    void choice(int code) {
        if (options.empty())
            return;
        if (code == 36 || code == 49 || code == 14) {
            if (chosen >= 0 && chosen < (int)options.size() && options[chosen]) {
                auto f = options[chosen];
                options.clear();
                if (!quiet)
                    sound(0);
                f();
            }
        } else if (code == 125 || code == 126 || code == 13 || code == 1 || code == 123 || code == 124) {
            int inc = code == 125 || code == 1 || code == 124 ? 1 : -1;
            int len = options.size();
            for (int j = 0; j < len; j++) {
                chosen = (chosen + inc + len) % len;
                if (options[chosen])
                    break;
            }
            if (!quiet)
                sound(0);
        }
    }
    void key(int code, bool down) {
        hintsIdle = 0;
        if (!down) {
            if ((held == -1 && (code == 0 || code == 123)) || (held == 1 && (code == 2 || code == 124)))
                held = 0;
            return;
        }
        if (code == 53) {
            reset();
            if (confirm)
                confirm = false;
            else if (help)
                help = false;
            else if (menu)
                menu = false;
            else if (speaker >= 0)
                speaker = -1;
            else if (story)
                story = 0;
            else if (tab)
                tab = 0;
            else if (title)
                return;
            else if (g.mode == Bridge) {
                g.mode = Stopped;
                save();
            } else if (g.mode != End)
                menu = true;
            return;
        }
        if (menu || help || confirm || title || g.mode == End || speaker >= 0) {
            choice(code);
            return;
        }
        if (story) {
            if (code == 14 || code == 49 || code == 36)
                nextLine();
            return;
        }
        if (g.mode == Incident || g.mode == Bridge) {
            choice(code);
            return;
        }
        if (tab) {
            if ((tab == 1 && code == 11) || (tab == 2 && code == 8) || (tab == 3 && code == 46) ||
                (tab == 4 && code == 34)) {
                closePage();
                return;
            }
            if (tab == 2 && code == 14) {
                assign();
                return;
            }
            if (tab == 3) {
                if (code == 49) {
                    departure();
                    return;
                }
                if (code == 13 || code == 1) {
                    changeSpeed(g.speed + (code == 13 ? 1 : -1));
                    return;
                }
            }
            choice(code);
            return;
        }
        if (code == 48) {
            hidden = !hidden;
            return;
        }
        if (code == 15) {
            modeSwitch();
            return;
        }
        if (code == 34) {
            modal(4);
            return;
        }
        if (code == 0 || code == 123 || code == 2 || code == 124) {
            held = (code == 0 || code == 123) ? -1 : 1;
            aim = -1;
            searching = -1;
            if (g.mode != Walking)
                pan = false;
            return;
        }
        if (g.mode == Walking) {
            if (code == 14)
                exploreKey();
            return;
        }
        switch (code) {
        case 14:
            if (pan)
                pan = false;
            else
                interact();
            break;
        case 6:
            brake();
            break;
        case 9:
            pan = !pan;
            held = 0;
            break;
        case 46:
            modal(3);
            break;
        case 11:
            modal(1);
            break;
        case 8:
            modal(2);
            break;
        case 49:
            departure();
            break;
        case 13:
        case 1:
            changeSpeed(g.speed + (code == 13 ? 1 : -1));
            break;
        case 18:
        case 19:
        case 20:
            changeSpeed(code - 18);
            break;
        case 3:
            fast = 5 - fast;
            break;
        case 37:
            scene.lamp = !scene.lamp;
            break;
        case 4:
            if (!quiet)
                sound(3);
            break;
        }
    }
    void tick(float dt) {
        notifyTime -= dt;
        hintsIdle += dt;
        if (menu || help || confirm || tab)
            return;
        scene.clock += dt;
        doorFade = max(0.f, doorFade - dt * 2);
        showNote -= dt;
        inTime += dt;
        if (title || story || g.mode == End || speaker >= 0)
            return;
        Mode last = g.mode;
        if (g.approaching())
            fast = 1;
        float targetSpeed = g.mode == Running && !g.paused
                                ? min(float(g.velocity()), sqrtf(max(0., stations[g.dest].km - g.km)) * 60)
                                : 0;
        displaySpeed += clamp(targetSpeed - displaySpeed, -dt * 50 * fast, dt * 28 * fast);
        if (g.mode == Running && !g.paused) {
            if (g.approaching() && g.brake)
                displaySpeed =
                    std::min(displaySpeed,
                             float(sqrt(g.distanceLeft() / std::max(.2, g.brakePoint())) * g.velocity()));
            double k = g.km;
            g.tick(dt * fast * (g.approaching() ? .52f : .86f) * max(.20f, displaySpeed / g.velocity()));
            scene.scroll += (g.km - k) * 290;
        }
        if (g.mode == Walking) {
            if (held || aim >= 0) {
                float target = aim >= 0 ? sitePos(aim) : held < 0 ? .043f : .957f;
                dir = target < g.walk ? -1 : 1;
                float step = min(float(fabs(target - g.walk)), dt * .113f);
                g.walk += step * dir;
                stride += step * 70;
                g.spend(step * 11);
                if (g.mode == Walking && aim >= 0 && fabs(g.walk - target) < .0001) {
                    int j = aim;
                    aim = -1;
                    walkTo(j);
                }
            }
            if (searching >= 0 && (search += dt * 1.14f) >= 1) {
                int j = searching;
                searching = -1;
                if (sites[g.station][j].d.crew >= 3) {
                    speaker = j;
                    reset();
                } else
                    take(j);
            }
        } else if (held && !pan && (g.mode == Stopped || g.mode == Running)) {
            dir = held;
            travel = clamp(travel - held * dt * .246f, .141f, cars() * .978f - .09f);
            stride += dt * 9;
        }
        scene.zoom += ((pan ? 0.f : 1.f) - scene.zoom) * min(1.f, dt * 4.9f);
        if (last != g.mode) {
            reset();
            tab = 0;
            if (g.mode == Stopped) {
                showNote = 5;
                fast = 1;
                displaySpeed = 0;
            }
            if (!quiet)
                sound(g.mode == End ? 2 : 1);
            save();
        }
        if (g.mode == Running || g.mode == Walking) {
            saveTimer += dt;
            if (saveTimer > 10)
                save();
        }
    }
    void paint() {
        mouseMoved = fabs(mx - oldX) + fabs(my - oldY) > 2;
        if (mouseMoved)
            hintsIdle = 0;
        oldX = mx;
        oldY = my;
        r.begin(scene.clock);
        actions.clear();
        options.clear();
        if (title)
            intro();
        else if (g.mode == End)
            finish();
        else {
            if (g.mode == Walking)
                exploring();
            else
                trainView();
            if (story)
                narrate();
            else if (speaker >= 0)
                conversation();
            else if (g.mode == Incident || g.mode == Bridge)
                encounter();
            else if (tab == 1)
                workshop();
            else if (tab == 2)
                crewPage();
            else if (tab == 3)
                map();
            else if (tab == 4)
                inventory();
        }
        popups();
        if (doorFade > 0)
            r.rect(0, 0, 1440, 900, {0x020608, doorFade});
    }
};
