/**************************************************************
* Class::  CSC-415-01 Fall 2025
* Name::Will Young
* Student ID::924230057
* GitHub-Name::Woyoung21
* Project:: Assignment 6 – Driver
*
* File:: young_will_HW6_driver.h
*
* Description::  Header file for encDriver.
*
**************************************************************/

#ifndef YOUNG_WILL_HW6_DRIVER_H
#define YOUNG_WILL_HW6_DRIVER_H

#define MAX_KEY_LENGTH 32
#define CMD_SET_KEY 1
#define CMD_SET_MODE 3
#define ENCRYPT_MODE 4
#define DECRYPT_MODE 5

typedef struct encryptionKey {

    char key[MAX_KEY_LENGTH];
    int length;

} encryptionKey;


#endif YOUNG_WILL_HW6_DRIVER_H