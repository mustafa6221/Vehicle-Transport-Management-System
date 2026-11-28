#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include "vehicle.h"
#include "driver.h"
#include "trip.h"

Vehicle fleet[MAX_VEHICLES];
int vehicle_count = 0;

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

static int find_vehicle(int id)
{
    int i;
    for (i = 0; i < vehicle_count; i++) if (fleet[i].vehicle_id == id) return i;
    return -1;
}

static int valid_status(const char *s)
{
    return strcmp(s, "Available") == 0 || strcmp(s, "In Use") == 0 || strcmp(s, "Maintenance") == 0;
}

static int valid_fuel(const char *s)
{
    return strcmp(s, "Petrol") == 0 || strcmp(s, "Diesel") == 0 || strcmp(s, "Electric") == 0;
}

void load_vehicles(void)
{
    FILE *fp = fopen("vehicles.txt", "r");
    char line[256];
    vehicle_count = 0;
    if (!fp) return;
    while (vehicle_count < MAX_VEHICLES && fgets(line, sizeof line, fp)) {
        Vehicle v;
        if (sscanf(line, "%d|%49[^|]|%19[^|]|%19[^|]|%19[^\n]", &v.vehicle_id, v.model, v.plate_number, v.status, v.fuel_type) == 5)
            fleet[vehicle_count++] = v;
    }
    fclose(fp);
}

void save_vehicles(void)
{
    FILE *fp = fopen("vehicles.txt", "w");
    int i;
    if (!fp) { printf("Error: could not save vehicles.txt.\n"); return; }
    for (i = 0; i < vehicle_count; i++)
        fprintf(fp, "%d|%s|%s|%s|%s\n", fleet[i].vehicle_id, fleet[i].model, fleet[i].plate_number, fleet[i].status, fleet[i].fuel_type);
    fclose(fp);
}

int vehicle_exists(int id) { return find_vehicle(id) >= 0; }

int vehicle_is_available(int id)
{
    int i = find_vehicle(id);
    return i >= 0 && strcmp(fleet[i].status, "Available") == 0;
}

int vehicle_set_status(int id, const char *status)
{
    int i = find_vehicle(id);
    if (i < 0 || !valid_status(status)) return 0;
    strcpy(fleet[i].status, status);
    save_vehicles();
    return 1;
}

int vehicle_delete_is_safe(int id)
{
    return !driver_is_assigned_to_any_vehicle(id) && !trip_has_active_vehicle(id);
}

static void add_vehicle(void)
{
    Vehicle v;
    if (vehicle_count >= MAX_VEHICLES) { printf("Vehicle storage is full.\n"); return; }
    if (!read_int("Enter Vehicle ID: ", &v.vehicle_id) || v.vehicle_id <= 0 || vehicle_exists(v.vehicle_id)) {
        printf("Invalid or duplicate vehicle ID.\n"); return;
    }
    read_line("Enter Model: ", v.model, sizeof v.model);
    read_line("Enter Plate Number: ", v.plate_number, sizeof v.plate_number);
    if (!v.model[0] || !v.plate_number[0]) { printf("Model and plate number cannot be empty.\n"); return; }
    printf("Fuel types: Petrol, Diesel, Electric\n");
    read_line("Enter Fuel Type: ", v.fuel_type, sizeof v.fuel_type);
    if (!valid_fuel(v.fuel_type)) { printf("Invalid fuel type.\n"); return; }
    strcpy(v.status, "Available");
    fleet[vehicle_count++] = v;
    save_vehicles();
    printf("Vehicle added successfully.\n");
}

static void view_vehicles(void)
{
    int i;
    if (!vehicle_count) { printf("No vehicles found.\n"); return; }
    printf("\n%-8s %-20s %-15s %-16s %-12s\n", "ID", "Model", "Plate", "Status", "Fuel");
    for (i = 0; i < vehicle_count; i++)
        printf("%-8d %-20s %-15s %-16s %-12s\n", fleet[i].vehicle_id, fleet[i].model, fleet[i].plate_number, fleet[i].status, fleet[i].fuel_type);
}

static void search_vehicle(void)
{
    int id, i;
    if (!read_int("Enter Vehicle ID: ", &id)) { printf("Invalid ID.\n"); return; }
    i = find_vehicle(id);
    if (i < 0) { printf("Vehicle not found.\n"); return; }
    printf("ID: %d\nModel: %s\nPlate: %s\nStatus: %s\nFuel: %s\n", fleet[i].vehicle_id, fleet[i].model, fleet[i].plate_number, fleet[i].status, fleet[i].fuel_type);
}

