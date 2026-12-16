# Process monitor kernel module (Parrot OS)

This out-of-tree teaching module takes one snapshot of the process list when loaded and writes PID, command name, and raw task state to the kernel log. It is not a continuously running monitor. The module uses the kernel's RCU-protected process-list iteration pattern.

## Project website

Open `site/index.html` in a browser for an interactive walkthrough, sample process table, copyable commands, and a browser-side benchmark demonstration. The website uses simulated process data; it cannot read the host process list or load a kernel module. Run the real module and benchmark from a terminal on Parrot OS as described below.

## Build on Parrot OS

Run these commands on the Parrot system, not in Windows PowerShell. Install build tools and headers matching the running kernel:

```sh
sudo apt update
sudo apt install build-essential linux-headers-$(uname -r)
make
```

If the exact headers package is unavailable, check `uname -r` and the available Parrot/Debian kernel header packages; boot the kernel whose matching headers you installed, then build again.

## Load and inspect

```sh
sudo insmod process_monitor.ko
sudo dmesg | tail -n 80
sudo rmmod process_monitor
```

Kernel logs are shared with the system. Use a disposable VM for experiments and avoid running untrusted modules.

## Experiments

Filter to a PID:

```sh
sudo insmod process_monitor.ko pid_filter=1
sudo dmesg | tail -n 20
sudo rmmod process_monitor
```

Filter to a raw task state value (decimal). Since `TASK_RUNNING` is normally zero:

```sh
sudo insmod process_monitor.ko state_filter=0
sudo dmesg | tail -n 80
sudo rmmod process_monitor
```

The raw `task->__state` value is a bitmask and its meaning can change across kernel versions. It is not a stable userspace state label; use matching kernel headers/source when interpreting nonzero values. The output is a point-in-time snapshot and tasks may exit or change state while it is collected.

## Benchmark experiment

The module reports the process-list scan duration in nanoseconds. Benchmark mode disables per-process `pr_info()` output so kernel-log I/O does not dominate the measurement. Run five repetitions each for a full scan, PID 1 filter, and running-state filter:

```sh
make
sudo ./benchmark.sh
```

Choose another repetition count with `sudo ./benchmark.sh 10`. Compare the reported medians. These are short, noisy measurements affected by machine load, kernel version, and process count; the PID/state filters still traverse the list, so their scan times should be similar to a full scan. Filtering reduces matched records, not traversal work. The measured interval includes list traversal and filter checks but excludes detailed process logging.

## Concepts

- `task_struct`: kernel's per-task record; `comm` is a short command name and `pid` is the thread-group leader PID exposed by this process-list traversal.
- `for_each_process()`: iterates process leaders. For all individual threads, the kernel has separate thread iteration macros; that is beyond this basic experiment.
- RCU: `rcu_read_lock()` protects safe traversal of the process list while tasks are added or removed.
- `pr_info()`: writes informational messages to the kernel log, viewable with `dmesg`.
- Module parameters are read-only (`0444`) and set at insertion time.

The `task->__state` field is an internal kernel interface, so source compatibility across kernel releases is not guaranteed. Build against the exact running kernel's headers. Secure Boot/module-signing policy may also prevent loading an unsigned module.
