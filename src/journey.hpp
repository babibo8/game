#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <cstdio>
#include <cstdint>

namespace train {
using std::clamp;
using std::string;
using std::vector;
inline string n(int i) {
    return std::to_string(i);
}
inline string pad(int i) {
    return (i < 10 ? "0" : "") + n(i);
}
inline string timeLabel(int t) {
    return pad(t / 60 % 24) + ":" + pad(t % 60);
}
struct Station {
    string name, region, note;
    int km;
};
inline const Station stations[] = {
    {"南陵总站", "南陵市", "出发前搜查候车厅，找找机车能用的物资。", 0},
    {"青石诊所", "城郊", "三楼亮着一盏灯。有人在敲暖气管。", 28},
    {"东郊油库", "工业区", "废油罐旁的铁路支线尚未被白雾覆盖。", 43},
    {"松间小学", "松岭林场", "广播室里，断断续续传来一首儿歌。", 76},
    {"白桦机务段", "云岭山口", "吊车还在运转。工棚里或许有备用滤芯。", 112},
    {"北桥信号所", "雪线以北", "桥面处于抬起状态。先搜索信号台，再决定如何落桥。", 148},
    {"北岸", "雪线以北", "北方广播仍在重复。", 178}};
struct Person {
    string name, job, effect, line;
};
inline const Person people[] = {
    {"老周", "铁路工程师", "值班时降低机车磨损", "这车还能跑。你听，连杆的声音又齐了。"},
    {"陈默", "厨师", "值班时减慢口粮消耗", "先让孩子吃吧。我把锅底那点米熬成粥。"},
    {"方远", "无线电员", "值班时每次搜寻节省 4 分钟", "广播里每隔七秒就有一声咳嗽。我录下来了。"},
    {"林晚", "护士", "值班时降低受伤和缺粮损失", "要是再有人来找我，窗台上留了北行的字条。"},
    {"小满", "学生", "在车上时，每次到站恢复 3 点士气", "你看，我画了每一扇窗。亮灯的地方就是家。"},
    {"苏晴", "植物学家", "值班时每次到站收获 2 份口粮", "那些种子怕潮，替我放在小炉子边上吧。"}};
// Supply rewards are shared by exploration, encounters and construction.
struct Delta {
    int oil = 0, food = 0, parts = 0, filter = 0, hull = 0, hope = 0, crew = -1;
};
inline string describe(Delta d) {
    string s;
    auto add = [&](string a, int v) {
        if (v) {
            if (!s.empty())
                s += "   ";
            s += a + (v > 0 ? "+" : "") + n(v);
        }
    };
    add("油", d.oil);
    add("粮", d.food);
    add("零件", d.parts);
    add("滤芯", d.filter);
    add("车况", d.hull);
    add("士气", d.hope);
    if (d.crew >= 0)
        s += people[d.crew].name + " 加入";
    return s.empty() ? "不消耗物资" : s;
}
struct Site {
    string name;
    int cost, weight;
    Delta d;
    string story;
};
inline const Site sites[6][4] = {
    {{"行李堆", 10, 2, {0, 7}, "一只搪瓷饭盒，底下压着几包干粮。"},
     {"检票室", 14, 2, {0, 0, 3}, "扳手上刻着南陵车务段的名字。"},
     {"站长室", 12, 1, {0, 0, 0, 1}, "一封电报写着「北桥只放行最后一列车」。"},
     {"站台油桶", 18, 3, {14}, "桶底还有能用的柴油。"}},
    {{"值班室", 10, 1, {0, 3, 0, 0, 0, 4}, "桌上摆着几只没喝完的茶杯。"},
     {"病房", 22, 0, {0, 0, 0, 0, 0, 0, 3}, "林晚把最后一份病历塞进包里，向你点点头。"},
     {"急救柜", 14, 2, {0, 0, 0, 1, 0, 5}, "找到密封的滤芯和应急包。"},
     {"后院", 20, 3, {12}, "备用发电机里还有一些柴油。"}},
    {{"泵房", 15, 3, {21}, "你把最后一点油抽进铁桶。"},
     {"工具架", 11, 2, {0, 0, 3}, "锈迹下是一套完好的轴承。"},
     {"临时帐篷", 19, 0, {0, 0, 0, 0, 0, 0, 5}, "苏晴紧紧抱着一个种子箱，问你车上有没有阳光。"},
     {"储油罐", 26, 4, {29}, "靠着手动泵，终于装满了两只桶。"}},
    {{"教工食堂", 14, 3, {0, 11}, "窗台下有几箱没拆封的饼干。"},
     {"广播室", 20, 0, {0, 0, 0, 0, 0, 0, 4}, "小满关掉唱片机，拿起书包。她想坐在靠窗的地方。"},
     {"实验室", 12, 2, {0, 0, 2, 1}, "防尘柜里的东西保存得很好。"},
     {"校车", 18, 3, {16}, "车门上贴着一张孩子们的合影。"}},
    {{"备件库", 14, 3, {0, 0, 5}, "这是老周一直在找的备件。"},
     {"维修台", 25, 1, {0, 0, 0, 0, 24}, "工棚设备让你修复了损坏的转向架。"},
     {"库房", 18, 2, {0, 0, 0, 2}, "你找到两套未拆封的过滤装置。"},
     {"调车机", 17, 3, {20}, "老旧的调车机再也用不上这些油了。"}},
    {{"路工小屋", 12, 2, {0, 6, 0, 0, 0, 5}, "墙上写着「北岸，前方三十公里」。"},
     {"信号台", 16, 1, {0, 0, 2, 0, 0, 6}, "值班簿里记录着同一个求救信号，日期却是十年前。"},
     {"保养箱", 13, 1, {0, 0, 0, 1}, "一枚备用滤芯，正好用在最后一程。"},
     {"应急泵站", 21, 3, {20}, "找到给过桥列车准备的最后一桶燃料。"}}};
struct Module {
    string name, desc;
    int cost;
};
inline const Module modules[] = {{"机车", "加装节油器，行车油耗降低 20%", 4},
                                 {"宿舍车", "换上保温窗，每次到站士气 +6", 2},
                                 {"仓库车", "改装手推车，探索负重从 7 升至 11", 3},
                                 {"餐车", "接入移动厨房，口粮消耗降低 35%", 4},
                                 {"维修车", "接入工坊，每次到站恢复 10 点车况", 5}};
struct Choice {
    string name;
    int minutes;
    Delta d;
};
struct Event {
    string name, body;
    Choice a, b;
};
inline const Event events[] = {
    {"远处的灯火",
     "有人在轨道旁打出求救灯号。老周说，这段坡道停车再启动很费油。",
     {"停车递送食物", 12, {0, -2, 0, 0, 0, 9}},
     {"继续前行", 0, {0, 0, 0, 0, 0, -3}}},
    {"雨中的棚屋",
     "铁皮屋顶下堆着几只铁桶，旁边一条小路已经被雨水淹没。",
     {"绕路取油", 23, {16}},
     {"沿线收集木料", 6, {0, 0, 1}}},
    {"一封旧信",
     "陈默从行李架上取下一封信。收信地址正是刚驶过的小站。",
     {"请方远代为广播", 13, {0, 0, 0, 0, 0, 7}},
     {"暂时收好", 0, {}}},
    {"轴承异响",
     "车身在弯道剧烈摇晃，老周提议检查后车转向架。",
     {"停车紧固", 18, {0, 0, 0, 0, 8}},
     {"坚持到下一站", 0, {0, 0, 0, 0, -9}}},
    {"陌生的车队",
     "一队步行的商贩愿意用滤芯换食物。",
     {"换一枚滤芯", 9, {0, -3, 0, 1}},
     {"听听路况", 5, {0, 0, 0, 0, 0, 2}}},
    {"倾斜的信号灯",
     "前方灯杆倒向轨道，车体可能擦过断裂的横梁。",
     {"停车清理", 19, {0, 0, 2}},
     {"低速通过", 5, {0, 0, 0, 0, -7}}},
    {"不眠之夜",
     "宿舍里没人能睡着。有人提议熄灯之前给大家讲讲北方。",
     {"陪他们聊一会", 15, {0, 0, 0, 0, 0, 8}},
     {"让他们安静休息", 0, {}}},
    {"水漫路基",
     "前方积水遮住了铁轨，绕上旧货运线会多消耗一些燃料。",
     {"走货运线", 9, {-4}},
     {"等水退去", 26, {}}},
    {"冷掉的晚饭",
     "陈默问能不能把仅剩的一些罐头拿出来，给全车人加餐。",
     {"同意加餐", 6, {0, -2, 0, 0, 0, 10}},
     {"留作储备", 0, {}}},
    {"屋顶漏水",
     "餐桌上摆满了接水的铁碗，滴答声在整节车厢里回响。",
     {"补上裂缝", 8, {0, 0, -1, 0, 4, 4}},
     {"先挪动床位", 4, {0, 0, 0, 0, 0, -4}}},
    {"雾里的声音",
     "收音机突然传出熟悉的报站声。那个车站早已沉入白雾。",
     {"录下这段声音", 10, {0, 0, 0, 0, 0, 4}},
     {"关闭收音机", 0, {}}},
    {"沿线果园", "几棵歪斜的苹果树挂着最后一批果子。", {"分队采摘", 20, {0, 8}}, {"摘几颗就走", 5, {0, 2}}},
    {"被遗弃的货车",
     "货车上只剩半车修路器材，绳索被雨泡得很紧。",
     {"仔细卸货", 22, {0, 0, 4}},
     {"拿走散落的配件", 7, {0, 0, 1}}},
    {"留给后来的人",
     "轨旁石碑刻满了留言。有人在找失散的亲人。",
     {"写下我们的路线", 10, {0, 0, 0, 0, 0, 6}},
     {"鸣笛致意", 0, {}}},
    {"孤独的道口",
     "老道口的看守人决定留在原地。他把两份物资推到你面前，让你挑一种。",
     {"拿走食物", 6, {0, 6}},
     {"拿走柴油", 6, {10}}}};

enum Mode { Stopped, Running, Walking, Incident, Bridge, End };
struct Game {
    Mode mode = Stopped;
    int brake = 0, station = 0, dest = 1, speed = 1, gear = 0, crew = 7, working = 3, taken = 0, load = 0,
        seen = 0, incident = -1, eventsLeft = 0, ending = -1, parts = 2, filters = 2, food = 14, hope = 70;
    double km = 0, minutes = 14 * 60 + 10, fog = -44, oil = 58, hull = 85, meal = 0, mask = 0, trigger = 0,
           walk = 0.06;
    unsigned seed = 731;
    bool bridgeOpen = false, paused = false;
    string note = "方远收到一段广播。北岸还在等我们，先下车搜查，再选方向。";
    bool flag(int bits, int i) const { return (bits >> i) & 1; }
    int count() const { return __builtin_popcount((unsigned)crew); }
    int capacity() const { return flag(gear, 2) ? 11 : 7; }
    bool active(int i) const { return flag(working, i); }
    int randInt(int bound) {
        seed = seed * 1664525u + 1013904223u;
        return (seed >> 8) % bound;
    }
    vector<int> routes() const {
        if (station == 0)
            return {1, 2};
        if (station == 1)
            return {2, 3};
        return {station + 1};
    }
    int velocity() const { return std::array<int, 3>{30, 60, 100}[speed]; }
    double rate() const {
        return std::array<double, 3>{.32, .43, .61}[speed] * (flag(gear, 0) ? .8 : 1.) *
               (1 + .035 * __builtin_popcount((unsigned)(gear & 24)));
    }
    int required(int to) const { return int(ceil((stations[to].km - km) * rate() - 1e-7)); }
    double lead() const { return km - fog; }
    int fogETA() const { return int(ceil(std::max(0., lead()) / .41)); }
    int searchTime(int i) const { return std::max(1, sites[station][i].cost - (active(2) ? 4 : 0)); }
    bool got(int i) const { return flag(taken, station * 4 + i); }
    bool afford(Delta d) const {
        return parts + d.parts >= 0 && food + d.food >= 0 && oil + d.oil >= -.00001 &&
               filters + d.filter >= 0;
    }
    void give(Delta d) {
        oil += d.oil;
        food += d.food;
        parts += d.parts;
        filters += d.filter;
        hull = std::min(100., hull + d.hull * (d.hull < 0 && active(3) ? .65 : 1.));
        hope = clamp(hope + d.hope, 0, 100);
        if (d.crew >= 0)
            crew |= 1 << d.crew;
    }
    void fail(string why) {
        mode = End;
        ending = 0;
        note = why;
        paused = false;
    }
    void check() {
        if (hull <= 0)
            fail("机车终于停了下来。下次记得在出发前用零件检修车身。");
        else if (hope <= 0)
            fail("乘客们决定下车寻找别的出路。留意食物和士气，再试一次。");
    }
    void spend(double dt, double distance = 0) {
        if (mode == End)
            return;
        double before = lead();
        minutes += dt;
        fog += dt * .41;
        km += distance;
        double inside = 0;
        if (before <= 0 && lead() <= 0)
            inside = dt;
        else if (before > 0 && lead() < 0)
            inside = dt * (-lead()) / (before - lead());
        else if (before < 0 && lead() > 0)
            inside = dt * (-before) / (lead() - before);
        mask -= inside;
        while (mask < -1e-6) {
            if (filters <= 0) {
                fail("白雾漫进了车厢。下次多带几枚滤芯，或更早离站。");
                return;
            }
            --filters;
            mask += 24;
        }
        meal += dt * count() / 140. * (active(1) ? .78 : 1.) * (flag(gear, 3) ? .65 : 1.);
        while (meal >= 1) {
            meal -= 1;
            if (food > 0)
                --food;
            else
                hope -= active(3) ? 3 : 6;
        }
        check();
    }
    void start() {
        if (mode != Stopped)
            return;
        auto r = routes();
        if (std::find(r.begin(), r.end(), dest) == r.end())
            return;
        if (station == 5 && !bridgeOpen) {
            mode = Bridge;
            return;
        }
        if (oil + .00001 < required(dest)) {
            note = "燃油不足。切换经济档、下车找油，或在整备页拆件换油。";
            return;
        }
        brake = 0;
        mode = Running;
        paused = false;
        eventsLeft = (stations[dest].km - km >= 29 ? 2 : 1);
        trigger = km + (stations[dest].km - km) * (eventsLeft == 2 ? .31 : .55);
        note = "列车已发车。抵站自动制动，途中可以换档或暂停。";
    }
    double distanceLeft() const { return stations[dest].km - km; }
    double brakePoint() const { return .54 + velocity() * velocity() * .00022; }
    bool approaching() const { return mode == Running && !eventsLeft && distanceLeft() < 6; }
    bool applyBrake() {
        if (!approaching() || paused || brake)
            return false;
        brake = fabs(distanceLeft() - brakePoint()) <= .65 ? 1 : 2;
        return true;
    }
    void tick(double dt) {
        if (mode != Running || paused || dt <= 0)
            return;
        double limit = eventsLeft ? trigger : stations[dest].km;
        double d = std::min(dt * velocity() / 60., limit - km);
        d = std::min(d, std::max(0., oil / rate()));
        oil = std::max(0., oil - d * rate());
        hull -= d * (speed == 2 ? .26 : .13) * (active(0) ? .56 : 1.);
        spend(d * 60 / velocity(), d);
        if (mode == End)
            return;
        if (km + 1e-5 < limit) {
            if (oil < .00001)
                fail("燃油耗尽，列车搁浅在荒野。请为途中事件预留燃料。");
            return;
        }
        km = limit;
        if (eventsLeft) {
            if (seen == 32767)
                seen = 0;
            do {
                incident = randInt(15);
            } while (flag(seen, incident));
            seen |= 1 << incident;
            --eventsLeft;
            mode = Incident;
            trigger = km + .55 * (stations[dest].km - km);
            return;
        }
        if (brake == 1)
            give({0, 0, 0, 0, 0, 5});
        station = dest;
        load = 0;
        walk = .06;
        if (flag(gear, 4))
            give({0, 0, 0, 0, 10});
        if (flag(gear, 1))
            give({0, 0, 0, 0, 0, 6});
        if (flag(crew, 4))
            give({0, 0, 0, 0, 0, 3});
        if (active(5))
            food += 2;
        if (station == 6) {
            mode = End;
            ending = (count() == 6 && hope >= 50 && flag(taken, 21)) ? 3 : (count() >= 5 ? 2 : 1);
            note = ending == 3 ? "方远比对了十年前的值班簿。那是循环广播。你们一起架起天线，第一次向身后的"
                                 "世界发出邀请。"
                   : ending == 2
                       ? "小小的灯火照亮了北岸。大家把旧站改成中转营，给下一列车留了一锅热汤。"
                       : "空荡的站台上，喇叭还在反复呼喊。你把车灯转向北方，在新地图上画下第一条线。";
            return;
        }
        mode = Stopped;
        dest = station + 1;
        note = stations[station].note;
    }
    bool decide(int option) {
        if (mode != Incident && mode != Bridge)
            return false;
        bool bridge = mode == Bridge;
        Choice c = bridge ? (option ? Choice{"修复电机", 10, {0, 0, -2}} : Choice{"手摇落桥", 42, {}})
                          : (option ? events[incident].b : events[incident].a);
        if (!afford(c.d) || (!bridge && c.d.oil < 0 && oil + c.d.oil + 1e-6 < required(dest)))
            return false;
        give(c.d);
        note = c.name + " · " + describe(c.d);
        mode = bridge ? Stopped : Running;
        if (bridge)
            bridgeOpen = true;
        spend(c.minutes);
        return true;
    }
    bool explore(int i) {
        if (mode != Walking || i < 0 || i >= 4 || got(i))
            return false;
        auto &s = sites[station][i];
        if (load + s.weight > capacity()) {
            note = "背包装不下了。改装仓库车可以增加负重。";
            return false;
        }
        taken |= 1 << (station * 4 + i);
        load += s.weight;
        give(s.d);
        note = s.story;
        spend(searchTime(i));
        return true;
    }
    void build(int i) {
        if (mode != Stopped || i < 0 || i >= 5 || flag(gear, i) || parts < modules[i].cost)
            return;
        parts -= modules[i].cost;
        gear |= 1 << i;
        note = modules[i].name + "已升级。" + modules[i].desc;
        spend(18);
    }
    void service(int i) {
        if (mode != Stopped)
            return;
        if (i == 0 && parts >= 1 && hull < 100) {
            --parts;
            give({0, 0, 0, 0, 22});
            note = "老周修好了车身。";
            spend(14);
        }
        if (i == 1 && food >= 3 && hope < 100) {
            food -= 3;
            give({0, 0, 0, 0, 0, 14});
            note = "热腾腾的饭菜让大家暂时忘了白雾。";
            spend(10);
        }
        if (i == 2) {
            if (parts > 0) {
                --parts;
                oil += 10;
                note = "用一份零件换回 10 升油。";
                spend(16);
            } else {
                give({8, 0, 0, 0, -8, -6});
                note = "从废车里抽出 8 升油。车身受损，士气下降。";
                spend(27);
            }
        }
    }
    void duty(int i) {
        if (i == 4 || !flag(crew, i))
            return;
        if (!active(i) && __builtin_popcount((unsigned)working) >= 2) {
            note = "只有两个值班位。先让一名值班员休息。";
            return;
        }
        working ^= 1 << i;
        note = people[i].name + (active(i) ? "开始值班。" : "回到宿舍休息。");
    }
    bool write(const string &file) const;
    bool read(const string &file);
};
} // namespace train
