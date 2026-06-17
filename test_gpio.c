#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define DEVICE_PATH "/dev/gpio_led"

static int write_value(int fd, const char *value)
{
    ssize_t written = write(fd, value, strlen(value));

    if (written < 0) {
        printf("FAIL: write(%s) failed: %s\n", value, strerror(errno));
        return -1;
    }

    if ((size_t)written != strlen(value)) {
        printf("FAIL: partial write for %s\n", value);
        return -1;
    }

    return 0;
}

static int read_value(int fd, char expected)
{
    char buf[8] = {0};
    ssize_t got;

    if (lseek(fd, 0, SEEK_SET) < 0) {
        printf("FAIL: lseek failed: %s\n", strerror(errno));
        return -1;
    }

    got = read(fd, buf, sizeof(buf) - 1);
    if (got < 0) {
        printf("FAIL: read failed: %s\n", strerror(errno));
        return -1;
    }

    if (buf[0] != expected) {
        printf("FAIL: expected %c, got %c\n", expected, buf[0]);
        return -1;
    }

    return 0;
}

int main(void)
{
    int fd = open(DEVICE_PATH, O_RDWR);

    if (fd < 0) {
        printf("FAIL: open %s failed: %s\n", DEVICE_PATH, strerror(errno));
        return 1;
    }

    if (write_value(fd, "1") < 0 || read_value(fd, '1') < 0 ||
        write_value(fd, "0") < 0 || read_value(fd, '0') < 0) {
        close(fd);
        return 1;
    }

    close(fd);
    printf("PASS: %s accepts GPIO on/off writes and reports state\n",
           DEVICE_PATH);
    return 0;
}
