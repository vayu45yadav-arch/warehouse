# Warehouse Inventory & Goods Dispatch Management System

## Overview

This is a console application for managing warehouse inventory and goods
dispatch operations. It provides item and location registration, receipts,
location-wise stock control, dispatch reservations and picking, reports,
transaction history, and text/binary persistence.

The system is organized into feature modules so that major responsibilities
remain separated.

## Features

- Register and update inventory items.
- Search and sort items.
- Register and update storage locations.
- Receive goods and put accepted quantity into a location.
- Track rejected/damaged quantity separately.
- Transfer stock between locations.
- Adjust available stock.
- Create, pick, dispatch, and cancel dispatch orders.
- Reserve stock for pending dispatches.
- View stock, receipts, movements, locations, and dispatches.
- Generate low-stock, damaged-stock, utilization, and dispatch reports.
- Save and restore data in text and binary formats.

## Requirements

- A C++17-compatible compiler, such as GNU g++ or MinGW-w64.
- Windows PowerShell or another terminal for running the console application.

## Build and Run

From the project directory:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp warehouse.cpp -o ans.exe
.\ans.exe
```

On exit, the application saves both text and binary data. It also loads the text
file automatically at startup when that file exists.

## Source Layout

| File | Responsibility |
|---|---|
| `main.cpp` | Console menu and application control flow |
| `warehouse.h` | Record structures, containers, templates, and `Warehouse` API |
| `warehouse.cpp` | Compatibility aggregator that includes implementation modules |
| `warehouse_utils.cpp` | Validation, ID lookup, logging, stock helpers, and core state |
| `warehouse_items_locations.cpp` | Item and storage-location operations |
| `warehouse_stock.cpp` | Goods receipts, stock transfers, adjustments, and displays |
| `warehouse_dispatch.cpp` | Dispatch creation, picking, dispatch, and cancellation |
| `warehouse_reports.cpp` | Reports, queue processing, history, and filtering |
| `warehouse_persistence.cpp` | Text and binary save/load implementations |
| `warehouse.txt` | Human-readable persistence file |
| `warehouse.dat` | Binary persistence file |

The `.cpp` modules are included by `warehouse.cpp`, preserving the simple build
command without requiring additional object files. They can also be compiled
as separate translation units if build files are added later.

## Core Data Model

### Item

An item contains an ID, description, unit, batch/lot, storage requirements,
reorder level, on-hand quantity, reserved quantity, and damaged quantity.

The available quantity is calculated as:

```text
on-hand - reserved - damaged
```

### Location

A location contains an ID, zone, rack, bin, capacity, and occupied quantity.
Each location may hold quantities for multiple items.

### Receipt

A receipt records an item, received quantity, rejected quantity, supplier,
batch/lot, received date, inspection status, and put-away location.

### StockMovement

A movement records stock changes caused by receipt, transfer, adjustment, or
dispatch. It includes source/destination locations, quantity, reason, type,
date, and movement ID.

### Dispatch

A dispatch contains a destination, creation date, status, requested item
quantities, and picked item quantities.

## Menu

| Option | Function |
|---|---|
| 1-2 | Register or update an item |
| 3-4 | Register or update a location |
| 5 | Receive goods and put accepted stock away |
| 6 | Transfer stock between locations |
| 7 | Adjust/remove stock |
| 8 | Create a dispatch and reserve stock |
| 9 | Enter picked quantities |
| 10 | Dispatch a picked order |
| 11 | Cancel a pending dispatch |
| 12-16 | Display items, locations, receipts, movements, or dispatches |
| 17 | Display stock ledger |
| 18-22 | Produce low-stock, damaged-stock, utilization, pending-pick, or status reports |
| 23 | Search for an item |
| 24 | Sort items by description |
| 25 | Calculate total available stock recursively |
| 26 | Filter dispatches by status |
| 27 | Display the pending dispatch queue |
| 28 | Display movement history |
| 29 | Save text and binary data |
| 30 | Load text data |
| 31 | Load binary data |
| 32 | Display the completed transaction count |
| 0 | Save and exit |

## Standard Workflows

### Goods Receipt

1. Enter a unique receipt number and item ID.
2. Enter the received and rejected quantities.
3. Enter supplier, batch/lot, received date, and inspection status.
4. If quantity was accepted, select a storage location with enough capacity.
5. The accepted quantity is added to the item and location; rejected quantity
   is added to damaged stock.

### Stock Transfer

1. Select an item and two different locations.
2. Enter the transfer quantity.
3. The transfer is accepted only if sufficient item availability and source
   location quantity exist, and destination capacity is sufficient.

### Dispatch

1. Create a `PENDING` dispatch with requested items and quantities.
2. Available stock is reserved for each requested item.
3. Confirm picking to change the dispatch to `PICKED`.
4. Dispatch the picked order to change it to `DISPATCHED`.
5. A pending dispatch can be cancelled; reservations are released.

## Status Rules

- Dispatch status transitions are:
  `PENDING -> PICKED -> DISPATCHED`.
- Only `PENDING` dispatches can be cancelled.
- A dispatch can only be dispatched after it is `PICKED`.
- Picked quantity cannot exceed requested quantity.
- Requested quantity must not exceed currently available stock.
- Duplicate item, location, receipt, movement, and dispatch IDs are rejected.
- Invalid numeric input, missing records, and invalid dates are reported as
  user-facing errors without terminating the application.

## Persistence

Option 29 saves both:

- `warehouse.txt` as quoted, human-readable text.
- `warehouse.dat` as length-delimited binary strings and binary numeric fields.

Option 30 replaces the in-memory text data with `warehouse.txt`. Option 31
restores `warehouse.dat`. On startup, the application attempts to load text
data. On exit, it attempts to save both formats.

Persistence restores items, locations, receipts, movements, dispatches, item
location-stock maps, dispatch pending IDs, and ID sets.

## Containers and Algorithms

The implementation demonstrates or uses:

- `vector` for items, movements, and locations.
- `list` for receipts.
- `map` for location-stock and dispatch item quantities.
- `set` for duplicate-ID tracking.
- `queue` for pending dispatch IDs.
- `stack` for movement history.
- `deque` for the bounded audit log.
- Linear search, sorting, filtering, and recursive stock calculation.

## Error Handling

Domain operations throw `std::runtime_error` for invalid state, missing records,
duplicate IDs, capacity violations, and date/inspection-status errors. The
menu catches exceptions and prints `Error: <message>` so the application can
continue running.

At startup and shutdown, persistence failures are reported as warnings or
save failures rather than allowed to crash unexpectedly.
