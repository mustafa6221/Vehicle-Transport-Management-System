#include <stdio.h>
#include <string.h>
#include "driver.h"
#include "vehicle.h"
#include "trip.h"

Driver drivers[MAX_DRIVERS];
int driver_count = 0;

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

static int find_driver(int id)
{
    int i;
    for (i = 0; i < driver_count; i++) if (drivers[i].id == id) return i;
    return -1;
}

static int assigned_id(const char *s)
{
    int id;
    char extra;
    if (strcmp(s, "Unassigned") == 0 || sscanf(s, "%d %c", &id, &extra) != 1) return 0;
    return id;
}

void load_drivers(void)
{
    FILE *fp = fopen("drivers.txt", "r");
    char line[256];
    driver_count = 0;
    if (!fp) return;
    while (driver_count < MAX_DRIVERS && fgets(line, sizeof line, fp)) {
        Driver d;
        if (sscanf(line, "%d|%49[^|]|%19[^|]|%19[^|]|%d", &d.id, d.name, d.license_number, d.assigned_vehicle_id, &d.is_active) == 5)
            drivers[driver_count++] = d;
    }
    fclose(fp);
}

void save_drivers(void)
{
    FILE *fp = fopen("drivers.txt", "w");
    int i;
    if (!fp) { printf("Error: could not save drivers.txt.\n"); return; }
    for (i = 0; i < driver_count; i++)
        fprintf(fp, "%d|%s|%s|%s|%d\n", drivers[i].id, drivers[i].name, drivers[i].license_number, drivers[i].assigned_vehicle_id, drivers[i].is_active);
    fclose(fp);
}

int driver_is_active(int id)
{
    int i = find_driver(id);
    return i >= 0 && drivers[i].is_active;
}

int driver_is_assigned_to_vehicle(int driver_id, int vehicle_id)
{
    int i = find_driver(driver_id);
    return i >= 0 && drivers[i].is_active && assigned_id(drivers[i].assigned_vehicle_id) == vehicle_id;
}

int driver_is_assigned_to_any_vehicle(int vehicle_id)
{
    int i;
    for (i = 0; i < driver_count; i++)
        if (drivers[i].is_active && assigned_id(drivers[i].assigned_vehicle_id) == vehicle_id) return 1;
    return 0;
}

int driver_assign_to_vehicle(int driver_id, int vehicle_id)
{
    int i, j;
    i = find_driver(driver_id);
    if (i < 0 || !drivers[i].is_active || !vehicle_exists(vehicle_id)) return 0;
    for (j = 0; j < driver_count; j++) {
        if (j != i && drivers[j].is_active && assigned_id(drivers[j].assigned_vehicle_id) == vehicle_id) return 0;
    }
    snprintf(drivers[i].assigned_vehicle_id, sizeof drivers[i].assigned_vehicle_id, "%d", vehicle_id);
    save_drivers();
    return 1;
}

static int next_driver_id(void)
{
    int i, max_id = 0;
    for (i = 0; i < driver_count; i++) if (drivers[i].id > max_id) max_id = drivers[i].id;
    return max_id + 1;
}

static void add_driver(void)
{
    Driver d;
    if (driver_count >= MAX_DRIVERS) { printf("Driver storage is full.\n"); return; }
    d.id = next_driver_id();
    printf("New Driver ID: %d\n", d.id);
    read_line("Enter Driver Name: ", d.name, sizeof d.name);
    read_line("Enter License Number: ", d.license_number, sizeof d.license_number);
    if (!d.name[0] || !d.license_number[0]) { printf("Name and license cannot be empty.\n"); return; }
    strcpy(d.assigned_vehicle_id, "Unassigned");
    d.is_active = 1;
    drivers[driver_count++] = d;
    save_drivers();
    printf("Driver added.\n");
}

static void view_drivers(void)
{
    int i, shown = 0;
    printf("\n%-5s %-25s %-18s %-20s\n", "ID", "Name", "License", "Vehicle");
    for (i = 0; i < driver_count; i++) if (drivers[i].is_active) {
        printf("%-5d %-25s %-18s %-20s\n", drivers[i].id, drivers[i].name, drivers[i].license_number, drivers[i].assigned_vehicle_id);
        shown++;
    }
    if (!shown) printf("No active driver records.\n");
}

