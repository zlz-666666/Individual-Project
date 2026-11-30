/* AI-generated learning reference. See AI_ASSISTANCE.md. */
#include "workbench.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

/* Record format: id,label,ohms,quantity. Labels deliberately exclude commas. */
static int read_record_line(FILE *file, char *line, size_t size) {
    if (!fgets(line, (int)size, file)) return ferror(file) ? -1 : 0;
    if (!strchr(line, '\n') && !feof(file)) return -1;
    line[strcspn(line, "\r\n")] = '\0'; return 1;
}
WbStatus inventory_save(const Inventory *inv, const char *path) {
    FILE *file; size_t i;
    char tmp[512], backup[512]; int had_old = 0;
    if (!inv || !path || !*path || strlen(path) > 500) return WB_INVALID;
    snprintf(tmp, sizeof(tmp), "%s.tmp", path); snprintf(backup, sizeof(backup), "%s.bak", path);
    /* Do not overwrite an unexamined recovery file from an interrupted save. */
    file = fopen(tmp,"r"); if (file) { fclose(file); return WB_IO; }
    file = fopen(backup,"r"); if (file) { fclose(file); return WB_IO; }
    file = fopen(tmp,"w"); if (!file) return WB_IO;
    if (fprintf(file,"WB1,%u\n",inv->next_id) < 0) goto failed_write;
    for (i=0; i<inv->count; ++i) {
        const Resistor *r = &inv->items[i];
        if (fprintf(file,"%u,%s,%.17g,%u\n",r->id,r->label,r->ohms,r->quantity)<0) goto failed_write;
    }
    if (fclose(file) != 0) { remove(tmp); return WB_IO; }
    file = fopen(path,"r");
    if (file) { fclose(file); if (rename(path,backup)!=0) { remove(tmp); return WB_IO; } had_old=1; }
    if (rename(tmp,path)!=0) {
        if (had_old && rename(backup,path)!=0) return WB_IO;
        remove(tmp); return WB_IO;
    }
    if (had_old && remove(backup)!=0) return WB_IO;
    return WB_OK;
failed_write:
    fclose(file); remove(tmp); return WB_IO;
}
WbStatus inventory_load(Inventory *inv, const char *path) {
    FILE *file; Inventory temp; char line[256], *tokens[4], *cursor;
    unsigned next, id, quantity; double ohms; int state; size_t i;
    if (!inv || !path || !*path) return WB_INVALID;
    file = fopen(path,"r"); if (!file) return WB_IO;
    inventory_init(&temp);
    if (read_record_line(file,line,sizeof(line))!=1 || strncmp(line,"WB1,",4)!=0 ||
        !parse_uint(line+4,1,UINT_MAX,&next)) goto invalid;
    while ((state=read_record_line(file,line,sizeof(line))) == 1) {
        cursor=line;
        for (i=0; i<4; ++i) {
            tokens[i]=cursor;
            if (i<3) { cursor=strchr(cursor,','); if (!cursor) goto invalid; *cursor++='\0'; }
        }
        if (strchr(tokens[3],',') || !parse_uint(tokens[0],1,UINT_MAX-1,&id) ||
            !parse_double(tokens[2],.001,WB_MAX_OHMS,&ohms) ||
            !parse_uint(tokens[3],1,WB_MAX_QUANTITY,&quantity) || inventory_find(&temp,id) || id>=next ||
            inventory_add(&temp,tokens[1],ohms,quantity)!=WB_OK) goto invalid;
        temp.items[temp.count-1].id=id;
    }
    if (state<0) goto invalid;
    if (fclose(file)!=0) return WB_IO;
    temp.next_id=next; *inv=temp; return WB_OK;
invalid:
    fclose(file); return WB_FORMAT;
}
