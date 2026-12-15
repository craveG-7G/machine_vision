#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>

using namespace cv;
using namespace std;

// ============================================================
// 练习2：直方图均衡（支持 3 通道彩色图）
// ------------------------------------------------------------
// OpenCV 的 equalizeHist 只能处理单通道灰度图。
// 这里实现 3 通道彩色图的直方图均衡，提供两种方式：
//   方法A：BGR 三通道分别均衡后再合并（最直接，但可能引起颜色偏移）
//   方法B：HSV 空间只均衡 V（明度）通道再转回（颜色更自然，推荐）
// ============================================================

// 从多个候选路径加载图片（兼容不同的运行工作目录）
Mat loadImage(const string& name) {
    vector<string> candidates = {
        name,
        "../" + name,
        "../../" + name,
        "../../Project1/" + name,
        "../../Project2/" + name,
        "../../Project3/" + name,
    };
    for (const string& p : candidates) {
        Mat img = imread(p);
        if (!img.empty()) {
            cout << "已加载图片: " << p << endl;
            return img;
        }
    }
    return Mat();
}

// 方法A：BGR 三通道分别均衡
Mat equalizeHistBGR(const Mat& img) {
    vector<Mat> channels;
    split(img, channels);
    for (auto& c : channels)
        equalizeHist(c, c);          // 单通道直方图均衡
    Mat out;
    merge(channels, out);
    return out;
}

// 方法B：HSV 空间只均衡 V（明度）通道
Mat equalizeHistHSV(const Mat& img) {
    Mat hsv;
    cvtColor(img, hsv, COLOR_BGR2HSV);
    vector<Mat> channels;
    split(hsv, channels);
    equalizeHist(channels[2], channels[2]);   // 只均衡 V 通道，保留 H（色调）和 S（饱和度）
    merge(channels, hsv);
    Mat out;
    cvtColor(hsv, out, COLOR_HSV2BGR);
    return out;
}

int main() {
    Mat img = loadImage("work2picture.png");
    if (img.empty()) {
        cout << "无法读取图片 work2picture.png" << endl;
        return -1;
    }

    Mat resultBGR = equalizeHistBGR(img);
    Mat resultHSV = equalizeHistHSV(img);

    // 保存结果
    imwrite("result_bgr.png", resultBGR);
    imwrite("result_hsv.png", resultHSV);
    cout << "已保存 result_bgr.png / result_hsv.png" << endl;

    // 显示
    imshow("Original", img);
    imshow("Equalize BGR (三通道分别)", resultBGR);
    imshow("Equalize HSV (只均衡V)", resultHSV);
    waitKey(0);
    destroyAllWindows();
    return 0;
}
