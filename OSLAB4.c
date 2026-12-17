#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/version.h>
#include <linux/workqueue.h>
#include <linux/slab.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/delay.h>
#include <linux/random.h>
#include <linux/atomic.h>
#include <linux/seq_file.h>

struct lab_work {
    struct work_struct work;
    struct list_head list;
    unsigned int id;
    unsigned int stages;
    atomic_t completed;
};

static struct workqueue_struct *tsulab_wq;
static LIST_HEAD(tsulab_works);
static DEFINE_MUTEX(tsulab_lock);
static bool tsulab_exiting;
static unsigned int tsulab_next_id = 1;
static struct proc_dir_entry *proc_file;

static void lab_work_handler(struct work_struct *work)
{
    struct lab_work *item;
    unsigned int stage;

    item = container_of(work, struct lab_work, work);

    pr_info("Работа %u: начало, этапов %u\n", item->id, item->stages);

    for (stage = 1; stage <= item->stages; stage++) {
        pr_info("Работа %u: этап %u/%u\n",
                item->id, stage, item->stages);
        msleep(1000);
        atomic_set(&item->completed, stage);
    }

    pr_info("Работа %u: завершена\n", item->id);
}

static int tsulab_queue_new(unsigned int stages)
{
    struct lab_work *item;

    if (stages == 0)
        return -EINVAL;

    item = kzalloc(sizeof(*item), GFP_KERNEL);
    if (!item)
        return -ENOMEM;

    INIT_WORK(&item->work, lab_work_handler);
    INIT_LIST_HEAD(&item->list);
    atomic_set(&item->completed, 0);
    item->stages = stages;

    mutex_lock(&tsulab_lock);

    if (tsulab_exiting) {
        mutex_unlock(&tsulab_lock);
        kfree(item);
        return -ESHUTDOWN;
    }

    item->id = tsulab_next_id++;
    list_add_tail(&item->list, &tsulab_works);

    if (!queue_work(tsulab_wq, &item->work)) {
        list_del(&item->list);
        mutex_unlock(&tsulab_lock);
        kfree(item);
        return -EIO;
    }

    mutex_unlock(&tsulab_lock);

    pr_info("Работа %u: поставлена в очередь, этапов %u\n",
            item->id, stages);
    return 0;
}

static int tsulab_show(struct seq_file *m, void *v)
{
    struct lab_work *item;

    mutex_lock(&tsulab_lock);

    seq_printf(m, "Статус работ:\n");
    seq_printf(m, "id этапов выполнено\n");

    list_for_each_entry(item, &tsulab_works, list) {
        seq_printf(m, "%u %u %u\n",
                   item->id,
                   item->stages,
                   atomic_read(&item->completed));
    }

    mutex_unlock(&tsulab_lock);
    return 0;
}

static int tsulab_proc_open(struct inode *inode, struct file *file)
{
    return single_open(file, tsulab_show, NULL);
}

static ssize_t tsulab_proc_write(struct file *file,
                                 const char __user *ubuf,
                                 size_t count,
                                 loff_t *ppos)
{
    char kbuf[64];
    unsigned int stages = 0;
    int n, ret;

    if (count >= sizeof(kbuf))
        return -EINVAL;

    if (copy_from_user(kbuf, ubuf, count))
        return -EFAULT;

    kbuf[count] = '\0';

    n = sscanf(kbuf, "start %u", &stages);
    if (n != 1 || stages == 0)
        return -EINVAL;

    ret = tsulab_queue_new(stages);
    if (ret)
        return ret;

    return count;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops proc_file_ops = {
    .proc_open    = tsulab_proc_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
    .proc_write   = tsulab_proc_write,
};
#else
static const struct file_operations proc_file_ops = {
    .open    = tsulab_proc_open,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
    .write   = tsulab_proc_write,
};
#endif

static int __init tsulab_init(void)
{
    int i;
    unsigned int stages;

    tsulab_wq = alloc_workqueue("tsulab_queue", WQ_UNBOUND, 2);
    if (!tsulab_wq) {
        pr_err("Не удалось создать очередь работ\n");
        return -ENOMEM;
    }

    proc_file = proc_create("tsulab", 0666, NULL, &proc_file_ops);
    if (!proc_file) {
        pr_err("Не удалось создать /proc/tsulab\n");
        destroy_workqueue(tsulab_wq);
        return -ENOMEM;
    }

    for (i = 0; i < 4; i++) {
        stages = 2 + (get_random_u32() % 4);
        if (tsulab_queue_new(stages))
            pr_warn("Не удалось поставить работу %d\n", i);
    }

    pr_info("Welcome to the Tomsk State University\n");
    return 0;
}

static void __exit tsulab_exit(void)
{
    struct lab_work *item, *tmp;

    mutex_lock(&tsulab_lock);
    tsulab_exiting = true;
    mutex_unlock(&tsulab_lock);

    proc_remove(proc_file);

    pr_info("Ждём завершения работ...\n");
    flush_workqueue(tsulab_wq);

    mutex_lock(&tsulab_lock);
    list_for_each_entry_safe(item, tmp, &tsulab_works, list) {
        list_del(&item->list);
        pr_info("Работа %u: итог %u/%u\n",
                item->id,
                atomic_read(&item->completed),
                item->stages);
        kfree(item);
    }
    mutex_unlock(&tsulab_lock);

    destroy_workqueue(tsulab_wq);

    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);
MODULE_LICENSE("GPL");
