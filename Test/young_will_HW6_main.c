/**************************************************************
* Class::  CSC-415-01 Fall 2025
* Name::Will Young
* Student ID::924230057
* GitHub-Name::Woyoung21
* Project:: Assignment 6 – Driver
*
* File:: young_will_HW6_main.c
*
* Description::  Tester application for driver
*
**************************************************************/

#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

#define DEVICE_PATH "/dev/encdrv"

#define MAX_KEY_LENGTH 32

typedef struct encryptionkey {

    char key[MAX_KEY_LENGTH];
    int length;
} encryptionKey;

#define ENCRYPT_MODE 0
#define DECRYPT_MODE 1

#define CMD_SET_KEY 1
#define CMD_SET_MODE 3

int main(void) {

    int fd;
    int mode;
    int msgLen;
    int i;
    encryptionKey key;
    ssize_t written, readBytes;
    char msg[256];
    char encBuf[256];
    char decBuf[256];

    printf("Opening device: %s.\n", DEVICE_PATH);
    fd = open(DEVICE_PATH, O_RDWR);
    if (fd < 0) {

        perror("open");
        return -1;
    }

    printf("Enter encryption key (no spaces, max %d characters): ", MAX_KEY_LENGTH-1);
    if (scanf("%31s", key.key)!=1) {

        printf("Error readying key.\n");
        close(fd);
        return -1;
    }

    key.length = (int)strlen(key.key);
    if (key.length <= 0) {

        printf("Key length must be > 0.\n");
        close(fd);
        return -1;
    }

    if (ioctl(fd, CMD_SET_KEY, &key) != 0) {

        perror("ioctl(CMD_SET_KEY)");
        close(fd);
        return -1;
    }

    printf("Key set (length = %d).\n", key.length);

    printf("Enter message to encrypt (no spaces, mac 255 characters): ");
    if (scanf("%255s", msg) != 1) {

        printf("Error reading message.\n");
        close(fd);
        return -1;
    }

    msgLen = (int)strlen(msg);
    if (msgLen <= 0) {

        printf("Message length must be > 0.\n");
        close(fd);
        return -1;
    }

    mode = ENCRYPT_MODE;
    if (ioctl(fd, CMD_SET_MODE, &mode) != 0) {

        perror("ioctl(CMD_SET_MODE, ENCRYPT_MODE)");
        close(fd);
        return -1;
    }

    printf("Mode set to ENCRYPT_MODE.\n");

    written = write(fd, msg, msgLen);
    if (written < 0) {

        perror("write (encypt)");
        close(fd);
        return -1;
    }
    printf("Wrote %zd plaintext bytes to device.\n", written);

    readBytes = read(fd, encBuf, sizeof(encBuf));
    if (readBytes < 0) {

        perror("read (encrypted)");
        close(fd);
        return -1;
    }

    printf("Read %zd encrypted bytes.\n", readBytes);
    printf("Encrypted (hex): ");
    for (i = 0; i < (int)readBytes; i++) {

        char currentChar = encBuf[i];
        printf("%02X ", currentChar);
    }
    printf("\n");

    mode = DECRYPT_MODE;
    if (ioctl(fd, CMD_SET_MODE, &mode) != 0) {

        perror("ioctl(CMD_SET_MODE, DECRYPT_MODE)");
        close(fd);
        return -2;
    }

    printf("Mode set to DECRYPT_MODE.\n");

    written = write(fd, encBuf, (int)readBytes);
    if (written < 0) {

        perror("Write (decrypt)");
        close(fd);
        return -2;
    }

    printf("Wrote %zd encrypted bytes back to device.\n", written);

    readBytes = read(fd, decBuf, sizeof(decBuf));
    if (readBytes < 0) {

        perror("Read (decrypted)");
        close(fd);
        return -2;
    }

    if (readBytes < (ssize_t)sizeof(decBuf)) {

        decBuf[readBytes] = '\0';
    }
    else {

        decBuf[sizeof(decBuf) -1] = '\0';
    }

    printf("Read %zd decrypted bytes.\n", readBytes);
    printf("Decrypted message: \"%s\"\n", decBuf);

    close(fd);
    return 0;


}