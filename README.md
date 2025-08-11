# SIYI A8mini SDK

思翼A8mini云台相机库v0.1

- 修改日期 : 2024年8月11日
- 作者 : 李双仪

## 云台相机参数

--------------------------------相机参数------------------------------

- 码流 : 录像流 / 主码流 / 副码流

  拉RTSP流只使用了主码流,因此仅对主码流参数进行设置。

- 分辨率 

  -  默认值 : 宽度1280 高度720
  - Option Value : 1280x720 / 1920x1080

- 固定码率码率 单位 Kbps 

  - 默认值 : 1570

--------------------------------云台参数------------------------------

- 云台运动模式 
  -  3: 锁定模式 : 在水平方向，当飞行器转动时，云台不会跟随飞行器自动转动。
  -  4: 跟随模式 : 在水平方向，云台自动跟随飞行器方向同步转动。
  -  5: FPV模式 : **锁定yaw轴**，云台随飞行器翻滚的方向同步转动。
- 云台控制 
  - yaw : -135.0度 - 135.0度
  - pitch : -90.0度 - 25.0度

注：控制的角度精度为 1 位小数，eg：指定 yaw 60.5 度，则 yaw 字段需设置为 605
注：返回的当前实际角度除以 10 后为实际角度，精度为 1 位小数



## 云台坐标系

<img src="./README_IMG/1.jpg" alt="图1-云台坐标系" style="zoom:50%;" />

<p style="text-align:center;">图1-云台坐标系</p>



## 云台相机库

查看接口只需看public

### 类的初始化

```c++
    /**
     * @brief 构造函数
     */
    A8_Grabber();

    /**
     * @brief 析构函数
     */
    ~A8_Grabber(){};
```

### 设置相机

修改分辨率/码率/运动模式

分辨率只支持特定格式:1080p(1920×1080),720p(1280×720)

```c++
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
```

### 初始化图像

```c++
    /**
     * @brief 用默认参数初始化并开启RTSP流
     *
     * @param timeout_ms 超时时间
     */
    void initGrabber(size_t timeout_ms = 1000);
```

### 获取图像

```c++

    /**
     * @brief 获取图像
     *
     * @return cv::Mat 获取到的图像
     */
    cv::Mat getImg();
```

### 设置云台姿态

```c++
    /**
     * @brief 设置云台姿态角度 (CMD_ID: 0x0E)
     * @param yaw 目标偏航角度 (度，精度1位小数，范围：A8 mini为-135.0~135.0度)
     * @param pitch 目标俯仰角度 (度，精度1位小数，范围：A8 mini为-90.0~25.0度)
     * @return bool 设置是否成功
     */
    bool setGimbalAttitude(float yaw, float pitch);
```

### 获取云台姿态

```c++
    /**
     * @brief 获取云台姿态数据 (CMD_ID: 0x0D)
     * @return GimbalAttitudeData 返回当前云台姿态数据，获取失败时所有值为0
     */
    GimbalAttitudeData getGimbalAttitude();
```



运行时间测试(图像):  25fps