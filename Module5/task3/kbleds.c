#include <linux/module.h>
#include <linux/init.h>
#include <linux/console.h>
#include <linux/tty.h>
#include <linux/tty_port.h>
#include <linux/vt_kern.h>
#include <linux/kernel.h>
#include <linux/kd.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/mutex.h>
#include <linux/jiffies.h>
#include <linux/workqueue.h>

#define ALL_LEDS (LED_SCR | LED_NUM | LED_CAP)
#define BLINK_MS 500
#define RESTORE_LEDS 0xff

static struct kobject *led_kobj;
static struct tty_struct *tty;
static struct tty_driver *my_driver;
static unsigned int mask;
static bool lit;
static bool manual;
static DEFINE_MUTEX(control_lock);

static int set_leds(unsigned long value)
{
    return my_driver->ops->ioctl(tty, KDSETLED, value);
}

static void restore_leds(void)
{
    if (!manual)
        return;

    if (set_leds(RESTORE_LEDS) < 0)
        pr_warn("kbleds: could not restore keyboard LEDs\n");
    else
        manual = false;
}

static void blink(struct work_struct *work);
static DECLARE_DELAYED_WORK(blink_work, blink);

static void blink(struct work_struct *work)
{
    int ret;

    lit = !lit;
    ret = set_leds(lit ? mask : 0);
    if (ret < 0) {
        pr_err("kbleds: KDSETLED failed (%d)\n", ret);
        WRITE_ONCE(mask, 0);
        restore_leds();
        return;
    }
    schedule_delayed_work(&blink_work, msecs_to_jiffies(BLINK_MS));
}

static ssize_t mask_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return sprintf(buf, "%u\n", READ_ONCE(mask));
}

static ssize_t mask_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    unsigned int value;
    int ret;

    if (count != 1 && !(count == 2 && buf[1] == '\n'))
        return -EINVAL;

    if (sscanf(buf, "%1u", &value) != 1 || value > ALL_LEDS)
        return -EINVAL;

    mutex_lock(&control_lock);
    cancel_delayed_work_sync(&blink_work);
    ret = set_leds(value);
    if (ret < 0) {
        WRITE_ONCE(mask, 0);
        restore_leds();
        mutex_unlock(&control_lock);
        return ret;
    }

    manual = true;
    WRITE_ONCE(mask, value);
    lit = value != 0;
    if (lit)
        schedule_delayed_work(&blink_work, msecs_to_jiffies(BLINK_MS));
    mutex_unlock(&control_lock);
    return count;
}

static struct kobj_attribute mask_attr = __ATTR(mask, 0644, mask_show, mask_store);

static int __init kbleds_init(void)
{
    struct vc_data *vc;
    int ret;

    console_lock();
    vc = vc_cons[fg_console].d;
    if (vc)
        tty = tty_port_tty_get(&vc->port);
    console_unlock();

    if (!tty)
        return -ENODEV;

    my_driver = tty->driver;
    if (!my_driver || !my_driver->ops || !my_driver->ops->ioctl) {
        tty_kref_put(tty);
        return -ENOTTY;
    }

    led_kobj = kobject_create_and_add("kbleds", kernel_kobj);
    if (!led_kobj) {
        tty_kref_put(tty);
        return -ENOMEM;
    }

    ret = sysfs_create_file(led_kobj, &mask_attr.attr);
    if (ret) {
        kobject_put(led_kobj);
        tty_kref_put(tty);
        return ret;
    }

    pr_info("kbleds: loaded, /sys/kernel/kbleds/mask\n");
    return 0;
}

static void __exit kbleds_exit(void)
{
    sysfs_remove_file(led_kobj, &mask_attr.attr);
    cancel_delayed_work_sync(&blink_work);
    restore_leds();
    tty_kref_put(tty);
    kobject_put(led_kobj);
    pr_info("kbleds: unloaded\n");
}

module_init(kbleds_init);
module_exit(kbleds_exit);
MODULE_AUTHOR("Alexandra Kostenkova");
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Keyboard LED blinking via sysfs and KDSETLED");
