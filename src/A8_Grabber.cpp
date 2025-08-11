#include "A8_Grabber.hpp"

/**
 * @brief 构造函数
 * 
 */
A8_Grabber::A8_Grabber(){};

/***********************设置相机***********************/
/**
 * @brief 初始化A8_mini相机
 */
void A8_Grabber::init() {
    // 读取配置文件
    try
    {
        YAML::Node config = YAML::LoadFile("../config/camera_setting.yaml");
        cameraIP = config["cameraIP"].as<std::string>();
        cameraPort = config["cameraPort"].as<uint16_t>();
        rtspURL = config["RTSP_URL"].as<std::string>();
    }
    catch (const std::exception &e)
    {
        COUT_RED_START
        std::cerr << "Configuration file not found! " << std::endl;
        COUT_COLOR_END

        // 退出程序
        exit(0);
    }

    // 创建 UDP 套接字
    sockfd = socket(AF_INET, SOCK_DGRAM, 0); 
    if (sockfd < 0)
    {
        COUT_RED_START
        std::cerr << "Failed to create socket!" << std::endl;
        COUT_COLOR_END
        exit(0);
    }

    // socket接收超时设置500ms
    struct timeval recv_timeout;
    recv_timeout.tv_sec = 0;        
    recv_timeout.tv_usec = 500000;  
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &recv_timeout, sizeof(recv_timeout)) < 0)
    {
        COUT_RED_START
        std::cout << "Warning: Failed to set socket receive timeout" << std::endl;
        COUT_COLOR_END
        exit(0);
    }

    // socket发送超时设置500ms
    struct timeval send_timeout;
    send_timeout.tv_sec = 0;        
    send_timeout.tv_usec = 500000;  
    if (setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, &send_timeout, sizeof(send_timeout)) < 0)
    {
        COUT_RED_START
        std::cout << "Warning: Failed to set socket send timeout" << std::endl;
        COUT_COLOR_END
        exit(0);
    }

    // 请求硬件ID 
    std::vector<uint8_t> hardwareData = requestHardwareId();
    if (!hardwareData.empty()) {
        if (hardwareData.size() >= 20) { 
            char hardware_id[13] = {0};
            memcpy(hardware_id, &hardwareData[8], 12);

            COUT_GREEN_START;
            std::cout << "Found A8_mini Device!" << std::endl;
            COUT_COLOR_END

            COUT_BLUE_START;
            std::cout << "硬件ID信息:" << std::endl;
            std::cout << "硬件ID: " << hardware_id << std::endl;
            
            uint8_t product_code = hardwareData[8];
            if (product_code == 0x73) {
                std::cout << "产品型号: A8 mini 云台相机" << std::endl;
            } else {
                std::cout << "产品编码: 0x" << std::hex << (int)product_code << std::dec << std::endl;
            }
            COUT_COLOR_END;
        }
    }

}

/**
 * @brief 关闭A8_mini相机
 */
void A8_Grabber::close() {
    if (cap.isOpened())
    {
        cap.release(); // 释放RTSP连接和解码资源
    }

    COUT_GREEN_START;
    std::cout << "A8_mini Close Successed!" << std::endl;
    COUT_COLOR_END;
}


/**
 * @brief 展示A8_mini相机参数
 */
