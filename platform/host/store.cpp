#include "store.h"
#include <chrono>
#include <ctime>
#include <fstream>
#include <sstream>
#ifdef _WIN32

#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif
namespace archery {
uint64_t LocalClock::ms() const {
  using namespace std::chrono;
  return duration_cast<milliseconds>(steady_clock::now().time_since_epoch())
      .count();
}
int LocalClock::today() const {
  auto t = std::time(nullptr);
  auto d = std::localtime(&t);
  return d ? (d->tm_year + 1900) * 10000 + (d->tm_mon + 1) * 100 + d->tm_mday
           : 0;
}
namespace {
constexpr size_t quota = 16 * 1024 * 1024;
uint32_t checksum(const std::string &s) {
  uint32_t h = 2166136261u;
  for (unsigned char c : s)
    h = (h ^ c) * 16777619u;
  return h;
}
void writePlan(std::ostream &o, const Plan &p) {
  o << int(p.type) << ' ' << p.distance << ' ' << p.face << ' ' << p.x << ' '
    << p.per << ' ' << p.ends << '\n';
}
bool readPlan(std::istream &i, Plan &p, bool legacy) {
  int code;
  if (!(i >> code >> p.distance >> p.face >> p.x >> p.per >> p.ends) ||
      (legacy && code > 1))
    return false;
  p.type = Bow(code);
  return p.allowed();
}
void writeSession(std::ostream &o, const Session &a) {
  o << a.id << ' ' << a.date << ' ' << a.tag << ' ' << a.revision << ' '
    << a.elapsed << ' ' << a.sealed << ' ';
  writePlan(o, a.plan);
  o << a.size() << ' ';
  for (auto v : a.arrows)
    o << char('A' + v);
  o << '\n';
}
bool readSession(std::istream &i, Session &a, bool draft, bool legacy) {
  int n;
  if (!(i >> a.id >> a.date >> a.tag >> a.revision >> a.elapsed >> a.sealed) ||
      !readPlan(i, a.plan, legacy) || !(i >> n))
    return false;
  if (a.id < 0 || !dateOK(a.date) || a.tag < 0 || a.tag > 3 || a.sealed < 0 ||
      a.sealed > n || a.revision < n || n > int(quota) ||
      (a.plan.ends && n > a.plan.target()))
    return false;
  if (draft ? (a.sealed % a.plan.per ||
               a.sealed == a.plan.target() && a.plan.ends ||
               n - a.sealed > a.plan.per || (!a.id && n))
            : (!a.id || !n || a.sealed != n))
    return false;
  for (int k = 0; k < n; k++) {
    char c;
    if (!(i >> c) || !valid(c - 'A', a.plan.x))
      return false;
    a.arrows.push_back(c - 'A');
  }
  return true;
}
} // namespace
int FileStore::remainingKB() const {
  std::error_code ec;
  auto used = std::filesystem::file_size(path, ec);
  if (ec)
    used = 0;
  auto free = std::filesystem::space(
                  path.has_parent_path() ? path.parent_path() : ".", ec)
                  .available;
  return int(std::min<uintmax_t>(quota - std::min<uintmax_t>(used, quota),
                                 ec ? 0 : free) /
             1024);
}
bool FileStore::load(Data &data) {
  std::error_code ec;
  if (!std::filesystem::exists(path, ec)) {
    if (ec)
      return false;
    data = {};
    return true;
  }
  if (std::filesystem::file_size(path, ec) > quota || ec)
    return false;
  std::ifstream in(path, std::ios::binary);
  std::string magic;
  uint32_t sum;
  if (!(in >> magic >> sum) ||
      (magic != "APTRAIN1" && magic != "APTRAIN2" && magic != "APTRAIN3") ||
      in.get() != '\n')
    return false;
  std::string body((std::istreambuf_iterator<char>(in)), {});
  if (checksum(body) != sum)
    return false;
  const bool legacy = magic == "APTRAIN1";
  std::istringstream s(body);
  Data n;
  int count;
  if (!(s >> n.sequence >> n.fast >> n.brightness >> n.nickname >> count) ||
      n.brightness < 30 || n.brightness > 100 || n.nickname.size() > 12 ||
      n.nickname.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-") !=
          std::string::npos ||
      count < 0 || n.sequence < 0)
    return false;
  if (magic == "APTRAIN3") {
    int mode;
    if (!(s >> n.inverted >> mode) || mode < 0 || mode > 2)
      return false;
    // Older APTRAIN3 snapshots may override keys. Always follow the display.
  }
  if (!readPlan(s, n.last, legacy) || !readSession(s, n.draft, true, legacy))
    return false;
  int prev = 0;
  for (int k = 0; k < count; k++) {
    Session a;
    if (!readSession(s, a, false, legacy) || a.id <= prev || a.id > n.sequence)
      return false;
    prev = a.id;
    n.history.push_back(std::move(a));
  }
  if (n.draft.id && (n.draft.id != n.sequence || prev >= n.draft.id))
    return false;
  s >> std::ws;
  if (!s.eof())
    return false;
  data = std::move(n);
  return true;
}
static bool replaceFile(const std::filesystem::path &path, const std::string &bytes);
uint32_t PowerFile::readPower() {
  std::ifstream input(path);
  uint32_t code=0;
  char extra;
  if (!(input>>code) || (input>>extra)) return 0;
  return code;
}
bool PowerFile::writePower(uint32_t code) {
  return replaceFile(path,std::to_string(code));
}
bool FileStore::save(const Data &data) {
  std::ostringstream s;
  s << data.sequence << ' ' << data.fast << ' ' << data.brightness << ' '
    << data.nickname << ' ' << data.history.size() << ' ' << data.inverted
    << ' ' << 0 << '\n';
  writePlan(s, data.last);
  writeSession(s, data.draft);
  for (auto &a : data.history)
    writeSession(s, a);
  auto body = s.str();
  auto bytes = "APTRAIN3 " + std::to_string(checksum(body)) + "\n" + body;
  if (bytes.size() > quota)
    return false;
  return replaceFile(path,bytes);
}
static bool replaceFile(const std::filesystem::path &path, const std::string &bytes) {
  auto tmp = path;
  tmp += ".tmp";
#ifdef _WIN32
  FILE *f = _wfopen(tmp.c_str(), L"wb");
#else
  FILE *f = fopen(tmp.c_str(), "wb");
#endif
  if (!f)
    return false;
  bool ok = fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size() &&
            fflush(f) == 0;
#ifdef _WIN32
  ok = ok && _commit(_fileno(f)) == 0;
#else
  ok = ok && fsync(fileno(f)) == 0;
#endif
  if (fclose(f) || !ok)
    return false;
#ifdef _WIN32
  return MoveFileExW(tmp.c_str(), path.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
  return std::rename(tmp.c_str(), path.c_str()) == 0;
#endif
}
} // namespace archery