static void search_driver(void)
{
    int id, i;
    if (!read_int("Enter Driver ID: ", &id)) { printf("Invalid ID.\n"); return; }
    i = find_driver(id);
    if (i < 0 || !drivers[i].is_active) { printf("Active driver not found.\n"); return; }
    printf("ID: %d\nName: %s\nLicense: %s\nAssigned Vehicle: %s\n", drivers[i].id, drivers[i].name, drivers[i].license_number, drivers[i].assigned_vehicle_id);
}

static void update_driver(void)
{
    int id, i;
    char temp[60];
    if (!read_int("Enter Driver ID to update: ", &id)) { printf("Invalid ID.\n"); return; }
    i = find_driver(id);
    if (i < 0 || !drivers[i].is_active) { printf("Active driver not found.\n"); return; }
    read_line("New Name (blank to keep): ", temp, sizeof temp);
    if (temp[0]) snprintf(drivers[i].name, sizeof drivers[i].name, "%.*s", (int)sizeof drivers[i].name - 1, temp);
    read_line("New License Number (blank to keep): ", temp, sizeof temp);
    if (temp[0]) snprintf(drivers[i].license_number, sizeof drivers[i].license_number, "%.*s", (int)sizeof drivers[i].license_number - 1, temp);
    save_drivers();
    printf("Driver updated.\n");
}

static void delete_driver(void)
{
    int id, i;
    if (!read_int("Enter Driver ID to delete: ", &id)) { printf("Invalid ID.\n"); return; }
    i = find_driver(id);
    if (i < 0 || !drivers[i].is_active) { printf("Active driver not found.\n"); return; }
    if (trip_has_active_driver(id)) { printf("Cannot delete a driver with a planned or in-progress trip.\n"); return; }
    drivers[i].is_active = 0;
    strcpy(drivers[i].assigned_vehicle_id, "Unassigned");
    save_drivers();
    printf("Driver marked inactive.\n");
}

static void assign_driver(void)
{
    int driver_id, vehicle_id;
    if (!read_int("Enter Driver ID: ", &driver_id) || !driver_is_active(driver_id)) { printf("Active driver not found or invalid ID.\n"); return; }
    if (!read_int("Enter existing Vehicle ID (0 to unassign): ", &vehicle_id) || vehicle_id < 0) { printf("Invalid Vehicle ID.\n"); return; }
    if (vehicle_id == 0) {
        int i;
        for (i = 0; i < driver_count; i++) if (drivers[i].id == driver_id) break;
        if (trip_has_active_driver(driver_id)) { printf("Cannot unassign a driver with an active trip.\n"); return; }
        strcpy(drivers[i].assigned_vehicle_id, "Unassigned");
        save_drivers();
        printf("Driver unassigned.\n");
        return;
    }
    if (!vehicle_exists(vehicle_id)) { printf("Vehicle does not exist.\n"); return; }
    if (trip_has_active_driver(driver_id)) { printf("Cannot change assignment while the driver has an active trip.\n"); return; }
    if (!driver_assign_to_vehicle(driver_id, vehicle_id)) { printf("That vehicle is already assigned to another active driver.\n"); return; }
    printf("Driver assigned to vehicle %d.\n", vehicle_id);
}

void driver_report(void)
{
    int i, active = 0, inactive = 0, assigned = 0;
    for (i = 0; i < driver_count; i++) {
        if (drivers[i].is_active) {
            active++;
            if (assigned_id(drivers[i].assigned_vehicle_id) > 0) assigned++;
        } else inactive++;
    }
    printf("\n--- DRIVER SUMMARY ---\nTotal driver records: %d\nActive drivers: %d\nInactive drivers: %d\nAssigned drivers: %d\nUnassigned active drivers: %d\n",
           driver_count, active, inactive, assigned, active - assigned);
}

void driver_menu(void)
{
    int choice;
    do {
        printf("\n--- DRIVER MANAGEMENT ---\n1. Add Driver\n2. View Drivers\n3. Search Driver\n4. Update Driver\n5. Delete Driver\n6. Assign/Unassign Vehicle\n7. Driver Summary\n0. Back\n");
        if (!read_int("Choice: ", &choice)) { printf("Enter a valid number.\n"); choice = -1; continue; }
        switch (choice) {
            case 1: add_driver(); break;
            case 2: view_drivers(); break;
            case 3: search_driver(); break;
            case 4: update_driver(); break;
            case 5: delete_driver(); break;
            case 6: assign_driver(); break;
            case 7: driver_report(); break;
            case 0: break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 0);
}
