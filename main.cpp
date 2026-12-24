/*
 * As the readme should say once I make it
 * this is a basic logging tool
 * you could in theory use the built in console
 * and that's what I did during testing, but since a lot of the japanese text is cp932
 * you'll just get some good old mojibake, this tool handles that
 * C++ so its small, self-contained, and a language i love :3
 * supports the 3 main used 3DS emulators: Citra, Azahar & AzaharPlus
 * Citra hasn't been tested as of writing this, the README should be more up-to-date
 * Regardless, don't use Citra - it's out of date, the Azahar team (goats) aren't working on Azahar for nothing :p
 */
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else // for cp932 conversion, windows has a native MultiByteToWideChar, for other OS' we use iconv 
#include <iconv.h>
#endif

namespace fs = std::filesystem;
constexpr std::string_view replacement = "\xEF\xBF\xBD";

static bool is_utf8(std::string_view s) {
  for (size_t i = 0; i < s.size();) {
    const auto lead = static_cast<unsigned char>(s[i]);
    const size_t len = lead < 0x80 ? 1 : lead >= 0xC2 && lead <= 0xDF ? 2 : (lead & 0xF0) == 0xE0 ? 3 : lead >= 0xF0 && lead <= 0xF4 ? 4 : 0;
    if (len == 0 || i + len > s.size()) return false;

    for (size_t j = 1; j < len; ++j) if ((static_cast<unsigned char>(s[i + j]) & 0xC0) != 0x80) return false;
    if (len > 2) {
      const auto next = static_cast<unsigned char>(s[i + 1]);
      if ((lead == 0xE0 && next < 0xA0) || (lead == 0xED && next > 0x9F) || (lead == 0xF0 && next < 0x90) || (lead == 0xF4 && next > 0x8F)) return false;
    }
    i += len;
  }
  return true;
}

#ifdef _WIN32
static std::string from_cp932(std::string_view s) {
  const int size = static_cast<int>(s.size());
  const int wide_size = MultiByteToWideChar(932, 0, s.data(), size, nullptr, 0);
  if (wide_size == 0) throw std::runtime_error("cp932 decoding failed :<");

  std::wstring wide(wide_size, L'\0');
  MultiByteToWideChar(932, 0, s.data(), size, wide.data(), wide_size);
  const int out_size = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wide_size, nullptr, 0, nullptr, nullptr);
  std::string out(out_size, '\0');
  WideCharToMultiByte(CP_UTF8, 0, wide.data(), wide_size, out.data(), out_size, nullptr, nullptr);
  return out;
}
#else
static std::string from_cp932(std::string_view s) {
  static const iconv_t converter = iconv_open("UTF-8", "CP932");

  if (converter == reinterpret_cast<iconv_t>(-1)) throw std::runtime_error("this system's iconv has no CP932 support :<"); // if this ever occurs, make an Issue or DM me on discord (@n123original)!
  iconv(converter, nullptr, nullptr, nullptr, nullptr);
  std::string input(s), out(s.size() * 3 + 4, '\0');
  char* in = input.data();
  char* dst = out.data();
  size_t in_left = input.size(), out_left = out.size();
  std::string result;
  while (in_left > 0) {
    if (iconv(converter, &in, &in_left, &dst, &out_left) != static_cast<size_t>(-1)) break;
    if (errno != EILSEQ && errno != EINVAL) throw std::runtime_error("cp932 decoding failed");
    // we just replace & carry on 
    result.append(out.data(), dst);
    result += replacement;
    dst = out.data();
    out_left = out.size();
    ++in;
    --in_left;
  }
  result.append(out.data(), dst);
  return result;
}
#endif

static bool is_cp932(std::string_view s) {
#ifdef _WIN32
  return MultiByteToWideChar(932, MB_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), nullptr, 0) != 0;
#else
  static const iconv_t converter = iconv_open("UTF-8", "CP932");
  if (converter == reinterpret_cast<iconv_t>(-1)) return false;

  iconv(converter, nullptr, nullptr, nullptr, nullptr);

  std::string input(s);
  char out[0x100]; // TODO: if ever needed adjust
  char* in = input.data(); // not sure why but something about char* in/dst feels like C to look at, not sure what that means, but it feels true
  char* dst = out;
  size_t in_left = input.size(), out_left = sizeof(out);

  const bool valid = iconv(converter, &in, &in_left, &dst, &out_left) != static_cast<size_t>(-1) && in_left == 0;

  return valid;
