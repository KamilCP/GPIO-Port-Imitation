#include <stdio.h>
#include <stdint.h>
#include <stddef.h>

#define PIN_COUNT 16

enum ERRORS {
    COMPLETED,
    INC_PIN,
    INC_TYPE
};

typedef struct Port {
    volatile uint32_t moder;
    volatile uint32_t otyper;
    volatile uint32_t ospeedr;
    volatile uint32_t pupdr;
    const volatile uint32_t idr;
    volatile uint32_t odr;
    volatile uint32_t bsrr;
} port;

void errorCheck(enum ERRORS result) {
    if (result == COMPLETED) printf("Task completed\n");
    else if (result == INC_PIN) printf("Incorrect pin insert\n");
    else if (result == INC_TYPE) printf("Incorrect type insert\n");
    else printf("Something went wrong\n");
}

int setPinMode(port* port, uint32_t portNum, int type) {
    uint32_t mask = 0x3U;

    if (portNum >= PIN_COUNT) {
        return INC_PIN;
    }

    if (type == 0) {
        port->moder = port->moder & (~(mask << 2 * portNum));
        return COMPLETED;
    }
    else if (type == 1) {
        port->moder = port->moder & (~(mask << 2 * portNum));
        port->moder = port->moder | ((mask >> 1) << 2 * portNum);
        return COMPLETED;
    }
    else {
        return INC_TYPE;
    }
}

int odrWrite(port* port, uint32_t portNum, int value) {
    uint32_t mask = 0x1U;

    if (portNum >= PIN_COUNT) {
        return INC_PIN;
    }

    if (value == 0) {
        port->odr = port->odr & (~(mask << portNum));
        return COMPLETED;
    }
    else if (value == 1) {
        port->odr = port->odr | (mask << portNum);
        return COMPLETED;
    }
    else {
        return INC_TYPE;
    }
}

int idrRead(port* port, uint32_t portNum, uint32_t* returnBase) {
    uint32_t idrCopy = port->idr;
    uint32_t mask = 0x1U;

    if (portNum >= PIN_COUNT) {
        return INC_PIN;
    }

    idrCopy = idrCopy >> portNum;
    idrCopy = idrCopy & mask;
    *returnBase = idrCopy;
    return COMPLETED;
}

void resetPort(port* port) {
    port->moder = 0;
}

void portPrint(uint32_t value) {
    uint32_t mask = 0x1U;

    for (int i = 31; i >= 0; i--) {
        uint32_t copyModer = value;
        copyModer = copyModer >> i;
        printf("%d", copyModer & mask);
    }
    printf("\nDone.\n");
}

int errorCheckCount(const char* name, int expected, int errType, int failCount, int i) {
    if (expected != errType) {
        printf("FAIL at i = %d\n", i);
        printf("%s\n", name);
        printf("Expected: %d, claimed: %d\n", expected, errType);
        failCount++;
    }
    return failCount;
}

int errorCheckCountHEX(const char * name, uint32_t actual, uint32_t expected, int failCount) {
    if (expected != actual) {
        printf("FAIL in %s\n", name);
        printf("Expected: %08X, actual: %08X\n", expected, actual);
        failCount++;
    }
    return failCount;
}

