#include "warehouse.h"

using namespace std;


void Warehouse::writeString(ofstream& out, const string& value) {
    size_t size = value.size();
    out.write(reinterpret_cast<const char*>(&size), sizeof(size));
    out.write(value.data(), static_cast<streamsize>(size));
}

string Warehouse::readString(ifstream& in) {
    size_t size = 0;
    in.read(reinterpret_cast<char*>(&size), sizeof(size));
    if (!in || size > 1000000) throw runtime_error("Invalid binary string length.");
    string value(size, '\0');
    if (size > 0) in.read(&value[0], static_cast<streamsize>(size));
    if (!in) throw runtime_error("Unable to read binary string.");
    return value;
}

void Warehouse::saveText() const {
    ofstream out("warehouse.txt");
    if (!out) throw runtime_error("Unable to open warehouse.txt for writing.");
    out << items.size() << '\n';
    for (const auto& item : items)
        out << item.id << ' ' << quoted(item.description) << ' ' << quoted(item.unit)
            << ' ' << quoted(item.batch) << ' ' << quoted(item.storageRequirement)
            << ' ' << item.reorderLevel << ' ' << item.onHand << ' ' << item.reserved
            << ' ' << item.damaged << '\n';
    out << locations.size() << '\n';
    for (const auto& location : locations)
        out << location.id << ' ' << quoted(location.zone) << ' ' << quoted(location.rack)
            << ' ' << quoted(location.bin) << ' ' << location.capacity << ' '
            << location.quantity << '\n';
    out << receipts.size() << '\n';
    for (const auto& receipt : receipts)
        out << receipt.id << ' ' << receipt.itemId << ' ' << receipt.locationId << ' '
            << receipt.quantity << ' ' << receipt.rejected << ' '
            << quoted(receipt.supplier) << ' ' << quoted(receipt.batch) << ' '
            << quoted(receipt.receivedDate) << ' ' << quoted(receipt.inspectionStatus) << '\n';
    out << movements.size() << '\n';
    for (const auto& movement : movements)
        out << movement.id << ' ' << movement.itemId << ' ' << movement.fromLocation << ' '
            << movement.toLocation << ' ' << movement.quantity << ' '
            << quoted(movement.type) << ' ' << quoted(movement.reason) << ' '
            << quoted(movement.date) << '\n';
    out << dispatches.size() << '\n';
    for (const auto& dispatch : dispatches) {
        out << dispatch.id << ' ' << quoted(dispatch.destination) << ' '
            << quoted(dispatch.status) << ' ' << quoted(dispatch.createdDate) << ' '
            << dispatch.requested.size();
        for (const auto& pair : dispatch.requested) out << ' ' << pair.first << ' ' << pair.second;
        out << ' ' << dispatch.picked.size();
        for (const auto& pair : dispatch.picked) out << ' ' << pair.first << ' ' << pair.second;
        out << '\n';
    }
    size_t stockEntries = 0;
    for (const auto& item : stockByLocation) stockEntries += item.second.size();
    out << stockEntries << '\n';
    for (const auto& item : stockByLocation)
        for (const auto& location : item.second)
            out << item.first << ' ' << location.first << ' ' << location.second << '\n';
    if (!out) throw runtime_error("Text file writing failed.");
    cout << "Text data saved.\n";
}

