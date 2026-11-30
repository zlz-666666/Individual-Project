/* AI-generated learning reference. See AI_ASSISTANCE.md. */
#include "workbench.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static int trailing_space_only(const char *s) {
    while (*s && isspace((unsigned char)*s)) ++s;
    return *s == '\0';
}
int parse_uint(const char *text, unsigned min, unsigned max, unsigned *value) {
    char *end;
    unsigned long n;
    if (!text || !value || min > max) return 0;
    while (isspace((unsigned char)*text)) ++text;
    if (*text == '-' || *text == '\0') return 0;
    errno = 0; n = strtoul(text, &end, 10);
    if (errno || end == text || !trailing_space_only(end) || n < min || n > max) return 0;
    *value = (unsigned)n; return 1;
}
int parse_double(const char *text, double min, double max, double *value) {
    char *end; double n;
    if (!text || !value || !isfinite(min) || !isfinite(max) || min > max) return 0;
    errno = 0; n = strtod(text, &end);
    if (errno || end == text || !trailing_space_only(end) || !isfinite(n) || n < min || n > max) return 0;
    *value = n; return 1;
}
int valid_label(const char *text) {
    size_t i, n;
    if (!text) return 0;
    n = strlen(text);
    if (n == 0 || n >= WB_LABEL_SIZE) return 0;
    for (i=0; i<n; ++i) {
        unsigned char c = (unsigned char)text[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-')) return 0;
    }
    return 1;
}
void inventory_init(Inventory *inv) {
    memset(inv, 0, sizeof(*inv)); inv->next_id = 1;
}
WbStatus inventory_add(Inventory *inv, const char *label, double ohms, unsigned quantity) {
    Resistor *r;
    if (!inv || !valid_label(label) || !isfinite(ohms) || ohms < .001 || ohms > WB_MAX_OHMS ||
        quantity == 0 || quantity > WB_MAX_QUANTITY || inv->next_id == 0 || inv->next_id == UINT_MAX) return WB_INVALID;
    if (inv->count >= WB_CAPACITY) return WB_FULL;
    r = &inv->items[inv->count++]; r->id = inv->next_id++;
    strcpy(r->label, label); r->ohms = ohms; r->quantity = quantity;
    return WB_OK;
}
const Resistor *inventory_find(const Inventory *inv, unsigned id) {
    size_t i;
    if (!inv) return NULL;
    for (i=0; i<inv->count; ++i) if (inv->items[i].id == id) return &inv->items[i];
    return NULL;
}
/* V2: update an existing record without changing its identifier. */
WbStatus inventory_update_quantity(Inventory *inv, unsigned id, unsigned quantity) {
    size_t i;
    if (!inv || quantity == 0 || quantity > WB_MAX_QUANTITY) return WB_INVALID;
    for (i=0; i<inv->count; ++i) {
        if (inv->items[i].id == id) {
            inv->items[i].quantity = quantity;
            return WB_OK;
        }
    }
    return WB_NOT_FOUND;
}
WbStatus inventory_remove(Inventory *inv, unsigned id) {
    size_t i;
    if (!inv) return WB_INVALID;
    for (i=0; i<inv->count; ++i) if (inv->items[i].id == id) {
        memmove(&inv->items[i], &inv->items[i+1], (inv->count-i-1)*sizeof(Resistor));
        --inv->count; return WB_OK;
    }
    return WB_NOT_FOUND;
}
WbStatus inventory_search(const Inventory *inv, double target, double tolerance, size_t *index, double *error) {
    size_t i, best = 0; double best_error = HUGE_VAL;
    if (!inv || !index || !error || !isfinite(target) || target < .001 || target > WB_MAX_OHMS ||
        !isfinite(tolerance) || tolerance < 0 || tolerance > 100) return WB_INVALID;
    for (i=0; i<inv->count; ++i) {
        double e = fabs(inv->items[i].ohms-target)/target*100;
        if (e < best_error) { best_error = e; best = i; }
    }
    if (best_error > tolerance) return WB_NOT_FOUND;
    *index = best; *error = best_error; return WB_OK;
}
WbStatus calculate_network(const double *values, size_t count, double *series, double *parallel) {
    size_t i; double sum = 0, reciprocal = 0;
    if (!values || !series || !parallel || count == 0 || count > WB_CAPACITY) return WB_INVALID;
    for (i=0; i<count; ++i) {
        if (!isfinite(values[i]) || values[i] < .001 || values[i] > WB_MAX_OHMS) return WB_INVALID;
        sum += values[i]; reciprocal += 1/values[i];
    }
    *series = sum; *parallel = 1/reciprocal; return WB_OK;
}
WbStatus calculate_divider(double vin, double top, double bottom, double load, double *ideal, double *loaded) {
    double effective;
    if (!ideal || !loaded || !isfinite(vin) || vin < 0 || vin > 1000 ||
        !isfinite(top) || top < .001 || top > WB_MAX_OHMS ||
        !isfinite(bottom) || bottom < .001 || bottom > WB_MAX_OHMS ||
        !isfinite(load) || load < .001 || load > WB_MAX_OHMS) return WB_INVALID;
    effective = 1/(1/bottom+1/load);
    *ideal = vin*bottom/(top+bottom); *loaded = vin*effective/(top+effective);
    return WB_OK;
}
const char *status_text(WbStatus s) {
    switch (s) {
        case WB_OK: return "OK";
        case WB_INVALID: return "Invalid value or unsupported range.";
        case WB_FULL: return "Inventory capacity reached (64 records).";
        case WB_NOT_FOUND: return "No matching record.";
        case WB_IO: return "File operation failed; current data retained.";
        case WB_FORMAT: return "Invalid file format; current data retained.";
    }
    return "Unknown error.";
}
