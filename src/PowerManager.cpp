// C library headers
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
// Linux headers
#include <fcntl.h>   // Contains file controls like O_RDWR
#include <errno.h>   // Error integer and strerror() function
#include <termios.h> // Contains POSIX terminal control definitions
#include <unistd.h>  // write(), read(), close()
#include <sys/select.h>

static int serial_fd = 0;
int serialSetup()
{
    int serial_port;
    serial_port = open("/dev/ttyS3", O_RDWR | O_NOCTTY);
    if (serial_port < 0)
    {
        perror("open uart device error\n");
        return -1;
    }
    // Create new termios struct, we call it 'tty' for convention
    // No need for "= {0}" at the end as we'll immediately write the existing
    // config to this struct
    struct termios tty;

    // Read in existing settings, and handle any error
    // NOTE: This is important! POSIX states that the struct passed to tcsetattr()
    // must have been initialized with a call to tcgetattr() overwise behaviour
    // is undefined
    if (tcgetattr(serial_port, &tty) != 0)
    {
        printf("Error %i from tcgetattr: %s\n", errno, strerror(errno));
        return -1;
    }
    tty.c_iflag &= ~(IGNBRK | BRKINT | ICRNL |
        INLCR | PARMRK | INPCK | ISTRIP | IXON);


    tty.c_oflag = 0;
    //
    // No line processing
    //
    // echo off, echo newline off, canonical mode off,
    // extended input processing off, signal chars off
    //
    tty.c_lflag &= ~(ECHO | ECHONL | ICANON | IEXTEN | ISIG);

    //
    // Turn off character processing
    //
    // clear current char size mask, no parity checking,
    // no output processing, force 8 bit input
    //
    tty.c_cflag &= ~(CSIZE | PARENB);
    tty.c_cflag |= CS8;

    //
    // One input byte is enough to return from read()
    // Inter-character timer off
    //
    tty.c_cc[VMIN] = 1;
    tty.c_cc[VTIME] = 0;
    cfsetispeed(&tty, B115200);
    cfsetospeed(&tty, B115200);
    if (tcsetattr(serial_port, TCSAFLUSH, &tty) != 0)
    {
        printf("Error %i from tcsetattr: %s\n", errno, strerror(errno));
        return -1;
    }
    tcflush(serial_port, TCIOFLUSH); // Flush serial buffer
    return serial_port;
}

static int serialWrite(int fd, uint8_t command)
{
    int len;
    len = write(fd, &command, 1);
    if (len < 0)
        return 0;
    return 1;
}

#define SERIAL_CMD_READ_ADC 0x58
#define SERIAL_CMD_POWEROFF 0x6a
#define SERIAL_CMD_USBMODE_NORMAL 0x11
#define SERIAL_CMD_USBMODE_WIFI_CAM 0x12
#define SERIAL_CMD_USBMODE_DIRECT 0x13
#define SERIAL_CMD_IS_CHARGING 0x59

/// @brief 发送一个命令字节并读取固定长度的应答
/// 原实现的问题：
///  1. 写命令后立即 tcflush(TCIOFLUSH)，可能把还没发出去的命令或已收到的应答清掉；
///  2. read() 只调用一次，2 字节应答可能只读到 1 字节，剩下的字节会被下一次
///     isCharging() 当成充电状态读走，导致数据错位；
///  3. 用 char 拼接，低字节 >= 0x80 时符号扩展成负数，约一半电压值被丢弃。
/// @return 成功读到 len 字节返回 true
static bool serialTransact(uint8_t command, uint8_t *buf, int len)
{
    if (serial_fd <= 0)
        return false;
    tcflush(serial_fd, TCIFLUSH); // 发送前清掉接收缓冲区里的残留字节
    if (!serialWrite(serial_fd, command))
        return false;
    int got = 0;
    while (got < len)
    {
        fd_set set;
        struct timeval timeout;
        FD_ZERO(&set);
        FD_SET(serial_fd, &set);
        timeout.tv_sec = 0;
        timeout.tv_usec = 150000;
        int select_result = select(serial_fd + 1, &set, NULL, NULL, &timeout);
        if (select_result <= 0)
            return false; // 出错或超时
        int n = read(serial_fd, buf + got, len - got);
        if (n <= 0)
            return false;
        got += n;
    }
    return true;
}

/// @return 电池电压(mV)，失败或数值不合理时返回 -1
int16_t PowerManager_getBatteryVoltage()
{
    uint8_t buf[2];
    if (!serialTransact(SERIAL_CMD_READ_ADC, buf, 2))
        return -1;
    int result = ((int)buf[0] << 8) | buf[1];
    {   // 调试：记录电源芯片返回的原始值（tmpfs，不写 SD 卡）
        FILE *f = fopen("/tmp/battery_raw", "w");
        if (f)
        {
            fprintf(f, "%02x %02x %d\n", buf[0], buf[1], result);
            fclose(f);
        }
    }
    if (result < 2500 || result > 4600) // 单节锂电不可能的数值视为读错
        return -1;
    return (int16_t)result;
}

bool PowerManager_isCharging()
{
    uint8_t buf = 0;
    if (!serialTransact(SERIAL_CMD_IS_CHARGING, &buf, 1))
        return false;
    return (buf == 1);
}

void PowerManager_init()
{
    serial_fd = serialSetup();
}

#include <signal.h>
void PowerManager_powerOff()
{
    if (serial_fd <= 0)
        return;
    serialWrite(serial_fd, SERIAL_CMD_POWEROFF);
    system("echo 1 > /tmp/poweroff");
    sync();
    system("poweroff");
    // 直接结束进程：exit() 会在其它线程还在用 HTTP 客户端时析构它，触发 abort（crash.log 里的 sig 06）
    _exit(0);
}