void Warehouse::loadText() {
    ifstream in("warehouse.txt");
    if (!in) { cout << "Text data file not found. Starting with empty data.\n"; return; }
    items.clear(); locations.clear(); receipts.clear(); movements.clear();
    dispatches.clear(); stockByLocation.clear(); pendingOrders = queue<int>();
    itemIds.clear(); locationIds.clear(); receiptIds.clear();
    movementIds.clear(); dispatchIds.clear();
    size_t count = 0;
    if (!(in >> count) || count > 100000) throw runtime_error("Invalid item count.");
    for (size_t i = 0; i < count; ++i) {
        Item item;
        in >> item.id >> quoted(item.description) >> quoted(item.unit) >> quoted(item.batch)
           >> quoted(item.storageRequirement) >> item.reorderLevel >> item.onHand
           >> item.reserved >> item.damaged;
        if (!in) throw runtime_error("Unable to restore item records.");
        items.push_back(item); itemIds.insert(item.id);
    }
    if (!(in >> count) || count > 100000) throw runtime_error("Invalid location count.");
    for (size_t i = 0; i < count; ++i) {
        Location location;
        in >> location.id >> quoted(location.zone) >> quoted(location.rack)
           >> quoted(location.bin) >> location.capacity >> location.quantity;
        if (!in) throw runtime_error("Unable to restore location records.");
        locations.push_back(location); locationIds.insert(location.id);
    }
    if (!(in >> count) || count > 100000) throw runtime_error("Invalid receipt count.");
    for (size_t i = 0; i < count; ++i) {
        Receipt receipt;
        in >> receipt.id >> receipt.itemId >> receipt.locationId >> receipt.quantity
           >> receipt.rejected >> quoted(receipt.supplier) >> quoted(receipt.batch)
           >> quoted(receipt.receivedDate) >> quoted(receipt.inspectionStatus);
        if (!in) throw runtime_error("Unable to restore receipts.");
        receipts.push_back(receipt); receiptIds.insert(receipt.id);
    }
    if (!(in >> count) || count > 100000) throw runtime_error("Invalid movement count.");
    for (size_t i = 0; i < count; ++i) {
        StockMovement movement;
        in >> movement.id >> movement.itemId >> movement.fromLocation >> movement.toLocation
           >> movement.quantity >> quoted(movement.type) >> quoted(movement.reason)
           >> quoted(movement.date);
        if (!in) throw runtime_error("Unable to restore movements.");
        movements.push_back(movement); movementIds.insert(movement.id);
    }
    if (!(in >> count) || count > 100000) throw runtime_error("Invalid dispatch count.");
    for (size_t i = 0; i < count; ++i) {
        Dispatch dispatch;
        size_t n = 0;
        in >> dispatch.id >> quoted(dispatch.destination) >> quoted(dispatch.status)
           >> quoted(dispatch.createdDate) >> n;
        if (!in || n > 100000) throw runtime_error("Invalid dispatch data.");
        for (size_t j = 0; j < n; ++j) {
            int itemId = 0, quantity = 0;
            in >> itemId >> quantity;
            dispatch.requested[itemId] = quantity;
        }
        in >> n;
        if (!in || n > 100000) throw runtime_error("Invalid picked data.");
        for (size_t j = 0; j < n; ++j) {
            int itemId = 0, quantity = 0;
            in >> itemId >> quantity;
            dispatch.picked[itemId] = quantity;
        }
        if (!in) throw runtime_error("Unable to restore dispatch.");
        dispatches.push_back(dispatch);
        dispatchIds.insert(dispatch.id);
        if (dispatch.status == "PENDING") pendingOrders.push(dispatch.id);
    }
    if (!(in >> count) || count > 100000) throw runtime_error("Invalid stock map.");
    for (size_t i = 0; i < count; ++i) {
        int itemId = 0, locationId = 0, quantity = 0;
        in >> itemId >> locationId >> quantity;
        if (!in) throw runtime_error("Unable to restore location stock.");
        stockByLocation[itemId][locationId] = quantity;
    }
    cout << "Text data restored.\n";
}

