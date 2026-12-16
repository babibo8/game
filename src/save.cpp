#include "journey.hpp"
namespace train {
bool Game::write(const string &file) const {
    if (mode == End)
        return false;
    string tmp = file + ".tmp";
    std::ofstream o(tmp);
    o << "LT4 " << int(mode) << ' ' << station << ' ' << dest << ' ' << speed << ' ' << gear << ' ' << crew
      << ' ' << working << ' ' << taken << ' ' << load << ' ' << seen << ' ' << incident << ' '
      << eventsLeft << ' ' << parts << ' ' << filters << ' ' << food << ' ' << hope << ' '
      << std::setprecision(17) << km << ' ' << minutes << ' ' << fog << ' ' << oil << ' ' << hull << ' '
      << meal << ' ' << mask << ' ' << trigger << ' ' << walk << ' ' << seed << ' ' << brake << ' '
      << bridgeOpen << ' ' << std::quoted(note) << '\n';
    o.close();
    return o.good() && std::rename(tmp.c_str(), file.c_str()) == 0;
}
bool Game::read(const string &file) {
    Game a;
    std::ifstream in(file);
    string tag;
    int m;
    if (!(in >> tag >> m >> a.station >> a.dest >> a.speed >> a.gear >> a.crew >> a.working >> a.taken >>
          a.load >> a.seen >> a.incident >> a.eventsLeft >> a.parts >> a.filters >> a.food >> a.hope >>
          a.km >> a.minutes >> a.fog >> a.oil >> a.hull >> a.meal >> a.mask >> a.trigger >> a.walk >>
          a.seed >> a.brake >> a.bridgeOpen >> std::quoted(a.note)))
        return false;
    if (a.brake < 0 || a.brake > 2 || tag != "LT4" || m < 0 || m >= End || a.station < 0 ||
        a.station >= 6 || a.dest <= a.station || a.dest > 6 || a.speed < 0 || a.speed > 2 ||
        a.incident < -1 || a.incident >= 15 || (m == Incident && a.incident < 0) || a.gear < 0 ||
        a.gear > 31 || a.crew < 7 || a.crew > 63 || a.km < stations[a.station].km ||
        a.km > stations[a.dest].km || a.oil < 0 || a.walk < 0 || a.walk > 1 || a.eventsLeft < 0 ||
        a.eventsLeft > 2 || a.seen < 0 || a.seen > 32767 || a.meal < 0 || a.meal >= 1 || a.mask < -.001 ||
        a.mask > 24.001 || a.minutes > 1e6 || a.minutes < 0 || a.note.size() > 1024 ||
        (a.eventsLeft && (a.trigger < a.km || a.trigger > stations[a.dest].km)))
        return false;
    a.mode = Mode(m);
    a.paused = m == Running;
    *this = a;
    return true;
}
} // namespace train
