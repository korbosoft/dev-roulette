#include <linux/init.h>
#include <linux/module.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/uaccess.h>
#include <linux/fs.h>

#include <linux/random.h>

static int roulette_open(struct inode *inode, struct file *file);
static int roulette_release(struct inode *inode, struct file *file);
static long roulette_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
static ssize_t roulette_read(struct file *file, char __user *buf, size_t count, loff_t *offset);
// static ssize_t roulette_write(struct file *file, const char __user *buf, size_t count, loff_t *offset);

static const struct file_operations roulette_fops = {
    .owner      = THIS_MODULE,
    .open       = roulette_open,
    .release    = roulette_release,
    .unlocked_ioctl = roulette_ioctl,
    .read       = roulette_read
    // .write       = roulette_dummy
};

static int dev_major = 0;
static struct class *roulette_class = NULL;
static struct cdev roulette_data;
static int dev_id = 0;
static int bullets = 6;
static int random = 0;

static int roulette_uevent(const struct device *dev, struct kobj_uevent_env *env)
{
    add_uevent_var(env, "DEVMODE=%#o", 0666);
    return 0;
}

static int __init roulette_init(void)
{
    int err;
    dev_t dev;

    err = alloc_chrdev_region(&dev, 0, 1, "roulette");

    if (err)
        return err;

    dev_major = MAJOR(dev);

    roulette_class = class_create("roulette");
    roulette_class->dev_uevent = roulette_uevent;

    dev_id = MKDEV(dev_major, 0);

    cdev_init(&roulette_data, &roulette_fops);
    roulette_data.owner = THIS_MODULE;

    cdev_add(&roulette_data, dev_id, 1);

    device_create(roulette_class, NULL, dev_id, NULL, "roulette");

    return 0;
}

static void __exit roulette_exit(void)
{
    device_destroy(roulette_class, dev_id);

    class_unregister(roulette_class);
    class_destroy(roulette_class);

    unregister_chrdev_region(dev_id, MINORMASK);
}

static int roulette_open(struct inode *inode, struct file *file)
{
    printk("ROULETTE: Device open\n");
    random = (get_random_u32_inclusive(1, bullets) == 1);
    return 0;
}

static int roulette_release(struct inode *inode, struct file *file)
{
    printk("ROULETTE: Device close\n");
    return 0;
}

static long roulette_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    printk("ROULETTE: Device ioctl\n");
    return 0;
}

static ssize_t roulette_read(struct file *file, char __user *buf, size_t count, loff_t *offset)
{
    char *msg;
    size_t len;

    if (*offset > 0)
        return 0;

    msg = "Click... It was a blank.\n";

    if (get_random_u32_inclusive(1, bullets) == 1) {
        panic("ROULETTE: You lost the game.");
    }

    bullets--;
    if (bullets <= 0) bullets = 6;

    len = strlen(msg);

    if (count < len) return -EINVAL;

    if (copy_to_user(buf, msg, len))
        return -EFAULT;

    *offset += len;
    return len;
}

// static ssize_t roulette_write(struct file *file, const char __user *buf, size_t count, loff_t *offset)
// {
//     size_t maxdatalen = 30, ncopied;
//     uint8_t databuf[maxdatalen];
//
//     printk("Writing device: %d\n", MINOR(file->f_path.dentry->d_inode->i_rdev));
//
//     if (count < maxdatalen) {
//         maxdatalen = count;
//     }
//
//     ncopied = copy_from_user(databuf, buf, maxdatalen);
//
//     if (ncopied == 0) {
//         printk("Copied %zd bytes from the user\n", maxdatalen);
//     } else {
//         printk("Could't copy %zd bytes from the user\n", ncopied);
//     }
//
//     databuf[maxdatalen] = 0;
//
//     printk("Data from the user: %s\n", databuf);
//
//     return count;
// }

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Russian roulette at /dev/roulette. Please do not use this.");
MODULE_AUTHOR("Korbo Q. Lamp <korbin.m.marshall@gmail.com>");

module_init(roulette_init);
module_exit(roulette_exit);