void A8_Grabber::displayCameraParam() {
    COUT_BLUE_START;
    std::cout << "-------------------------------录像流参数---------------------------------" << std::endl;
    std::vector<uint8_t> recordData = requestCameraEncodeParams(0);
    if (!recordData.empty()) {
        if (recordData.size() >= 15) 
        { 
            uint8_t streamType = recordData[8];           // 流类型
            uint8_t videoEncType = recordData[9];         // 编码类型
            uint16_t resolutionW = *(uint16_t*)&recordData[10];  // 分辨率宽
            uint16_t resolutionH = *(uint16_t*)&recordData[12];  // 分辨率高
            uint16_t videoBitrate = *(uint16_t*)&recordData[14]; // 码率
            uint8_t videoFrameRate = recordData[16];      // 帧率
            
            std::cout << "相机编码参数信息:" << std::endl;
            
            // 流类型
            std::cout << "流类型: ";
            switch (streamType) {
                case 0: std::cout << "录像流"; break;
                case 1: std::cout << "主码流"; break;
                case 2: std::cout << "副码流"; break;
                default: std::cout << "未知(" << (int)streamType << ")"; break;
            }
            std::cout << std::endl;
            
            // 编码类型
            std::cout << "编码类型: ";
            switch (videoEncType) {
                case 1: std::cout << "H264"; break;
                case 2: std::cout << "H265"; break;
                default: std::cout << "未知(" << (int)videoEncType << ")"; break;
            }
            std::cout << std::endl;
            
            std::cout << "分辨率: " << resolutionW << "x" << resolutionH << std::endl;
            std::cout << "码率: " << videoBitrate << " Kbps" << std::endl;
            std::cout << "帧率: " << (int)videoFrameRate << " fps" << std::endl;
        }
    } else {
        std::cout << "获取录像流参数失败" << std::endl;
    }

    std::cout << "------------------------------主码流参数----------------------------------" << std::endl;
    std::vector<uint8_t> mainData = requestCameraEncodeParams(1);
    if (!mainData.empty()) {
        if (mainData.size() >= 15) 
        { 
            uint8_t streamType = mainData[8];           // 流类型
            uint8_t videoEncType = mainData[9];         // 编码类型
            uint16_t resolutionW = *(uint16_t*)&mainData[10];  // 分辨率宽
            uint16_t resolutionH = *(uint16_t*)&mainData[12];  // 分辨率高
            uint16_t videoBitrate = *(uint16_t*)&mainData[14]; // 码率
            uint8_t videoFrameRate = mainData[16];      // 帧率
            
            std::cout << "相机编码参数信息:" << std::endl;
            
            // 流类型
            std::cout << "流类型: ";
            switch (streamType) {
                case 0: std::cout << "录像流"; break;
                case 1: std::cout << "主码流"; break;
                case 2: std::cout << "副码流"; break;
                default: std::cout << "未知(" << (int)streamType << ")"; break;
            }
            std::cout << std::endl;
            
            // 编码类型
            std::cout << "编码类型: ";
            switch (videoEncType) {
                case 1: std::cout << "H264"; break;
                case 2: std::cout << "H265"; break;
                default: std::cout << "未知(" << (int)videoEncType << ")"; break;
            }
            std::cout << std::endl;
            
            std::cout << "分辨率: " << resolutionW << "x" << resolutionH << std::endl;
            std::cout << "码率: " << videoBitrate << " Kbps" << std::endl;
            std::cout << "帧率: " << (int)videoFrameRate << " fps" << std::endl;
        }
    } else {
        std::cout << "获取主码流参数失败" << std::endl;
    }

    std::cout << "------------------------------副码流参数----------------------------------" << std::endl;
    std::vector<uint8_t> subData = requestCameraEncodeParams(2);
    if (!subData.empty()) {
        if (subData.size() >= 15) 
        { 
            uint8_t streamType = subData[8];           // 流类型
            uint8_t videoEncType = subData[9];         // 编码类型
            uint16_t resolutionW = *(uint16_t*)&subData[10];  // 分辨率宽
            uint16_t resolutionH = *(uint16_t*)&subData[12];  // 分辨率高
            uint16_t videoBitrate = *(uint16_t*)&subData[14]; // 码率
            uint8_t videoFrameRate = subData[16];      // 帧率
            
            std::cout << "相机编码参数信息:" << std::endl;
            
            // 流类型
            std::cout << "流类型: ";
            switch (streamType) {
                case 0: std::cout << "录像流"; break;
                case 1: std::cout << "主码流"; break;
                case 2: std::cout << "副码流"; break;
                default: std::cout << "未知(" << (int)streamType << ")"; break;
            }
            std::cout << std::endl;
            
            // 编码类型
            std::cout << "编码类型: ";
            switch (videoEncType) {
                case 1: std::cout << "H264"; break;
                case 2: std::cout << "H265"; break;
                default: std::cout << "未知(" << (int)videoEncType << ")"; break;
            }
            std::cout << std::endl;

            std::cout << "分辨率: " << resolutionW << "x" << resolutionH << std::endl;
            std::cout << "码率: " << videoBitrate << " Kbps" << std::endl;
            std::cout << "帧率: " << (int)videoFrameRate << " fps" << std::endl;
        }
    } else {
        std::cout << "获取副码流参数失败" << std::endl;
    }
    
    std::cout << "------------------------------云台模式信息----------------------------------" << std::endl;
    std::vector<uint8_t> gimbalData = requestMotionMode();
    if (!gimbalData.empty()) {
        if (gimbalData.size() >= 9) {
            uint8_t gimbalMode = gimbalData[8];  // 云台模式
            
            std::cout << "云台模式信息:" << std::endl;
            std::cout << "当前云台模式: ";
            switch (gimbalMode) {
                case 0: std::cout << "锁定模式"; break;
                case 1: std::cout << "跟随模式"; break;
                case 2: std::cout << "FPV模式"; break;
                default: std::cout << "未知模式(" << (int)gimbalMode << ")"; break;
            }
            std::cout << std::endl;
        }
    } else {
        std::cout << "获取云台模式失败" << std::endl;
    }

    COUT_COLOR_END;
}

/**
 * @brief 设置A8_mini相机参数
 * @param height 视频高度
 * @param width 视频宽度  
 * @param bitrate 比特率
 * @param motionMode 运动模式: 0-不设置, 3-锁定模式, 4-跟随模式, 5-FPV模式
 */