static void update_vehicle(void)
{
    int id, i;
    char temp[60];
    if (!read_int("Enter Vehicle ID to update: ", &id)) { printf("Invalid ID.\n"); return; }
    i = find_vehicle(id);
    if (i < 0) { printf("Vehicle not found.\n"); return; }
    read_line("New Model: ", temp, sizeof temp);
    if (temp[0]) snprintf(fleet[i].model, sizeof fleet[i].model, "%.*s", (int)sizeof fleet[i].model - 1, temp);
    read_line("New Plate Number: ", temp, sizeof temp);
    if (temp[0]) snprintf(fleet[i].plate_number, sizeof fleet[i].plate_number, "%.*s", (int)sizeof fleet[i].plate_number - 1, temp);
    printf("Status options: Available, In Use, Maintenance\n");
    read_line("New Status (blank to keep): ", temp, sizeof temp);
    if (temp[0]) {
        if (!valid_status(temp)) { printf("Invalid status; update cancelled.\n"); return; }
        if (strcmp(temp, "Available") == 0 && trip_has_active_vehicle(id)) { printf("Cannot mark available while an active trip exists.\n"); return; }
        if (strcmp(temp, "Maintenance") == 0 && trip_has_active_vehicle(id)) { printf("Cannot send a vehicle with an active trip to maintenance.\n"); return; }
        strcpy(fleet[i].status, temp);
    }
    printf("Fuel options: Petrol, Diesel, Electric\n");
    read_line("New Fuel Type (blank to keep): ", temp, sizeof temp);
    if (temp[0]) {
        if (!valid_fuel(temp)) { printf("Invalid fuel type; update cancelled.\n"); return; }
        strcpy(fleet[i].fuel_type, temp);
    }
    save_vehicles();
    printf("Vehicle updated.\n");
}

static void delete_vehicle(void)
{
    int id, i, j;
    if (!read_int("Enter Vehicle ID to delete: ", &id)) { printf("Invalid ID.\n"); return; }
    i = find_vehicle(id);
    if (i < 0) { printf("Vehicle not found.\n"); return; }
    if (!vehicle_delete_is_safe(id)) { printf("Cannot delete: this vehicle is assigned to a driver or has an active trip.\n"); return; }
    for (j = i; j < vehicle_count - 1; j++) fleet[j] = fleet[j + 1];
    vehicle_count--;
    save_vehicles();
    printf("Vehicle deleted.\n");
}

static void check_availability(void)
{
    int i, count = 0;
    printf("\nAvailable vehicles:\n");
    for (i = 0; i < vehicle_count; i++) if (strcmp(fleet[i].status, "Available") == 0) {
        printf("ID: %d | %s | %s\n", fleet[i].vehicle_id, fleet[i].model, fleet[i].plate_number); count++;
    }
    printf("Total available: %d\n", count);
}

void vehicle_report(void)
{
    int i, available = 0, in_use = 0, maintenance = 0, assigned = 0;
    for (i = 0; i < vehicle_count; i++) {
        if (strcmp(fleet[i].status, "Available") == 0) available++;
        else if (strcmp(fleet[i].status, "In Use") == 0) in_use++;
        else if (strcmp(fleet[i].status, "Maintenance") == 0) maintenance++;
        if (driver_is_assigned_to_any_vehicle(fleet[i].vehicle_id)) assigned++;
    }
    printf("\n--- VEHICLE SUMMARY ---\nTotal vehicles: %d\nAvailable: %d\nIn Use: %d\nUnder maintenance: %d\nAssigned to drivers: %d\nUnassigned: %d\n",
           vehicle_count, available, in_use, maintenance, assigned, vehicle_count - assigned);
}

void vehicle_menu(void)
{
    int choice;
    do {
        printf("\n--- VEHICLE MANAGEMENT ---\n1. Add Vehicle\n2. View Vehicles\n3. Search Vehicle\n4. Update Vehicle\n5. Delete Vehicle\n6. Check Availability\n7. Vehicle Summary\n0. Back\n");
        if (!read_int("Choice: ", &choice)) { printf("Enter a valid number.\n"); choice = -1; continue; }
        switch (choice) {
            case 1: add_vehicle(); break;
            case 2: view_vehicles(); break;
            case 3: search_vehicle(); break;
            case 4: update_vehicle(); break;
            case 5: delete_vehicle(); break;
            case 6: check_availability(); break;
            case 7: vehicle_report(); break;
            case 0: break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 0);
}
