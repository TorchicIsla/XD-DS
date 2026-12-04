// The game thread's speed on phones (0.5.9, ORRE DS on the AYN Thor).
//
// Measures: the game thread works, then waits for the next picture in VIWaitForRetrace. The time between the end
// of one wait and the start of the next is its work for that picture; once a minute "[perf]" says how long that
// took (average, 95th percentile, worst), how often it ran past one or two fields (16.7 / 33.4 ms), how much of
// the minute it spent waiting, and which processor cores it ran on. "[perf] threads" lists the busiest threads of
// the whole app (all of /proc/self/task) with their share of one core and the core they were last on.
//
// Boost (Android, OFF unless stream_overlay/perf_on.txt exists or XD_PERF=1: it trades heat for fewer late pictures,
// and ORRE DS aims for a cooler phone, so it is a test choice only):
//   - the game thread is kept off the phone's slowest cores (the cluster with the lowest top speed: the A510s on
//     the Snapdragon 8 Gen 2 of the Thor Base / Pro / Max, the A55s on the Snapdragon 865 of the Thor Lite);
//   - Android's performance hints (APerformanceHint, Android 13+) are told the work each picture took and that
//     one field is the target, so the phone raises clocks before the game runs late instead of after.
// Both only change where and how fast the thread runs: the game itself, its timing and its pictures are the same.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#if defined(__linux__)
#include <dirent.h>
#include <pthread.h>
#include <sched.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif
#if defined(__ANDROID__)
#include <dlfcn.h>
#endif

