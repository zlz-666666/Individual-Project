/* AI-generated learning reference. See AI_ASSISTANCE.md. */
#include "workbench.h"
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef enum { MENU, ADD, LIST, SEARCH, REMOVE, NETWORK, DIVIDER, SAVE, LOAD, EDIT_QUANTITY, STOCK_NETWORK, QUIT, EXIT } State;
typedef struct { Inventory data; int dirty; const char *path; } App;

/* 1 = complete line, 0 = EOF, -1 = too long. Drain overflow before retry. */
static int read_line(char *buffer, size_t size) {
    int c;
    if (!fgets(buffer,(int)size,stdin)) return 0;
    if (!strchr(buffer,'\n') && !feof(stdin)) {
        while ((c=getchar())!='\n' && c!=EOF) { }
        puts("Input too long. Please try again."); return -1;
    }
    buffer[strcspn(buffer,"\r\n")]='\0'; return 1;
}
static int ask_uint(const char *prompt, unsigned min, unsigned max, unsigned *value) {
    char text[128]; int result;
    for (;;) {
        printf("%s",prompt); fflush(stdout); result=read_line(text,sizeof(text));
        if (result==0) return 0;
        if (result==1 && parse_uint(text,min,max,value)) return 1;
        if (result==1) printf("Invalid integer. Enter %u to %u.\n",min,max);
    }
}
static int ask_double(const char *prompt, double min, double max, double *value) {
    char text[128]; int result;
    for (;;) {
        printf("%s",prompt); fflush(stdout); result=read_line(text,sizeof(text));
        if (result==0) return 0;
        if (result==1 && parse_double(text,min,max,value)) return 1;
        if (result==1) printf("Invalid number. Enter %.6g to %.6g.\n",min,max);
    }
}
static void show_inventory(const Inventory *inv) {
    size_t i; puts("ID   Label                            Ohms          Qty");
    for (i=0; i<inv->count; ++i) {
        const Resistor *r=&inv->items[i];
        printf("%-4u %-31s %12.6g %8u\n",r->id,r->label,r->ohms,r->quantity);
    }
    printf("%zu/%d records\n",inv->count,WB_CAPACITY);
}
static State handle_add(App *app) {
    char label[128]; int result; double ohms; unsigned quantity; WbStatus status;
    if (app->data.count>=WB_CAPACITY) { puts(status_text(WB_FULL)); return MENU; }
    for (;;) {
        printf("Label (1-31 ASCII letters/digits/_/-): "); fflush(stdout);
        result=read_line(label,sizeof(label)); if (!result) return QUIT;
        if (result==1 && valid_label(label)) break;
        if (result==1) puts("Invalid label.");
    }
    if (!ask_double("Resistance (ohms): ",.001,WB_MAX_OHMS,&ohms) ||
        !ask_uint("Quantity: ",1,WB_MAX_QUANTITY,&quantity)) return QUIT;
    status=inventory_add(&app->data,label,ohms,quantity); puts(status_text(status));
    if (status==WB_OK) app->dirty=1;
    return MENU;
}
static State handle_search(App *app) {
    double target,tolerance,error; size_t index; WbStatus status;
    if (!ask_double("Target (ohms): ",.001,WB_MAX_OHMS,&target) ||
        !ask_double("Allowed nominal difference (%): ",0,100,&tolerance)) return QUIT;
    status=inventory_search(&app->data,target,tolerance,&index,&error);
    if (status!=WB_OK) puts(status_text(status));
    else { const Resistor *r=&app->data.items[index];
        printf("Closest: ID %u, %s, %.6g ohms; difference %.3f%%\n",r->id,r->label,r->ohms,error); }
    return MENU;
}
static State handle_remove(App *app) {
    unsigned id; WbStatus status;
    if (!ask_uint("ID to remove: ",1,UINT_MAX-1,&id)) return QUIT;
    status=inventory_remove(&app->data,id); puts(status_text(status));
    if (status==WB_OK) app->dirty=1;
    return MENU;
}
/* V2 implemented feature: change stock quantity for an existing ID. */
static State handle_edit_quantity(App *app) {
    unsigned id, quantity;
    WbStatus status;
    if (!ask_uint("Record ID: ",1,UINT_MAX-1,&id)) return QUIT;
    if (!inventory_find(&app->data,id)) { puts(status_text(WB_NOT_FOUND)); return MENU; }
    if (!ask_uint("New quantity (1-1000000): ",1,WB_MAX_QUANTITY,&quantity)) return QUIT;
    status=inventory_update_quantity(&app->data,id,quantity);
    puts(status_text(status));
    if (status==WB_OK) app->dirty=1;
    return MENU;
}
/* V2 unfinished feature: deliberately no calculation or stock mutation yet. */
static State handle_stock_network(const App *app) {
    (void)app;
    /* TODO(V2-01): accept an array of (record ID, requested quantity) pairs. */
    /* TODO(V2-02): merge repeated IDs and validate total quantities before use. */
    /* TODO(V2-03): call pure network logic and preview the selected components. */
    /* TODO(V2-04): define whether calculations reserve stock; add tests first. */
    puts("Stock-based network calculation is not implemented in V2 yet.");
    puts("No components have been selected or consumed. Use option 5 for manual values.");
    return MENU;
}
static State handle_network(void) {
    double values[WB_CAPACITY],series,parallel; unsigned n,i;
    if (!ask_uint("Number of resistors (1-64): ",1,WB_CAPACITY,&n)) return QUIT;
    for (i=0;i<n;++i) if (!ask_double("Resistance (ohms): ",.001,WB_MAX_OHMS,&values[i])) return QUIT;
    if (calculate_network(values,n,&series,&parallel)==WB_OK)
        printf("Series: %.6g ohms | Parallel: %.6g ohms\n",series,parallel);
    return MENU;
}
static void voltage_bar(const char *label,double voltage,double reference) {
    int i,filled=reference>0?(int)lround(voltage/reference*30):0;
    printf("%-7s [",label); for (i=0;i<30;++i) putchar(i<filled?'#':'.');
    printf("] %.6g V\n",voltage);
}
static State handle_divider(void) {
    double vin,top,bottom,load,ideal,loaded;
    if (!ask_double("Input voltage (0-1000 V): ",0,1000,&vin) ||
        !ask_double("Top resistor (ohms): ",.001,WB_MAX_OHMS,&top) ||
        !ask_double("Bottom resistor (ohms): ",.001,WB_MAX_OHMS,&bottom) ||
        !ask_double("Load resistance (ohms): ",.001,WB_MAX_OHMS,&load)) return QUIT;
    if (calculate_divider(vin,top,bottom,load,&ideal,&loaded)==WB_OK) {
        puts("Output comparison (bar length relative to input):");
        voltage_bar("Ideal",ideal,vin); voltage_bar("Loaded",loaded,vin);
        printf("Load-induced drop: %.3f%%\n",ideal>0?(ideal-loaded)/ideal*100:0);
    }
    return MENU;
}
static State menu(const App *app) {
    unsigned choice;
    printf("\nResistor Workbench V2 WIP%s\n",app->dirty?" [unsaved changes]":"");
    puts("1 Add stock\n2 List stock\n3 Find closest nominal value\n4 Remove record");
    puts("5 Series / parallel calculator\n6 Loaded voltage divider\n7 Save\n8 Load\n9 Edit stock quantity\n10 Stock-based network [TODO]\n0 Quit");
    if (!ask_uint("Choice: ",0,10,&choice)) return QUIT;
    switch (choice) {
        case 1:return ADD; case 2:return LIST; case 3:return SEARCH; case 4:return REMOVE;
        case 5:return NETWORK; case 6:return DIVIDER; case 7:return SAVE; case 8:return LOAD;
        case 9:return EDIT_QUANTITY; case 10:return STOCK_NETWORK;
        default:return QUIT;
    }
}
int main(int argc,char **argv) {
    App app; State state=MENU; unsigned choice; WbStatus status; int exit_code=0;
    if (argc>2) { fprintf(stderr,"Usage: %s [inventory-file]\n",argv[0]); return 2; }
    inventory_init(&app.data); app.dirty=0; app.path=argc==2?argv[1]:"inventory.csv";
    puts("AI-assisted V2 development snapshot created on 30 November 2026.");
    puts("Option 10 is unfinished. This is a new branch, not a historical milestone.");
    printf("Data file: %s (choose Load to read an existing file)\n",app.path);
    while (state!=EXIT) {
        switch (state) {
            case MENU: state=menu(&app); break;
            case ADD: state=handle_add(&app); break;
            case LIST: show_inventory(&app.data); state=MENU; break;
            case SEARCH: state=handle_search(&app); break;
            case REMOVE: state=handle_remove(&app); break;
            case NETWORK: state=handle_network(); break;
            case EDIT_QUANTITY: state=handle_edit_quantity(&app); break;
            case STOCK_NETWORK: state=handle_stock_network(&app); break;
            case DIVIDER: state=handle_divider(); break;
            case SAVE:
                status=inventory_save(&app.data,app.path); puts(status_text(status));
                if (status==WB_OK) app.dirty=0;
                state=MENU; break;
            case LOAD:
                if (app.dirty) {
                    if (!ask_uint("Replace unsaved data? 1 Yes / 0 No: ",0,1,&choice)) { state=QUIT; break; }
                    if (!choice) { state=MENU; break; }
                }
                status=inventory_load(&app.data,app.path); puts(status_text(status));
                if (status==WB_OK) app.dirty=0;
                state=MENU; break;
            case QUIT:
                if (!app.dirty) { state=EXIT; break; }
                if (!ask_uint("Unsaved data: 1 Save and quit / 2 Discard / 0 Cancel: ",0,2,&choice)) {
                    status=inventory_save(&app.data,app.path);
                    if (status!=WB_OK) { fprintf(stderr,"EOF: %s\n",status_text(status)); exit_code=1; }
                    else puts("EOF: changes saved.");
                    state=EXIT; break;
                }
                if (choice==0) state=MENU;
                else if (choice==2) state=EXIT;
                else {
                    status=inventory_save(&app.data,app.path); puts(status_text(status));
                    state=status==WB_OK?EXIT:MENU;
                }
                break;
            case EXIT: break;
        }
    }
    puts("Goodbye."); return exit_code;
}
