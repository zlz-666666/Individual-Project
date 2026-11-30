/* AI-generated learning reference. See AI_ASSISTANCE.md. */
#ifndef WORKBENCH_H
#define WORKBENCH_H
#include <stddef.h>
#define WB_CAPACITY 64
#define WB_LABEL_SIZE 32
#define WB_MAX_OHMS 1000000000.0
#define WB_MAX_QUANTITY 1000000u

typedef struct { unsigned id; char label[WB_LABEL_SIZE]; double ohms; unsigned quantity; } Resistor;
typedef struct { Resistor items[WB_CAPACITY]; size_t count; unsigned next_id; } Inventory;
typedef enum { WB_OK, WB_INVALID, WB_FULL, WB_NOT_FOUND, WB_IO, WB_FORMAT } WbStatus;

void inventory_init(Inventory *inv);
int valid_label(const char *text);
int parse_uint(const char *text, unsigned min, unsigned max, unsigned *value);
int parse_double(const char *text, double min, double max, double *value);
WbStatus inventory_add(Inventory *inv, const char *label, double ohms, unsigned quantity);
const Resistor *inventory_find(const Inventory *inv, unsigned id);
WbStatus inventory_update_quantity(Inventory *inv, unsigned id, unsigned quantity);
WbStatus inventory_remove(Inventory *inv, unsigned id);
WbStatus inventory_search(const Inventory *inv, double target, double tolerance, size_t *index, double *error);
WbStatus calculate_network(const double *values, size_t count, double *series, double *parallel);
WbStatus calculate_divider(double vin, double top, double bottom, double load, double *ideal, double *loaded);
WbStatus inventory_save(const Inventory *inv, const char *path);
WbStatus inventory_load(Inventory *inv, const char *path);
const char *status_text(WbStatus status);
#endif
