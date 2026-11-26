#include "warehouse.h"

#include <cctype>
#include <functional>
#include <iomanip>
#include <sstream>

using namespace std;

int Warehouse::transactionCount = 0;

int WarehouseInspector::inspectItemCount(const Warehouse& warehouse) {
    return static_cast<int>(warehouse.items.size());
}

string readText(const string& prompt) {
    string value;
    do {
        cout << prompt;
        getline(cin, value);
        if (!value.empty()) return value;
        cout << "This field is required.\n";
    } while (true);
}

bool validDate(const string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
    for (size_t i = 0; i < date.size(); ++i)
        if (i != 4 && i != 7 && !isdigit(static_cast<unsigned char>(date[i]))) return false;
    int year = stoi(date.substr(0, 4));
    int month = stoi(date.substr(5, 2));
    int day = stoi(date.substr(8, 2));
    if (year < 2000 || month < 1 || month > 12 || day < 1) return false;
    int days = 31;
    if (month == 4 || month == 6 || month == 9 || month == 11) days = 30;
    if (month == 2) {
        bool leap = (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
        days = leap ? 29 : 28;
    }
    return day <= days;
}

Warehouse::Warehouse() {}
Warehouse::Warehouse(const Warehouse& other)
    : items(other.items), locations(other.locations), receipts(other.receipts),
      movements(other.movements), dispatches(other.dispatches),
      itemIds(other.itemIds), locationIds(other.locationIds),
      receiptIds(other.receiptIds), movementIds(other.movementIds),
      dispatchIds(other.dispatchIds), stockByLocation(other.stockByLocation),
      pendingOrders(other.pendingOrders), movementHistory(other.movementHistory),
      auditLog(other.auditLog) {}
Warehouse::~Warehouse() {}

Item* Warehouse::findItem(int id) {
    for (auto& item : items) if (item.id == id) return &item;
    return nullptr;
}
const Item* Warehouse::findItem(int id) const {
    for (const auto& item : items) if (item.id == id) return &item;
    return nullptr;
}
Location* Warehouse::findLocation(int id) {
    for (auto& location : locations) if (location.id == id) return &location;
    return nullptr;
}
const Location* Warehouse::findLocation(int id) const {
    for (const auto& location : locations) if (location.id == id) return &location;
    return nullptr;
}
Dispatch* Warehouse::findDispatch(int id) {
    for (auto& dispatch : dispatches) if (dispatch.id == id) return &dispatch;
    return nullptr;
}
Receipt* Warehouse::findReceipt(int id) {
    for (auto& receipt : receipts) if (receipt.id == id) return &receipt;
    return nullptr;
}

int Warehouse::locationStock(int itemId, int locationId) const {
    auto itemIt = stockByLocation.find(itemId);
    if (itemIt == stockByLocation.end()) return 0;
    auto locationIt = itemIt->second.find(locationId);
    return locationIt == itemIt->second.end() ? 0 : locationIt->second;
}

void Warehouse::setLocationStock(int itemId, int locationId, int quantity) {
    if (quantity == 0) stockByLocation[itemId].erase(locationId);
    else stockByLocation[itemId][locationId] = quantity;
}

void Warehouse::log(const string& message) {
    movementHistory.push(message);
    auditLog.push_back(message);
    if (auditLog.size() > 100) auditLog.pop_front();
}

int Warehouse::nextMovementId() const {
    int id = 1;
    while (movementIds.count(id)) ++id;
    return id;
}

bool Warehouse::validateCommonItemData(const Item&) const { return true; }
int Warehouse::getTransactionCount() { return transactionCount; }
