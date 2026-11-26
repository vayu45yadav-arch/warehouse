#include "warehouse.h"

using namespace std;

void Warehouse::addItem() {
    Item item;
    item.id = readNumber<int>("Item ID: ", 1);
    if (itemIds.count(item.id)) throw runtime_error("Duplicate item ID.");
    item.description = readText("Description: ");
    item.unit = readText("Unit: ");
    item.batch = readText("Batch/lot reference: ");
    item.reorderLevel = readNumber<int>("Reorder level: ", 0);
    item.storageRequirement = readText("Storage requirement: ");
    if (!validateCommonItemData(item)) throw runtime_error("Invalid item data.");
    items.push_back(item);
    itemIds.insert(item.id);
    ++transactionCount;
    log("Registered item " + to_string(item.id));
    cout << "Item registered. Count inspected by friend: "
         << WarehouseInspector::inspectItemCount(*this) << '\n';
}

void Warehouse::updateItem() {
    int id = readNumber<int>("Item ID: ", 1);
    Item* item = findItem(id);
    if (!item) throw runtime_error("Item not found.");
    item->description = readText("New description: ");
    item->unit = readText("New unit: ");
    item->reorderLevel = readNumber<int>("New reorder level: ", 0);
    item->storageRequirement = readText("New storage requirement: ");
    log("Updated item " + to_string(id));
    cout << "Item updated.\n";
}

void Warehouse::searchItem() const {
    int id = readNumber<int>("Item ID to search: ", 1);
    auto it = find_if(items.begin(), items.end(),
                      [id](const Item& item) { return item.id == id; });
    if (it == items.end()) { cout << "Item not found.\n"; return; }
    cout << it->id << " | " << it->description << " | Unit " << it->unit
         << " | On-hand " << it->onHand << " | Reserved " << it->reserved
         << " | Damaged " << it->damaged << " | Available " << it->available() << '\n';
}

void Warehouse::sortItems() {
    sort(items.begin(), items.end(),
         [](const Item& a, const Item& b) { return a.description < b.description; });
    cout << "Items sorted by description.\n";
    showItems();
}

void Warehouse::addLocation() {
    Location location;
    location.id = readNumber<int>("Location ID: ", 1);
    if (locationIds.count(location.id)) throw runtime_error("Duplicate location ID.");
    location.zone = readText("Zone: ");
    location.rack = readText("Rack: ");
    location.bin = readText("Bin: ");
    location.capacity = readNumber<int>("Location capacity: ", 1);
    locations.push_back(location);
    locationIds.insert(location.id);
    int zoneIndex = static_cast<int>(toupper(location.zone.empty() ? 'A' : location.zone[0]) - 'A') % 5;
    int rackIndex = static_cast<int>(location.rack.empty() ? '1' : location.rack[0]) % 5;
    zoneCapacity[abs(zoneIndex)][rackIndex % 5] += location.capacity;
    ++transactionCount;
    log("Registered location " + to_string(location.id));
    cout << "Storage location registered.\n";
}

void Warehouse::updateLocation() {
    int id = readNumber<int>("Location ID: ", 1);
    Location* location = findLocation(id);
    if (!location) throw runtime_error("Location not found.");
    location->zone = readText("New zone: ");
    location->rack = readText("New rack: ");
    location->bin = readText("New bin: ");
    int newCapacity = readNumber<int>("New capacity: ", 1);
    if (newCapacity < location->quantity) throw runtime_error("Capacity below stored quantity.");
    location->capacity = newCapacity;
    log("Updated location " + to_string(id));
    cout << "Storage location updated.\n";
}