void A8_Grabber::setCameraParam(int height, int width, int bitrate, uint8_t motionMode) {
    // 录像流画面 = 主码流画面 , 不使用副码流
    // 默认设置主码流参数 (H265, 1280x720, 2000Kbps)
    std::vector<uint8_t> setResult = setCameraEncodeParams(1, 2, width, height, bitrate);
    if (!setResult.empty()) {
        if (setResult.size() >= 10) 
        {
            if (setResult[9] == 1)
            {
                COUT_GREEN_START
                std::cout << "Set Camera Param Successed!" << std::endl;
                COUT_COLOR_END
                
                // 如果指定了运动模式，则设置运动模式
                if (motionMode >= 3 && motionMode <= 5) {
                    setMotionMode(motionMode);
                }
            }
            else
            {
                COUT_RED_START
                std::cout << "Set Camera Param Failed!" << std::endl;
                COUT_COLOR_END
            }
        }
    } else {
        COUT_RED_START
        std::cout << "Set Camera Param Failed!" << std::endl;
        COUT_COLOR_END
    }
}

/***********************图像处理 ***********************/
/**
 * @brief 用默认参数初始化并开启RTSP流
 *
 * @param timeout_ms 超时时间
 */
void A8_Grabber::initGrabber(size_t timeout_ms)
{
    cap.set(cv::CAP_PROP_BUFFERSIZE, 0); // 最小缓冲区，减少延迟
    cap.set(cv::CAP_PROP_FPS, 30);       // 设置帧率
    cap.set(cv::CAP_PROP_FOURCC, cv::VideoWriter::fourcc('H', '2', '6', '4'));

    cap.set(cv::CAP_PROP_OPEN_TIMEOUT_MSEC, timeout_ms); // 连接超时
    cap.set(cv::CAP_PROP_READ_TIMEOUT_MSEC, timeout_ms); // 读取超时

    if (!cap.open(rtspURL, cv::CAP_FFMPEG)) 
    {
        COUT_RED_START;
        // 错误原因 : 网络不通、地址错误或超时
        std::cerr << "RTSP connection cannot be established!" << rtspURL << std::endl;
        std::cerr << "Init Grabber Failed!" << std::endl;
        COUT_COLOR_END;
        return;
    }

    // 检查流是否正常打开
    if (!cap.isOpened())
    {
        COUT_RED_START;
        // 错误原因 :认证失败或相机未推流
        std::cerr << "RTSP stream is interrupted!" << std::endl;
        std::cerr << "Init Grabber Failed!" << std::endl;
        COUT_COLOR_END;
        return;
    }

    int frameCount = 0;
    cv::Mat initFrameSet;
    // 过滤初始5帧图像,增强数据稳定性
    while (frameCount < 5)
    {
        if (!cap.read(initFrameSet))
        {
            COUT_RED_START;
            std::cout << "Init Grabber Time Out!" << std::endl;
            COUT_COLOR_END;
            return;
        }
        frameCount++;
    }

    COUT_GREEN_START;
    std::cout << "Init Grabber Successed!" << std::endl;
    COUT_COLOR_END;
}

/**
 * @brief 获取图像
 *
 * @return cv::Mat 获取到的图像
 */
cv::Mat A8_Grabber::getImg()
{
    cv::Mat frame;
    if (!cap.read(frame))
    {
        COUT_RED_START;
        std::cerr << "Failed to capture image from RTSP stream!" << std::endl;
        COUT_COLOR_END;
    }
    return frame;
}

/****************************************************/

/***********************云台控制 ***********************/
/**
 * @brief 设置云台姿态角度 (CMD_ID: 0x0E)
 * @param yaw 目标偏航角度 (度，精度1位小数，范围：A8 mini为-135.0~135.0度)
 * @param pitch 目标俯仰角度 (度，精度1位小数，范围：A8 mini为-90.0~25.0度)
 * @return bool 设置是否成功
 */