void Warehouse::saveBinary() const {
    ofstream out("warehouse.dat", ios::binary);
    if (!out) throw runtime_error("Unable to open warehouse.dat for writing.");
    size_t count = items.size();
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (const auto& item : items) {
        out.write(reinterpret_cast<const char*>(&item.id), sizeof(item.id));
        writeString(out, item.description); writeString(out, item.unit);
        writeString(out, item.batch); writeString(out, item.storageRequirement);
        out.write(reinterpret_cast<const char*>(&item.reorderLevel), sizeof(item.reorderLevel));
        out.write(reinterpret_cast<const char*>(&item.onHand), sizeof(item.onHand));
        out.write(reinterpret_cast<const char*>(&item.reserved), sizeof(item.reserved));
        out.write(reinterpret_cast<const char*>(&item.damaged), sizeof(item.damaged));
    }
    count = locations.size();
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (const auto& location : locations) {
        out.write(reinterpret_cast<const char*>(&location.id), sizeof(location.id));
        writeString(out, location.zone); writeString(out, location.rack);
        writeString(out, location.bin);
        out.write(reinterpret_cast<const char*>(&location.capacity), sizeof(location.capacity));
        out.write(reinterpret_cast<const char*>(&location.quantity), sizeof(location.quantity));
    }
    count = receipts.size();
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (const auto& receipt : receipts) {
        out.write(reinterpret_cast<const char*>(&receipt.id), sizeof(receipt.id));
        out.write(reinterpret_cast<const char*>(&receipt.itemId), sizeof(receipt.itemId));
        out.write(reinterpret_cast<const char*>(&receipt.locationId), sizeof(receipt.locationId));
        out.write(reinterpret_cast<const char*>(&receipt.quantity), sizeof(receipt.quantity));
        out.write(reinterpret_cast<const char*>(&receipt.rejected), sizeof(receipt.rejected));
        writeString(out, receipt.supplier); writeString(out, receipt.batch);
        writeString(out, receipt.receivedDate); writeString(out, receipt.inspectionStatus);
    }
    count = movements.size();
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (const auto& movement : movements) {
        out.write(reinterpret_cast<const char*>(&movement.id), sizeof(movement.id));
        out.write(reinterpret_cast<const char*>(&movement.itemId), sizeof(movement.itemId));
        out.write(reinterpret_cast<const char*>(&movement.fromLocation), sizeof(movement.fromLocation));
        out.write(reinterpret_cast<const char*>(&movement.toLocation), sizeof(movement.toLocation));
        out.write(reinterpret_cast<const char*>(&movement.quantity), sizeof(movement.quantity));
        writeString(out, movement.type); writeString(out, movement.reason); writeString(out, movement.date);
    }
    count = dispatches.size();
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (const auto& dispatch : dispatches) {
        out.write(reinterpret_cast<const char*>(&dispatch.id), sizeof(dispatch.id));
        writeString(out, dispatch.destination); writeString(out, dispatch.status);
        writeString(out, dispatch.createdDate);
        size_t n = dispatch.requested.size();
        out.write(reinterpret_cast<const char*>(&n), sizeof(n));
        for (const auto& pair : dispatch.requested) {
            out.write(reinterpret_cast<const char*>(&pair.first), sizeof(pair.first));
            out.write(reinterpret_cast<const char*>(&pair.second), sizeof(pair.second));
        }
        n = dispatch.picked.size();
        out.write(reinterpret_cast<const char*>(&n), sizeof(n));
        for (const auto& pair : dispatch.picked) {
            out.write(reinterpret_cast<const char*>(&pair.first), sizeof(pair.first));
            out.write(reinterpret_cast<const char*>(&pair.second), sizeof(pair.second));
        }
    }
    size_t stockEntries = 0;
    for (const auto& item : stockByLocation) stockEntries += item.second.size();
    out.write(reinterpret_cast<const char*>(&stockEntries), sizeof(stockEntries));
    for (const auto& item : stockByLocation)
        for (const auto& location : item.second) {
            out.write(reinterpret_cast<const char*>(&item.first), sizeof(item.first));
            out.write(reinterpret_cast<const char*>(&location.first), sizeof(location.first));
            out.write(reinterpret_cast<const char*>(&location.second), sizeof(location.second));
        }
    if (!out) throw runtime_error("Binary file writing failed.");
    cout << "Binary data saved.\n";
}

