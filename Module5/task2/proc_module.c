#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
#include <linux/mutex.h>

#define PROC_NAME "eltex"
#define BUFFER_SIZE 256
#define PROC_PERMISSIONS 0644

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Alexandra Kostenkova");
MODULE_DESCRIPTION("Data exchange with userspace via procfs");

static char *msg;
static size_t len;
static struct proc_dir_entry *proc_entry;
static DEFINE_MUTEX(msg_lock);

static ssize_t read_proc(struct file *filp, char __user *buf, size_t count, loff_t *offp)
{
    if (*offp < 0) return -EINVAL;

    mutex_lock(&msg_lock);

    if (*offp >= len) {
        mutex_unlock(&msg_lock);
        return 0;
    }

    if (count > len - *offp)
        count = len - *offp;

    if (copy_to_user(buf, msg + *offp, count)) {
        mutex_unlock(&msg_lock);
        return -EFAULT;
    }

    *offp += count;

    mutex_unlock(&msg_lock);

    return count;
}

static ssize_t write_proc(struct file *filp, const char __user *buf, size_t count, loff_t *offp)
{
    char temp[BUFFER_SIZE];

    if (count == 0)
        return 0;

    if (count >= BUFFER_SIZE)
        return -ENOSPC;

    if (copy_from_user(temp, buf, count))
        return -EFAULT;

    temp[count] = '\0';

    mutex_lock(&msg_lock);

    memcpy(msg, temp, count + 1);
    len = count;

    mutex_unlock(&msg_lock);

    return count;
}

static const struct proc_ops proc_fops = {
    .proc_read = read_proc,
    .proc_write = write_proc,
};

static int __init proc_init(void)
{
    msg = kmalloc(BUFFER_SIZE, GFP_KERNEL);

    if (!msg)
        return -ENOMEM;

    msg[0] = '\0';

    proc_entry = proc_create(PROC_NAME, PROC_PERMISSIONS, NULL, &proc_fops);

    if (!proc_entry) {
        kfree(msg);
        return -ENOMEM;
    }

    pr_info("Created /proc/%s\n", PROC_NAME);

    return 0;
}

static void __exit proc_cleanup(void)
{
    proc_remove(proc_entry);
    kfree(msg);

    pr_info("Removed /proc/%s\n", PROC_NAME);
}

module_init(proc_init);
module_exit(proc_cleanup);