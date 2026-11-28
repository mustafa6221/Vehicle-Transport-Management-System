#ifndef TRIP_H
#define TRIP_H

#define MAX_TRIPS 100
#define PLACE_LEN 50
#define DATE_LEN 20
#define TRIP_STATUS_LEN 20

typedef struct {
    int tripID;
    int vehicleID;
    int driverID;
    char source[PLACE_LEN];
    char destination[PLACE_LEN];
    char date[DATE_LEN];
    char status[TRIP_STATUS_LEN];
} Trip;

extern Trip trips[MAX_TRIPS];
extern int tripCount;

void load_trips(void);
void save_trips(void);
void trip_menu(void);
int trip_has_active_vehicle(int vehicle_id);
int trip_has_active_driver(int driver_id);
int trip_vehicle_is_in_use(int vehicle_id);
void trip_report(void);

#endif
