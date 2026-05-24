#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>

static void enable_pmu(void *info) {
    /* Enable user-mode access to PMU */
    asm volatile("mcr p15, 0, %0, c9, c14, 0" :: "r"(1));
    /* Reset and enable cycle counter */
    asm volatile("mcr p15, 0, %0, c9, c12, 0" :: "r"(5));
    /* Enable cycle counter specifically */
    asm volatile("mcr p15, 0, %0, c9, c12, 1" :: "r"(0x80000000));
}

static int __init pmu_init(void) {
    on_each_cpu(enable_pmu, NULL, 1);
    printk(KERN_INFO "PMU: cycle counter enabled for userspace\n");
    return 0;
}

static void __exit pmu_exit(void) {
    printk(KERN_INFO "PMU: module unloaded\n");
}

module_init(pmu_init);
module_exit(pmu_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ali");
MODULE_DESCRIPTION("Enable ARM PMU cycle counter for userspace");
