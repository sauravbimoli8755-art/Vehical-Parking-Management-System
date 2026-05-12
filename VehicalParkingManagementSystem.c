#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ============================================================
//   VEHICLE PARKING MANAGEMENT SYSTEM - C Backend
// ============================================================

#define MAX_SLOTS    48
#define MAX_FLOORS   2
#define SLOTS_PER_FLOOR 24
#define ROWS         3
#define COLS         8
#define MAX_PLATE    20
#define MAX_NAME     50
#define MAX_TYPE     10
#define DATA_FILE    "parking_data.txt"

// ===== ENUMS =====
typedef enum {
    FREE     = 0,
    OCCUPIED = 1,
    RESERVED = 2
} SlotStatus;

// ===== STRUCTS =====
typedef struct {
    char     slot_id[10];
    int      floor;
    SlotStatus status;
    char     plate[MAX_PLATE];
    char     owner[MAX_NAME];
    char     vehicle_type[MAX_TYPE];
    time_t   entry_time;
    double   fee;
} ParkingSlot;

typedef struct {
    char     plate[MAX_PLATE];
    char     slot_id[10];
    int      floor;
    char     status[5];    // "IN" or "OUT"
    char     timestamp[30];
} ActivityLog;

// ===== GLOBALS =====
ParkingSlot  slots[MAX_FLOORS][SLOTS_PER_FLOOR];
ActivityLog  log_entries[500];
int          log_count = 0;

// ===== HELPER: FORMAT TIME =====
void format_time(time_t t, char *buf) {
    struct tm *tm_info = localtime(&t);
    strftime(buf, 30, "%Y-%m-%d %H:%M:%S", tm_info);
}

// ===== INITIALIZE SLOTS =====
void init_parking() {
    char rows[] = {'A', 'B', 'C'};
    int idx;
    for (int f = 0; f < MAX_FLOORS; f++) {
        idx = 0;
        for (int r = 0; r < ROWS; r++) {
            for (int c = 1; c <= COLS; c++, idx++) {
                sprintf(slots[f][idx].slot_id, "%c-%02d", rows[r], c);
                slots[f][idx].floor = f + 1;
                slots[f][idx].status = FREE;
                strcpy(slots[f][idx].plate, "");
                strcpy(slots[f][idx].owner, "");
                strcpy(slots[f][idx].vehicle_type, "");
                slots[f][idx].entry_time = 0;
                slots[f][idx].fee = 0.0;
            }
        }
    }
    printf("  [OK] Parking initialized: %d floors, %d slots each.\n",
           MAX_FLOORS, SLOTS_PER_FLOOR);
}

// ===== DISPLAY MAP =====
void display_map(int floor) {
    char rows[] = {'A', 'B', 'C'};
    int f = floor - 1;
    printf("\n  +----- PARKING MAP : FLOOR %d -----+\n", floor);
    printf("  | %-8s", "");
    for (int c = 1; c <= COLS; c++) printf("  C%02d ", c);
    printf("|\n");

    int idx;
    for (int r = 0; r < ROWS; r++) {
        printf("  | ROW %c  ", rows[r]);
        for (int c = 0; c < COLS; c++) {
            idx = r * COLS + c;
            switch (slots[f][idx].status) {
                case FREE:     printf("[--] "); break;
                case OCCUPIED: printf("[XX] "); break;
                case RESERVED: printf("[RR] "); break;
            }
        }
        printf("|\n");
    }
    printf("  +-----------------------------------+\n");
    printf("  Legend: [--]=Free  [XX]=Occupied  [RR]=Reserved\n\n");
}

// ===== FIND FREE SLOT =====
int find_free_slot(int floor) {
    int f = floor - 1;
    for (int i = 0; i < SLOTS_PER_FLOOR; i++) {
        if (slots[f][i].status == FREE) return i;
    }
    return -1;
}

