#ifndef A8_GRABBER_HPP
#define A8_GRABBER_HPP

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstring>
#include <unistd.h>

#include <thread>
#include <mutex>
#include <string>
#include <vector>
#include <chrono>
#include <thread>
#include <sys/time.h>
#include <yaml-cpp/yaml.h>
#include <opencv2/opencv.hpp>

#include <iostream>
#include <iomanip>

/*
 * 通信协议帧格式:
 * +----------+-------+----------+------------------------------------------+
 * | 字段     | 索引  | 字节大小 | 内容说明                                 |
 * +----------+-------+----------+------------------------------------------+
 * | STX      | 0     | 2        | 0x6655 为起始标志（低字节在前）          |
 * | CTRL     | 2     | 1        | 0：need_ack 当前数据包是否需要 ack      |
 * |          |       |          | 1：ack_pack 此包是否为 ack 包          |
 * |          |       |          | 2-7：预留                             |
 * | Data_len | 3     | 2        | 数据域字节长度（低字节在前）              |
 * | SEQ      | 5     | 2        | 帧的序列,范围(0~65535)（低字节在前）      |
 * | CMD_ID   | 7     | 1        | 命令 ID                               |
 * | DATA     | 8     | Data_len | 数据（低字节在前）                      |
 * | CRC16    | 末尾   | 2        | 整个数据包的 CRC16 校验（低字节在前）     |
 * +----------+-------+----------+------------------------------------------+
 */

// 云台姿态数据结构
struct GimbalAttitudeData {
    float yaw;              // 偏航角度 (度)
    float pitch;            // 俯仰角度 (度)
    float roll;             // 横滚角度 (度)
    float yaw_velocity;     // 陀螺仪偏航角速度 (度/秒)
    float pitch_velocity;   // 陀螺仪俯仰角速度 (度/秒)
    float roll_velocity;    // 陀螺仪横滚角速度 (度/秒)
};

class A8_Grabber 
{
public:
    /**
     * @brief 构造函数
     */
    A8_Grabber();

    /**
     * @brief 析构函数
     */
    ~A8_Grabber(){};

private:
    int sockfd = -1;
    cv::VideoCapture cap;
    std::string cameraIP;
    uint16_t cameraPort;
    std::string rtspURL;

/***********************设置相机***********************/
public:
    /**
     * @brief 初始化A8_mini相机
     */
    void init();

    /**
     * @brief 关闭A8_mini相机
     */
    void close();

    /**
     * @brief 展示A8_mini相机参数
     */
    void displayCameraParam();

    /**
     * @brief 设置A8_mini相机参数
     */
    void setCameraParam(int height = 720, int width = 1280, int bitrate = 1570, uint8_t motionMode = 4);

/****************************************************/

/***********************图像处理 ***********************/
public:
    /**
     * @brief 用默认参数初始化并开启RTSP流
     *
     * @param timeout_ms 超时时间
     */
    void initGrabber(size_t timeout_ms = 1000);

    /**
     * @brief 获取图像
     *
     * @return cv::Mat 获取到的图像
     */
    cv::Mat getImg();

/****************************************************/

/***********************云台控制 ***********************/
public:
    /**
     * @brief 设置云台姿态角度 (CMD_ID: 0x0E)
     * @param yaw 目标偏航角度 (度，精度1位小数，范围：A8 mini为-135.0~135.0度)
     * @param pitch 目标俯仰角度 (度，精度1位小数，范围：A8 mini为-90.0~25.0度)
     * @return bool 设置是否成功
     */
    bool setGimbalAttitude(float yaw, float pitch);

    /**
     * @brief 获取云台姿态数据 (CMD_ID: 0x0D)
     * @return GimbalAttitudeData 返回当前云台姿态数据，获取失败时所有值为0
     */
    GimbalAttitudeData getGimbalAttitude();

    void moveGimbalTrajectory(float startYaw, float startPitch,
                              float endYaw, float endPitch, float durationSec, int steps)
    {
        float stepYaw = (endYaw - startYaw) / steps;
        float stepPitch = (endPitch - startPitch) / steps;
        float stepTime = durationSec / steps;

        for (int i = 0; i <= steps; i++)
        {
            float targetYaw = startYaw + i * stepYaw;
            float targetPitch = startPitch + i * stepPitch;

            setGimbalAttitude(targetYaw, targetPitch);
            getGimbalAttitude(); // 确保姿态数据更新
            std::this_thread::sleep_for(std::chrono::milliseconds((int)(stepTime * 1000)));
        }
    }

/****************************************************/

/********************* 通信函数封装 *********************/
private:
    /**
     * @brief 请求云台硬件ID (CMD_ID: 0x02)
     * @return std::vector<uint8_t> 返回接收到的完整数据包，如果失败返回空vector
     */
    std::vector<uint8_t> requestHardwareId();

    /**
     * @brief 请求云台模式 (CMD_ID: 0x19)
     * @return std::vector<uint8_t> 返回接收到的完整数据包，如果失败返回空vector
     */
    std::vector<uint8_t> requestMotionMode();

    /**
     * @brief 请求云台姿态数据 (CMD_ID: 0x0D)
     * @return std::vector<uint8_t> 返回接收到的完整数据包，如果失败返回空vector
     */
    std::vector<uint8_t> requestGimbalAttitude();