namespace {

using Clock = std::chrono::steady_clock;
constexpr int64_t kFieldNs = 16683333;  // one NTSC field (60000/1001 Hz)

struct Window {
  Clock::time_point start{};
  uint64_t frames = 0, overOne = 0, overTwo = 0;
  int64_t workNs = 0, waitNs = 0, maxNs = 0;
  std::vector<int32_t> workUs;  // for the 95th percentile
  std::map<int, uint32_t> cores;
} sWin;

bool sStarted = false;
#if defined(__linux__)
pthread_t sGameThread{};
#endif
Clock::time_point sWaitEnd{};
Clock::time_point sWaitBegin{};
std::string sBoost = "off";

#if defined(__linux__)
long ReadLong(const std::string& path) {
  long v = -1;
  if (std::FILE* f = std::fopen(path.c_str(), "rb")) {
    if (std::fscanf(f, "%ld", &v) != 1) v = -1;
    std::fclose(f);
  }
  return v;
}

/* the cores whose top speed is above the slowest cluster's (none found, or all alike: empty) */
std::vector<int> FastCores() {
  std::vector<std::pair<int, long>> top;
  for (int c = 0; c < 16; c++) {
    const long hz = ReadLong("/sys/devices/system/cpu/cpu" + std::to_string(c) + "/cpufreq/cpuinfo_max_freq");
    if (hz > 0) top.emplace_back(c, hz);
  }
  if (top.size() < 2) return {};
  long low = top[0].second;
  for (const auto& t : top) low = std::min(low, t.second);
  std::vector<int> fast;
  for (const auto& t : top)
    if (t.second > low) fast.push_back(t.first);
  if (fast.empty() || fast.size() == top.size()) return {};
  return fast;
}
#endif

#if defined(__ANDROID__)
struct Hint {
  using GetManager = void* (*)();
  using Create = void* (*)(void*, const int32_t*, size_t, int64_t);
  using Report = int (*)(void*, int64_t);
  Report report = nullptr;
  void* session = nullptr;
} sHint;

bool StartHint(pid_t tid) {
  void* lib = dlopen("libandroid.so", RTLD_NOW);
  if (lib == nullptr) return false;
  auto getManager = reinterpret_cast<Hint::GetManager>(dlsym(lib, "APerformanceHint_getManager"));
  auto create = reinterpret_cast<Hint::Create>(dlsym(lib, "APerformanceHint_createSession"));
  sHint.report = reinterpret_cast<Hint::Report>(dlsym(lib, "APerformanceHint_reportActualWorkDuration"));
  if (getManager == nullptr || create == nullptr || sHint.report == nullptr) return false;
  void* manager = getManager();
  if (manager == nullptr) return false;
  const int32_t tids[1] = {static_cast<int32_t>(tid)};
  sHint.session = create(manager, tids, 1, kFieldNs);
  return sHint.session != nullptr;
}
#endif

void Start() {
  sStarted = true;
#if defined(__linux__)
  sGameThread = pthread_self();
#endif
  sWin.start = Clock::now();
#if defined(__linux__)
  pthread_setname_np(pthread_self(), "xd game");  // so the thread list can say which one is the game
#endif
#if defined(__ANDROID__)
  const char* env = std::getenv("XD_PERF");
  const bool on = (env != nullptr && env[0] == '1') || access("/data/data/net.pokemonxdpc.port/files/stream_overlay/perf_on.txt", F_OK) == 0;
  if (!on) {
    sBoost = "off";
    std::fprintf(stderr, "[perf] speed boost off (the default: less heat); test kit DATA turns it on to compare\n");
    return;
  }
  const pid_t tid = static_cast<pid_t>(syscall(SYS_gettid));
  std::string what;
  const std::vector<int> fast = FastCores();
  if (!fast.empty()) {
    cpu_set_t set;
    CPU_ZERO(&set);
    std::string list;
    for (int c : fast) {
      CPU_SET(c, &set);  // a do/while macro on Android: its own statement
      list += (list.empty() ? "" : ",") + std::to_string(c);
    }
    const bool ok = sched_setaffinity(0, sizeof set, &set) == 0;
    what += ok ? "cores " + list : "cores (refused)";
  } else {
    what += "cores (all alike: left to Android)";
  }
  const bool hint = StartHint(tid);
  what += hint ? ", performance hints on" : ", performance hints not offered here";
  sBoost = what;
  std::fprintf(stderr, "[perf] boost on for the game thread (%d): %s\n", static_cast<int>(tid), what.c_str());
#endif
}

#if defined(__linux__)
/* the busiest threads of this app over the last minute */
struct ThreadSeen {
  std::string name;
  unsigned long long ticks = 0;
  int core = -1;
};
std::map<int, unsigned long long> sLastTicks;
void LogThreads(double seconds) {
  DIR* d = opendir("/proc/self/task");
  if (d == nullptr) return;
  std::vector<std::pair<double, ThreadSeen>> rows;
  std::map<int, unsigned long long> now;
  const long hz = sysconf(_SC_CLK_TCK) > 0 ? sysconf(_SC_CLK_TCK) : 100;
  while (dirent* e = readdir(d)) {
    const int tid = std::atoi(e->d_name);
    if (tid <= 0) continue;
    std::FILE* f = std::fopen(("/proc/self/task/" + std::string(e->d_name) + "/stat").c_str(), "rb");
    if (f == nullptr) continue;
    char buf[1024] = {};
    const size_t n = std::fread(buf, 1, sizeof buf - 1, f);
    std::fclose(f);
    buf[n] = 0;
    char* open = std::strchr(buf, '(');
    char* close = std::strrchr(buf, ')');
    if (open == nullptr || close == nullptr) continue;
    ThreadSeen t;
    t.name.assign(open + 1, close);
    /* after ") ": field 3 is the state; utime and stime are fields 14 and 15, the last core is field 39 */
    std::vector<std::string> fields;
    for (char* p = std::strtok(close + 2, " "); p != nullptr; p = std::strtok(nullptr, " ")) fields.emplace_back(p);
    if (fields.size() < 37) continue;
    t.ticks = std::strtoull(fields[11].c_str(), nullptr, 10) + std::strtoull(fields[12].c_str(), nullptr, 10);
    t.core = std::atoi(fields[36].c_str());
    now[tid] = t.ticks;
    const auto last = sLastTicks.find(tid);
    const unsigned long long used = last != sLastTicks.end() && t.ticks >= last->second ? t.ticks - last->second : 0;
    rows.emplace_back(100.0 * double(used) / double(hz) / seconds, t);
  }
  closedir(d);
  const bool first = sLastTicks.empty();
  sLastTicks = now;
  if (first) return;
  std::sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
  std::string line = "[perf] threads (share of one core, last core):";
  for (size_t i = 0; i < rows.size() && i < 8 && rows[i].first >= 1.0; i++) {
    char b[96];
    std::snprintf(b, sizeof b, " %s %.0f%% cpu%d;", rows[i].second.name.c_str(), rows[i].first, rows[i].second.core);
    line += b;
  }
  std::fprintf(stderr, "%s\n", line.c_str());
}
#endif

void Report(Clock::time_point now) {
  Window& w = sWin;
  const double seconds = std::chrono::duration<double>(now - w.start).count();
  if (w.frames != 0) {
    std::vector<int32_t> us = w.workUs;
    std::sort(us.begin(), us.end());
    const double p95 = us.empty() ? 0.0 : us[std::min(us.size() - 1, us.size() * 95 / 100)] / 1000.0;
    std::string cores;
    for (const auto& c : w.cores) {
      char b[32];
      std::snprintf(b, sizeof b, "%scpu%d %.0f%%", cores.empty() ? "" : ", ", c.first, 100.0 * c.second / double(w.frames));
      cores += b;
    }
    std::fprintf(stderr,
                 "[perf] game thread, %.0f s: %llu pictures; work per picture %.2f ms (95%% under %.2f, worst %.2f); over one field "
                 "(16.7 ms) %llu, over two %llu; waiting %.0f%% of the time; cores: %s; boost: %s\n",
                 seconds, static_cast<unsigned long long>(w.frames), w.workNs / 1e6 / double(w.frames), p95, w.maxNs / 1e6,
                 static_cast<unsigned long long>(w.overOne), static_cast<unsigned long long>(w.overTwo),
                 100.0 * double(w.waitNs) / 1e9 / seconds, cores.c_str(), sBoost.c_str());
  }
#if defined(__linux__)
  LogThreads(seconds);
#endif
  w = Window{};
  w.start = now;
}

}  // namespace

