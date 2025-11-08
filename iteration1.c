#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define RATE_PER_KM 10.0
#define MAX_STACK 100

// STRUCTURES

typedef struct Location {
    float x;
    float y;
} Location;

typedef struct Driver {
    int id;
    char name[50];
    char status[20];
    Location location;
    float rateMultiplier;
    float distance;
    float fare;
    float pickupDistance;
    float optimalScore;
    struct Driver *left;
    struct Driver *right;
} Driver;

typedef struct User {
    char name[50];
    Location pickup;
    Location destination;
} User;

typedef struct Booking {
    User user;
    Driver driver;
    struct Booking *next;
} Booking;

typedef struct History {
    User user;
    Driver driver;
} History;

// GLOBAL VARIABLES

Driver *bst_root = NULL;
int driver_count = 0;

Booking *queue_front = NULL;
Booking *queue_rear = NULL;

History history_stack[MAX_STACK];
int stack_top = -1;

// UTILITY FUNCTIONS

float calculateDistance(Location loc1, Location loc2) {
    return sqrt(pow(loc2.x - loc1.x, 2) + pow(loc2.y - loc1.y, 2));
}

float calculateFare(float tripDistance, float multiplier) {
    return tripDistance * RATE_PER_KM * multiplier;
}

float generateRateMultiplier() {
    return 1.0 + ((float)rand() / RAND_MAX);
}

// BST OPERATIONS

Driver* createDriverNode(int id, char *name, Location loc) {
    Driver *newDriver = (Driver*)malloc(sizeof(Driver));
    newDriver->id = id;
    strcpy(newDriver->name, name);
    newDriver->location = loc;
    strcpy(newDriver->status, "Available");
    newDriver->rateMultiplier = generateRateMultiplier();
    newDriver->distance = 0;
    newDriver->fare = 0;
    newDriver->pickupDistance = 0;
    newDriver->optimalScore = 0;
    newDriver->left = NULL;
    newDriver->right = NULL;
    return newDriver;
}

Driver* insertDriver(Driver *root, Driver *newDriver) {
    if (root == NULL) {
        return newDriver;
    }
    if (newDriver->id < root->id) {
        root->left = insertDriver(root->left, newDriver);
    } else if (newDriver->id > root->id) {
        root->right = insertDriver(root->right, newDriver);
    }
    return root;
}

Driver* findMin(Driver *root) {
    while (root->left != NULL)
        root = root->left;
    return root;
}

Driver* deleteDriver(Driver *root, int id) {
    if (root == NULL) return root;

    if (id < root->id) {
        root->left = deleteDriver(root->left, id);
    } else if (id > root->id) {
        root->right = deleteDriver(root->right, id);
    } else {
        if (root->left == NULL) {
            Driver *temp = root->right;
            free(root);
            return temp;
        } else if (root->right == NULL) {
            Driver *temp = root->left;
            free(root);
            return temp;
        }
        Driver *temp = findMin(root->right);
        root->id = temp->id;
        strcpy(root->name, temp->name);
        root->location = temp->location;
        strcpy(root->status, temp->status);
        root->rateMultiplier = temp->rateMultiplier;
        root->right = deleteDriver(root->right, temp->id);
    }
    return root;
}

Driver* searchDriver(Driver *root, int id) {
    if (root == NULL || root->id == id)
        return root;
    if (id < root->id)
        return searchDriver(root->left, id);
    return searchDriver(root->right, id);
}

void inorderTraversal(Driver *root) {
    if (root != NULL) {
        inorderTraversal(root->left);
        printf("ID: %d | Name: %-20s | Location: (%.2f, %.2f) | Rate: %.2fx | Status: %s\n",
               root->id, root->name, root->location.x, root->location.y,
               root->rateMultiplier, root->status);
        inorderTraversal(root->right);
    }
}

void calculateAllDistances(Driver *root, Location pickup, Location destination) {
    if (root != NULL) {
        calculateAllDistances(root->left, pickup, destination);

        root->pickupDistance = calculateDistance(root->location, pickup);
        float tripDistance = calculateDistance(pickup, destination);
        root->distance = tripDistance;
        root->fare = calculateFare(tripDistance, root->rateMultiplier);
        root->optimalScore = (root->pickupDistance * 0.5) + (root->fare * 0.5);

        calculateAllDistances(root->right, pickup, destination);
    }
}

void findNearest(Driver *root, Driver **nearest) {
    if (root != NULL) {
        findNearest(root->left, nearest);
        if (strcmp(root->status, "Available") == 0) {
            if (*nearest == NULL || root->pickupDistance < (*nearest)->pickupDistance) {
                *nearest = root;
            }
        }
        findNearest(root->right, nearest);
    }
}

