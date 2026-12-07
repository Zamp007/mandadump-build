// MandaDump: dumps the IL2CPP class/field/method layout of MandaBusca at runtime
// (Unity 6000.6.7f1 UnityFramework, global-metadata version 108, which Il2CppDumper
// 6.7.46 rejects). Resolves everything through the il2cpp_* exports of UnityFramework,
// so no static offsets are used. Output: <app sandbox>/Documents/dump.cs and dump_log.txt.
#include <dlfcn.h>
#include <mach-o/dyld.h>
#include <mach-o/loader.h>
#include <pthread.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {

struct Il2CppDomain; struct Il2CppAssembly; struct Il2CppImage; struct Il2CppClass;
struct Il2CppType; struct FieldInfo; struct MethodInfo; struct Il2CppThread;

// Static-class flag etc. from the ECMA/il2cpp public metadata flags.
constexpr uint32_t kTypeAttrVisibilityMask = 0x7;
constexpr uint32_t kTypeAttrInterface = 0x20;
constexpr uint32_t kTypeAttrAbstract = 0x80;
constexpr uint32_t kTypeAttrSealed = 0x100;
constexpr uint32_t kFieldAttrAccessMask = 0x7;
constexpr uint32_t kFieldAttrStatic = 0x10;
constexpr uint32_t kFieldAttrLiteral = 0x40;
constexpr uint32_t kMethodAttrAccessMask = 0x7;
constexpr uint32_t kMethodAttrStatic = 0x10;
constexpr uint32_t kMethodAttrVirtual = 0x40;
constexpr uint32_t kMethodAttrAbstract = 0x400;

template <class F> struct Api { F fn = nullptr; };

struct Il2Cpp {
  void* handle = nullptr;
  Il2CppDomain* (*domain_get)() = nullptr;
  const Il2CppAssembly** (*domain_get_assemblies)(const Il2CppDomain*, size_t*) = nullptr;
  const Il2CppImage* (*assembly_get_image)(const Il2CppAssembly*) = nullptr;
  const char* (*image_get_name)(const Il2CppImage*) = nullptr;
  size_t (*image_get_class_count)(const Il2CppImage*) = nullptr;
  const Il2CppClass* (*image_get_class)(const Il2CppImage*, size_t) = nullptr;
  const char* (*class_get_name)(Il2CppClass*) = nullptr;
  const char* (*class_get_namespace)(Il2CppClass*) = nullptr;
  Il2CppClass* (*class_get_parent)(Il2CppClass*) = nullptr;
  Il2CppClass* (*class_get_declaring_type)(Il2CppClass*) = nullptr;
  FieldInfo* (*class_get_fields)(Il2CppClass*, void**) = nullptr;
  const MethodInfo* (*class_get_methods)(Il2CppClass*, void**) = nullptr;
  int (*class_get_flags)(const Il2CppClass*) = nullptr;
  bool (*class_is_enum)(const Il2CppClass*) = nullptr;
  const char* (*field_get_name)(FieldInfo*) = nullptr;
  size_t (*field_get_offset)(FieldInfo*) = nullptr;
  const Il2CppType* (*field_get_type)(FieldInfo*) = nullptr;
  int (*field_get_flags)(FieldInfo*) = nullptr;
  char* (*type_get_name)(const Il2CppType*) = nullptr;
  const char* (*method_get_name)(const MethodInfo*) = nullptr;
  uint32_t (*method_get_flags)(const MethodInfo*, uint32_t*) = nullptr;
  uint32_t (*method_get_param_count)(const MethodInfo*) = nullptr;
  const Il2CppType* (*method_get_param)(const MethodInfo*, uint32_t) = nullptr;
  const Il2CppType* (*method_get_return_type)(const MethodInfo*) = nullptr;
  Il2CppThread* (*thread_attach)(Il2CppDomain*) = nullptr;
  void (*free_)(void*) = nullptr;
};

Il2Cpp g;
FILE* g_log = nullptr;

