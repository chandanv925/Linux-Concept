#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/interrupt.h>
#include <linux/atomic.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

#define PROC_NAME "linux_interrupt_demo"

static int irq_number;
module_param(irq_number, int, 0444);
MODULE_PARM_DESC(irq_number,
                 "Linux IRQ number to claim; 0 disables hardware IRQ handling");

static atomic64_t irq_count;
static struct proc_dir_entry *proc_entry;
static bool irq_registered;

static irqreturn_t demo_irq_handler(int irq, void *dev_id)
{
    (void)irq;
    (void)dev_id;

    atomic64_inc(&irq_count);
    return IRQ_HANDLED;
}

static int proc_show(struct seq_file *seq, void *unused)
{
    (void)unused;

    seq_printf(seq,
               "irq_number=%d\n"
               "irq_registered=%s\n"
               "irq_count=%lld\n",
               irq_number,
               irq_registered ? "yes" : "no",
               (long long)atomic64_read(&irq_count));

    return 0;
}

static int __init irq_demo_init(void)
{
    int result;

    atomic64_set(&irq_count, 0);

    proc_entry = proc_create_single(PROC_NAME, 0444, NULL, proc_show);
    if (!proc_entry) {
        pr_err("irq_demo: cannot create /proc/%s\n", PROC_NAME);
        return -ENOMEM;
    }

    if (irq_number <= 0) {
        pr_info("irq_demo: IRQ handling disabled; irq_number=%d\n",
                irq_number);
        return 0;
    }

    result = request_irq(irq_number, demo_irq_handler, 0,
                         "linux_interrupt_demo", NULL);
    if (result) {
        pr_err("irq_demo: request_irq(%d) failed: %d\n",
               irq_number, result);
        remove_proc_entry(PROC_NAME, NULL);
        proc_entry = NULL;
        return result;
    }

    irq_registered = true;
    pr_info("irq_demo: registered IRQ %d\n", irq_number);

    return 0;
}

static void __exit irq_demo_exit(void)
{
    if (irq_registered) {
        free_irq(irq_number, NULL);
        irq_registered = false;
        pr_info("irq_demo: freed IRQ %d\n", irq_number);
    }

    if (proc_entry) {
        remove_proc_entry(PROC_NAME, NULL);
        proc_entry = NULL;
    }

    pr_info("irq_demo: unloaded\n");
}

module_init(irq_demo_init);
module_exit(irq_demo_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Linux-Consept");
MODULE_DESCRIPTION("Minimal Linux hardware IRQ handler demonstration");
MODULE_VERSION("1.0");