void findCheapest(Driver *root, Driver **cheapest) {
    if (root != NULL) {
        findCheapest(root->left, cheapest);
        if (strcmp(root->status, "Available") == 0) {
            if (*cheapest == NULL || root->fare < (*cheapest)->fare) {
                *cheapest = root;
            }
        }
        findCheapest(root->right, cheapest);
    }
}

void findOptimal(Driver *root, Driver **optimal) {
    if (root != NULL) {
        findOptimal(root->left, optimal);
        if (strcmp(root->status, "Available") == 0) {
            if (*optimal == NULL || root->optimalScore < (*optimal)->optimalScore) {
                *optimal = root;
            }
        }
        findOptimal(root->right, optimal);
    }
}

// FILE OPERATIONS FOR DRIVERS

void saveInorder(Driver *root, FILE *fp) {
    if (root != NULL) {
        saveInorder(root->left, fp);
        fprintf(fp, "%d %s %.2f %.2f %.2f %s\n",
                root->id, root->name, root->location.x, root->location.y,
                root->rateMultiplier, root->status);
        saveInorder(root->right, fp);
    }
}

void saveDriversToFile() {
    FILE *fp = fopen("drivers.txt", "w");
    if (fp == NULL) {
        printf("Error saving drivers!\n");
        return;
    }
    saveInorder(bst_root, fp);
    fclose(fp);
    printf("File saved to: drivers.txt in current directory\n");
}

void loadDriversFromFile() {
    FILE *fp = fopen("drivers.txt", "r");
    if (fp == NULL) {
        return;
    }

    int id;
    char name[50], status[20];
    float x, y, multiplier;

    while (fscanf(fp, "%d %s %f %f %f %s", &id, name, &x, &y, &multiplier, status) != EOF) {
        Location loc = {x, y};
        Driver *newDriver = createDriverNode(id, name, loc);
        newDriver->rateMultiplier = multiplier;
        strcpy(newDriver->status, status);
        bst_root = insertDriver(bst_root, newDriver);
        if (id >= driver_count) driver_count = id + 1;
    }

    fclose(fp);
}

// FILE OPERATIONS FOR BOOKING QUEUE

void saveQueueToFile() {
    FILE *fp = fopen("bookings.txt", "w");
    if (fp == NULL) {
        printf("Error saving bookings!\n");
        return;
    }

    Booking *temp = queue_front;
    while (temp != NULL) {
        fprintf(fp, "%s %.2f %.2f %.2f %.2f %d %s %.2f %.2f %.2f %.2f %.2f\n",
                temp->user.name,
                temp->user.pickup.x,
                temp->user.pickup.y,
                temp->user.destination.x,
                temp->user.destination.y,
                temp->driver.id,
                temp->driver.name,
                temp->driver.location.x,
                temp->driver.location.y,
                temp->driver.rateMultiplier,
                temp->driver.distance,
                temp->driver.fare);
        temp = temp->next;
    }

    fclose(fp);
}

void loadQueueFromFile() {
    FILE *fp = fopen("bookings.txt", "r");
    if (fp == NULL) {
        return;
    }

    User user;
    Driver driver;

    while (fscanf(fp, "%s %f %f %f %f %d %s %f %f %f %f %f",
                  user.name,
                  &user.pickup.x,
                  &user.pickup.y,
                  &user.destination.x,
                  &user.destination.y,
                  &driver.id,
                  driver.name,
                  &driver.location.x,
                  &driver.location.y,
                  &driver.rateMultiplier,
                  &driver.distance,
                  &driver.fare) != EOF) {

        Booking *newBooking = (Booking*)malloc(sizeof(Booking));
        newBooking->user = user;
        newBooking->driver = driver;
        newBooking->next = NULL;

        if (queue_rear == NULL) {
            queue_front = queue_rear = newBooking;
        } else {
            queue_rear->next = newBooking;
            queue_rear = newBooking;
        }
    }

    fclose(fp);
}

// FILE OPERATIONS FOR HISTORY STACK

