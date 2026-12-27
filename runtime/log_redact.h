// Links taken out of a log line (log_redact.c): a notice can show a link the log must not keep, as the browser stream's
// (whoever has it takes a free player; logs get shared). Free of the runtime so tests/stream builds it alone.
#pragma once
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// text into out (cap bytes, always terminated) with each "http://..." or "https://..." up to the next space, quote or
// closing bracket replaced by "<link>"; a trailing '.', ',', ';' or ':' after a link stays. Returns out.
char *log_redact_links(const char *text, char *out, size_t cap);

#ifdef __cplusplus
}
#endif
