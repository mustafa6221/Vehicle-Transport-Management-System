#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "trip.h"
#include "vehicle.h"
#include "driver.h"

Trip trips[MAX_TRIPS];
int tripCount = 0;

static void read_line(const char *prompt, char *out, int size)
{
    int ch;
    printf("%s", prompt);
    if (fgets(out, size, stdin) == NULL) { out[0] = '\0'; return; }
    if (strchr(out, '\n') == NULL) while ((ch = getchar()) != '\n' && ch != EOF) {}
    out[strcspn(out, "\n")] = '\0';
}

static int read_int(const char *prompt, int *value)
{
    char line[80], extra;
    read_line(prompt, line, sizeof line);
    return sscanf(line, " %d %c", value, &extra) == 1;
}

static int find_trip(int id)
{
    int i;
    for (i = 0; i < tripCount; i++) if (trips[i].tripID == id) return i;
    return -1;
}

static int is_active_status(const char *status)
{
    return strcmp(status, "Planned") == 0 || strcmp(status, "In Progress") == 0;
}

int trip_has_active_vehicle(int vehicle_id)
{
    int i;
    for (i = 0; i < tripCount; i++)
        if (trips[i].vehicleID == vehicle_id && is_active_status(trips[i].status)) return 1;
    return 0;
}

int trip_has_active_driver(int driver_id)
{
    int i;
    for (i = 0; i < tripCount; i++)
        if (trips[i].driverID == driver_id && is_active_status(trips[i].status)) return 1;
    return 0;
}

int trip_vehicle_is_in_use(int vehicle_id)
{
    int i;
    for (i = 0; i < tripCount; i++)
        if (trips[i].vehicleID == vehicle_id && strcmp(trips[i].status, "In Progress") == 0) return 1;
    return 0;
}

void load_trips(void)
{
    FILE *fp = fopen("trips.txt", "r");
    char line[256];
    tripCount = 0;
    if (!fp) return;
    while (tripCount < MAX_TRIPS && fgets(line, sizeof line, fp)) {
        Trip t;
        if (sscanf(line, "%d|%d|%d|%49[^|]|%49[^|]|%19[^|]|%19[^\n]", &t.tripID, &t.vehicleID, &t.driverID, t.source, t.destination, t.date, t.status) == 7)
            trips[tripCount++] = t;
    }
    fclose(fp);
}

void save_trips(void)
{
    FILE *fp = fopen("trips.txt", "w");
    int i;
    if (!fp) { printf("Error: could not save trips.txt.\n"); return; }
    for (i = 0; i < tripCount; i++)
        fprintf(fp, "%d|%d|%d|%s|%s|%s|%s\n", trips[i].tripID, trips[i].vehicleID, trips[i].driverID, trips[i].source, trips[i].destination, trips[i].date, trips[i].status);
    fclose(fp);
}

static int valid_date(const char *date)
{
    int d, m, y;
    char extra;
    if (sscanf(date, "%d/%d/%d%c", &d, &m, &y, &extra) != 3) return 0;
    if (y < 2000 || m < 1 || m > 12 || d < 1) return 0;
    if (m == 2) return d <= ((y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) ? 29 : 28);
    if (m == 4 || m == 6 || m == 9 || m == 11) return d <= 30;
    return d <= 31;
}

static void create_trip(void)
{
    Trip t;
    if (tripCount >= MAX_TRIPS) { printf("Trip storage is full.\n"); return; }
    if (!read_int("Enter new Trip ID: ", &t.tripID) || t.tripID <= 0 || find_trip(t.tripID) >= 0) { printf("Trip ID must be positive and unique.\n"); return; }
    if (!read_int("Enter Vehicle ID: ", &t.vehicleID) || !vehicle_exists(t.vehicleID)) { printf("Vehicle does not exist.\n"); return; }
    if (!vehicle_is_available(t.vehicleID)) { printf("Vehicle is not available.\n"); return; }
    if (!read_int("Enter Driver ID: ", &t.driverID) || !driver_is_active(t.driverID)) { printf("Active driver does not exist.\n"); return; }
    if (!driver_is_assigned_to_vehicle(t.driverID, t.vehicleID)) { printf("Assign this driver to the selected vehicle before creating the trip.\n"); return; }
    if (trip_has_active_vehicle(t.vehicleID) || trip_has_active_driver(t.driverID)) { printf("Vehicle or driver already has a planned/in-progress trip.\n"); return; }
    read_line("Enter Source: ", t.source, sizeof t.source);
    read_line("Enter Destination: ", t.destination, sizeof t.destination);
    read_line("Enter Date (DD/MM/YYYY): ", t.date, sizeof t.date);
    if (!t.source[0] || !t.destination[0] || !valid_date(t.date)) { printf("Source, destination, or date is invalid. Use DD/MM/YYYY.\n"); return; }
    strcpy(t.status, "Planned");
    trips[tripCount++] = t;
    save_trips();
    printf("Trip created successfully. Initial status: Planned.\n");
}

