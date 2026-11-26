#ifndef WAREHOUSE_H
#define WAREHOUSE_H

#include <algorithm>
#include <deque>
#include <fstream>
#include <iostream>
#include <list>
#include <limits>
#include <map>
#include <queue>
#include <set>
#include <stack>
#include <stdexcept>
#include <string>
#include <vector>

struct Item {
    int id = 0;
    std::string description, unit, batch, storageRequirement;
    int reorderLevel = 0, onHand = 0, reserved = 0, damaged = 0;
    int available() const { return onHand - reserved - damaged; }
};

struct Location {
    int id = 0;
    std::string zone, rack, bin;
    int capacity = 0, quantity = 0;
};

struct Receipt {
    int id = 0, itemId = 0, locationId = 0, quantity = 0, rejected = 0;
    std::string supplier, batch, receivedDate, inspectionStatus;
};

struct StockMovement {
    int id = 0, itemId = 0, fromLocation = 0, toLocation = 0;
    int quantity = 0;
    std::string type, reason, date;
};

struct Dispatch {
    int id = 0;
    std::string destination, status = "PENDING", createdDate;
    std::map<int, int> requested, picked;
};

// Overloaded quantity arithmetic is used for receipt and dispatch totals.
struct Quantity {
    int value = 0;
    Quantity() = default;
    explicit Quantity(int v) : value(v) {}
    Quantity operator+(const Quantity& other) const { return Quantity(value + other.value); }
    Quantity operator-(const Quantity& other) const { return Quantity(value - other.value); }
    bool operator<(const Quantity& other) const { return value < other.value; }
};

template <typename T>
T readNumber(const std::string& prompt, T minimum = 0);

template <typename T>
T readNumber(const std::string& prompt, T minimum) {
    T value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= minimum) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        std::cout << "Invalid number. Try again.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

std::string readText(const std::string& prompt);
bool validDate(const std::string& date);

template <typename T>
class RecordList {
    std::vector<T> records;
public:
    void add(const T& record) { records.push_back(record); }
    std::vector<T>& data() { return records; }
    const std::vector<T>& data() const { return records; }
};

template <>
class RecordList<std::string> {
    std::vector<std::string> records;
public:
    void add(const std::string& record) { records.push_back(record); }
    const std::vector<std::string>& data() const { return records; }
};

class WarehouseReport {
public:
    virtual void generate() const = 0;
    virtual ~WarehouseReport() = default;
};

class Warehouse;

class WarehouseInspector {
public:
    static int inspectItemCount(const Warehouse& warehouse);
};

class Warehouse {
    std::vector<Item> items;
    std::vector<Location> locations;
    std::list<Receipt> receipts;
    std::vector<StockMovement> movements;
    std::vector<Dispatch> dispatches;
    std::set<int> itemIds, locationIds, receiptIds, movementIds, dispatchIds;
    std::map<int, std::map<int, int> > stockByLocation; // item -> location -> quantity
    std::queue<int> pendingOrders;
    std::stack<std::string> movementHistory;
    std::deque<std::string> auditLog;
    int zoneCapacity[5][5] = {};
    static int transactionCount;

    Item* findItem(int id);
    const Item* findItem(int id) const;
    Location* findLocation(int id);
    const Location* findLocation(int id) const;
    Dispatch* findDispatch(int id);
    Receipt* findReceipt(int id);
    int nextMovementId() const;
    int locationStock(int itemId, int locationId) const;
    void setLocationStock(int itemId, int locationId, int quantity);
    void log(const std::string& message);

    static void writeString(std::ofstream& out, const std::string& value);
    static std::string readString(std::ifstream& in);
    bool validateCommonItemData(const Item& item) const;

    friend class WarehouseInspector;

public:
    Warehouse();
    Warehouse(const Warehouse&);
    ~Warehouse();

    void addItem();
    void updateItem();
    void searchItem() const;
    void sortItems();
    void addLocation();
    void updateLocation();
    void receiveGoods();
    void transferStock();
    void adjustStock();
    void cancelDispatch();

    void createDispatch();
    void pickDispatch();
    void dispatchOrder();

    void showItems() const;
    void showLocations() const;
    void showReceipts() const;
    void showMovements() const;
    void showDispatches() const;
    void pendingPicksReport() const;
    void dispatchStatusReport() const;
    void lowStockReport() const;
    void damagedReport() const;
    void locationUtilization() const;
    void stockLedgerReport() const;
    void movementReport() const;
    void processPendingQueue() const;
    void recursiveStockTotal() const;
    void filterDispatches() const;

    void saveAll() const;
    void loadText();
    void loadBinary();
    void saveText() const;
    void saveBinary() const;
    void loadBinaryInternal();
    static int getTransactionCount();
};

#endif