#endif
}

// because "[  <NUM>] ..." marks the beginning of a log entry, if we don't see this it's just a continuation
static bool starts_entry(std::string_view line) {
  const size_t close = line.find(']');
  return line.starts_with('[') && close != std::string_view::npos && close > 1 && line.substr(1, close - 1).find_first_not_of(" 0123456789.") == std::string_view::npos;
}


/*
 * because a space isn't ever a part of a multi-byte char in either UTF-8 or cp932
 * every space-separated piece can be detected on its own
 * nice and simple
 * also note that we assume cp932 if it could be either
 * this is because most UTF8 text ingame is ASCII (so either is safe)
 * therefore its most likely cp932
 * even then, if its cp932 its probably a more important character e.g. text, while if it's UTF-8 its probably one of Level-5s attention grabbing markers (pretty common for studios around this time iirc)
 * or something else, that is in general less important, and thus a lower priority
 */
static std::string decode(std::string_view line) {
  std::string out;
  for (size_t start = 0;;) {
    const size_t end = line.find(' ', start);
    const auto prt = line.substr(start, end == std::string_view::npos ? end : end - start);

    if (std::ranges::all_of(prt, [](unsigned char c) { return c < 0x80; }))
      out += prt;
    else if (is_cp932(prt))
      out += from_cp932(prt);
    else if (is_utf8(prt))
      out += prt;
    else
      out += from_cp932(prt);

    if (end == std::string_view::npos) return out;
    out += ' ';
    start = end + 1;
  }
}


class Printer {
public:
  explicit Printer(bool show_all) : show_all_(show_all) {}

  void line(std::string_view text) {
    if (text.ends_with('\r')) text.remove_suffix(1);
    if (starts_entry(text)) {
      const size_t call = text.find("OutputDebugString:");
      const size_t tag = call == std::string_view::npos ? call : text.find(": [XQ", call);
      visible_ = show_all_ || tag != std::string_view::npos;
      if (!show_all_ && visible_) text.remove_prefix(tag + 2);
    }
    if (visible_ && !text.empty()) std::cout << decode(text) << '\n';
  }

private:
  bool show_all_;
  bool visible_ = false;
};

/*
 * we reopen on every poll
 * because if we keep the handle held, Windows wouldn't let the emu mess with the log
 * so we do it like this
 */
