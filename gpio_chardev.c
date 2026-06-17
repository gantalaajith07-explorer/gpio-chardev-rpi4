/*
 * gpio_chardev.c - Raspberry Pi 4 GPIO Character Device Driver
 *
 * Creates /dev/gpio_led so user-space code can control BCM GPIO 17 with
 * simple read/write calls.
 *
 * Usage:
 *   echo "1" > /dev/gpio_led    # turn LED on
 *   echo "0" > /dev/gpio_led    # turn LED off
 *   cat /dev/gpio_led           # read current pin state
 *
 * Board:  Raspberry Pi 4 (BCM2711)
 * Kernel: Raspberry Pi OS 5.15+
 */

#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/gpio.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/version.h>

#define DRIVER_NAME "gpio_chardev"
#define DEVICE_NAME "gpio_led"
#define CLASS_NAME  "gpio_class"
#define GPIO_PIN    17
#define BUF_SIZE    8

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Gantala Ajith Kumar");
MODULE_DESCRIPTION("GPIO character device driver for Raspberry Pi 4");
MODULE_VERSION("1.0");

static dev_t dev_num;
static struct cdev gpio_cdev;
static struct class *gpio_class;
static struct device *gpio_device;
static int gpio_value;

static int gpio_open(struct inode *inode, struct file *file)
{
    pr_info("%s: device opened\n", DRIVER_NAME);
    return 0;
}

static int gpio_release(struct inode *inode, struct file *file)
{
    pr_info("%s: device closed\n", DRIVER_NAME);
    return 0;
}

static ssize_t gpio_read(struct file *file, char __user *buf,
                         size_t len, loff_t *offset)
{
    char kbuf[BUF_SIZE];
    int nbytes;

    if (*offset > 0)
        return 0;

    gpio_value = gpio_get_value(GPIO_PIN);
    nbytes = scnprintf(kbuf, sizeof(kbuf), "%d\n", gpio_value);

    if (len < nbytes)
        return -EINVAL;

    if (copy_to_user(buf, kbuf, nbytes)) {
        pr_err("%s: copy_to_user failed\n", DRIVER_NAME);
        return -EFAULT;
    }

    *offset += nbytes;
    pr_info("%s: read GPIO%d = %d\n", DRIVER_NAME, GPIO_PIN, gpio_value);
    return nbytes;
}

static ssize_t gpio_write(struct file *file, const char __user *buf,
                          size_t len, loff_t *offset)
{
    char kbuf[BUF_SIZE];
    size_t copy_len;

    if (len == 0)
        return 0;

    copy_len = min(len, (size_t)(BUF_SIZE - 1));

    if (copy_from_user(kbuf, buf, copy_len)) {
        pr_err("%s: copy_from_user failed\n", DRIVER_NAME);
        return -EFAULT;
    }
    kbuf[copy_len] = '\0';

    gpio_value = (kbuf[0] == '1') ? 1 : 0;
    gpio_set_value(GPIO_PIN, gpio_value);

    pr_info("%s: set GPIO%d = %d\n", DRIVER_NAME, GPIO_PIN, gpio_value);
    return len;
}

static const struct file_operations gpio_fops = {
    .owner = THIS_MODULE,
    .open = gpio_open,
    .release = gpio_release,
    .read = gpio_read,
    .write = gpio_write,
};

static int __init gpio_driver_init(void)
{
    int ret;

    pr_info("%s: initializing\n", DRIVER_NAME);

    ret = alloc_chrdev_region(&dev_num, 0, 1, DRIVER_NAME);
    if (ret < 0) {
        pr_err("%s: alloc_chrdev_region failed (%d)\n", DRIVER_NAME, ret);
        return ret;
    }

    cdev_init(&gpio_cdev, &gpio_fops);
    gpio_cdev.owner = THIS_MODULE;

    ret = cdev_add(&gpio_cdev, dev_num, 1);
    if (ret < 0) {
        pr_err("%s: cdev_add failed (%d)\n", DRIVER_NAME, ret);
        goto err_cdev_add;
    }

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
    gpio_class = class_create(CLASS_NAME);
#else
    gpio_class = class_create(THIS_MODULE, CLASS_NAME);
#endif
    if (IS_ERR(gpio_class)) {
        ret = PTR_ERR(gpio_class);
        pr_err("%s: class_create failed (%d)\n", DRIVER_NAME, ret);
        goto err_class_create;
    }

    gpio_device = device_create(gpio_class, NULL, dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(gpio_device)) {
        ret = PTR_ERR(gpio_device);
        pr_err("%s: device_create failed (%d)\n", DRIVER_NAME, ret);
        goto err_device_create;
    }

    ret = gpio_request(GPIO_PIN, DRIVER_NAME);
    if (ret < 0) {
        pr_err("%s: gpio_request GPIO%d failed (%d)\n",
               DRIVER_NAME, GPIO_PIN, ret);
        goto err_gpio_request;
    }

    ret = gpio_direction_output(GPIO_PIN, 0);
    if (ret < 0) {
        pr_err("%s: gpio_direction_output failed (%d)\n", DRIVER_NAME, ret);
        goto err_gpio_direction;
    }

    gpio_value = 0;
    pr_info("%s: ready at /dev/%s for GPIO%d (major=%d minor=%d)\n",
            DRIVER_NAME, DEVICE_NAME, GPIO_PIN,
            MAJOR(dev_num), MINOR(dev_num));
    return 0;

err_gpio_direction:
    gpio_free(GPIO_PIN);
err_gpio_request:
    device_destroy(gpio_class, dev_num);
err_device_create:
    class_destroy(gpio_class);
err_class_create:
    cdev_del(&gpio_cdev);
err_cdev_add:
    unregister_chrdev_region(dev_num, 1);
    return ret;
}

static void __exit gpio_driver_exit(void)
{
    gpio_set_value(GPIO_PIN, 0);
    gpio_free(GPIO_PIN);
    device_destroy(gpio_class, dev_num);
    class_destroy(gpio_class);
    cdev_del(&gpio_cdev);
    unregister_chrdev_region(dev_num, 1);

    pr_info("%s: unloaded\n", DRIVER_NAME);
}

module_init(gpio_driver_init);
module_exit(gpio_driver_exit);
