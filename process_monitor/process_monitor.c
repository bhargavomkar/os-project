// SPDX-License-Identifier: GPL-2.0
/* Snapshot process metadata when the module is loaded. */
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/ktime.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>

static int pid_filter = -1;
module_param(pid_filter, int, 0444);
MODULE_PARM_DESC(pid_filter, "Only report this process ID; -1 reports all processes");

static int state_filter = -1;
module_param(state_filter, int, 0444);
MODULE_PARM_DESC(state_filter, "Only report tasks whose raw __state equals this integer; -1 disables filter");

static bool benchmark;
module_param(benchmark, bool, 0444);
MODULE_PARM_DESC(benchmark, "Suppress per-process logs and report scan timing");

static char *run_id = "manual";
module_param(run_id, charp, 0444);
MODULE_PARM_DESC(run_id, "Tag benchmark output so scripts can find this run");

static int __init process_monitor_init(void)
{
    struct task_struct *task;
    unsigned int scanned = 0;
    unsigned int count = 0;
    u64 start_ns, elapsed_ns;

    start_ns = ktime_get_ns();

    rcu_read_lock();
    for_each_process(task) {
        unsigned int state = READ_ONCE(task->__state);

        scanned++;
        if (pid_filter >= 0 && task->pid != pid_filter)
            continue;
        if (state_filter >= 0 && state != (unsigned int)state_filter)
            continue;

        if (!benchmark)
            pr_info("process_monitor: pid=%d comm=\"%s\" state=0x%x\n",
                    task->pid, task->comm, state);
        count++;
    }
    rcu_read_unlock();
    elapsed_ns = ktime_get_ns() - start_ns;

    pr_info("process_monitor: run_id=%s benchmark=%d scanned=%u matched=%u scan_ns=%llu pid_filter=%d state_filter=%d\n",
            run_id, benchmark, scanned, count,
            (unsigned long long)elapsed_ns, pid_filter, state_filter);
    return 0;
}

static void __exit process_monitor_exit(void)
{
    pr_info("process_monitor: unloaded\n");
}

module_init(process_monitor_init);
module_exit(process_monitor_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Process Monitoring Lab");
MODULE_DESCRIPTION("Logs a filtered snapshot of processes at module load");