extern "C" {

/* VIWaitForRetrace, on the game thread, before it sleeps */
void PortPerf_WaitBegin(void) {
  if (!sStarted) Start();
#if defined(__linux__)
  if (!pthread_equal(pthread_self(), sGameThread)) return;  // only the game thread's own waits
#endif
  const Clock::time_point now = Clock::now();
  sWaitBegin = now;
  if (sWaitEnd.time_since_epoch().count() == 0) return;
  const int64_t work = std::chrono::duration_cast<std::chrono::nanoseconds>(now - sWaitEnd).count();
  Window& w = sWin;
  w.frames++;
  w.workNs += work;
  w.maxNs = std::max(w.maxNs, work);
  if (w.workUs.size() < 8000) w.workUs.push_back(static_cast<int32_t>(work / 1000));
  if (work > kFieldNs) w.overOne++;
  if (work > 2 * kFieldNs) w.overTwo++;
#if defined(__linux__)
  const int core = sched_getcpu();
  if (core >= 0) w.cores[core]++;
#endif
#if defined(__ANDROID__)
  /* a second wait straight after the first (a picture that takes two fields) is no work: not told, or the phone
     would think the game needs less speed than it does */
  if (sHint.session != nullptr && work > 500000) sHint.report(sHint.session, work);
#endif
}

/* VIWaitForRetrace, after it woke */
void PortPerf_WaitEnd(void) {
  if (!sStarted) return;
#if defined(__linux__)
  if (!pthread_equal(pthread_self(), sGameThread)) return;
#endif
  const Clock::time_point now = Clock::now();
  sWin.waitNs += std::chrono::duration_cast<std::chrono::nanoseconds>(now - sWaitBegin).count();
  sWaitEnd = now;
  if (now - sWin.start >= std::chrono::seconds(60)) Report(now);
}
}