[[noreturn]] static void follow(const fs::path& path, Printer printer) {
  std::uintmax_t offset = 0;
  std::string head, pending;
  std::vector<char> chunk(1 << 16);
  for (;;) {
    if (std::ifstream file{path, std::ios::binary}) {
      file.seekg(0, std::ios::end);
      const auto size = static_cast<std::uintmax_t>(file.tellg());
      std::string now(std::min<std::uintmax_t>(size, 128), '\0');
      file.seekg(0);
      file.read(now.data(), static_cast<std::streamsize>(now.size()));
      if (size < offset || !now.starts_with(head)) {
        offset = 0;
        pending.clear();
        std::cout << "--- LOG RESTART ---\n";
      }
      head = now;
      file.seekg(static_cast<std::streamoff>(offset));
      while (file.read(chunk.data(), static_cast<std::streamsize>(chunk.size())), file.gcount() > 0) {
        pending.append(chunk.data(), static_cast<size_t>(file.gcount()));
        offset += static_cast<std::uintmax_t>(file.gcount());
        size_t start = 0;
        for (size_t end; (end = pending.find('\n', start)) != std::string::npos; start = end + 1) printer.line(std::string_view(pending).substr(start, end - start));
        pending.erase(0, start);
      }
      std::cout.flush();
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
  }
}

struct Log {
  std::string name;
  fs::path path;
};

static std::string utf8(const fs::path& path) {
  const auto text = path.u8string();
  return {text.begin(), text.end()};
}

// we resolve symlinks and junctions here
static fs::path real_path(const fs::path& path) {
#ifdef _WIN32
  // thanks win32, making my life easy, as usual
  const HANDLE handle = CreateFileW(path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (handle == INVALID_HANDLE_VALUE) throw std::runtime_error("cannot open " + utf8(path));
  std::wstring out(32768, L'\0');
  const DWORD size = GetFinalPathNameByHandleW(handle, out.data(), static_cast<DWORD>(out.size()), 0);
  CloseHandle(handle);
  if (size == 0 || size >= out.size()) throw std::runtime_error("cannot resolve " + utf8(path));
  out.resize(size);
  return out;
#else
  return fs::canonical(path);
#endif
}

static void add_logs(std::vector<Log>& logs, const std::string& name, const fs::path& dir) {
  if (!fs::is_directory(dir)) return;
  for (const auto& entry : fs::directory_iterator(dir)) {
    if (!entry.is_regular_file() || !utf8(entry.path().filename()).ends_with("_log.txt")) continue;
    const auto real = real_path(entry.path());
    const auto same = std::ranges::find_if(logs, [&](const Log& log) { return real_path(log.path) == real; });
    if (same == logs.end()) logs.push_back({name, entry.path()});
    else same->name += "/" + name;
  }
}

static std::vector<Log> find_logs() {
  fs::path base;
#ifdef _WIN32
  if (const wchar_t* appdata = _wgetenv(L"APPDATA")) base = appdata;
#else
  const char* home = std::getenv("HOME");
#ifdef __APPLE__
  if (home) base = fs::path(home) / "Library/Application Support";
#else
  if (const char* data = std::getenv("XDG_DATA_HOME"); data && *data) base = data;
  else if (home) base = fs::path(home) / ".local/share";
#endif
#endif
  if (base.empty()) throw std::runtime_error("cannot locate the user data folder");

  std::vector<Log> logs;
  for (const char* name : {"AzaharPlus", "Azahar", "azahar-emu", "Citra", "citra-emu"}) add_logs(logs, name, base / name / "log"); // just in case TODO: figure out how to make a JIT joke here
  std::ranges::sort(logs, std::ranges::greater{}, [](const Log& log) { return fs::last_write_time(log.path); });
  return logs;
}

static std::string ask(std::string_view question) {
  std::cout << question << std::flush;
  std::string answer;
  if (!std::getline(std::cin, answer)) throw std::runtime_error("no input");
  if (answer.ends_with('\r')) answer.pop_back();
  return answer;
}

static const Log& pick(const std::vector<Log>& logs) {
  if (logs.size() == 1) return logs.front();
  for (size_t i = 0; i < logs.size(); ++i)
    std::cout << "  " << i + 1 << ") " << logs[i].name << "  " << utf8(logs[i].path) << '\n';
  while (true) {
    const auto answer = ask("Pick a log; input the corresponding number shown above: ");
    if (answer.empty()) return logs.front();
    for (size_t i = 0; i < logs.size(); ++i)
      if (answer == std::to_string(i + 1)) return logs[i];
  }
}

static void run(const std::vector<fs::path>& args) {
  if (args.size() > 1) throw std::runtime_error("usage: yw-xqlog [log file | user folder | log folder]");
  std::vector<Log> logs;
  if (args.empty()) {
    logs = find_logs();
  } else if (fs::is_regular_file(args[0])) {
    logs.push_back({"file", args[0]});
  } else {
    add_logs(logs, "folder", args[0]);
    add_logs(logs, "folder", args[0] / "log");
  }
  if (logs.empty()) throw std::runtime_error("no log found; provide the log file or the emulator's user folder");

  const Log& log = pick(logs);
  const auto answer = ask("Show non-XQ logs? [y/N]: ");
  const bool show_all = answer == "y" || answer == "Y"; // otherwise we assume no, realistically you aren't going to want this most of the time 
  std::cout << "Following " << log.name << ": " << utf8(log.path) << '\n'
            << "If nothing shows, add Debug.Emulated:Debug to log_filter.\n" // then make an Issue/DM me (after you double check you read the README)
            << "If the output is laggy, try enabling both instant_debug_log and Flush output log on every message.\n\n"; // ^
  follow(log.path, Printer(show_all));
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
  SetConsoleOutputCP(CP_UTF8);
#else
int main(int argc, char** argv) {
#endif
  try {
    run({argv + 1, argv + argc});
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "yw-xqlog: " << error.what() << '\n';
    return 1;
  }
}
