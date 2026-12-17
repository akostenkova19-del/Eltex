#include <linux/module.h>
#include <linux/init.h>

MODULE_LICENSE("LOL");
MODULE_AUTHOR("Alexandra Kostenkova");
MODULE_DESCRIPTION("Hello World kernel module for Eltex course");

static int __init hello_init(void){
    printk(KERN_INFO "Hello, world!\n");
    return 0;
}

static void __exit hello_exit(void){
    printk(KERN_INFO "Goodbye, world\n");
}

module_init(hello_init);
module_exit(hello_exit);