bool A8_Grabber::setGimbalAttitude(float yaw, float pitch)
{
    // 角度范围检查 (A8 mini)
    if (yaw < -135.0f || yaw > 135.0f)
    {
        COUT_RED_START
        std::cout << "Invalid yaw angle! Range: -135.0 ~ 135.0 degrees" << std::endl;
        COUT_COLOR_END
        return false;
    }

    if (pitch < -90.0f || pitch > 25.0f)
    {
        COUT_RED_START
        std::cout << "Invalid pitch angle! Range: -90.0 ~ 25.0 degrees" << std::endl;
        COUT_COLOR_END
        return false;
    }

    // 将角度转换为协议要求的格式 (乘以10)
    int16_t yaw_cmd = (int16_t)(yaw * 10);
    int16_t pitch_cmd = (int16_t)(pitch * 10);

    // 构建设置云台姿态角度的数据包
    uint8_t send_buf[] = {
        0x55, 0x66,                  // STX: 起始标志
        0x01,                        // CTRL: need_ack=1
        0x04, 0x00,                  // Data_len: 4 (4字节数据)
        0x00, 0x00,                  // SEQ: 序列号
        0x0E,                        // CMD_ID: 0x0E 设置云台姿态角度
        (uint8_t)(yaw_cmd & 0xFF),   // DATA[0]: 目标偏航角度低字节
        (uint8_t)(yaw_cmd >> 8),     // DATA[1]: 目标偏航角度高字节
        (uint8_t)(pitch_cmd & 0xFF), // DATA[2]: 目标俯仰角度低字节
        (uint8_t)(pitch_cmd >> 8)    // DATA[3]: 目标俯仰角度高字节
    };

    // 计算CRC16校验码
    uint16_t crc = crc16Cal(send_buf, sizeof(send_buf), 0x0000);

    // 完整数据包 (加上CRC16)
    uint8_t complete_buf[sizeof(send_buf) + 2];
    memcpy(complete_buf, send_buf, sizeof(send_buf));
    complete_buf[sizeof(send_buf)] = crc & 0xFF;            // CRC低字节
    complete_buf[sizeof(send_buf) + 1] = (crc >> 8) & 0xFF; // CRC高字节

    // 发送数据包
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(cameraPort);
    server_addr.sin_addr.s_addr = inet_addr(cameraIP.c_str());

    // 设置socket为非阻塞模式
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);

    int ret = sendto(sockfd, complete_buf, sizeof(complete_buf), 0,
                     (struct sockaddr *)&server_addr, sizeof(server_addr));

    // 恢复阻塞模式
    fcntl(sockfd, F_SETFL, flags);
    
    if (ret < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            COUT_RED_START
            std::cout << "setGimbalAttitude: Send timeout!" << std::endl;
            COUT_COLOR_END
        }
        return false;
    }

    if (ret > 0)
    {
        // 接收响应
        uint8_t recv_buf[64];
        struct sockaddr_in recv_addr;
        socklen_t addr_len = sizeof(recv_addr);

        int recv_len = recvfrom(sockfd, recv_buf, sizeof(recv_buf), 0,
                                (struct sockaddr *)&recv_addr, &addr_len);

        if (recv_len > 12)
        { // 响应应该包含当前角度信息
            std::vector<uint8_t> response(recv_buf, recv_buf + recv_len);

            // 解析当前角度 (从第8字节开始，按照协议格式)
            if (response.size() >= 14)
            {
                int16_t current_yaw = *(int16_t *)&response[8];    // 当前偏航角度
                int16_t current_pitch = *(int16_t *)&response[10]; // 当前俯仰角度
                int16_t current_roll = *(int16_t *)&response[12];  // 当前横滚角度

                COUT_GREEN_START
                std::cout << "Gimbal attitude set successfully!" << std::endl;
                std::cout << "Target: Yaw=" << yaw << "°, Pitch=" << pitch << "°" << std::endl;
                std::cout << "Current: Yaw=" << (current_yaw / 10.0f) << "°, Pitch="
                          << (current_pitch / 10.0f) << "°, Roll=" << (current_roll / 10.0f) << "°" << std::endl;
                COUT_COLOR_END
                return true;
            }
            else
            {
                COUT_GREEN_START
                std::cout << "Gimbal attitude set successfully!" << std::endl;
                std::cout << "Target: Yaw=" << yaw << "°, Pitch=" << pitch << "°" << std::endl;
                COUT_COLOR_END
                return true;
            }
        }
        else
        {
            if (recv_len < 0) {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    COUT_RED_START
                    std::cout << "setGimbalAttitude: Receive timeout!" << std::endl;
                    COUT_COLOR_END
                }
            } else {
                COUT_RED_START
                std::cout << "setGimbalAttitude: Receive failed!" << std::endl;
                COUT_COLOR_END
            }
            return false;
        }
    }
    else
    {
        COUT_RED_START
        std::cout << "Failed to send gimbal attitude command!" << std::endl;
        COUT_COLOR_END
        return false;
    }
}

/**
 * @brief 获取云台姿态数据 (CMD_ID: 0x0D)
 * @return GimbalAttitudeData 返回当前云台姿态数据，获取失败时所有值为0
 */