void Log(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void Log(const char* fmt, ...) {
  if (!g_log) return;
  va_list ap; va_start(ap, fmt);
  vfprintf(g_log, fmt, ap);
  va_end(ap);
  fputc('\n', g_log);
  fflush(g_log);
}

std::string DocumentsPath(const char* file) {
  const char* home = getenv("HOME");
  std::string p = home ? home : "/tmp";
  p += "/Documents/";
  p += file;
  return p;
}

template <class T> bool Bind(T& slot, const char* name) {
  slot = reinterpret_cast<T>(dlsym(g.handle, name));
  if (!slot) Log("missing export: %s", name);
  return slot != nullptr;
}

bool ResolveApi() {
  // UnityFramework is already loaded by the app; RTLD_NOLOAD must find it by image path.
  const uint32_t count = _dyld_image_count();
  for (uint32_t i = 0; i < count; ++i) {
    const char* name = _dyld_get_image_name(i);
    if (name && strstr(name, "UnityFramework.framework/UnityFramework")) {
      g.handle = dlopen(name, RTLD_NOLOAD | RTLD_NOW);
      Log("UnityFramework image: %s (dyld index %u)", name, i);
      break;
    }
  }
  if (!g.handle) return false;
  bool ok = true;
  ok &= Bind(g.domain_get, "il2cpp_domain_get");
  ok &= Bind(g.domain_get_assemblies, "il2cpp_domain_get_assemblies");
  ok &= Bind(g.assembly_get_image, "il2cpp_assembly_get_image");
  ok &= Bind(g.image_get_name, "il2cpp_image_get_name");
  ok &= Bind(g.image_get_class_count, "il2cpp_image_get_class_count");
  ok &= Bind(g.image_get_class, "il2cpp_image_get_class");
  ok &= Bind(g.class_get_name, "il2cpp_class_get_name");
  ok &= Bind(g.class_get_namespace, "il2cpp_class_get_namespace");
  ok &= Bind(g.class_get_parent, "il2cpp_class_get_parent");
  ok &= Bind(g.class_get_declaring_type, "il2cpp_class_get_declaring_type");
  ok &= Bind(g.class_get_fields, "il2cpp_class_get_fields");
  ok &= Bind(g.class_get_methods, "il2cpp_class_get_methods");
  ok &= Bind(g.class_get_flags, "il2cpp_class_get_flags");
  ok &= Bind(g.class_is_enum, "il2cpp_class_is_enum");
  ok &= Bind(g.field_get_name, "il2cpp_field_get_name");
  ok &= Bind(g.field_get_offset, "il2cpp_field_get_offset");
  ok &= Bind(g.field_get_type, "il2cpp_field_get_type");
  ok &= Bind(g.field_get_flags, "il2cpp_field_get_flags");
  ok &= Bind(g.type_get_name, "il2cpp_type_get_name");
  ok &= Bind(g.method_get_name, "il2cpp_method_get_name");
  ok &= Bind(g.method_get_flags, "il2cpp_method_get_flags");
  ok &= Bind(g.method_get_param_count, "il2cpp_method_get_param_count");
  ok &= Bind(g.method_get_param, "il2cpp_method_get_param");
  ok &= Bind(g.method_get_return_type, "il2cpp_method_get_return_type");
  ok &= Bind(g.thread_attach, "il2cpp_thread_attach");
  ok &= Bind(g.free_, "il2cpp_free");
  return ok;
}

struct ModuleRange { uintptr_t base = 0; uintptr_t end = 0; };

ModuleRange FindUnityFrameworkRange() {
  ModuleRange r;
  Dl_info info{};
  if (!dladdr(reinterpret_cast<void*>(g.domain_get), &info) || !info.dli_fbase) return r;
  r.base = reinterpret_cast<uintptr_t>(info.dli_fbase);
  const uint32_t count = _dyld_image_count();
  for (uint32_t i = 0; i < count; ++i) {
    if (reinterpret_cast<uintptr_t>(_dyld_get_image_header(i)) != r.base) continue;
    const auto* mh = reinterpret_cast<const struct mach_header_64*>(_dyld_get_image_header(i));
    const uint8_t* p = reinterpret_cast<const uint8_t*>(mh) + sizeof(*mh);
    uintptr_t slide = static_cast<uintptr_t>(_dyld_get_image_vmaddr_slide(i));
    uintptr_t hi = 0;
    for (uint32_t c = 0; c < mh->ncmds; ++c) {
      const auto* lc = reinterpret_cast<const struct load_command*>(p);
      if (lc->cmd == LC_SEGMENT_64) {
        const auto* seg = reinterpret_cast<const struct segment_command_64*>(p);
        if (strcmp(seg->segname, "__PAGEZERO") != 0) {
          uintptr_t e = static_cast<uintptr_t>(seg->vmaddr + seg->vmsize) + slide;
          if (e > hi) hi = e;
        }
      }
      p += lc->cmdsize;
    }
    r.end = hi;
    break;
  }
  return r;
}

std::string TypeName(const Il2CppType* t) {
  if (!t) return "?";
  char* n = g.type_get_name(t);
  if (!n) return "?";
  std::string s = n;
  if (g.free_) g.free_(n);
  return s;
}

const char* Access(uint32_t a) {
  switch (a) {
    case 1: return "private";
    case 2: return "private protected";
    case 3: return "internal";
    case 4: return "protected";
    case 5: return "protected internal";
    case 6: return "public";
    default: return "";
  }
}

// MethodInfo begins with `Il2CppMethodPointer methodPointer` in every il2cpp runtime
// layout known to me, but this has NOT been confirmed for 6000.6.7f1. The value is only
// printed when it falls inside UnityFramework; anything else prints as RVA 0x0 plus a note.
uintptr_t MethodPointer(const MethodInfo* m, const ModuleRange& mod) {
  uintptr_t p = *reinterpret_cast<const uintptr_t*>(m);
  if (p >= mod.base && p < mod.end) return p;
  return 0;
}

void DumpClass(FILE* out, Il2CppClass* k, const ModuleRange& mod) {
  const char* ns = g.class_get_namespace(k);
  const char* nm = g.class_get_name(k);
  const int flags = g.class_get_flags(k);
  const bool isEnum = g.class_is_enum(k);
  const bool isIface = (flags & kTypeAttrInterface) != 0;
  Il2CppClass* parent = g.class_get_parent(k);
  Il2CppClass* outer = g.class_get_declaring_type(k);

  fprintf(out, "\n// Namespace: %s\n", ns ? ns : "");
  if (outer) fprintf(out, "// Declared in: %s\n", g.class_get_name(outer));
  fprintf(out, "%s%s%s %s %s", ((flags & kTypeAttrVisibilityMask) == 1 || (flags & kTypeAttrVisibilityMask) == 0) ? "" : "public ",
          (flags & kTypeAttrAbstract) && !isIface ? "abstract " : "",
          (flags & kTypeAttrSealed) && !isEnum ? "sealed " : "",
          isEnum ? "enum" : isIface ? "interface" : "class", nm ? nm : "?");
  if (parent && !isEnum) fprintf(out, " : %s", g.class_get_name(parent));
  fprintf(out, "\n{\n");

  void* it = nullptr;
  fprintf(out, "\t// Fields\n");
  while (FieldInfo* f = g.class_get_fields(k, &it)) {
    const int ff = g.field_get_flags(f);
    const bool isStatic = (ff & kFieldAttrStatic) != 0;
    const bool isConst = (ff & kFieldAttrLiteral) != 0;
    fprintf(out, "\t%s %s%s%s %s; // 0x%zX%s\n", Access(ff & kFieldAttrAccessMask),
            isConst ? "const " : "", isStatic ? "static " : "",
            TypeName(g.field_get_type(f)).c_str(), g.field_get_name(f),
            g.field_get_offset(f), isStatic ? " (static storage offset, not instance offset)" : "");
  }

  it = nullptr;
  fprintf(out, "\n\t// Methods\n");
  while (const MethodInfo* m = g.class_get_methods(k, &it)) {
    uint32_t iflags = 0;
    const uint32_t mf = g.method_get_flags(m, &iflags);
    const uintptr_t ptr = MethodPointer(m, mod);
    fprintf(out, "\t// RVA: 0x%zX\n", ptr ? static_cast<size_t>(ptr - mod.base) : static_cast<size_t>(0));
    fprintf(out, "\t%s %s%s%s %s(", Access(mf & kMethodAttrAccessMask),
            (mf & kMethodAttrStatic) ? "static " : "",
            (mf & kMethodAttrAbstract) ? "abstract " : ((mf & kMethodAttrVirtual) ? "virtual " : ""),
            TypeName(g.method_get_return_type(m)).c_str(), g.method_get_name(m));
    const uint32_t pc = g.method_get_param_count(m);
    for (uint32_t i = 0; i < pc && i < 64; ++i)
      fprintf(out, "%s%s arg%u", i ? ", " : "", TypeName(g.method_get_param(m, i)).c_str(), i);
    fprintf(out, ") { }%s\n", ptr ? "" : " // pointer unavailable (abstract, generic, or layout unverified)");
  }
  fprintf(out, "}\n");
}

void* DumpThread(void*) {
  g_log = fopen(DocumentsPath("dump_log.txt").c_str(), "w");
  Log("MandaDump started");
  // Wait until UnityFramework is loaded and the IL2CPP runtime has a domain with the game assembly.
  for (int i = 0; i < 240; ++i) {
    if (ResolveApi() == true) break;
    g.handle = nullptr;
    sleep(1);
  }
  if (!g.handle || !g.domain_get) { Log("il2cpp exports not resolved; aborting"); return nullptr; }

  Il2CppDomain* domain = nullptr;
  const Il2CppAssembly** asms = nullptr;
  size_t asmCount = 0;
  bool ready = false;
  for (int i = 0; i < 240 && !ready; ++i) {
    domain = g.domain_get();
    if (domain) {
      asmCount = 0;
      asms = g.domain_get_assemblies(domain, &asmCount);
      for (size_t a = 0; asms && a < asmCount; ++a) {
        const char* n = g.image_get_name(g.assembly_get_image(asms[a]));
        if (n && strstr(n, "Assembly-CSharp")) { ready = true; break; }
      }
    }
    if (!ready) sleep(1);
  }
  if (!ready) { Log("Assembly-CSharp not found after 240 s (assemblies=%zu); aborting", asmCount); return nullptr; }
  sleep(5);  // let the runtime finish its own startup before we walk metadata
  g.thread_attach(domain);

  const ModuleRange mod = FindUnityFrameworkRange();
  Log("UnityFramework runtime range: 0x%zX - 0x%zX (RVAs below are relative to base)",
      static_cast<size_t>(mod.base), static_cast<size_t>(mod.end));
  if (!mod.base || mod.end <= mod.base) { Log("could not determine module range; aborting"); return nullptr; }

  FILE* out = fopen(DocumentsPath("dump.cs").c_str(), "w");
  if (!out) { Log("cannot open dump.cs"); return nullptr; }
  fprintf(out, "// MandaDump runtime dump. Base-relative RVAs are relative to UnityFramework.\n");
  fprintf(out, "// Field offsets are il2cpp instance offsets (include the 0x10 object header for reference types).\n");

  size_t classTotal = 0;
  for (size_t a = 0; a < asmCount; ++a) {
    const Il2CppImage* img = g.assembly_get_image(asms[a]);
    const size_t n = g.image_get_class_count(img);
    fprintf(out, "\n// ===== Image: %s (%zu classes) =====\n", g.image_get_name(img), n);
    if (n > 200000) { Log("implausible class count %zu for %s; skipped", n, g.image_get_name(img)); continue; }
    for (size_t c = 0; c < n; ++c) {
      auto* k = const_cast<Il2CppClass*>(g.image_get_class(img, c));
      if (!k) continue;
      DumpClass(out, k, mod);
      ++classTotal;
    }
  }
  fclose(out);
  Log("done: %zu assemblies, %zu classes written to Documents/dump.cs", asmCount, classTotal);
  fclose(g_log); g_log = nullptr;
  return nullptr;
}

}  // namespace

__attribute__((constructor)) static void MandaDumpInit() {
  pthread_t t;
  if (pthread_create(&t, nullptr, DumpThread, nullptr) == 0) pthread_detach(t);
}