    /**
     * @brief 请求相机编码参数 (CMD_ID: 0x20)
     * @param streamType 请求的流类型 (0:录像流, 1:主码流, 2:副码流)
     * @return std::vector<uint8_t> 返回接收到的完整数据包，如果失败返回空vector
     */
    std::vector<uint8_t> requestCameraEncodeParams(uint8_t streamType);

    /**
     * @brief 设置相机编码参数 (CMD_ID: 0x21)
     * @param streamType 流类型 (0:录像流, 1:主码流, 2:副码流)
     * @param videoEncType 编码类型 (1:H264, 2:H265)
     * @param resolutionW 分辨率宽度 (1920, 1280)
     * @param resolutionH 分辨率高度 (1080, 720)
     * @param videoBitrate 固定码率 (单位Kbps)
     * @return std::vector<uint8_t> 返回接收到的完整数据包，如果失败返回空vector
     */
    std::vector<uint8_t> setCameraEncodeParams(uint8_t streamType, uint8_t videoEncType, 
                                               uint16_t resolutionW, uint16_t resolutionH, 
                                               uint16_t videoBitrate);

    /**
     * @brief 设置运动模式 (CMD_ID: 0x0C)
     * @param mode 运动模式类型
     *             3: 锁定模式 : 在水平方向，当飞行器转动时，云台不会跟随飞行器自动转动。
     *             4: 跟随模式 : 在水平方向，云台自动跟随飞行器方向同步转动。
     *             5: FPV模式 : //!锁定yaw轴，云台随飞行器翻滚的方向同步转动
     * @return bool 设置是否成功
     */
    void setMotionMode(uint8_t mode);

/****************************************************/

/*********************计算 CRC16 校验码*********************/
private:
    /**
     * @brief 计算 CRC16 校验码
     * 
     * @param ptr       指向需要计算校验码的数据缓冲区
     * @param len       数据缓冲区的长度（字节数）
     * @param crc_init  CRC计算的初始值，通常为0xFFFF或0x0000
     * @return uint16_t 计算得到的16位CRC校验码
     */
    uint16_t crc16Cal(uint8_t *ptr, uint32_t len, uint16_t crc_init);

    // 查找表
    const uint16_t crc16_tab[256] = {
        0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
        0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF,
        0x1231, 0x0210, 0x3273, 0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6,
        0x9339, 0x8318, 0xB37B, 0xA35A, 0xD3BD, 0xC39C, 0xF3FF, 0xE3DE,
        0x2462, 0x3443, 0x0420, 0x1401, 0x64E6, 0x74C7, 0x44A4, 0x5485,
        0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE, 0xF5CF, 0xC5AC, 0xD58D,
        0x3653, 0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6, 0x5695, 0x46B4,
        0xB75B, 0xA77A, 0x9719, 0x8738, 0xF7DF, 0xE7FE, 0xD79D, 0xC7BC,
        0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840, 0x1861, 0x2802, 0x3823,
        0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A, 0xB92B,
        0x5AF5, 0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12,
        0xDBFD, 0xCBDC, 0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A,
        0x6CA6, 0x7C87, 0x4CE4, 0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41,
        0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD, 0xAD2A, 0xBD0B, 0x8D68, 0x9D49,
        0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13, 0x2E32, 0x1E51, 0x0E70,
        0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A, 0x9F59, 0x8F78,
        0x9188, 0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E, 0xE16F,
        0x1080, 0x00A1, 0x30C2, 0x20E3, 0x5004, 0x4025, 0x7046, 0x6067,
        0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC33D, 0xD31C, 0xE37F, 0xF35E,
        0x02B1, 0x1290, 0x22F3, 0x32D2, 0x4235, 0x5214, 0x6277, 0x7256,
        0xB5EA, 0xA5CB, 0x95A8, 0x8589, 0xF56E, 0xE54F, 0xD52C, 0xC50D,
        0x34E2, 0x24C3, 0x14A0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
        0xA7DB, 0xB7FA, 0x8799, 0x97B8, 0xE75F, 0xF77E, 0xC71D, 0xD73C,
        0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657, 0x7676, 0x4615, 0x5634,
        0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9, 0xB98A, 0xA9AB,
        0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882, 0x28A3,
        0xCB7D, 0xDB5C, 0xEB3F, 0xFB1E, 0x8BF9, 0x9BD8, 0xABBB, 0xBB9A,
        0x4A75, 0x5A54, 0x6A37, 0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92,
        0xFD2E, 0xED0F, 0xDD6C, 0xCD4D, 0xBDAA, 0xAD8B, 0x9DE8, 0x8DC9,
        0x7C26, 0x6C07, 0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0, 0x0CC1,
        0xEF1F, 0xFF3E, 0xCF5D, 0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8,
        0x6E17, 0x7E36, 0x4E55, 0x5E74, 0x2E93, 0x3EB2, 0x0ED1, 0x1EF0};

/*********************打印颜色定义*********************/
private:
#define COUT_RED_START std::cout << "\033[1;31m";
#define COUT_GREEN_START std::cout << "\033[1;32m";
#define COUT_YELLOW_START std::cout << "\033[1;33m";
#define COUT_BLUE_START std::cout << "\033[1;34m";
#define COUT_PURPLE_START std::cout << "\033[1;35m";
#define COUT_CYAN_START std::cout << "\033[1;36m";
#define COUT_WHITE_START std::cout << "\033[1;37m";
#define COUT_COLOR_END std::cout << "\033[0m";
};

#endif // A8_GRABBER_HPP