GimbalAttitudeData A8_Grabber::getGimbalAttitude() {
    GimbalAttitudeData attitudeData = {0};  // 初始化
    
    std::vector<uint8_t> response = requestGimbalAttitude();
    
    if (!response.empty() && response.size() >= 20) {  // 检查数据长度，需要至少20字节(8+12)
        // 解析云台姿态数据 (从第8字节开始，按照协议格式)
        // 数据格式：yaw(2字节) + pitch(2字节) + roll(2字节) + yaw_vel(2字节) + pitch_vel(2字节) + roll_vel(2字节)
        int16_t raw_yaw = *(int16_t*)&response[8];           // 偏航角度 (原始值)
        int16_t raw_pitch = *(int16_t*)&response[10];        // 俯仰角度 (原始值)
        int16_t raw_roll = *(int16_t*)&response[12];         // 横滚角度 (原始值)
        int16_t raw_yaw_vel = *(int16_t*)&response[14];      // 偏航角速度 (原始值)
        int16_t raw_pitch_vel = *(int16_t*)&response[16];    // 俯仰角速度 (原始值)
        int16_t raw_roll_vel = *(int16_t*)&response[18];     // 横滚角速度 (原始值)
        
        // 转换为实际值 (除以10，精度为1位小数)
        attitudeData.yaw = raw_yaw / 10.0f;
        attitudeData.pitch = raw_pitch / 10.0f;
        attitudeData.roll = raw_roll / 10.0f;
        attitudeData.yaw_velocity = raw_yaw_vel / 10.0f;
        attitudeData.pitch_velocity = raw_pitch_vel / 10.0f;
        attitudeData.roll_velocity = raw_roll_vel / 10.0f;

        printf("Gimbal Attitude Data:\n");
        printf("Attitude: Yaw=%.1f°, Pitch=%.1f°, Roll=%.1f°\n",
               attitudeData.yaw, attitudeData.pitch, attitudeData.roll);
        printf("Velocity: Yaw=%.1f°/s, Pitch=%.1f°/s, Roll=%.1f°/s\n",
               attitudeData.yaw_velocity, attitudeData.pitch_velocity, attitudeData.roll_velocity);
    } 
    else 
    {
        COUT_RED_START
        std::cout << "Failed to get gimbal attitude data!" << std::endl;
        COUT_COLOR_END
    }
    
    return attitudeData;
}

/****************************************************/

/********************* 通信函数封装 *********************/
/**
 * @brief 请求云台硬件ID (CMD_ID: 0x02)
 * @return std::vector<uint8_t> 返回接收到的完整数据包，如果失败返回空vector
 */
std::vector<uint8_t> A8_Grabber::requestHardwareId() {
    // 构建请求硬件ID的数据包
    uint8_t send_buf[] = {
        0x55, 0x66,       // STX: 起始标志
        0x01,             // CTRL: need_ack=1
        0x00, 0x00,       // Data_len: 0 (无数据)
        0x00, 0x00,       // SEQ: 序列号
        0x02              // CMD_ID: 0x02 请求硬件ID
    };
    
    // 计算CRC16校验码
    uint16_t crc = crc16Cal(send_buf, sizeof(send_buf), 0x0000);
    
    // 完整数据包 (加上CRC16)
    uint8_t complete_buf[sizeof(send_buf) + 2];
    memcpy(complete_buf, send_buf, sizeof(send_buf));
    complete_buf[sizeof(send_buf)] = crc & 0xFF;     // CRC低字节
    complete_buf[sizeof(send_buf) + 1] = (crc >> 8) & 0xFF; // CRC高字节
    
    // 发送数据包
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(cameraPort);
    server_addr.sin_addr.s_addr = inet_addr(cameraIP.c_str());

    // 设置socket为非阻塞模式
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);
    
    int ret = sendto(sockfd, complete_buf, sizeof(complete_buf), 0,
                     (struct sockaddr*)&server_addr, sizeof(server_addr));
    
    // 恢复阻塞模式
    fcntl(sockfd, F_SETFL, flags);
    
    if (ret < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            COUT_RED_START
            std::cout << "requestHardwareId: Send timeout!" << std::endl;
            COUT_COLOR_END
        }
        exit(0);
    }

    if (ret > 0) {
        // 接收响应
        uint8_t recv_buf[64];
        struct sockaddr_in recv_addr;
        socklen_t addr_len = sizeof(recv_addr);
        
        int recv_len = recvfrom(sockfd, recv_buf, sizeof(recv_buf), 0,
                               (struct sockaddr*)&recv_addr, &addr_len);
        
        if (recv_len > 8) 
        { 
            return std::vector<uint8_t>(recv_buf, recv_buf + recv_len);
        } 
        else if (recv_len < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                COUT_RED_START
                std::cout << "No Device Found!" << std::endl;
                COUT_COLOR_END
            }
            exit(0);
        }
    }
    
    // 失败
    return std::vector<uint8_t>();
}

/**
 * @brief 请求云台模式 (CMD_ID: 0x19)
 * @return std::vector<uint8_t> 返回接收到的完整数据包，如果失败返回空vector
 */