static void view_trip_history(void)
{
    int i;
    if (!tripCount) { printf("No trip records available.\n"); return; }
    for (i = 0; i < tripCount; i++)
        printf("\nTrip ID: %d\nVehicle ID: %d\nDriver ID: %d\nSource: %s\nDestination: %s\nDate: %s\nStatus: %s\n",
               trips[i].tripID, trips[i].vehicleID, trips[i].driverID, trips[i].source, trips[i].destination, trips[i].date, trips[i].status);
}

static void search_trip(void)
{
    int id, i;
    if (!read_int("Enter Trip ID to search: ", &id)) { printf("Invalid ID.\n"); return; }
    i = find_trip(id);
    if (i < 0) { printf("Trip not found.\n"); return; }
    printf("Trip ID: %d\nVehicle ID: %d\nDriver ID: %d\nSource: %s\nDestination: %s\nDate: %s\nStatus: %s\n",
           trips[i].tripID, trips[i].vehicleID, trips[i].driverID, trips[i].source, trips[i].destination, trips[i].date, trips[i].status);
}

static void update_trip_status(void)
{
    int id, i, choice, j;
    char new_status[TRIP_STATUS_LEN];
    if (!read_int("Enter Trip ID to update: ", &id)) { printf("Invalid ID.\n"); return; }
    i = find_trip(id);
    if (i < 0) { printf("Trip not found.\n"); return; }
    printf("1. Planned\n2. In Progress\n3. Completed\n4. Cancelled\n");
    if (!read_int("Choose new status: ", &choice)) { printf("Invalid choice.\n"); return; }
    switch (choice) {
        case 1: strcpy(new_status, "Planned"); break;
        case 2: strcpy(new_status, "In Progress"); break;
        case 3: strcpy(new_status, "Completed"); break;
        case 4: strcpy(new_status, "Cancelled"); break;
        default: printf("Invalid status choice.\n"); return;
    }
    if (is_active_status(new_status)) {
        if (!vehicle_exists(trips[i].vehicleID) || !driver_is_active(trips[i].driverID) ||
            !driver_is_assigned_to_vehicle(trips[i].driverID, trips[i].vehicleID)) {
            printf("Cannot activate this trip: vehicle/driver/assignment is no longer valid.\n"); return;
        }
        for (j = 0; j < tripCount; j++) if (j != i && is_active_status(trips[j].status) &&
            (trips[j].vehicleID == trips[i].vehicleID || trips[j].driverID == trips[i].driverID)) {
            printf("Cannot activate: vehicle or driver is already booked on another active trip.\n"); return;
        }
    }
    strcpy(trips[i].status, new_status);
    if (strcmp(new_status, "In Progress") == 0) vehicle_set_status(trips[i].vehicleID, "In Use");
    else if (strcmp(new_status, "Completed") == 0 || strcmp(new_status, "Cancelled") == 0) {
        if (vehicle_exists(trips[i].vehicleID) && !trip_vehicle_is_in_use(trips[i].vehicleID))
            vehicle_set_status(trips[i].vehicleID, "Available");
    } else if (strcmp(new_status, "Planned") == 0 && vehicle_exists(trips[i].vehicleID)) {
        if (!trip_vehicle_is_in_use(trips[i].vehicleID)) vehicle_set_status(trips[i].vehicleID, "Available");
    }
    save_trips();
    printf("Trip status updated to %s.\n", new_status);
}

void trip_report(void)
{
    int i, planned = 0, progress = 0, completed = 0, cancelled = 0;
    for (i = 0; i < tripCount; i++) {
        if (strcmp(trips[i].status, "Planned") == 0) planned++;
        else if (strcmp(trips[i].status, "In Progress") == 0) progress++;
        else if (strcmp(trips[i].status, "Completed") == 0) completed++;
        else if (strcmp(trips[i].status, "Cancelled") == 0) cancelled++;
    }
    printf("\n--- TRIP SUMMARY ---\nTotal trips: %d\nPlanned: %d\nIn Progress: %d\nCompleted: %d\nCancelled: %d\n",
           tripCount, planned, progress, completed, cancelled);
}

void trip_menu(void)
{
    int choice;
    do {
        printf("\n--- TRIP MANAGEMENT ---\n1. Create Trip\n2. View Trip History\n3. Search Trip\n4. Update Trip Status\n5. Trip Summary\n0. Back\n");
        if (!read_int("Choice: ", &choice)) { printf("Enter a valid number.\n"); choice = -1; continue; }
        switch (choice) {
            case 1: create_trip(); break;
            case 2: view_trip_history(); break;
            case 3: search_trip(); break;
            case 4: update_trip_status(); break;
            case 5: trip_report(); break;
            case 0: break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 0);
}
