# IPC News Distribution System

This project is a simulation of a news studio that uses various Inter-Process Communication (IPC) mechanisms available in Linux/POSIX environments. It demonstrates how different processes can coordinate to distribute news from reporters to a final screen display, handle advertisements, and manage concurrent access.

## Components

The system is composed of several distinct programs that run concurrently:

  * **`reporter` (x3):** These programs act as news sources. They read input from the user and send it to the editor via named pipes (FIFOs).
  * **`editor`:** The central hub of the system. It uses `poll()` to concurrently listen for news from all reporters. It then forwards the news to the readers via a POSIX message queue. It also receives advertisements and displays them.
  * **`advertiser`:** This program sends advertisements to the editor using shared memory and signals (`SIGUSR1`).
  * **`reader` (x2):** These processes read news from the editor's message queue. They work in strict alternation, coordinated by POSIX semaphores, to ensure that only one reader processes a news item at a time.
  * **`screen`:** This is the final display. It receives and prints all news and advertisements from a dedicated message queue.

## IPC Mechanisms Used

This project makes extensive use of the following POSIX IPC features:

  * **Named Pipes (FIFOs):** For one-way communication from `reporter` processes to the `editor`.
  * **POSIX Message Queues:** Used for communication between the `editor`, `readers`, and the `screen`.
  * **POSIX Semaphores:** To enforce strict, alternating access between the two `reader` processes.
  * **POSIX Shared Memory:** For the `advertiser` to share ad content and the `editor`'s process ID.
  * **Signals (`SIGUSR1`):** Used by the `advertiser` to notify the `editor` that a new ad is ready to be displayed.

## How to Compile and Run

A `Makefile` is provided for easy compilation and execution.

### 1. Compile all programs:

```bash
make
```

### 2. Run the entire system:

This command will open all the necessary programs in separate `gnome-terminal` windows.

```bash
make run
```

### 3. Clean up:

This will remove all compiled executables and any lingering IPC files in `/tmp`, `/dev/shm`, and `/dev/mqueue`.

```bash
make clean
```