std::vector<uint8_t> A8_Grabber::requestMotionMode() {
    // 构建请求云台模式的数据包
    uint8_t send_buf[] = {
        0x55, 0x66,       // STX: 起始标志
        0x01,             // CTRL: need_ack=1
        0x00, 0x00,       // Data_len: 0 
        0x00, 0x00,       // SEQ: 序列号
        0x19              // CMD_ID: 0x19 请求云台模式
    };
    
    // 计算CRC16校验码
    uint16_t crc = crc16Cal(send_buf, sizeof(send_buf), 0x0000);
    
    // 完整数据包 (加上CRC16)
    uint8_t complete_buf[sizeof(send_buf) + 2];
    memcpy(complete_buf, send_buf, sizeof(send_buf));
    complete_buf[sizeof(send_buf)] = crc & 0xFF;     // CRC低字节
    complete_buf[sizeof(send_buf) + 1] = (crc >> 8) & 0xFF; // CRC高字节
    
    // 发送数据包
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(cameraPort);
    server_addr.sin_addr.s_addr = inet_addr(cameraIP.c_str());

    // 设置socket为非阻塞模式
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);
    
    int ret = sendto(sockfd, complete_buf, sizeof(complete_buf), 0,
                     (struct sockaddr*)&server_addr, sizeof(server_addr));
    
    // 恢复阻塞模式
    fcntl(sockfd, F_SETFL, flags);
    
    if (ret < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            COUT_RED_START
            std::cout << "requestMotionMode: Send timeout!" << std::endl;
            COUT_COLOR_END
        }
        exit(0);
    }
    
    if (ret > 0) {
        // 接收响应
        uint8_t recv_buf[64];
        struct sockaddr_in recv_addr;
        socklen_t addr_len = sizeof(recv_addr);
        
        int recv_len = recvfrom(sockfd, recv_buf, sizeof(recv_buf), 0,
                               (struct sockaddr*)&recv_addr, &addr_len);
        
        if (recv_len > 8) 
        { 
            return std::vector<uint8_t>(recv_buf, recv_buf + recv_len);
        } 
        else if (recv_len < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                COUT_RED_START
                std::cout << "requestMotionMode: Receive timeout!" << std::endl;
                COUT_COLOR_END
            }
        }
    }

    exit(0);
}

/**
 * @brief 请求云台姿态数据 (CMD_ID: 0x0D)
 * @return std::vector<uint8_t> 返回接收到的完整数据包，如果失败返回空vector
 */
std::vector<uint8_t> A8_Grabber::requestGimbalAttitude() {
    // 构建请求云台姿态数据的数据包
    uint8_t send_buf[] = {
        0x55, 0x66,       // STX: 起始标志
        0x01,             // CTRL: need_ack=1
        0x00, 0x00,       // Data_len: 0 (无数据)
        0x00, 0x00,       // SEQ: 序列号
        0x0D              // CMD_ID: 0x0D 请求云台姿态数据
    };
    
    // 计算CRC16校验码
    uint16_t crc = crc16Cal(send_buf, sizeof(send_buf), 0x0000);
    
    // 完整数据包 (加上CRC16)
    uint8_t complete_buf[sizeof(send_buf) + 2];
    memcpy(complete_buf, send_buf, sizeof(send_buf));
    complete_buf[sizeof(send_buf)] = crc & 0xFF;     // CRC低字节
    complete_buf[sizeof(send_buf) + 1] = (crc >> 8) & 0xFF; // CRC高字节
    
    // 发送数据包
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(cameraPort);
    server_addr.sin_addr.s_addr = inet_addr(cameraIP.c_str());

    // 设置socket为非阻塞模式
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);
    
    int ret = sendto(sockfd, complete_buf, sizeof(complete_buf), 0,
                     (struct sockaddr*)&server_addr, sizeof(server_addr));
    
    // 恢复阻塞模式
    fcntl(sockfd, F_SETFL, flags);
    
    if (ret < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            COUT_RED_START
            std::cout << "requestGimbalAttitude: Send timeout!" << std::endl;
            COUT_COLOR_END
        }
        return std::vector<uint8_t>();
    }
    
    if (ret > 0) {
        // 接收响应
        uint8_t recv_buf[64];
        struct sockaddr_in recv_addr;
        socklen_t addr_len = sizeof(recv_addr);
        
        int recv_len = recvfrom(sockfd, recv_buf, sizeof(recv_buf), 0,
                               (struct sockaddr*)&recv_addr, &addr_len);
        
        if (recv_len > 8) 
        { 
            return std::vector<uint8_t>(recv_buf, recv_buf + recv_len);
        } 
        else if (recv_len < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                COUT_RED_START
                std::cout << "requestGimbalAttitude: Receive timeout!" << std::endl;
                COUT_COLOR_END
            }
        }
    }
    
    // 失败
    return std::vector<uint8_t>();
}

/**
 * @brief 请求相机编码参数 (CMD_ID: 0x20)
 * @param streamType 请求的流类型 (0:录像流, 1:主码流, 2:副码流)
 * @return std::vector<uint8_t> 返回接收到的完整数据包，如果失败返回空vector
 */
