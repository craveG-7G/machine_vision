#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>

using namespace cv;
using namespace std;

// 把 4 个角点排序为：左上、右上、右下、左下
static void orderPoints(const Point2f in[4], Point2f out[4]) {
    float minS = 1e9f, maxS = -1e9f, minD = 1e9f, maxD = -1e9f;
    for (int i = 0; i < 4; i++) {
        float s = in[i].x + in[i].y;   // x+y
        float d = in[i].y - in[i].x;   // y-x
        if (s < minS) { minS = s; out[0] = in[i]; }   // 左上：x+y 最小
        if (s > maxS) { maxS = s; out[2] = in[i]; }   // 右下：x+y 最大
        if (d < minD) { minD = d; out[1] = in[i]; }   // 右上：y-x 最小
        if (d > maxD) { maxD = d; out[3] = in[i]; }   // 左下：y-x 最大
    }
}

int main() {
    // 1. 读取图片
    string imgPath = "3914.png";
    Mat src = imread(imgPath);
    if (src.empty()) {
        cout << "图片读取失败，请检查路径!" << endl;
        return -1;
    }

    // 2. 灰度 + 反向阈值：白色背景(>235)变黑，照片内容(<235)变白
    Mat gray, mask;
    cvtColor(src, gray, COLOR_BGR2GRAY);
    threshold(gray, mask, 235, 255, THRESH_BINARY_INV);

    // 3. 抹掉图片最外圈的黑色细边框（避免它干扰轮廓检测）
    rectangle(mask, Rect(0, 0, mask.cols, mask.rows), Scalar(0), 12);

    // 4. 形态学：开运算去噪点 + 闭运算填洞，把照片连成一整块
    morphologyEx(mask, mask, MORPH_OPEN, getStructuringElement(MORPH_RECT, Size(5, 5)));
    morphologyEx(mask, mask, MORPH_CLOSE, getStructuringElement(MORPH_RECT, Size(15, 15)));

    // 5. 找面积最大的轮廓（即倾斜的照片）
    vector<vector<Point>> contours;
    findContours(mask, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    if (contours.empty()) {
        cout << "未找到照片区域" << endl;
        return -1;
    }
    int best = 0;
    for (size_t i = 1; i < contours.size(); i++)
        if (contourArea(contours[i]) > contourArea(contours[best])) best = (int)i;

    // 6. 最小外接矩形 -> 4 个角点
    RotatedRect rr = minAreaRect(contours[best]);
    Point2f box[4], q[4];
    rr.points(box);
    orderPoints(box, q);
    cout << "倾斜角度: " << rr.angle << "°" << endl;

    // 7. 透视变换，把倾斜照片映射成正矩形
    float w = (float)norm(q[1] - q[0]);   // 上边宽
    float h = (float)norm(q[3] - q[0]);   // 左边高
    Point2f dst[4] = { {0, 0}, {w - 1, 0}, {w - 1, h - 1}, {0, h - 1} };
    Mat M = getPerspectiveTransform(q, dst);
    Mat result;
    warpPerspective(src, result, M, Size(cvRound(w), cvRound(h)), INTER_CUBIC, BORDER_REPLICATE);
    cout << "转正后尺寸: " << result.cols << " x " << result.rows << endl;

    // 8. 保存结果
    imwrite("result.png", result);
    imwrite("mask.png", mask);
    cout << "已保存结果到 D:\\vs_code\\Project3_result.png" << endl;

    // 9. 显示：两个独立窗口（原图 / 转正后）
    Mat showImg, showResult;
    resize(src, showImg, Size(400, 400));
    resize(result, showResult, Size(400, 400));
    imshow("Original", showImg);
    imshow("Corrected", showResult);
    waitKey(0);
    destroyAllWindows();

    return 0;
}
