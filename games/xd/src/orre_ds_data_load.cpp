/* ORRE DS: reads ORRE DS's data file once (randomizer/orre_ds_data.h).

   The built-in copy (games/xd/data/orre_ds.json) is always read first. Then orre_ds.json in the game's data folder,
   if there is one, changes the parts it names. Each start writes the built-in copy beside it as orre_ds.default.json,
   to copy from (the game never reads that one). Everything is written to the log under "[orre ds data]", and what was
   used to the companion's folder as datause.js (the companion's ⚙ DATA page, where the file is also picked). */
#include "orre_ds_data.h"
#include "xd_user_folder.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace xd::orreds {

namespace {

bool ReadAll(const std::filesystem::path& file, std::string& out) {
  std::ifstream in(file, std::ios::binary);
  if (!in) return false;
  out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
  return true;
}

void WriteDefault(const std::filesystem::path& folder) {
  const std::filesystem::path file = folder / "orre_ds.default.json";
  const std::string_view text = BuiltInText();
  std::string have;
  if (ReadAll(file, have) && have == text) return;
  std::error_code ec;
  std::filesystem::create_directories(folder, ec);
  std::ofstream out(file, std::ios::binary | std::ios::trunc);
  if (out) out.write(text.data(), static_cast<std::streamsize>(text.size()));
}

std::string Quote(const std::string& s) {
  std::string q = "\"";
  for (const char c : s) {
    if (c == '"' || c == '\\') q += '\\', q += c;
    else if (static_cast<unsigned char>(c) < 0x20) q += ' ';
    else q += c;
  }
  return q + "\"";
}

/* for the companion: which file the game uses this run, and what it refused (shown under ORRE DS data file) */
void TellCompanion(const std::filesystem::path& folder, const char* source, const std::vector<std::string>& notes) {
  std::string js = std::string("window.XDDataUse&&XDDataUse({\"source\":\"") + source + "\",\"notes\":[";
  for (size_t i = 0; i < notes.size() && i < 20; i++) js += (i ? "," : "") + Quote(notes[i]);
  js += "]});\n";
  const std::filesystem::path dir = folder / "stream_overlay";
  std::error_code ec;
  std::filesystem::create_directories(dir, ec);
  {
    std::ofstream out(dir / "datause.js.part", std::ios::binary | std::ios::trunc);
    if (!out) return;
    out << js;
  }
  std::filesystem::rename(dir / "datause.js.part", dir / "datause.js", ec);
}

Data Load() {
  Data data;
  std::string error;
  if (!Parse(BuiltInText(), data, error)) {
    /* only a broken build gets here (the unit test xd_orre_ds_data_test reads the same text) */
    std::fprintf(stderr, "[orre ds data] THE BUILT-IN FILE IS BROKEN: %s. ORRE DS's own content is off for this run.\n", error.c_str());
    return Data{};
  }
  std::fprintf(stderr, "[orre ds data] built in: %zu new members, %zu Greevil places, %zu snag rates, %zu legendary homes, %zu Day Care changes\n",
               data.members.size(), data.greevil.places.size(), data.catchRates.size(), data.homes.size(), data.dayCare.size());
  const std::filesystem::path folder = xd::SettingsFolder();
  WriteDefault(folder);
  const std::filesystem::path own = folder / "orre_ds.json";
  std::string text;
  if (!ReadAll(own, text)) {
    std::fprintf(stderr, "[orre ds data] no orre_ds.json in %s: the built-in values are used\n", folder.string().c_str());
    TellCompanion(folder, "built-in", {});
    return data;
  }
  Data changed = data;
  if (!ApplyChanges(text, changed, error)) {
    std::fprintf(stderr, "[orre ds data] %s is not used (not JSON: %s). The built-in values are used.\n", own.string().c_str(), error.c_str());
    TellCompanion(folder, "broken", {"not JSON: " + error});
    return data;
  }
  for (const std::string& note : changed.notes) std::fprintf(stderr, "[orre ds data] %s: %s\n", own.filename().string().c_str(), note.c_str());
  TellCompanion(folder, "own", changed.notes);
  changed.notes.clear();
  std::fprintf(stderr, "[orre ds data] %s read: %zu new members, %zu Greevil places, %zu snag rates, %zu legendary homes, %zu Day Care changes\n",
               own.string().c_str(), changed.members.size(), changed.greevil.places.size(), changed.catchRates.size(), changed.homes.size(), changed.dayCare.size());
  return changed;
}

}  // namespace

const Data& Current() {
  static const Data data = Load();
  return data;
}

}  // namespace xd::orreds
