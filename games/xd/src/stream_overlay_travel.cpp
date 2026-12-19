/* The companion feed's fast travel, PURIFY NOW and the POKé SPOTS page: split out of stream_overlay.cpp (0.6.0) without changes. */
#include "stream_overlay_in.h"

namespace xd::stream {
namespace in {

/* ---- 0.5.9: fast travel and PURIFY NOW (companion_act.txt, travel.js) ----
   Fast travel is the world map's own jump: floorLink(floor, 0), the place's main entrance, and the world map's visited mark.
   The world map's table is only in memory while the world map is on screen, so its floors and flags are kept from the
   last time it was read (travel_places.txt). Allowed only while quiet in the field, not in a pushed room, from a place the
   world map itself lists as unlocked, and never in the story's Citadark Isle part (story 890 to the end at 960), which
   the player must not leave. */
std::vector<TravelPlace> sTravel;
void TravelLoad() {
  static bool loaded = false;
  if (loaded) return;
  loaded = true;
  std::ifstream f(sFolder / "travel_places.txt");
  TravelPlace t;
  while (f >> t.floor >> t.flag) {
    t.key = 0;
    sTravel.push_back(t);
  }
}
void TravelRemember(const std::vector<TravelPlace>& places) {
  if (places.empty()) return;
  sTravel = places;
  std::string t;
  for (const TravelPlace& p : places) t += std::to_string(p.floor) + " " + std::to_string(p.flag) + "\n";
  WriteWhole(sFolder / "travel_places.txt", t);
}
bool TravelUnlocked(const TravelPlace& p) { return p.flag == 0 || GSflagGet(p.flag) != 0; }
u32 TravelKey(TravelPlace& p) {
  if (p.key == 0 && p.floor != 0 && p.floor < 0x10000) p.key = floorGetPlaceName(p.floor);
  return p.key;
}
/* why fast travel can't go now ("" = it can) */
std::string TravelWhy(bool quiet) {
  if (sTravel.empty()) return "Open the world map in the game once: its places are read while it is on screen.";
  if (floordata == nullptr || GSfloorGetCurrent() == 0) return "Waiting for the game.";
  if (fightIsFight() != 0) return "Not during a battle.";
  const u32 story = GSflagGet(0x3C4);
  if (story >= 890 && story < 960) return "Not now: Citadark Isle has to be finished first.";
  if (GSfloorIsFloorPushed()) return "Not from here.";
  if (!quiet || windowGetActiveID() != 0 || PortMenu_Active() || PortMenu_Pending() || PortXD_PcTradeBusy())
    return "Stand still in the field for a moment, with no menu open.";
  const u32 here = floorGetPlaceName(static_cast<u32>(GSfloorGetCurrent()));
  bool known = false;
  for (TravelPlace& p : sTravel)
    if (TravelUnlocked(p) && here != 0 && TravelKey(p) == here) known = true;
  if (!known) return "Only from a place on the world map.";
  return "";
}
/* 0.5.9: the Gen 3 trade opens after the first visit to Gateon Port: its world-map place marked visited (2), the player
   standing there, or the story past the Agate elder (Gateon comes before Agate) */
bool GateonVisited() {
  if (floordata == nullptr || GSfloorGetCurrent() == 0) return false;
  if (GSflagGet(0x3C4) >= 270) return true;
  const u32 gateon = floorGetPlaceName(153);  // room 153: Gateon Port (the test kit's room list)
  if (gateon == 0) return false;
  if (floorGetPlaceName(static_cast<u32>(GSfloorGetCurrent())) == gateon) return true;
  for (TravelPlace& p : sTravel)
    if (TravelKey(p) == gateon && p.flag != 0 && GSflagGet(p.flag) == 2) return true;
  return false;
}
/* 0.5.9.1: a world-map place visited: marked visited (2) by the map, or the player standing there (routes.cpp: Gateon's way
   out leads to Route 1 once Agate has been visited) */
bool PlaceVisited(u32 floor) {
  if (floordata == nullptr || GSfloorGetCurrent() == 0) return false;
  const u32 place = floorGetPlaceName(floor);
  if (place == 0) return false;
  if (floorGetPlaceName(static_cast<u32>(GSfloorGetCurrent())) == place) return true;
  for (TravelPlace& p : sTravel)  // the world map's places, as the companion last read them (empty until then: the caller has the story to go by)
    if (TravelKey(p) == place && p.flag != 0 && GSflagGet(p.flag) == 2) return true;
  return false;
}
/* 0.5.9: the POKé SPOTS page (spots.js). The game counts steps, not time (esaba.cpp): with snacks out and no visitor,
   one may come once flag4 reaches limitA and surely by limitB; a visitor eats a snack every "rate" steps (flag8 counts
   toward it) and leaves when they are gone. When a visitor first shows up is noted here (the game keeps no time). */
void SpotsTick(int tick) {
  const EsaData* spots = static_cast<const EsaData*>(esabadata);  // relglobal.h has them as void*
  const EsaAppData* app = static_cast<const EsaAppData*>(esabaappdata);
  if (tick % 60 != 17 || spots == nullptr || esabadata_number == nullptr || app == nullptr || floordata == nullptr || GSfloorGetCurrent() == 0)
    return;
  static uint32_t seenId[3] = {0, 0, 0};
  static long long seenAt[3] = {0, 0, 0};
  const long long now = static_cast<long long>(std::time(nullptr));
  std::string t = "window.XDSpots&&XDSpots({\"a\":" + std::to_string(app->limitA) + ",\"b\":" + std::to_string(app->limitB) + ",\"spots\":[";
  const u32 n = std::min<u32>(*esabadata_number, 3);
  for (u32 i = 0; i < n; i++) {
    const EsaData& d = spots[i];
    const u32 id = GSflagGet(d.flagID), num = GSflagGet(d.flagNum);
    if (id != seenId[i]) seenId[i] = id, seenAt[i] = id != 0 ? now : 0;
    int lo = 0, hi = 0;
    uint32_t count = 0;
    if (id != 0)
      if (auto* rows = static_cast<SpotRowView*>(PortXD_SpotList(static_cast<int>(i), &count)))
        for (uint32_t k = 0; k < count && k < 64; k++)
          if (rows[k].id == id) lo = rows[k].minLevel, hi = rows[k].maxLevel;
    t += (i ? "," : "") + std::string("{\"row\":") + std::to_string(id) + ",\"num\":" + std::to_string(num) + ",\"rate\":" +
         std::to_string(id != 0 ? esabaGetDigestRate(i) : 0) + ",\"eaten\":" + std::to_string(GSflagGet(d.flag8)) + ",\"steps\":" +
         std::to_string(GSflagGet(d.flag4)) + ",\"paused\":" + (GSflagGet(d.flag14) != 0 ? "1" : "0") + ",\"lo\":" + std::to_string(lo) +
         ",\"hi\":" + std::to_string(hi) + ",\"ago\":" + std::to_string(seenAt[i] ? (now - seenAt[i]) / 60 : -1) + "}";
  }
  t += "]});\n";
  static std::string last;
  if (t != last && WriteWhole(sFolder / "spots.js", t)) last = t;
}
void ActTick(int tick, bool quiet) {
  TravelLoad();
  static std::string result;
  std::error_code ec;
  const fs::path req = sFolder / "companion_act.txt";
  if (tick % 15 == 9 && fs::exists(req, ec)) {
    std::string line;
    {
      std::ifstream f(req);
      std::getline(f, line);
    }
    fs::remove(req, ec);
    const size_t comma = line.find(',');
    const std::string cmd = line.substr(0, comma);
    const long nonce = comma != std::string::npos ? std::atol(line.c_str() + comma + 1) : 0;
    const std::string why = TravelWhy(quiet);
    bool ok = false;
    std::string msg;
    if (cmd.rfind("travel ", 0) == 0) {
      const u32 floor = static_cast<u32>(std::strtoul(cmd.c_str() + 7, nullptr, 10));
      const TravelPlace* to = nullptr;
      for (const TravelPlace& p : sTravel)
        if (p.floor == floor) to = &p;
      if (!why.empty()) msg = why;
      else if (to == nullptr || !TravelUnlocked(*to)) msg = "That place isn't on the world map yet.";
      else if (static_cast<u32>(GSfloorGetCurrent()) == floor) msg = "You are already there.";
      else {
        ok = PortXD_DevGameAction(("travel " + std::to_string(floor) + " " + std::to_string(to->flag)).c_str());
        msg = ok ? "On the way." : "The game couldn't take it now.";
      }
    } else if (cmd == "hard 1" || cmd == "hard 0") {
      const bool on = cmd == "hard 1";
      if (floordata == nullptr || GSfloorGetCurrent() == 0) msg = "Load your save first.";
      else if (on && !PortXD_OrreHardOpen()) msg = PortXD_OrreHard() != 0 ? "Challenge mode can't be chosen again on this save." : "Challenge mode is chosen on a new save, before its first battle.";
      else {
        ok = PortXD_OrreHardSet(on ? 1 : 0) != 0;
        msg = on ? "Challenge mode on: save in the game to keep it." : "Back to Original, for good: save in the game to keep it.";
      }
    } else if (cmd == "purify") {
      const bool safe = floordata != nullptr && GSfloorGetCurrent() != 0 && fightIsFight() == 0 && !GSfloorIsFloorPushed() && quiet &&
                        windowGetActiveID() == 0 && !PortMenu_Active() && !PortMenu_Pending() && !PortXD_PcTradeBusy();
      if (!safe) msg = "Stand still in the field for a moment, with no menu open.";
      else {
        ok = PortXD_DevGameAction("purify");
        msg = ok ? "The Relic Stone's purification starts." : "The game couldn't take it now.";
      }
    } else {
      msg = "That request could not be read.";
    }
    result = "{\"n\":" + std::to_string(nonce) + ",\"ok\":" + (ok ? "1" : "0") + ",\"msg\":" + JsonString(msg) + "}";
    std::fprintf(stderr, "[companion] %s: %s\n", cmd.c_str(), msg.c_str());
  }
  if (tick % 30 != 13) return;
  std::string t = "window.XDTravel&&XDTravel({\"places\":[";
  for (size_t i = 0; i < sTravel.size(); i++)
    t += (i ? "," : "") + std::string("{\"floor\":") + std::to_string(sTravel[i].floor) + ",\"ok\":" + (TravelUnlocked(sTravel[i]) ? "1" : "0") + "}";
  t += "],\"hard\":" + std::to_string(floordata != nullptr && GSfloorGetCurrent() != 0 ? PortXD_OrreHard() : -1) + ",\"hardok\":" +
       std::to_string(floordata != nullptr && GSfloorGetCurrent() != 0 ? PortXD_OrreHardOpen() : 0);
  t += ",\"gateon\":" + std::string(GateonVisited() ? "1" : "0") + ",\"why\":" + JsonString(TravelWhy(quiet)) + ",\"here\":" + std::to_string(floordata != nullptr ? GSfloorGetCurrent() : 0) +
       ",\"res\":" + (result.empty() ? "null" : result) + "});\n";
  static std::string last;
  if (t != last && WriteWhole(sFolder / "travel.js", t)) last = t;
}

}  // namespace in
}  // namespace xd::stream

extern "C" int PortXD_PlaceVisited(uint32_t floor) { return xd::stream::in::PlaceVisited(floor) ? 1 : 0; }  // routes.cpp (0.5.9.1)