std::vector<uint8_t> A8_Grabber::requestCameraEncodeParams(uint8_t streamType) {
    // 构建请求相机编码参数的数据包
    uint8_t send_buf[] = {
        0x55, 0x66,       // STX: 起始标志
        0x01,             // CTRL: need_ack=1
        0x01, 0x00,       // Data_len: 1 (1字节数据)
        0x00, 0x00,       // SEQ: 序列号
        0x20,             // CMD_ID: 0x20 请求相机编码参数
        streamType        // DATA: 流类型
    };
    
    // 计算CRC16校验码
    uint16_t crc = crc16Cal(send_buf, sizeof(send_buf), 0x0000);
    
    // 完整数据包 (加上CRC16)
    uint8_t complete_buf[sizeof(send_buf) + 2];
    memcpy(complete_buf, send_buf, sizeof(send_buf));
    complete_buf[sizeof(send_buf)] = crc & 0xFF;     // CRC低字节
    complete_buf[sizeof(send_buf) + 1] = (crc >> 8) & 0xFF; // CRC高字节
    
    // 发送数据包
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(cameraPort);
    server_addr.sin_addr.s_addr = inet_addr(cameraIP.c_str());

    // 设置socket为非阻塞模式
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);
    
    int ret = sendto(sockfd, complete_buf, sizeof(complete_buf), 0,
                     (struct sockaddr*)&server_addr, sizeof(server_addr));
    
    // 恢复阻塞模式
    fcntl(sockfd, F_SETFL, flags);
    
    if (ret < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            COUT_RED_START
            std::cout << "requestCameraEncodeParams: Send timeout!" << std::endl;
            COUT_COLOR_END
        }
        exit(0);
    }
    
    if (ret > 0) {
        // 接收响应
        uint8_t recv_buf[64];
        struct sockaddr_in recv_addr;
        socklen_t addr_len = sizeof(recv_addr);
        
        int recv_len = recvfrom(sockfd, recv_buf, sizeof(recv_buf), 0,
                               (struct sockaddr*)&recv_addr, &addr_len);
        
        if (recv_len > 8) 
        { 
            return std::vector<uint8_t>(recv_buf, recv_buf + recv_len);
        } 
        else if (recv_len < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                COUT_RED_START
                std::cout << "requestCameraEncodeParams: Receive timeout!" << std::endl;
                COUT_COLOR_END
            }
        }
    }
    
    // 失败
    exit(0);
}

/**
 * @brief 设置相机编码参数 (CMD_ID: 0x21)
 * @param streamType 流类型 (0:录像流, 1:主码流, 2:副码流)
 * @param videoEncType 编码类型 (1:H264, 2:H265)
 * @param resolutionW 分辨率宽度 (1920, 1280)
 * @param resolutionH 分辨率高度 (1080, 720)
 * @param videoBitrate 固定码率 (单位Kbps)
 * @return std::vector<uint8_t> 返回接收到的完整数据包，如果失败返回空vector
 */
std::vector<uint8_t> A8_Grabber::setCameraEncodeParams(uint8_t streamType, uint8_t videoEncType, 
                                                       uint16_t resolutionW, uint16_t resolutionH, 
                                                       uint16_t videoBitrate) {
    // 构建设置相机编码参数的数据包
    uint8_t send_buf[] = {
        0x55, 0x66,                    // STX: 起始标志
        0x01,                          // CTRL: need_ack=1
        0x09, 0x00,                    // Data_len: 9
        0x00, 0x00,                    // SEQ: 序列号
        0x21,                          // CMD_ID: 0x21 设置相机编码参数
        streamType,                    // DATA[0]: 流类型
        videoEncType,                  // DATA[1]: 编码类型
        (uint8_t)(resolutionW & 0xFF), // DATA[2]: 分辨率宽度低字节
        (uint8_t)(resolutionW >> 8),   // DATA[3]: 分辨率宽度高字节
        (uint8_t)(resolutionH & 0xFF), // DATA[4]: 分辨率高度低字节
        (uint8_t)(resolutionH >> 8),   // DATA[5]: 分辨率高度高字节
        (uint8_t)(videoBitrate & 0xFF),// DATA[6]: 码率低字节
        (uint8_t)(videoBitrate >> 8),  // DATA[7]: 码率高字节
        0x00                           // DATA[8]: 保留字节
    };


    // 计算CRC16校验码
    uint16_t crc = crc16Cal(send_buf, sizeof(send_buf), 0x0000);
    
    // 完整数据包 (加上CRC16)
    uint8_t complete_buf[sizeof(send_buf) + 2];
    memcpy(complete_buf, send_buf, sizeof(send_buf));
    complete_buf[sizeof(send_buf)] = crc & 0xFF;     // CRC低字节
    complete_buf[sizeof(send_buf) + 1] = (crc >> 8) & 0xFF; // CRC高字节
    
    // 发送数据包
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(cameraPort);
    server_addr.sin_addr.s_addr = inet_addr(cameraIP.c_str());

    // 设置socket为非阻塞模式
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);

    int ret = sendto(sockfd, complete_buf, sizeof(complete_buf), 0,
                     (struct sockaddr*)&server_addr, sizeof(server_addr));
    
    // 恢复阻塞模式
    fcntl(sockfd, F_SETFL, flags);
    
    if (ret < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            COUT_RED_START
            std::cout << "setCameraEncodeParams: Send timeout!" << std::endl;
            COUT_COLOR_END
        }
        exit(0);
    }
    
    if (ret > 0) {
        // 接收响应
        uint8_t recv_buf[64];
        struct sockaddr_in recv_addr;
        socklen_t addr_len = sizeof(recv_addr);
        
        int recv_len = recvfrom(sockfd, recv_buf, sizeof(recv_buf), 0,
                               (struct sockaddr*)&recv_addr, &addr_len);
        
        if (recv_len > 8) 
        {
            return std::vector<uint8_t>(recv_buf, recv_buf + recv_len);
        } 
        else if (recv_len < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                COUT_RED_START
                std::cout << "setCameraEncodeParams: Receive timeout!" << std::endl;
                COUT_COLOR_END
            }
        }
    }
    
    // 失败
    return std::vector<uint8_t>();
}

