// Links taken out of a log line (log_redact.h). The browser stream's link reached the log through the notice that shows
// it (menu_notice logged every notice's text): the maintainer's log of 27/12/2026 had the trycloudflare.com address.
#include "log_redact.h"

#include <string.h>

static int link_start(const char *p) { return !strncmp(p, "https://", 8) || !strncmp(p, "http://", 7); }

static int link_end(char c) { return !c || c == ' ' || c == '"' || c == '\'' || c == ')' || c == ']' || c == '>'; }

char *log_redact_links(const char *text, char *out, size_t cap) {
    if (!cap) return out;
    size_t n = 0;
    for (const char *p = text ? text : ""; *p && n + 1 < cap;) {
        if (!link_start(p)) { out[n++] = *p++; continue; }
        const char *e = p;
        while (!link_end(*e)) e++;
        while (e > p && strchr(".,;:", e[-1])) e--;   // the sentence's punctuation is not the link's
        static const char mark[] = "<link>";
        for (size_t i = 0; mark[i] && n + 1 < cap; i++) out[n++] = mark[i];
        p = e;
    }
    out[n] = 0;
    return out;
}