// ===== FIND SLOT BY ID =====
int find_slot_by_id(int floor, const char *id) {
    int f = floor - 1;
    for (int i = 0; i < SLOTS_PER_FLOOR; i++) {
        if (strcmp(slots[f][i].slot_id, id) == 0) return i;
    }
    return -1;
}

// ===== FIND SLOT BY PLATE =====
int find_slot_by_plate(const char *plate, int *out_floor) {
    for (int f = 0; f < MAX_FLOORS; f++) {
        for (int i = 0; i < SLOTS_PER_FLOOR; i++) {
            if (strcmp(slots[f][i].plate, plate) == 0 &&
                slots[f][i].status == OCCUPIED) {
                *out_floor = f;
                return i;
            }
        }
    }
    return -1;
}

// ===== LOG ACTIVITY =====
void log_activity(const char *plate, const char *slot_id,
                  int floor, const char *status) {
    ActivityLog *entry = &log_entries[log_count % 500];
    strcpy(entry->plate,   plate);
    strcpy(entry->slot_id, slot_id);
    entry->floor = floor;
    strcpy(entry->status, status);
    time_t now = time(NULL);
    format_time(now, entry->timestamp);
    log_count++;
}

// ===== PARK VEHICLE =====
void park_vehicle() {
    char plate[MAX_PLATE], owner[MAX_NAME], type[MAX_TYPE];
    int floor;

    printf("\n  --- PARK VEHICLE ---\n");
    printf("  Enter Plate Number  : ");
    scanf(" %s", plate);
    printf("  Enter Owner Name    : ");
    scanf(" %[^\n]", owner);
    printf("  Vehicle Type (Car/Bike/SUV/Truck/Bus): ");
    scanf(" %s", type);
    printf("  Enter Floor (1 or 2): ");
    scanf("%d", &floor);

    if (floor < 1 || floor > MAX_FLOORS) {
        printf("  [ERROR] Invalid floor.\n");
        return;
    }

    int idx = find_free_slot(floor);
    if (idx == -1) {
        printf("  [ERROR] No free slots on Floor %d!\n", floor);
        return;
    }

    ParkingSlot *s = &slots[floor - 1][idx];
    strcpy(s->plate,        plate);
    strcpy(s->owner,        owner);
    strcpy(s->vehicle_type, type);
    s->status     = OCCUPIED;
    s->entry_time = time(NULL);
    s->fee        = 0.0;

    char tbuf[30];
    format_time(s->entry_time, tbuf);
    log_activity(plate, s->slot_id, floor, "IN");

    printf("\n  [OK] Vehicle Parked!\n");
    printf("  +-------------------------------+\n");
    printf("  | Slot    : %-19s |\n", s->slot_id);
    printf("  | Floor   : %-19d |\n", floor);
    printf("  | Plate   : %-19s |\n", plate);
    printf("  | Owner   : %-19s |\n", owner);
    printf("  | Time In : %-19s |\n", tbuf);
    printf("  +-------------------------------+\n");
}

// ===== CALCULATE FEE =====
double calculate_fee(time_t entry, const char *type) {
    double hours = difftime(time(NULL), entry) / 3600.0;
    if (hours < 1.0) hours = 1.0;
    double rate = 30.0;  // base per hour (INR)
    if (strcmp(type, "SUV")   == 0) rate = 40.0;
    if (strcmp(type, "Truck") == 0) rate = 60.0;
    if (strcmp(type, "Bus")   == 0) rate = 80.0;
    if (strcmp(type, "Bike")  == 0) rate = 15.0;
    return hours * rate;
}

