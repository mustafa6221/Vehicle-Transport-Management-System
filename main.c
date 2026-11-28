#include <stdio.h>
#include <string.h>
#include "vehicle.h"
#include "driver.h"
#include "trip.h"

static int read_choice(void)
{
    char line[80], extra;
    int choice;
    printf("Enter choice: ");
    if (!fgets(line, sizeof line, stdin)) return -1;
    if (strchr(line, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {}
    }
    if (sscanf(line, " %d %c", &choice, &extra) != 1) return -1;
    return choice;
}

int main(void)
{
    int choice;
    load_vehicles();
    load_drivers();
    load_trips();

    printf("\nVehicle and Transport Management System\n");
    printf("Loaded %d vehicles, %d driver records, and %d trips.\n", vehicle_count, driver_count, tripCount);

    do {
        printf("\n===== MAIN MENU =====\n");
        printf("1. Vehicle Management\n");
        printf("2. Driver Management\n");
        printf("3. Trip Management\n");
        printf("4. Overall Transport Summary\n");
        printf("0. Exit\n");
        choice = read_choice();
        switch (choice) {
            case 1: vehicle_menu(); break;
            case 2: driver_menu(); break;
            case 3: trip_menu(); break;
            case 4:
                vehicle_report();
                driver_report();
                trip_report();
                break;
            case 0: printf("Exiting system. All changes have been saved.\n"); break;
            default: printf("Invalid choice. Please enter 0-4.\n");
        }
    } while (choice != 0);
    return 0;
}
