/**************************************************************
* Class::  CSC-415-01 Fall 2025
* Name::Will Young
* Student ID::924230057
* GitHub-Name::Woyoung21
* Project:: Assignment 6 – Driver
*
* File:: young_will_HW6_driver.c
*
* Description::  Implementation file for encDriver
*
**************************************************************/

#include "young_will_HW6_driver.h"
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/string.h>

#define MAX_BUFF_SIZE 256
#define DEVICE_NAME "young_will_HW6_driver"



typedef struct encryptDev {

    encryptionKey   myKey;
    int             mode;
    char            myBuff[MAX_BUFF_SIZE];
    int             length;
    int             count;
    
} encryptDev;

static encryptDev encDev;

static int majorNumber;

static int encOpen(struct inode *inode, struct file *fs);
static int encRelease(struct inode *inode, struct file *fs);
static ssize_t encRead(struct file *fs, char __user *buf,
                        size_t hsize, loff_t *offset);
static ssize_t encWrite(struct file *fs, const char __user *buf,
                        size_t hsize, loff_t *offset);
static long encIoctl(struct file *fs, unsigned int command,
                        unsigned long data);
static int __init encInit(void);
static void __exit encExit(void);



static struct file_operations encFops = {

    .read           = encRead,
    .write          = encWrite,
    .open           = encOpen,
    .release        = encRelease,
    .unlocked_ioctl = encIoctl
};

//link private_data ptr to global struct
static int encOpen(struct inode *inode, struct file *fs) {

    fs->private_data = &encDev;
    printk(KERN_INFO "[enc] open called.\n");
    return 0;
}

//logs the device was released
static int encRelease(struct inode *inode, struct file *fs) {

    printk(KERN_INFO "[enc] release called.\n");
    return 0;
}

//copies encrypted/decrypted bytes from struct buff -> userspace
//returns number of bytes successfully read
static ssize_t encRead(struct file *fs, char __user *buf,
                        size_t hsize, loff_t *offset) {

    encryptDev *myDev = (encryptDev *)fs->private_data;
    int toCopy;

    if (myDev->length == 0) {

        return 0;
    }

    if (hsize < (size_t)myDev->length) {

        toCopy = (int)hsize;
    }

    else {

        toCopy = myDev->length;
    }

    if (copy_to_user(buf, myDev->myBuff, toCopy) != 0) {

        printk(KERN_ERR "[enc] copy_to_user failed in read.\n");
        return -EFAULT;
    }

    printk(KERN_INFO "[enc] read %d bytes.\n", toCopy);
    return (ssize_t)toCopy;
}

//copies data from user space to struct buffer and uses key to XOR
//each bytes of the buf (repeating the key), updatings tracking vars
static ssize_t encWrite(struct file *fs, const char __user *buf,
                        size_t hsize, loff_t *offset) {

    encryptDev *myDev = (encryptDev *)fs->private_data;
    int len;
    int i;

    if (hsize > MAX_BUFF_SIZE) {

        hsize = MAX_BUFF_SIZE;
    }

    len = (int)hsize;
    if (len <= 0) {

        return 0;
    }

    if (copy_from_user(myDev->myBuff, buf, len) != 0) {

        printk(KERN_ERR "[enc] copy_from_user failed in write\n");
        return -EFAULT;
    }

    if (myDev->myKey.length > 0) {

        for (i = 0; i < len; i++) {

            char keyByte = myDev->myKey.key[i % myDev->myKey.length];
            char in = myDev->myBuff[i];
            char out = in ^ keyByte;

            myDev->myBuff[i] = out;
        }
    }

    myDev->length = len;
    myDev->count = myDev->count + 1;

    printk(KERN_INFO "[enc] write #%d: %d bytes, mode=%d\n",
            myDev->count, len, myDev->mode);

    return (ssize_t)len;
}

//Handles control command from user space. Copies an encryptionKey struct
//from user space with validation and stores it in myKey. Copies CMD_SET_MODE
//and determines how too update mode. 
static long encIoctl(struct file *fs, unsigned int command,
                        unsigned long data) {

    encryptDev *myDev = (encryptDev *)fs->private_data;

    if (command == CMD_SET_KEY) {

        encryptionKey userKey;

        if (copy_from_user(&userKey, (encryptionKey __user *)data,
                sizeof(encryptionKey)) != 0) {

            printk(KERN_ERR "[enc] SET_KEY copy_from_user failed.\n");
            return -EFAULT;
        }

        if (userKey.length <= 0 || userKey.length > MAX_KEY_LENGTH) {

            printk(KERN_ERR "[enc] invalid key length %d.\n", userKey.length);
            return -EINVAL;
        }

        myDev->myKey = userKey;
        printk(KERN_INFO "[enc] key set, length=%d.\n", myDev->myKey.length);
        return 0;
    }

    if (command == CMD_SET_MODE) {

        int mode;
        int *userMode = (int *)data;

        if (copy_from_user(&mode, userMode, sizeof(int)) != 0) {

            printk(KERN_ERR "[enc] SET_MODE copy_from_user failed.\n");
            return -EFAULT;
        }

        if (mode != ENCRYPT_MODE && mode != DECRYPT_MODE) {

            printk(KERN_ERR "[enc] invalid mode %d.\n", mode);
            return -EINVAL;
        }

        myDev->mode = mode;
        printk(KERN_INFO "[enc] mode set to %d.\n", myDev->mode);
        return 0;
    }

    printk(KERN_ERR "[enc] unknown ioctl command %u.\n", command);
    return -EINVAL;

}

//Init functioncalled when driver is loaded. Initializes encDev struct
//to 0 and sets default mode to Encrypt while registering the char device
//with the kernel.
static int __init encInit(void) {

    memset(&encDev, 0, sizeof(encDev));
    encDev.mode = ENCRYPT_MODE;

    majorNumber = register_chrdev(0, DEVICE_NAME, &encFops);
    if (majorNumber < 0) {

        printk(KERN_ERR "[enc] failed to register char device.\n");
        return majorNumber;
    }

    printk(KERN_INFO "[enc] loaded, major=%d.\n", majorNumber);
    return 0;

}

//Module cleanup function called when the driver is unloaded.
//Unregisters the char device.
static void __exit encExit(void) {

    unregister_chrdev(majorNumber, DEVICE_NAME);
    printk(KERN_INFO "[enc] unloaded.\n");
}

//Macros for the kernel
module_init(encInit);
module_exit(encExit);
MODULE_LICENSE("GPL");