void saveHistoryToFile() {
    FILE *fp = fopen("history.txt", "w");
    if (fp == NULL) {
        printf("Error saving history!\n");
        return;
    }

    fprintf(fp, "%d\n", stack_top + 1);

    for (int i = 0; i <= stack_top; i++) {
        fprintf(fp, "%s %.2f %.2f %.2f %.2f %d %s %.2f %.2f %.2f %.2f %.2f\n",
                history_stack[i].user.name,
                history_stack[i].user.pickup.x,
                history_stack[i].user.pickup.y,
                history_stack[i].user.destination.x,
                history_stack[i].user.destination.y,
                history_stack[i].driver.id,
                history_stack[i].driver.name,
                history_stack[i].driver.location.x,
                history_stack[i].driver.location.y,
                history_stack[i].driver.rateMultiplier,
                history_stack[i].driver.distance,
                history_stack[i].driver.fare);
    }

    fclose(fp);
}

void loadHistoryFromFile() {
    FILE *fp = fopen("history.txt", "r");
    if (fp == NULL) {
        return;
    }

    int count;
    fscanf(fp, "%d", &count);

    for (int i = 0; i < count && i < MAX_STACK; i++) {
        User user;
        Driver driver;

        if (fscanf(fp, "%s %f %f %f %f %d %s %f %f %f %f %f",
                   user.name,
                   &user.pickup.x,
                   &user.pickup.y,
                   &user.destination.x,
                   &user.destination.y,
                   &driver.id,
                   driver.name,
                   &driver.location.x,
                   &driver.location.y,
                   &driver.rateMultiplier,
                   &driver.distance,
                   &driver.fare) != EOF) {
            stack_top++;
            history_stack[stack_top].user = user;
            history_stack[stack_top].driver = driver;
        }
    }

    fclose(fp);
}

// QUEUE OPERATIONS

void enqueueBooking(User user, Driver driver) {
    Booking *newBooking = (Booking*)malloc(sizeof(Booking));
    newBooking->user = user;
    newBooking->driver = driver;
    newBooking->next = NULL;

    if (queue_rear == NULL) {
        queue_front = queue_rear = newBooking;
    } else {
        queue_rear->next = newBooking;
        queue_rear = newBooking;
    }

    saveQueueToFile();
    printf("\nBooking added to queue successfully!\n");
}

void displayQueue() {
    if (queue_front == NULL) {
        printf("\nNo bookings in queue!\n");
        return;
    }

    printf("\n--- BOOKING QUEUE ---\n");
    Booking *temp = queue_front;
    int position = 1;
    while (temp != NULL) {
        printf("%d. User: %s | Driver: %s (ID: %d) | Rate: %.2fx | Fare: Rs.%.2f\n",
               position, temp->user.name, temp->driver.name, temp->driver.id,
               temp->driver.rateMultiplier, temp->driver.fare);
        temp = temp->next;
        position++;
    }
}

// STACK OPERATIONS

void pushHistory(User user, Driver driver) {
    if (stack_top >= MAX_STACK - 1) {
        printf("History stack is full!\n");
        return;
    }
    stack_top++;
    history_stack[stack_top].user = user;
    history_stack[stack_top].driver = driver;

    saveHistoryToFile();
}

void displayHistory() {
    if (stack_top == -1) {
        printf("\nNo ride history available!\n");
        return;
    }

    printf("\n--- RIDE HISTORY ---\n");
    for (int i = stack_top; i >= 0; i--) {
        printf("User: %s | Pickup: (%.2f, %.2f) | Destination: (%.2f, %.2f)\n",
               history_stack[i].user.name,
               history_stack[i].user.pickup.x,
               history_stack[i].user.pickup.y,
               history_stack[i].user.destination.x,
               history_stack[i].user.destination.y);
        printf("Driver: %s (ID: %d) | Rate: %.2fx | Trip Distance: %.2f km | Fare: Rs.%.2f\n\n",
               history_stack[i].driver.name,
               history_stack[i].driver.id,
               history_stack[i].driver.rateMultiplier,
               history_stack[i].driver.distance,
               history_stack[i].driver.fare);
    }
}

// DRIVER MENU FUNCTIONS

void registerDriver() {
    char name[50];
    float x, y;

    printf("\nEnter Driver Name: ");
    scanf(" %[^\n]", name);
    printf("Enter Driver Location x: ");
    scanf("%f", &x);
    printf("Enter Driver Location y: ");
    scanf("%f", &y);

    Location loc = {x, y};
    Driver *newDriver = createDriverNode(driver_count, name, loc);
    bst_root = insertDriver(bst_root, newDriver);

    saveDriversToFile();
    printf("\nDriver registered successfully with ID: %d\n", driver_count);
    printf("Rate Multiplier: %.2fx (randomly generated between 1.0-2.0)\n", newDriver->rateMultiplier);
    driver_count++;
}

