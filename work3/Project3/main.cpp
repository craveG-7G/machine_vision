#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>
#include <vector>

using namespace cv;
using namespace std;

// ============================================================
// 练习3：gamma 矫正提取隐藏信息
// ------------------------------------------------------------
// 图片曝光不足（很暗），其中的文字看不清。
// 用 gamma 矫正（gamma < 1 提亮），设置合适参数，找出隐藏的信息。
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

// 查表法建 LUT（与练习1一致）
Mat buildGammaLut(double gamma) {
    Mat lut(1, 256, CV_8UC1);
    for (int i = 0; i < 256; ++i) {
        double norm = i / 255.0;
        lut.at<uchar>(i) = saturate_cast<uchar>(pow(norm, gamma) * 255);
    }
    return lut;
}

int main() {
    Mat img = loadImage("work3picture.png");
    if (img.empty()) {
        cout << "无法读取图片 work3picture.png" << endl;
        return -1;
    }

    // 曝光不足 -> gamma < 1 提亮；可调整这个参数看效果
    double gamma = 0.4;
    Mat lut = buildGammaLut(gamma);
    Mat enhanced;
    cv::LUT(img, lut, enhanced);

    // 保存结果
    imwrite("result.png", enhanced);
    cout << "已用 gamma=" << gamma << " 提亮，结果保存为 result.png" << endl;

    // 显示
    imshow("Original (曝光不足)", img);
    imshow("Enhanced (gamma=0.4)", enhanced);
    waitKey(0);
    destroyAllWindows();
    return 0;
}
