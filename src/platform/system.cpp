#include "platform/system.h"

#include <SDL3/SDL.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <pwd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace sys {
bool quiet = false;

double now() {
  static const auto t0 = std::chrono::steady_clock::now();
  return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() + 1;  // never 0, which means "not yet" to some
}
void nap(double s) {
  if (s > 0) SDL_DelayPrecise((Uint64)(s * 1e9));
}

void fatal(const std::string &what) {
  fprintf(stderr, "%s\n", what.c_str());
  fflush(stderr);
  if (!quiet) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Gridlock '02", what.c_str(), nullptr);
  std::_Exit(1);  // other threads may be at work: nothing is taken down under them
}

bool folder(const std::string &dir) {
  if (dir.empty()) return false;
  return SDL_CreateDirectory(dir.c_str());
}

bool remove(const std::string &file) { return SDL_RemovePath(file.c_str()); }

#if defined(_WIN32)
static std::wstring wide(const std::string &s) {
  const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
  std::wstring w((size_t)n, 0);
  MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
  return w;
}
void *pages(size_t n) {
  void *p = VirtualAlloc(nullptr, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
  if (!p) fatal("There is not enough memory.");
  return p;
}
void unpage(void *p, size_t) { VirtualFree(p, 0, MEM_RELEASE); }
std::string saveFolder() {
  const wchar_t *w = _wgetenv(L"APPDATA");
  if (!w || !*w) return "";
  const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
  std::string s((size_t)n, 0);
  WideCharToMultiByte(CP_UTF8, 0, w, -1, &s[0], n, nullptr, nullptr);
  s.resize((size_t)n - 1);
  for (char &c : s)
    if (c == '\\') c = '/';
  return s + "/GRIDLOCK 02";
}
// A virus scanner or the search index may hold a file for a moment, just after it was written: that passes.
template <class F>
static bool patient(F &&f) {
  for (int i = 0;; i++) {
    if (f()) return true;
    const DWORD e = GetLastError();
    if (i >= 12 || (e != ERROR_SHARING_VIOLATION && e != ERROR_LOCK_VIOLATION && e != ERROR_ACCESS_DENIED)) return false;
    Sleep(25);
  }
}
Look read(const std::string &file, std::string &out, size_t limit) {
  const std::wstring w = wide(file);
  const DWORD a = GetFileAttributesW(w.c_str());
  if (a == INVALID_FILE_ATTRIBUTES) return NOTHING;
  if (a & FILE_ATTRIBUTE_DIRECTORY) return UNREADABLE;
  HANDLE h = INVALID_HANDLE_VALUE;
  if (!patient([&] {
        h = CreateFileW(w.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
        return h != INVALID_HANDLE_VALUE;
      }))
    return UNREADABLE;
  LARGE_INTEGER n;
  bool ok = GetFileSizeEx(h, &n) && (unsigned long long)n.QuadPart < limit;
  if (ok) {
    DWORD got = 0;
    out.resize((size_t)n.QuadPart);
    ok = out.empty() || ReadFile(h, &out[0], (DWORD)out.size(), &got, nullptr);
    out.resize(got);
  }
  CloseHandle(h);
  return ok ? READ : UNREADABLE;
}
bool write(const std::string &dir, const std::string &name, const std::string &s) {
  if (!folder(dir)) return false;
  const std::wstring to = wide(dir + "/" + name), tmp = to + L"." + std::to_wstring(GetCurrentProcessId());
  const HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (h == INVALID_HANDLE_VALUE) return false;
  DWORD n = 0;
  bool ok = (s.empty() || WriteFile(h, s.data(), (DWORD)s.size(), &n, nullptr)) && n == s.size() && FlushFileBuffers(h);
  ok = CloseHandle(h) && ok && patient([&] { return MoveFileExW(tmp.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0; });
  if (!ok) DeleteFileW(tmp.c_str());
  return ok;
}
bool move(const std::string &from, const std::string &to) { return MoveFileExW(wide(from).c_str(), wide(to).c_str(), MOVEFILE_REPLACE_EXISTING) != 0; }
void console() {
  auto open = [](DWORD id, FILE *f) {  // what is already led into a file or a pipe stays as it is
    const HANDLE h = GetStdHandle(id);
    if (h && h != INVALID_HANDLE_VALUE && GetFileType(h) != FILE_TYPE_UNKNOWN) return;
    if (freopen("CONOUT$", "w", f)) setvbuf(f, nullptr, _IONBF, 0);
  };
  const HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
  if (h && h != INVALID_HANDLE_VALUE && GetFileType(h) != FILE_TYPE_UNKNOWN) return;
  if (!AttachConsole(ATTACH_PARENT_PROCESS)) return;
  open(STD_OUTPUT_HANDLE, stdout);
  open(STD_ERROR_HANDLE, stderr);
}
#else
void *pages(size_t n) {
  void *p = mmap(nullptr, n, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
  if (p == MAP_FAILED) fatal("There is not enough memory.");
  return p;
}
void unpage(void *p, size_t n) { munmap(p, n); }
std::string saveFolder() {
#if !defined(__APPLE__)
  if (const char *x = getenv("XDG_DATA_HOME"); x && *x == '/') return std::string(x) + "/GRIDLOCK 02";
#endif
  const char *h = getenv("HOME");
  if (!h || *h != '/') {
    const passwd *w = getpwuid(getuid());
    h = w ? w->pw_dir : nullptr;
  }
  if (!h || *h != '/') return "";
#if defined(__APPLE__)
  return std::string(h) + "/Library/Application Support/GRIDLOCK 02";
#else
  return std::string(h) + "/.local/share/GRIDLOCK 02";
#endif
}
Look read(const std::string &file, std::string &out, size_t limit) {
  struct stat st;
  if (stat(file.c_str(), &st)) return NOTHING;
  if (!S_ISREG(st.st_mode) || (size_t)st.st_size >= limit) return UNREADABLE;
  FILE *q = fopen(file.c_str(), "rb");
  if (!q) return UNREADABLE;
  out.resize((size_t)st.st_size);
  if (!out.empty()) out.resize(fread(&out[0], 1, out.size(), q));
  fclose(q);
  return READ;
}
bool write(const std::string &dir, const std::string &name, const std::string &s) {
  if (!folder(dir)) return false;
  const std::string to = dir + "/" + name, tmp = to + "." + std::to_string(getpid());
  const int f = ::open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (f < 0) return false;
  size_t n = 0;
  while (n < s.size()) {
    const ssize_t k = ::write(f, s.data() + n, s.size() - n);
    if (k > 0)
      n += (size_t)k;
    else if (k == 0 || errno != EINTR)
      break;
  }
  bool ok = n == s.size() && !fsync(f);
  ok = !close(f) && ok && !rename(tmp.c_str(), to.c_str());
  if (!ok) unlink(tmp.c_str());
  return ok;
}
bool move(const std::string &from, const std::string &to) { return !rename(from.c_str(), to.c_str()); }
void console() {}
#endif
}  // namespace sys