void Warehouse::loadBinaryInternal() {
    ifstream in("warehouse.dat", ios::binary);
    if (!in) throw runtime_error("warehouse.dat not found.");
    items.clear(); locations.clear(); receipts.clear(); movements.clear();
    dispatches.clear(); stockByLocation.clear();
    itemIds.clear(); locationIds.clear(); receiptIds.clear(); movementIds.clear(); dispatchIds.clear();
    size_t count = 0;
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!in || count > 100000) throw runtime_error("Invalid binary item count.");
    for (size_t i = 0; i < count; ++i) {
        Item item;
        in.read(reinterpret_cast<char*>(&item.id), sizeof(item.id));
        item.description = readString(in); item.unit = readString(in);
        item.batch = readString(in); item.storageRequirement = readString(in);
        in.read(reinterpret_cast<char*>(&item.reorderLevel), sizeof(item.reorderLevel));
        in.read(reinterpret_cast<char*>(&item.onHand), sizeof(item.onHand));
        in.read(reinterpret_cast<char*>(&item.reserved), sizeof(item.reserved));
        in.read(reinterpret_cast<char*>(&item.damaged), sizeof(item.damaged));
        if (!in) throw runtime_error("Unable to restore binary items.");
        items.push_back(item); itemIds.insert(item.id);
    }
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!in || count > 100000) throw runtime_error("Invalid binary location count.");
    for (size_t i = 0; i < count; ++i) {
        Location location;
        in.read(reinterpret_cast<char*>(&location.id), sizeof(location.id));
        location.zone = readString(in); location.rack = readString(in); location.bin = readString(in);
        in.read(reinterpret_cast<char*>(&location.capacity), sizeof(location.capacity));
        in.read(reinterpret_cast<char*>(&location.quantity), sizeof(location.quantity));
        if (!in) throw runtime_error("Unable to restore binary locations.");
        locations.push_back(location); locationIds.insert(location.id);
    }
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!in || count > 100000) throw runtime_error("Invalid binary receipt count.");
    for (size_t i = 0; i < count; ++i) {
        Receipt receipt;
        in.read(reinterpret_cast<char*>(&receipt.id), sizeof(receipt.id));
        in.read(reinterpret_cast<char*>(&receipt.itemId), sizeof(receipt.itemId));
        in.read(reinterpret_cast<char*>(&receipt.locationId), sizeof(receipt.locationId));
        in.read(reinterpret_cast<char*>(&receipt.quantity), sizeof(receipt.quantity));
        in.read(reinterpret_cast<char*>(&receipt.rejected), sizeof(receipt.rejected));
        receipt.supplier = readString(in); receipt.batch = readString(in);
        receipt.receivedDate = readString(in); receipt.inspectionStatus = readString(in);
        if (!in) throw runtime_error("Unable to restore binary receipts.");
        receipts.push_back(receipt); receiptIds.insert(receipt.id);
    }
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!in || count > 100000) throw runtime_error("Invalid binary movement count.");
    for (size_t i = 0; i < count; ++i) {
        StockMovement movement;
        in.read(reinterpret_cast<char*>(&movement.id), sizeof(movement.id));
        in.read(reinterpret_cast<char*>(&movement.itemId), sizeof(movement.itemId));
        in.read(reinterpret_cast<char*>(&movement.fromLocation), sizeof(movement.fromLocation));
        in.read(reinterpret_cast<char*>(&movement.toLocation), sizeof(movement.toLocation));
        in.read(reinterpret_cast<char*>(&movement.quantity), sizeof(movement.quantity));
        movement.type = readString(in); movement.reason = readString(in); movement.date = readString(in);
        if (!in) throw runtime_error("Unable to restore binary movements.");
        movements.push_back(movement); movementIds.insert(movement.id);
    }
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!in || count > 100000) throw runtime_error("Invalid binary dispatch count.");
    for (size_t i = 0; i < count; ++i) {
        Dispatch dispatch;
        in.read(reinterpret_cast<char*>(&dispatch.id), sizeof(dispatch.id));
        dispatch.destination = readString(in); dispatch.status = readString(in);
        dispatch.createdDate = readString(in);
        size_t n = 0;
        in.read(reinterpret_cast<char*>(&n), sizeof(n));
        if (!in || n > 100000) throw runtime_error("Invalid binary requested items.");
        for (size_t j = 0; j < n; ++j) {
            int itemId = 0, quantity = 0;
            in.read(reinterpret_cast<char*>(&itemId), sizeof(itemId));
            in.read(reinterpret_cast<char*>(&quantity), sizeof(quantity));
            dispatch.requested[itemId] = quantity;
        }
        in.read(reinterpret_cast<char*>(&n), sizeof(n));
        if (!in || n > 100000) throw runtime_error("Invalid binary picked items.");
        for (size_t j = 0; j < n; ++j) {
            int itemId = 0, quantity = 0;
            in.read(reinterpret_cast<char*>(&itemId), sizeof(itemId));
            in.read(reinterpret_cast<char*>(&quantity), sizeof(quantity));
            dispatch.picked[itemId] = quantity;
        }
        if (!in) throw runtime_error("Unable to restore binary dispatch.");
        dispatches.push_back(dispatch); dispatchIds.insert(dispatch.id);
    }
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!in || count > 100000) throw runtime_error("Invalid binary stock map.");
    for (size_t i = 0; i < count; ++i) {
        int itemId = 0, locationId = 0, quantity = 0;
        in.read(reinterpret_cast<char*>(&itemId), sizeof(itemId));
        in.read(reinterpret_cast<char*>(&locationId), sizeof(locationId));
        in.read(reinterpret_cast<char*>(&quantity), sizeof(quantity));
        if (!in) throw runtime_error("Unable to restore binary stock map.");
        stockByLocation[itemId][locationId] = quantity;
    }
    pendingOrders = queue<int>();
    for (const auto& dispatch : dispatches)
        if (dispatch.status == "PENDING") pendingOrders.push(dispatch.id);
}

void Warehouse::loadBinary() {
    loadBinaryInternal();
    cout << "Binary data restored.\n";
}

void Warehouse::saveAll() const {
    saveText();
    saveBinary();
}
