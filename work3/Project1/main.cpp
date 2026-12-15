#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>
#include <vector>

using namespace cv;
using namespace std;

// ============================================================
// 练习1：Gamma 矫正
// ------------------------------------------------------------
// 核心公式：Output = Input ^ gamma （Input 已归一化到 [0,1]）
//   gamma < 1  -> 图像变亮（适合曝光不足的暗图）
//   gamma = 1  -> 不变
//   gamma > 1  -> 图像变暗
// 两种实现方式：遍历法 / 查表法（LUT）
// ============================================================

// 从多个候选路径加载图片（兼容不同的运行工作目录：
// 既支持从 VS 里运行，也支持直接双击 x64\Debug 下的 exe）
Mat loadImage(const string& name) {
    vector<string> candidates = {
        name,                          // 工作目录 = 工程目录（VS 默认）
        "../" + name,                  // 工作目录 = 工程目录的子目录
        "../../" + name,               // 工作目录 = x64
        "../../Project1/" + name,      // 工作目录 = x64\Debug（双击 exe）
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

// 方法A：遍历法（严格按 PPT 三步：归一化 -> gamma -> *255）
Mat gammaDirectLoop(const Mat& img, double gamma) {
    Mat out = Mat::zeros(img.size(), img.type());

    if (img.channels() == 1) {                       // 单通道灰度图
        for (int y = 0; y < img.rows; ++y) {
            for (int x = 0; x < img.cols; ++x) {
                double norm = img.at<uchar>(y, x) / 255.0;             // 1. 归一化到 [0,1]
                double output = pow(norm, gamma);                       // 2. Output = Input^gamma
                out.at<uchar>(y, x) = saturate_cast<uchar>(output * 255); // 3. Intensity = Output*255
            }
        }
    }
    else {                                          // 3 通道彩色图
        for (int y = 0; y < img.rows; ++y) {
            for (int x = 0; x < img.cols; ++x) {
                for (int c = 0; c < 3; ++c) {
                    double norm = img.at<Vec3b>(y, x)[c] / 255.0;
                    double output = pow(norm, gamma);
                    out.at<Vec3b>(y, x)[c] = saturate_cast<uchar>(output * 255);
                }
            }
        }
    }
    return out;
}

// 方法B：查表法 —— 建 LUT 表，size == 256
Mat buildGammaLut(double gamma) {
    Mat lut(1, 256, CV_8UC1);
    for (int i = 0; i < 256; ++i) {                    // 遍历 [0,255]
        double norm = i / 255.0;                      // 1. 下标归一化到 [0,1]
        double output = pow(norm, gamma);              // 2. Output = Input^gamma
        lut.at<uchar>(i) = saturate_cast<uchar>(output * 255); // 3. Lut[i] = Output*255
    }
    return lut;
}

// 方法B：查表法 —— 像素值作下标，直接从 LUT 读出变换后的值
Mat gammaLut(const Mat& img, double gamma) {
    Mat lut = buildGammaLut(gamma);
    Mat out;
    cv::LUT(img, lut, out);   // OpenCV 的 LUT：像素值作下标查表，多通道自动逐通道应用
    return out;
}

int main() {
    Mat img = loadImage("work1picture.png");
    if (img.empty()) {
        cout << "无法读取图片 work1picture.png" << endl;
        return -1;
    }

    double gamma = 0.5;   // < 1 提亮

    Mat resultDirect = gammaDirectLoop(img, gamma);
    Mat resultLut    = gammaLut(img, gamma);

    // 验证两种方法结果一致（查表法等价于遍历法）
    bool same = (norm(resultDirect, resultLut, NORM_INF) == 0);   // 用 norm 比较（支持多通道）
    cout << "两种方法结果是否一致: " << (same ? "是（查表法等价于遍历法）" : "否") << endl;

    // 保存结果
    imwrite("result_direct.png", resultDirect);
    imwrite("result_lut.png", resultLut);
    cout << "已保存 result_direct.png / result_lut.png" << endl;

    // 显示
    imshow("Original", img);
    imshow("Gamma Direct (遍历法)", resultDirect);
    imshow("Gamma LUT (查表法)", resultLut);
    waitKey(0);
    destroyAllWindows();
    return 0;
}
