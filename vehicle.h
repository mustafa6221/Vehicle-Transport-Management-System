#ifndef VEHICLE_H
#define VEHICLE_H

#define MAX_VEHICLES 100
#define MODEL_LEN 50
#define PLATE_LEN 20
#define STATUS_LEN 20
#define FUEL_LEN 20

typedef struct {
    int vehicle_id;
    char model[MODEL_LEN];
    char plate_number[PLATE_LEN];
    char status[STATUS_LEN];
    char fuel_type[FUEL_LEN];
} Vehicle;

extern Vehicle fleet[MAX_VEHICLES];
extern int vehicle_count;

void load_vehicles(void);
void save_vehicles(void);
void vehicle_menu(void);
int vehicle_exists(int id);
int vehicle_is_available(int id);
int vehicle_set_status(int id, const char *status);
int vehicle_delete_is_safe(int id);
void vehicle_report(void);

#endif