void showAllDrivers() {
    if (bst_root == NULL) {
        printf("\nNo drivers registered yet!\n");
        return;
    }

    printf("\n--- ALL DRIVERS ---\n");
    inorderTraversal(bst_root);
}

void updateDriver() {
    int id;
    printf("\nEnter Driver ID to update: ");
    scanf("%d", &id);

    Driver *driver = searchDriver(bst_root, id);
    if (driver == NULL) {
        printf("Driver not found!\n");
        return;
    }

    printf("\nCurrent Details:\n");
    printf("ID: %d\n", driver->id);
    printf("Name: %s\n", driver->name);
    printf("Location: (%.2f, %.2f)\n", driver->location.x, driver->location.y);
    printf("Rate Multiplier: %.2fx\n", driver->rateMultiplier);
    printf("Status: %s\n", driver->status);

    int choice;
    printf("\nWhat to update?\n");
    printf("1. Name\n");
    printf("2. Location\n");
    printf("3. Status\n");
    printf("Enter choice: ");
    scanf("%d", &choice);

    switch (choice) {
        case 1:
            printf("Enter new name: ");
            scanf(" %[^\n]", driver->name);
            break;
        case 2:
            printf("Enter new x: ");
            scanf("%f", &driver->location.x);
            printf("Enter new y: ");
            scanf("%f", &driver->location.y);
            break;
        case 3:
            printf("Enter new status (Available/Booked): ");
            scanf(" %[^\n]", driver->status);
            break;
        default:
            printf("Invalid choice!\n");
            return;
    }

    saveDriversToFile();
    printf("\nDriver updated successfully!\n");
}

void deleteDriverMenu() {
    int id;
    printf("\nEnter Driver ID to delete: ");
    scanf("%d", &id);

    Driver *driver = searchDriver(bst_root, id);
    if (driver == NULL) {
        printf("Driver not found!\n");
        return;
    }

    bst_root = deleteDriver(bst_root, id);
    saveDriversToFile();
    printf("\nDriver deleted successfully!\n");
}

// USER MENU FUNCTIONS

void showDriversByCriteria(User user, char *criteria) {
    if (bst_root == NULL) {
        printf("\nNo drivers available!\n");
        return;
    }

    calculateAllDistances(bst_root, user.pickup, user.destination);

    if (strcmp(criteria, "nearest") == 0) {
        Driver *nearest = NULL;
        findNearest(bst_root, &nearest);
        if (nearest == NULL) {
            printf("\nNo available drivers!\n");
            return;
        }
        printf("\n--- NEAREST DRIVER ---\n");
        printf("Driver ID: %d\n", nearest->id);
        printf("Driver Name: %s\n", nearest->name);
        printf("Driver Location: (%.2f, %.2f)\n", nearest->location.x, nearest->location.y);
        printf("Distance from Pickup: %.2f km\n", nearest->pickupDistance);
        printf("Trip Distance: %.2f km\n", nearest->distance);
        printf("Rate Multiplier: %.2fx\n", nearest->rateMultiplier);
        printf("Fare: Rs.%.2f\n", nearest->fare);
        printf("Status: %s\n", nearest->status);
    }
    else if (strcmp(criteria, "cheapest") == 0) {
        Driver *cheapest = NULL;
        findCheapest(bst_root, &cheapest);
        if (cheapest == NULL) {
            printf("\nNo available drivers!\n");
            return;
        }
        printf("\n--- CHEAPEST DRIVER ---\n");
        printf("Driver ID: %d\n", cheapest->id);
        printf("Driver Name: %s\n", cheapest->name);
        printf("Driver Location: (%.2f, %.2f)\n", cheapest->location.x, cheapest->location.y);
        printf("Distance from Pickup: %.2f km\n", cheapest->pickupDistance);
        printf("Trip Distance: %.2f km\n", cheapest->distance);
        printf("Rate Multiplier: %.2fx\n", cheapest->rateMultiplier);
        printf("Fare: Rs.%.2f\n", cheapest->fare);
        printf("Status: %s\n", cheapest->status);
    }
    else if (strcmp(criteria, "both") == 0) {
        Driver *optimal = NULL;
        findOptimal(bst_root, &optimal);

        if (optimal == NULL) {
            printf("\nNo available drivers!\n");
            return;
        }

        printf("\n--- BEST DRIVER (Optimal: Nearest + Cheapest) ---\n");
        printf("Driver ID: %d\n", optimal->id);
        printf("Driver Name: %s\n", optimal->name);
        printf("Driver Location: (%.2f, %.2f)\n", optimal->location.x, optimal->location.y);
        printf("Distance from Pickup: %.2f km\n", optimal->pickupDistance);
        printf("Trip Distance: %.2f km\n", optimal->distance);
        printf("Rate Multiplier: %.2fx\n", optimal->rateMultiplier);
        printf("Fare: Rs.%.2f\n", optimal->fare);
        printf("Optimal Score: %.2f\n", optimal->optimalScore);
        printf("Status: %s\n", optimal->status);
    }
}