// ===== EXIT VEHICLE =====
void exit_vehicle() {
    char plate[MAX_PLATE];
    int floor_idx, slot_idx;

    printf("\n  --- VEHICLE EXIT ---\n");
    printf("  Enter Plate Number: ");
    scanf(" %s", plate);

    slot_idx = find_slot_by_plate(plate, &floor_idx);
    if (slot_idx == -1) {
        printf("  [ERROR] Vehicle not found: %s\n", plate);
        return;
    }

    ParkingSlot *s = &slots[floor_idx][slot_idx];
    double fee = calculate_fee(s->entry_time, s->vehicle_type);

    char tin[30], tout[30];
    format_time(s->entry_time, tin);
    format_time(time(NULL),   tout);
    double hours = difftime(time(NULL), s->entry_time) / 3600.0;

    printf("\n  PARKING RECEIPT\n");
    printf("  +-------------------------------+\n");
    printf("  | Slot     : %-18s |\n", s->slot_id);
    printf("  | Floor    : %-18d |\n", s->floor);
    printf("  | Plate    : %-18s |\n", s->plate);
    printf("  | Owner    : %-18s |\n", s->owner);
    printf("  | Type     : %-18s |\n", s->vehicle_type);
    printf("  | Time In  : %-18s |\n", tin);
    printf("  | Time Out : %-18s |\n", tout);
    printf("  | Duration : %-14.2f hrs |\n", hours < 1 ? 1.0 : hours);
    printf("  | TOTAL FEE: Rs. %-11.2f |\n", fee);
    printf("  +-------------------------------+\n");

    log_activity(s->plate, s->slot_id, s->floor, "OUT");

    // Free the slot
    strcpy(s->plate, "");
    strcpy(s->owner, "");
    strcpy(s->vehicle_type, "");
    s->status     = FREE;
    s->entry_time = 0;
    s->fee        = 0.0;

    printf("  [OK] Slot %s is now free.\n", slots[floor_idx][slot_idx].slot_id);
}

// ===== RESERVE SLOT =====
void reserve_slot() {
    char slot_id[10];
    int  floor;

    printf("\n  --- RESERVE SLOT ---\n");
    printf("  Enter Floor (1/2)  : ");
    scanf("%d", &floor);
    printf("  Enter Slot ID (e.g. A-01): ");
    scanf(" %s", slot_id);

    int idx = find_slot_by_id(floor, slot_id);
    if (idx == -1) {
        printf("  [ERROR] Slot %s not found on Floor %d.\n", slot_id, floor);
        return;
    }

    ParkingSlot *s = &slots[floor - 1][idx];
    if (s->status != FREE) {
        printf("  [ERROR] Slot %s is not free.\n", slot_id);
        return;
    }

    s->status = RESERVED;
    strcpy(s->plate, "RESERVED");
    printf("  [OK] Slot %s on Floor %d is now RESERVED.\n", slot_id, floor);
}

// ===== SHOW STATISTICS =====
void show_statistics() {
    int total = MAX_FLOORS * SLOTS_PER_FLOOR;
    int free = 0, occupied = 0, reserved = 0;

    for (int f = 0; f < MAX_FLOORS; f++)
        for (int i = 0; i < SLOTS_PER_FLOOR; i++) {
            if (slots[f][i].status == FREE)     free++;
            if (slots[f][i].status == OCCUPIED) occupied++;
            if (slots[f][i].status == RESERVED) reserved++;
        }

    printf("\n  +--- PARKING STATISTICS ---+\n");
    printf("  | Total Slots : %-10d |\n", total);
    printf("  | Available   : %-10d |\n", free);
    printf("  | Occupied    : %-10d |\n", occupied);
    printf("  | Reserved    : %-10d |\n", reserved);
    printf("  | Occupancy   : %-8.1f%% |\n",
           (double)occupied / total * 100.0);
    printf("  +--------------------------+\n");
}

// ===== SHOW ACTIVITY LOG =====
void show_log() {
    int show = log_count < 10 ? log_count : 10;
    printf("\n  +--- RECENT ACTIVITY (last %d) ---+\n", show);
    printf("  %-15s %-7s %-3s %-4s  %-20s\n",
           "PLATE", "SLOT", "FL", "STAT", "TIMESTAMP");
    printf("  %s\n", "-----------------------------------------------------");
    for (int i = log_count - 1; i >= log_count - show && i >= 0; i--) {
        ActivityLog *e = &log_entries[i % 500];
        printf("  %-15s %-7s %-3d %-4s  %-20s\n",
               e->plate, e->slot_id, e->floor,
               e->status, e->timestamp);
    }
    printf("\n");
}

