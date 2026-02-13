# IPC Distributed Multiprocessing Calculator

A multi-threaded C project demonstrating three concurrent Inter-Process Communication (IPC) mechanisms:

* **Named Pipes (FIFO)**
* **POSIX Shared Memory**
* **TCP Sockets**

The server listens on all three IPC channels simultaneously using POSIX threads. The project is modular, thread-safe, and maintains a persistent calculation history.

---

## Features

* Single **multi-threaded server** handling three IPC mechanisms concurrently
* Separate modules for:

  * Addition
  * Subtraction
  * Multiplication
  * Division
* Expression parsing and operation dispatching
* **Process-shared mutex** for synchronized shared memory access between client and server
* Thread-safe logging system
* Persistent history stored in `history.log`
* Clean modular architecture

---

## Project Structure

```
.
├── server.c        # Server entry point
├── client.c        # Client entry point / User interface
├── protocol.h      # Common structures (Request, Reply, ShmBlock)
├── calc.c          # Expression parsing and operation dispatch
├── logger.c        # Thread-safe file logging (history.log)
├── add.c           # Addition module
├── sub.c           # Subtraction module
├── mul.c           # Multiplication module
├── div.c           # Division module
├── demo.sh         # Build & demo script
├── Makefile
└── history.log
```

---

## Build & Compilation

Use the provided script:

```bash
chmod +x demo.sh
./demo.sh
```

Or compile manually:

```bash
make
```

To clean build files:

```bash
make clean
```

---

## Running the Project

### 1. Start Server

Open a terminal:

```bash
./server
```

---

### 2. Run Client (Choose IPC Method)

Open another terminal and run:

```bash
./client pipe
```

or

```bash
./client shm
```

or

```bash
./client socket
```

---

## Usage Examples

Once the client starts:

```
calc> 10 + 20
ok
10 + 20 = 30

calc> 5 * 2.5
ok
5 * 2.5 = 12.5

calc> history
```

Displays contents of `history.log`

```
calc> quit
```

---

## IPC Configuration

| IPC Method          | Path / Port          |
| ------------------- | -------------------- |
| TCP Socket          | Port **5000**        |
| Named Pipe Request  | `/tmp/calc_req.fifo` |
| Named Pipe Reply    | `/tmp/calc_rep.fifo` |
| POSIX Shared Memory | `/calc_shm`          |

---

## Verifying IPC Mechanism

### Named Pipes (FIFO)

If client started with:

```bash
./client pipe
```

Check:

```bash
ls /tmp | grep fifo
```

Expected output:

```
calc_req.fifo
calc_rep.fifo
```

---

### POSIX Shared Memory

If client started with:

```bash
./client shm
```

Check:

```bash
ipcs -m
```

You should see a shared memory segment for `calc_shm`.

---

### TCP Socket

If client started with:

```bash
./client socket
```

Check:

```bash
netstat -an | grep 5000
```

You should see the server listening on port **5000**.

---

## Logging

All calculations are recorded in:

```
history.log
```

The logger is thread-safe and supports concurrent writes from multiple IPC handlers.

---

## Useful Commands

```bash
ls -l            # Check file permissions
chmod +x demo.sh # Make script executable
make             # Compile project
make clean       # Remove build files
```

---

## Notes

* Server must be running before starting any client
* Multiple clients can connect simultaneously using different IPC methods
* Shared memory uses a **process-shared mutex** for synchronization
* Designed for Linux / POSIX systems

---

## Demo Flow

1. Start server
2. Launch client with chosen IPC
3. Perform calculations
4. View history
5. Exit

---

## Author

IPC Multi-Process Calculator — Systems Programming Project
POSIX Threads • Shared Memory • Named Pipes • TCP Sockets

---
