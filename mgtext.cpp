#include "mgtext.h"

// Every language of every text, measured while compiling.
struct MgLine { const char *s[LANG_COUNT]; };
static constexpr int len(const char *s) { return *s ? 1 + len(s + 1) : 0; }
static constexpr bool fits(int most, const char *a, const char *b, const char *c, const char *d,
                           const char *e, const char *f) {
  return len(a) <= most && len(b) <= most && len(c) <= most && len(d) <= most &&
         len(e) <= most && len(f) <= most;
}
#define X(id, most, ...) static_assert(fits(most, __VA_ARGS__), "MT_" #id " is too long in one language");
MG_TEXTS(X)
#undef X

static const MgLine LINES[MT_COUNT] = {
#define X(id, most, ...) { { __VA_ARGS__ } },
  MG_TEXTS(X)
#undef X
};
const char *mgT(MgText t) { return LINES[t].s[gLang]; }