int main() {
    port Port1 = { 0, 0, 0, 0, 0 };
    port Port2 = { 0, 0, 0, 0, 0x20 };
    port Port3 = { 0, 0, 0, 0, 0x20 };
    int failCount = 0;
    int errType;
    int expected;

    for (int i = 0; i <= 20; i++) {
        errType = setPinMode(&Port1, i, 1);
        if (i < PIN_COUNT) expected = COMPLETED; else expected = INC_PIN;
        failCount = errorCheckCount("setPinMode pin check", expected, errType, failCount, i);
    }

    for (int i = -2; i <= 8; i++) {
        errType = setPinMode(&Port1, 5, i);
        if (i == 0 || i == 1) expected = COMPLETED; else expected = INC_TYPE;
        failCount = errorCheckCount("setPinMode type check", expected, errType, failCount, i);
    }

    if (failCount == 0) printf("All OK\n");
    else printf("FAILED: %d\n", failCount);

    failCount = 0;

    for (int i = 0; i <= 20; i++) {
        errType = odrWrite(&Port2, i, 1);
        if (i < PIN_COUNT) expected = COMPLETED; else expected = INC_PIN;
        failCount = errorCheckCount("odr pin check", expected, errType, failCount, i);
    }

    for (int i = -3; i <= 4; i++) {
        errType = odrWrite(&Port2, 5, i);
        if (i == 0 || i == 1) expected = COMPLETED; else expected = INC_TYPE;
        failCount = errorCheckCount("odr value check", expected, errType, failCount, i);
    }

    if (failCount == 0) printf("All OK\n");
    else printf("FAILED: %d\n", failCount);

    failCount = 0;
    setPinMode(&Port3, 5, 1);
    failCount = errorCheckCountHEX("moder pin5 output", Port3.moder, 0x00000400, failCount);

    for (int i = 0; i < PIN_COUNT; i++) {
        setPinMode(&Port3, i, 1);
    }

    failCount = errorCheckCountHEX("moder check", Port3.moder, 0x55555555, failCount);
    setPinMode(&Port3, 5, 0);
    failCount = errorCheckCountHEX("moder check + change pin5", Port3.moder, 0x55555155, failCount);
    if (failCount == 0) printf("All OK\n");
    else printf("FAILED: %d\n", failCount);

    for (int i = 0; i < PIN_COUNT; i++) {
        odrWrite(&Port3, i, 1);
    }

    failCount = 0;

    failCount = errorCheckCountHEX("odr check", Port3.odr, 0x0000FFFF, failCount);
    odrWrite(&Port3, 3, 0);
    failCount = errorCheckCountHEX("odr check + change pin3", Port3.odr, 0x0000FFF7, failCount);
    if (failCount == 0) printf("All OK\n");
    else printf("FAILED: %d\n", failCount);

    failCount = 0;
    uint32_t resultidr;

    errType = idrRead(&Port3, 5, &resultidr);
    failCount = errorCheckCount("idr check", COMPLETED, errType, failCount, 5);
    failCount = errorCheckCountHEX("idr pin5 value", resultidr, 0x00000001, failCount);

    errType = idrRead(&Port3, 4, &resultidr);
    failCount = errorCheckCount("idr check", COMPLETED, errType, failCount, 4);
    failCount = errorCheckCountHEX("idr pin4 value", resultidr, 0x00000000, failCount);

    resultidr = 7;
    errType = idrRead(&Port3, 17, &resultidr);
    failCount = errorCheckCount("idr check", INC_PIN, errType, failCount, 17);
    failCount = errorCheckCountHEX("idr pin17 value", resultidr, 0x00000007, failCount);

    if (failCount == 0) printf("All OK\n");
    else printf("FAILED: %d\n", failCount);

    port Port4 = { 0, 0, 0 };
    uintptr_t link1 = (uintptr_t)&Port4;
    port * fakeport = (port *)link1;
    setPinMode(fakeport, 1, 1);
    portPrint(fakeport->moder);

    failCount = 0;
    uint32_t check1 = offsetof(port, idr);
    failCount = errorCheckCountHEX("checking", check1, 0x10, failCount);
    uint32_t check2 = offsetof(port, odr);
    failCount = errorCheckCountHEX("checking 2", check2, 0x14, failCount);
    if (failCount == 0) printf("All OK\n");
    else printf("FAILED: %d\n", failCount);

    port * GPIOA = (port *)0x40020000;
    uint32_t check3 = (uint32_t)&GPIOA->odr;
    uint32_t check4 = (uint32_t)&GPIOA->idr;
    uint32_t check5 = (uint32_t)&GPIOA->bsrr;
    failCount = 0;
    failCount = errorCheckCountHEX("checking 3", check3, 0x40020014, failCount);
    failCount = errorCheckCountHEX("checking 4", check4, 0x40020010, failCount);
    failCount = errorCheckCountHEX("checking 5", check5, 0x40020018, failCount);
    if (failCount == 0) printf("All OK\n");
    else printf("FAILED: %d\n", failCount);
}