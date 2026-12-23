#include "tools/script.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

#include "platform/system.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#define STBI_WRITE_NO_STDIO
#if defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#include "../../third_party/stb_image_write.h"

namespace tools {
namespace {
struct Book {  // made when first used, so that a module may write into it before main() begins
  std::map<std::string, std::function<std::string(const Args &)>> cmd;
  std::map<std::string, std::function<void(double)>> var;
  std::vector<std::pair<std::string, std::function<std::string()>>> field;
};
Book &book() {
  static Book b;
  return b;
}
[[noreturn]] void usage(const std::string &why) {
  sys::quiet = true;
  sys::fatal(why + "\nusage: gridlock [--script file.txt | --bench] [--out dir] [--size WxH] [--mute]");
}
bool save(const std::string &file, const std::string &s) {
  const size_t k = file.find_last_of('/');
  return sys::write(k == std::string::npos ? "." : file.substr(0, k), file.substr(k == std::string::npos ? 0 : k + 1), s);
}
}  // namespace

bool parse(int argc, char **argv, Options &o) {
  bool any = false;
  for (int i = 1; i < argc; i++) {
    const std::string a = argv[i];
    auto next = [&] {
      if (i + 1 >= argc) usage(a + " needs a value");
      return std::string(argv[++i]);
    };
    if (a == "--script")
      o.script = next(), any = true;
    else if (a == "--bench")
      o.bench = any = true;
    else if (a == "--out")
      o.out = next();
    else if (a == "--mute")
      o.mute = true;
    else if (a == "--size") {
      if (sscanf(next().c_str(), "%dx%d", &o.w, &o.h) != 2 || o.w < 64 || o.h < 64 || o.w > 8192 || o.h > 8192) usage("--size wants something like 640x360");
    } else if (a.compare(0, 5, "-psn_"))  // the Finder used to add this one
      usage("unknown option " + a);
  }
  for (char &c : o.out)
    if (c == '\\') c = '/';
  if (any) sys::quiet = true;
  return any;
}

std::string Args::str(size_t i, const char *otherwise) const {
  if (i < v.size()) return v[i];
  if (!otherwise) bad = true;
  return otherwise ? otherwise : "";
}
double Args::num(size_t i) const {
  char *e = nullptr;
  const double d = i < v.size() ? strtod(v[i].c_str(), &e) : 0;
  if (i >= v.size() || !e || *e || e == v[i].c_str() || !(d - d == 0)) bad = true;
  return bad ? 0 : d;
}
double Args::num(size_t i, double otherwise) const { return i < v.size() ? num(i) : otherwise; }

void command(const std::string &n, std::function<std::string(const Args &)> fn) { book().cmd[n] = std::move(fn); }
void variable(const std::string &n, std::function<void(double)> put) { book().var[n] = std::move(put); }
void report(const std::string &n, std::function<std::string()> json) { book().field.push_back({n, std::move(json)}); }
std::string quote(const std::string &s) {
  std::string o = "\"";
  for (char c : s) {
    if (c == '"' || c == '\\') o += '\\';
    if ((unsigned char)c >= 32) o += c;
  }
  return o + "\"";
}
std::string state() {
  std::string o = "{";
  for (auto &f : book().field) o += (o.size() > 1 ? "," : "") + quote(f.first) + ":" + f.second();
  return o + "}";
}

bool perform(const std::string &file) {
  std::string text;
  if (sys::read(file, text, 1 << 20) != sys::READ) {
    fprintf(stderr, "the script %s cannot be read\n", file.c_str());
    return false;
  }
  Book &b = book();
  b.cmd["set"] = [&b](const Args &a) -> std::string {
    const auto q = b.var.find(a.str(0));
    if (q == b.var.end()) {
      std::string all;
      for (auto &v : b.var) all += " " + v.first;
      return "no such variable; there are" + all;
    }
    const double d = a.num(1);
    if (!a.bad) q->second(d);
    return "";
  };
  b.cmd["state"] = [](const Args &) -> std::string {
    printf("%s\n", state().c_str());
    fflush(stdout);
    return "";
  };
  b.cmd["expect"] = [&b](const Args &a) -> std::string {  // expect <field of state> [<|>] <value>: ends the run when it is not so
    const std::string name = a.str(0), how = a.size() > 2 ? a.str(1) : "=", want = a.str(a.size() > 2 ? 2 : 1);
    for (auto &f : b.field) {
      if (f.first != name) continue;
      std::string is = f.second();
      if (is.size() > 1 && is[0] == '"') is = is.substr(1, is.size() - 2);
      const bool ok = how == "<" ? atof(is.c_str()) < atof(want.c_str()) : how == ">" ? atof(is.c_str()) > atof(want.c_str()) : is == want;
      return ok ? "" : name + " is " + is;
    }
    return "no such field";
  };
  int n = 0;
  for (size_t i = 0; i < text.size();) {
    size_t e = text.find('\n', i);
    if (e == std::string::npos) e = text.size();
    std::string l = text.substr(i, e - i);
    i = e + 1;
    n++;
    if (const size_t k = l.find('#'); k != std::string::npos) l.resize(k);
    Args a;
    std::string w;
    for (char c : l + " ")
      if (c == ' ' || c == '\t' || c == '\r') {
        if (!w.empty()) a.v.push_back(w);
        w.clear();
      } else
        w += c;
    if (a.v.empty()) continue;
    const std::string name = a.v[0];
    a.v.erase(a.v.begin());
    if (name == "quit") return true;
    const auto q = b.cmd.find(name);
    std::string bad = q == b.cmd.end() ? "unknown command" : q->second(a);
    if (bad.empty() && a.bad) bad = "a value is missing or no number";
    if (!bad.empty()) {
      fprintf(stderr, "%s:%d: %s: %s\n", file.c_str(), n, l.c_str(), bad.c_str());
      return false;
    }
  }
  return true;
}

bool png(const std::string &file, int w, int h, const uint8_t *px, bool flip, bool alpha) {
  const int n = alpha ? 4 : 3;
  std::vector<uint8_t> q((size_t)w * h * n);
  for (int y = 0; y < h; y++) {
    const uint8_t *s = px + (size_t)(flip ? h - 1 - y : y) * w * 4;
    for (int x = 0; x < w; x++) memcpy(&q[((size_t)y * w + x) * n], s + (size_t)x * 4, (size_t)n);
  }
  std::string o;
  stbi_write_png_to_func([](void *to, void *d, int k) { ((std::string *)to)->append((const char *)d, (size_t)k); }, &o, w, h, n, q.data(), w * n);
  return !o.empty() && save(file, o);
}
bool wav(const std::string &file, int rate, const std::vector<float> &s) {
  std::string o;
  auto put = [&](uint32_t v, int n) {
    for (int i = 0; i < n; i++) o += (char)(v >> (8 * i) & 255);
  };
  const uint32_t n = (uint32_t)(s.size() * 2);
  o += "RIFF";
  put(36 + n, 4);
  o += "WAVEfmt ";
  put(16, 4);
  put(1, 2);
  put(2, 2);
  put((uint32_t)rate, 4);
  put((uint32_t)rate * 4, 4);
  put(4, 2);
  put(16, 2);
  o += "data";
  put(n, 4);
  for (float f : s) put((uint32_t)(int)((f < -1 ? -1 : f > 1 ? 1 : f == f ? f : 0) * 32767), 2);
  return save(file, o);
}
}  // namespace tools