// ===== SAVE DATA =====
void save_data() {
    FILE *fp = fopen(DATA_FILE, "w");
    if (!fp) { printf("  [ERROR] Cannot save data!\n"); return; }
    for (int f = 0; f < MAX_FLOORS; f++) {
        for (int i = 0; i < SLOTS_PER_FLOOR; i++) {
            ParkingSlot *s = &slots[f][i];
            fprintf(fp, "%s|%d|%d|%s|%s|%s|%ld\n",
                s->slot_id, s->floor, (int)s->status,
                s->plate, s->owner, s->vehicle_type,
                (long)s->entry_time);
        }
    }
    fclose(fp);
    printf("  [OK] Data saved to %s\n", DATA_FILE);
}

// ===== LOAD DATA =====
void load_data() {
    FILE *fp = fopen(DATA_FILE, "r");
    if (!fp) { printf("  [INFO] No saved data found. Starting fresh.\n"); return; }
    char line[200];
    while (fgets(line, sizeof(line), fp)) {
        char sid[10], plate[20], owner[50], type[10];
        int  fl, st;
        long et;
        if (sscanf(line, "%9[^|]|%d|%d|%19[^|]|%49[^|]|%9[^|]|%ld",
                   sid, &fl, &st, plate, owner, type, &et) == 7) {
            int idx = find_slot_by_id(fl, sid);
            if (idx >= 0) {
                ParkingSlot *s = &slots[fl - 1][idx];
                s->status = (SlotStatus)st;
                strcpy(s->plate, plate);
                strcpy(s->owner, owner);
                strcpy(s->vehicle_type, type);
                s->entry_time = (time_t)et;
            }
        }
    }
    fclose(fp);
    printf("  [OK] Data loaded from %s\n", DATA_FILE);
}

// ===== SEARCH VEHICLE =====
void search_vehicle() {
    char plate[MAX_PLATE];
    printf("\n  Enter Plate Number to Search: ");
    scanf(" %s", plate);
    int floor_idx, idx;
    idx = find_slot_by_plate(plate, &floor_idx);
    if (idx == -1) {
        printf("  [NOT FOUND] %s is not currently parked.\n", plate);
        return;
    }
    ParkingSlot *s = &slots[floor_idx][idx];
    char tbuf[30];
    format_time(s->entry_time, tbuf);
    printf("\n  [FOUND]\n");
    printf("  Slot: %s | Floor: %d | Owner: %s | Type: %s | In: %s\n",
           s->slot_id, s->floor, s->owner, s->vehicle_type, tbuf);
}

// ===== MAIN MENU =====
int main() {
    int choice;
    int floor;

    printf("\n  ==========================================\n");
    printf("     PARKX - Vehicle Parking Management\n");
    printf("  ==========================================\n");

    init_parking();
    load_data();

    while (1) {
        printf("\n  +----- MAIN MENU -----+\n");
        printf("  | 1. Park Vehicle     |\n");
        printf("  | 2. Vehicle Exit     |\n");
        printf("  | 3. View Parking Map |\n");
        printf("  | 4. Reserve Slot     |\n");
        printf("  | 5. Search Vehicle   |\n");
        printf("  | 6. Statistics       |\n");
        printf("  | 7. Activity Log     |\n");
        printf("  | 8. Save & Exit      |\n");
        printf("  +---------------------+\n");
        printf("  Choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1: park_vehicle(); break;
            case 2: exit_vehicle(); break;
            case 3:
                printf("  Floor (1/2): ");
                scanf("%d", &floor);
                display_map(floor);
                break;
            case 4: reserve_slot(); break;
            case 5: search_vehicle(); break;
            case 6: show_statistics(); break;
            case 7: show_log(); break;
            case 8:
                save_data();
                printf("  Goodbye!\n");
                return 0;
            default:
                printf("  Invalid choice. Try again.\n");
        }
    }
    return 0;
}
