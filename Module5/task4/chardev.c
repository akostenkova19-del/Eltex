#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/atomic.h>
#include <linux/mutex.h>
#include <linux/string.h>

#define DEVICE_NAME "chardev"
#define BUF_LEN 80
#define DEVICE_FREE 0
#define DEVICE_BUSY 1

static int major;
static struct class *cls;
static char msg[BUF_LEN];
static size_t msg_len;
static atomic_t already_open = ATOMIC_INIT(DEVICE_FREE);
static DEFINE_MUTEX(msg_lock);

static int device_open(struct inode *inode, struct file *file)
{
    if (iminor(inode) != 0)
        return -ENODEV;

    if (atomic_cmpxchg(&already_open, DEVICE_FREE, DEVICE_BUSY) != DEVICE_FREE)
        return -EBUSY;

    return 0;
}

static int device_release(struct inode *inode, struct file *file)
{
    atomic_set(&already_open, DEVICE_FREE);
    return 0;
}

static ssize_t device_read(struct file *file, char __user *buffer, size_t count, loff_t *offset)
{
    ssize_t result;

    mutex_lock(&msg_lock);
    result = simple_read_from_buffer(buffer, count, offset, msg, msg_len);
    mutex_unlock(&msg_lock);
    return result;
}

static ssize_t device_write(struct file *file, const char __user *buffer, size_t count, loff_t *offset)
{
    char temp[BUF_LEN];

    if (count == 0)
        return 0;
    if (count > BUF_LEN)
        return -EMSGSIZE;
    if (copy_from_user(temp, buffer, count) != 0)
        return -EFAULT;

    mutex_lock(&msg_lock);
    memcpy(msg, temp, count);
    msg_len = count;
    *offset = 0;
    mutex_unlock(&msg_lock);

    return count;
}

static const struct file_operations chardev_fops = {
    .owner = THIS_MODULE,
    .open = device_open,
    .release = device_release,
    .read = device_read,
    .write = device_write,
};

static int __init chardev_init(void)
{
    struct device *dev;

    major = register_chrdev(0, DEVICE_NAME, &chardev_fops);
    if (major < 0)
        return major;


    cls = class_create(DEVICE_NAME);

    if (IS_ERR(cls)) {
        unregister_chrdev(major, DEVICE_NAME);
        return PTR_ERR(cls);
    }

    dev = device_create(cls, NULL, MKDEV(major, 0), NULL, DEVICE_NAME);
    if (IS_ERR(dev)) {
        class_destroy(cls);
        unregister_chrdev(major, DEVICE_NAME);
        return PTR_ERR(dev);
    }

    pr_info("chardev: created /dev/%s, major = %d\n", DEVICE_NAME, major);
    return 0;
}

static void __exit chardev_exit(void)
{
    device_destroy(cls, MKDEV(major, 0));
    class_destroy(cls);
    unregister_chrdev(major, DEVICE_NAME);
    pr_info("chardev: unloaded\n");
}

module_init(chardev_init);
module_exit(chardev_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Alexandra Kostenkova");
MODULE_DESCRIPTION("Character device for exchanging messages with userspace");
