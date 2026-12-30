// Replacements for W functions that the GCC runtime (libgcc, libstdc++) pulls in and that do not work on 9x.
//
// On 9x those functions exist in kernel32.dll but do nothing (they return an error). For example, libstdc++
// mutexes are built with CreateSemaphoreW: on 98 they would be broken. Here we define the import pointer
// (__imp__Name@N) that code uses: so the linker takes ours instead of kernel32's. On NT it calls the real W
// function; on 9x, the A one.
//
// Compiled into every binary that links the static runtime (gui.dll and shitty.exe): see the CMake files.
// If a newer GCC imports another W function, tools/check_imports.sh 98 shows it and it gets added here.
#include <windows.h>

namespace {

bool is_nt() { return (GetVersion() & 0x80000000u) == 0; }

// No function-local "static" here: C++ guards its initialization with a mutex, the mutex is built with
// CreateSemaphoreW... which is this very shim, and it hangs. GetProcAddress every time costs nothing.
FARPROC real(const char* name) { return GetProcAddress(GetModuleHandleA("kernel32.dll"), name); }

// For these uses the names are ASCII (runtime DLLs, unnamed semaphores): anything else becomes '?'.
const char* to_a(LPCWSTR w, char* buf, size_t n) {
  if (!w) return nullptr;
  size_t i = 0;
  for (; w[i] && i + 1 < n; ++i) buf[i] = w[i] < 0x80 ? (char)w[i] : '?';
  buf[i] = 0;
  return buf;
}

HANDLE WINAPI shim_CreateSemaphoreW(LPSECURITY_ATTRIBUTES sa, LONG initial, LONG max, LPCWSTR name) {
  if (is_nt()) {
    typedef HANDLE(WINAPI * Fn)(LPSECURITY_ATTRIBUTES, LONG, LONG, LPCWSTR);
    const Fn f = (Fn)(void*)real("CreateSemaphoreW");
    if (f) return f(sa, initial, max, name);
  }
  char buf[MAX_PATH];
  return CreateSemaphoreA(sa, initial, max, to_a(name, buf, sizeof(buf)));
}

HMODULE WINAPI shim_GetModuleHandleW(LPCWSTR name) {
  if (is_nt()) {
    typedef HMODULE(WINAPI * Fn)(LPCWSTR);
    const Fn f = (Fn)(void*)real("GetModuleHandleW");
    if (f) return f(name);
  }
  char buf[MAX_PATH];
  return GetModuleHandleA(to_a(name, buf, sizeof(buf)));
}

HMODULE WINAPI shim_LoadLibraryW(LPCWSTR name) {
  if (is_nt()) {
    typedef HMODULE(WINAPI * Fn)(LPCWSTR);
    const Fn f = (Fn)(void*)real("LoadLibraryW");
    if (f) return f(name);
  }
  char buf[MAX_PATH];
  return LoadLibraryA(to_a(name, buf, sizeof(buf)));
}

}  // namespace

// The import pointers, with the exact name the calling code uses (32-bit stdcall).
extern "C" {
__attribute__((used)) void* shim_imp_CreateSemaphoreW __asm__("__imp__CreateSemaphoreW@16") =
    (void*)&shim_CreateSemaphoreW;
__attribute__((used)) void* shim_imp_GetModuleHandleW __asm__("__imp__GetModuleHandleW@4") =
    (void*)&shim_GetModuleHandleW;
__attribute__((used)) void* shim_imp_LoadLibraryW __asm__("__imp__LoadLibraryW@4") = (void*)&shim_LoadLibraryW;
}
