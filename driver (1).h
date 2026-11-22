#ifndef DRIVER_H
#define DRIVER_H

#define MAX_DRIVERS 100
#define NAME_LEN 50
#define LICENSE_LEN 20
#define ASSIGNED_LEN 20

typedef struct {
    int id;
    char name[NAME_LEN];
    char license_number[LICENSE_LEN];
    char assigned_vehicle_id[ASSIGNED_LEN];
    int is_active;
} Driver;

extern Driver drivers[MAX_DRIVERS];
extern int driver_count;

void load_drivers(void);
void save_drivers(void);
void driver_menu(void);
int driver_is_active(int id);
int driver_is_assigned_to_vehicle(int driver_id, int vehicle_id);
int driver_is_assigned_to_any_vehicle(int vehicle_id);
int driver_assign_to_vehicle(int driver_id, int vehicle_id);
void driver_report(void);

#endif
