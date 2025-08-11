# include "A8_Grabber.hpp"

#include <opencv2/opencv.hpp>

using namespace std;
using namespace cv;

// ctrl c中断
#include <signal.h>
bool ctrl_c_pressed = false;
void ctrlc(int)
{
    ctrl_c_pressed = true;
}

int main()
{
    // Ctrl C 中断
    signal(SIGINT, ctrlc);

    A8_Grabber A8;

    A8.init();

    A8.displayCameraParam();
    A8.setCameraParam();

    A8.initGrabber(1000);

    int frame_count = 0;
    double freq = cv::getTickFrequency();
    int64_t last_tick = cv::getTickCount();

    // A8.setGimbalAttitude(-90,-90);
    A8.moveGimbalTrajectory( 0.0, 0.0, 90.0, 10.0, 5.0, 50); // 5秒从(0,0)转到(90,10)

    while (1)
    {
        if (ctrl_c_pressed == true)
            break;

        /*********************可视化图像***********************/
        // 获取相机图像
        cv::Mat ImgMat = A8.getImg();

        if (ImgMat.cols * ImgMat.rows != 0)
            imshow("Color_Img", ImgMat);

        /****************************************************/

        /********************* 计算FPS ***********************/
        frame_count++;

        int64_t now_tick = cv::getTickCount();
        double elapsed = (now_tick - last_tick) / freq;
        if (elapsed >= 1.0)
        { 
            double fps = frame_count / elapsed;
            printf("FPS: %.2f\n", fps);
            frame_count = 0;
            last_tick = now_tick;
        }
        /****************************************************/

        /********************* 显示姿态 ***********************/
        // GimbalAttitudeData attitudeData = {0}; // 初始化
        // attitudeData = A8.getGimbalAttitude();

        /****************************************************/

        cv::waitKey(1);
    }

    A8.close();

    return 0;
}