/**
 * @brief 设置A8_mini相机运动模式
 * @param mode 运动模式:
 *  3: 锁定模式 : 在水平方向，当飞行器转动时，云台不会跟随飞行器自动转动。
 *  4: 跟随模式 : 在水平方向，云台自动跟随飞行器方向同步转动。
 *  5: FPV模式 : //!锁定yaw轴，云台随飞行器翻滚的方向同步转动
 */
void A8_Grabber::setMotionMode(uint8_t mode) {
    if (mode < 3 || mode > 5) {
        COUT_RED_START
        std::cout << "Invalid motion mode! Supported modes: 3(锁定), 4(跟随), 5(FPV)" << std::endl;
        COUT_COLOR_END
        return;
    }

    // 构建设置相机运动模式的数据包
    uint8_t send_buf[] = {
        0x55, 0x66,       // STX: 起始标志
        0x01,             // CTRL: need_ack=1
        0x01, 0x00,       // Data_len: 1 (1字节数据)
        0x00, 0x00,       // SEQ: 序列号
        0x0C,             // CMD_ID: 0x0C 设置运动模式
        mode              // DATA: 运动模式
    };
    
    // 计算CRC16校验码
    uint16_t crc = crc16Cal(send_buf, sizeof(send_buf), 0x0000);
    
    // 完整数据包 (加上CRC16)
    uint8_t complete_buf[sizeof(send_buf) + 2];
    memcpy(complete_buf, send_buf, sizeof(send_buf));
    complete_buf[sizeof(send_buf)] = crc & 0xFF;     // CRC低字节
    complete_buf[sizeof(send_buf) + 1] = (crc >> 8) & 0xFF; // CRC高字节
    
    // 发送数据包
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(cameraPort);
    server_addr.sin_addr.s_addr = inet_addr(cameraIP.c_str());

    // 设置socket为非阻塞模式
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);
    
    int ret = sendto(sockfd, complete_buf, sizeof(complete_buf), 0,
                     (struct sockaddr*)&server_addr, sizeof(server_addr));

    // 恢复阻塞模式
    fcntl(sockfd, F_SETFL, flags);
    
    if (ret < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            COUT_RED_START
            std::cout << "setMotionMode: Send timeout!" << std::endl;
            COUT_COLOR_END
        }
        return;
    }
    
    // 运动模式设置成功（不需要等待ACK）
    COUT_GREEN_START
    std::cout << "Motion mode set to: ";
    switch (mode) {
        case 3: std::cout << "锁定模式"; break;
        case 4: std::cout << "跟随模式"; break;
        case 5: std::cout << "FPV模式"; break;
        default: std::cout << "未知模式"; break;
    }
    std::cout << std::endl;
    COUT_COLOR_END

}

/*********************计算 CRC16 校验码*********************/
/**
 * @brief 计算 CRC16 校验码
 *
 * @param ptr       指向需要计算校验码的数据缓冲区
 * @param len       数据缓冲区的长度（字节数）
 * @param crc_init  CRC计算的初始值，通常为0xFFFF或0x0000
 * @return uint16_t 计算得到的16位CRC校验码
 */
uint16_t A8_Grabber::crc16Cal(uint8_t *ptr, uint32_t len, uint16_t crc_init)
{
    uint16_t crc = crc_init;
    uint16_t oldcrc16;
    uint8_t temp;

    while (len-- != 0)
    {
        temp = (crc >> 8) & 0xFF;
        oldcrc16 = crc16_tab[*ptr ^ temp];
        crc = (crc << 8) ^ oldcrc16;
        ptr++;
    }

    return crc; // 返回校验结果
}
