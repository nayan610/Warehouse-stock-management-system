# Warehouse-stock-management-system
# Warehouse Stock Management System

A console-based inventory management application written in C++ (`warehouse stock management.cpp`) that utilizes a **Binary Search Tree (BST)** for fast product indexing and a **Singly Linked List** to maintain a chronological log of stock transactions.

---

## Features

- **Add New Products (BST Insert):** Register new items with a unique integer Product ID, Name, Initial Quantity, Unit Price, and Reorder Alert Level. Prevents duplicate IDs.
- **Stock Updates (Inbound & Outbound):**
  - **Stock IN (Restock):** Increment stock quantities for incoming inventory.
  - **Stock OUT (Dispatch):** Deduct stock for outgoing orders with built-in validation to prevent dispatching more units than currently available.
- **Fast Product Lookup:**
  - **Search by ID:** Leverages Binary Search Tree traversal for $O(\log n)$ average lookup time.
  - **Search by Name:** Case-insensitive substring/partial keyword search across the entire inventory tree.
- **Sorted Inventory View:** Performs an **In-Order Traversal** of the BST to display all products sorted ascending by Product ID, complete with `[OK]` or `[LOW STOCK]` status indicators.
- **Low-Stock Reorder Alerts:** Scans the warehouse inventory and highlights any SKU whose current quantity has fallen to or below its configured reorder threshold.
- **Transaction History Log:** Uses a **Linked List** (`historyHead`) to record `ADDED`, `STOCK_IN`, `STOCK_OUT`, and `DELETED` actions, displaying the most recent transactions first.
- **Remove Products (BST Delete):** Safely removes discontinued items from the BST while preserving tree structure and logging the deletion.
- **Preloaded Sample Data:** Initializes with sample inventory items (e.g., *Wireless Mouse*, *Mechanical Keyboard*, *USB-C Hub*) for immediate testing.
- **Memory Management:** Properly frees all dynamically allocated BST nodes and linked list transaction records upon exit.

---

## Data Structures & Architecture

| Data Structure | Purpose | Key Functions |
| :--- | :--- | :--- |
| **Binary Search Tree (BST)** | Stores `Product` records keyed by `Product ID` for efficient insertion, deletion, lookup, and sorted reporting. | `insertProduct`, `searchByID`, `searchByName`, `deleteProduct`, `displayInventory`, `checkLowStock`, `freeBST` |
| **Singly Linked List** | Acts as a stack/prepend log (`historyHead`) to track all inventory movements in reverse-chronological order (latest first). | `logTransaction`, `displayTransactions`, `freeTransactions` |

---

## Tech Stack

- **Language:** C++ (compiled with GNU GCC / MinGW-w64 `4.9.2`, 64-bit)
- **Standard Libraries:** `<cstdio>`, `<cstdlib>`, `<cstring>`, `<cctype>`
- **Platform:** Windows (Console Application / `.exe`)

---

## Getting Started

### Prerequisites

- A C++ compiler such as **GCC / MinGW-w64** (`g++`) on Windows, or `g++` / `clang++` on Linux/macOS.

### Compilation & Execution

1. **Compile the source code:**
   ```bash
   g++ -O2 -std=c++11 "warehouse stock management.cpp" -o warehouse_management.exe