void bookDriver(User user, char *criteria) {
    if (bst_root == NULL) {
        printf("\nNo drivers available!\n");
        return;
    }

    calculateAllDistances(bst_root, user.pickup, user.destination);
    Driver *selectedDriver = NULL;

    if (strcmp(criteria, "nearest") == 0) {
        findNearest(bst_root, &selectedDriver);
    } else if (strcmp(criteria, "cheapest") == 0) {
        findCheapest(bst_root, &selectedDriver);
    } else if (strcmp(criteria, "both") == 0) {
        findOptimal(bst_root, &selectedDriver);
    }

    if (selectedDriver == NULL) {
        printf("\nNo available drivers to book!\n");
        return;
    }

    enqueueBooking(user, *selectedDriver);
    strcpy(selectedDriver->status, "Booked");
    saveDriversToFile();
    pushHistory(user, *selectedDriver);

    printf("Driver %s (ID: %d) booked successfully!\n", selectedDriver->name, selectedDriver->id);
    printf("Rate: %.2fx | Trip Distance: %.2f km | Fare: Rs.%.2f\n",
           selectedDriver->rateMultiplier, selectedDriver->distance, selectedDriver->fare);
}

void userSubMenu(User user, char *criteria) {
    int choice;
    do {
        printf("\n--- OPTIONS BY %s ---\n", criteria);
        printf("1. Show\n");
        printf("2. Book\n");
        printf("3. Back\n");
        printf("Enter choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                showDriversByCriteria(user, criteria);
                break;
            case 2:
                bookDriver(user, criteria);
                break;
            case 3:
                break;
            default:
                printf("Invalid choice!\n");
        }
    } while (choice != 3);
}

void userMenu() {
    User user;

    printf("\nEnter your name: ");
    scanf(" %[^\n]", user.name);
    printf("Enter your pickup location x: ");
    scanf("%f", &user.pickup.x);
    printf("Enter your pickup location y: ");
    scanf("%f", &user.pickup.y);
    printf("Enter your destination location x: ");
    scanf("%f", &user.destination.x);
    printf("Enter your destination location y: ");
    scanf("%f", &user.destination.y);

    int choice;
    do {
        printf("\n--- USER MENU ---\n");
        printf("1. Options by Cheapest\n");
        printf("2. Options by Nearest\n");
        printf("3. Options by Both\n");
        printf("4. Back\n");
        printf("Enter choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                userSubMenu(user, "cheapest");
                break;
            case 2:
                userSubMenu(user, "nearest");
                break;
            case 3:
                userSubMenu(user, "both");
                break;
            case 4:
                break;
            default:
                printf("Invalid choice!\n");
        }
    } while (choice != 4);
}

void driverMenu() {
    int choice;
    do {
        printf("\n--- DRIVER MENU ---\n");
        printf("1. Register\n");
        printf("2. Show Drivers\n");
        printf("3. Update Driver\n");
        printf("4. Delete Driver\n");
        printf("5. Back\n");
        printf("Enter choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                registerDriver();
                break;
            case 2:
                showAllDrivers();
                break;
            case 3:
                updateDriver();
                break;
            case 4:
                deleteDriverMenu();
                break;
            case 5:
                break;
            default:
                printf("Invalid choice!\n");
        }
    } while (choice != 5);
}

int main() {
    srand(time(NULL));

    loadDriversFromFile();
    loadQueueFromFile();
    loadHistoryFromFile();

    printf("\n=== Cab Booking System ===\n");
    printf("Files will be created in the current working directory\n\n");

    int choice;
    do {
        printf("\n--- MAIN MENU ---\n");
        printf("1. Driver\n");
        printf("2. User\n");
        printf("3. History\n");
        printf("4. Exit\n");
        printf("Enter choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                driverMenu();
                break;
            case 2:
                userMenu();
                break;
            case 3:
                displayHistory();
                break;
            case 4:
                printf("\nThank you for using Cab Booking System!\n");
                break;
            default:
                printf("Invalid choice!\n");
        }
    } while (choice != 4);

    return 0;
}
