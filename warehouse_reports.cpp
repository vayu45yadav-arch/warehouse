#include "warehouse.h"

#include <functional>
#include <iomanip>

using namespace std;


void Warehouse::showItems() const {
    if (items.empty()) { cout << "No item records.\n"; return; }
    cout << "\nID | Description | Unit | On-hand | Reserved | Damaged | Available | Reorder\n";
    for (const auto& item : items)
        cout << item.id << " | " << item.description << " | " << item.unit << " | "
             << item.onHand << " | " << item.reserved << " | " << item.damaged << " | "
             << item.available() << " | " << item.reorderLevel << '\n';
}

void Warehouse::showLocations() const {
    if (locations.empty()) { cout << "No storage locations.\n"; return; }
    for (const auto& location : locations)
        cout << location.id << " | " << location.zone << "/" << location.rack << "/"
             << location.bin << " | " << location.quantity << "/" << location.capacity << '\n';
}

void Warehouse::showReceipts() const {
    if (receipts.empty()) { cout << "No goods receipts.\n"; return; }
    for (const auto& receipt : receipts)
        cout << receipt.id << " | Item " << receipt.itemId << " | Supplier " << receipt.supplier
             << " | " << receipt.quantity << " received | " << receipt.rejected
             << " rejected | " << receipt.receivedDate << " | " << receipt.inspectionStatus << '\n';
}

void Warehouse::showMovements() const {
    if (movements.empty()) { cout << "No stock movements.\n"; return; }
    stockLedgerReport();
}

void Warehouse::showDispatches() const {
    if (dispatches.empty()) { cout << "No dispatch orders.\n"; return; }
    for (const auto& dispatch : dispatches) {
        cout << dispatch.id << " | " << dispatch.destination << " | " << dispatch.status << " | Items:";
        for (const auto& pair : dispatch.requested)
            cout << " " << pair.first << ":" << pair.second;
        cout << '\n';
    }
}

class LowStockReportImpl : public WarehouseReport {
    vector<Item> items;
public:
    explicit LowStockReportImpl(const vector<Item>& source) : items(source) {}
    void generate() const override {
        cout << "\nLOW-STOCK REPORT\n";
        bool found = false;
        for (const auto& item : items) {
            if (item.available() <= item.reorderLevel) {
                cout << item.id << " | " << item.description << " | Available "
                     << item.available() << " | Reorder " << item.reorderLevel << '\n';
                found = true;
            }
        }
        if (!found) cout << "No low-stock items.\n";
    }
};

void Warehouse::lowStockReport() const {
    LowStockReportImpl report(items);
    WarehouseReport* base = &report;
    base->generate();
}

void Warehouse::damagedReport() const {
    cout << "\nDAMAGED-STOCK REPORT\n";
    bool found = false;
    for (const auto& item : items) {
        if (item.damaged > 0) {
            cout << item.id << " | " << item.description << " | Damaged " << item.damaged << '\n';
            found = true;
        }
    }
    if (!found) cout << "No damaged stock.\n";
}

void Warehouse::locationUtilization() const {
    cout << "\nLOCATION UTILIZATION\n";
    bool empty = locations.empty();
    if (empty) { cout << "No storage locations.\n"; return; }
    for (const auto& location : locations) {
        double percent = location.capacity == 0 ? 0.0 :
                         100.0 * location.quantity / location.capacity;
        cout << location.id << " | " << location.quantity << "/" << location.capacity
             << " | " << fixed << setprecision(1) << percent << "%\n";
    }
}

void Warehouse::stockLedgerReport() const {
    cout << "\nSTOCK LEDGER / MOVEMENT HISTORY\n";
    if (movements.empty()) { cout << "No stock movements.\n"; return; }
    for (const auto& movement : movements)
        cout << movement.id << " | " << movement.type << " | Item " << movement.itemId
             << " | Qty " << movement.quantity << " | From " << movement.fromLocation
             << " | To " << movement.toLocation << " | " << movement.reason
             << " | " << movement.date << '\n';
}

void Warehouse::movementReport() const {
    if (movementHistory.empty()) { cout << "No movement history.\n"; return; }
    stack<string> copy = movementHistory;
    while (!copy.empty()) {
        cout << copy.top() << '\n';
        copy.pop();
    }
}

void Warehouse::pendingPicksReport() const {
    cout << "\nPENDING PICKS\n";
    bool found = false;
    for (const auto& dispatch : dispatches) {
        if (dispatch.status == "PENDING" || dispatch.status == "PICKED") {
            cout << dispatch.id << " | " << dispatch.destination << " | " << dispatch.status << '\n';
            found = true;
        }
    }
    if (!found) cout << "No pending picks.\n";
}

void Warehouse::dispatchStatusReport() const {
    cout << "\nDISPATCH STATUS\n";
    if (dispatches.empty()) { cout << "No dispatch records.\n"; return; }
    map<string, int> totals;
    for (const auto& dispatch : dispatches) ++totals[dispatch.status];
    for (const auto& pair : totals) cout << pair.first << ": " << pair.second << '\n';
}

void Warehouse::processPendingQueue() const {
    if (pendingOrders.empty()) { cout << "No dispatches in the queue.\n"; return; }
    cout << "Pending queue (FIFO): ";
    queue<int> copy = pendingOrders;
    while (!copy.empty()) { cout << copy.front() << ' '; copy.pop(); }
    cout << '\n';
}

void Warehouse::recursiveStockTotal() const {
    function<int(size_t)> calculate = [&](size_t index) -> int {
        if (index == items.size()) return 0;
        return items[index].available() + calculate(index + 1);
    };
    cout << "Total available stock: " << calculate(0) << '\n';
}

void Warehouse::filterDispatches() const {
    string status = readText("Status filter (PENDING/PICKED/DISPATCHED/CANCELLED): ");
    typedef bool (*DispatchFilter)(const Dispatch&, const string&);
    DispatchFilter predicate = [](const Dispatch& dispatch, const string& wanted) {
        return dispatch.status == wanted;
    };
    bool found = false;
    for (const auto& dispatch : dispatches) {
        if (predicate(dispatch, status)) {
            cout << dispatch.id << " | " << dispatch.destination << " | " << dispatch.status << '\n';
            found = true;
        }
    }
    if (!found) cout << "No matching dispatches.\n";
}
