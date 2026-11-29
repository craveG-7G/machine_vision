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
        if (s < minS) { minS = s; out[0] = in[i]; }   // 左上
        if (s > maxS) { maxS = s; out[2] = in[i]; }   // 右下
        if (d < minD) { minD = d; out[1] = in[i]; }   // 右上
        if (d > maxD) { maxD = d; out[3] = in[i]; }   // 左下
    }
}

int main() {
    // 1. 读取图片
    string imgPath = "4.jpg";
    Mat src = imread(imgPath);
    if (src.empty()) {
        cout << "图片读取失败，请检查路径!" << endl;
        return -1;
    }

    // 2. HSV 颜色分割：书的封面是蓝色，桌面是木纹(黄褐色)。
    //    灰度阈值分不开（木纹明暗和书重叠），所以按颜色分割。
    Mat hsv, mask;
    cvtColor(src, hsv, COLOR_BGR2HSV);
    inRange(hsv, Scalar(85, 50, 50), Scalar(130, 255, 255), mask);

    // 3. 形态学：开运算去噪点 + 大核闭运算把封面中间的白色波浪带连成一整块
    morphologyEx(mask, mask, MORPH_OPEN, getStructuringElement(MORPH_RECT, Size(5, 5)));
    morphologyEx(mask, mask, MORPH_CLOSE, getStructuringElement(MORPH_RECT, Size(41, 41)));

    // 4. 最大轮廓 -> 凸包 -> 多边形逼近成四边形
    vector<vector<Point>> contours;
    findContours(mask, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    if (contours.empty()) {
        cout << "没有分割出书本区域" << endl;
        return -1;
    }
    int best = 0;
    for (size_t i = 1; i < contours.size(); i++)
        if (contourArea(contours[i]) > contourArea(contours[best])) best = (int)i;

    vector<Point> hull;
    convexHull(contours[best], hull);

    vector<Point> quad;
    double peri = arcLength(hull, true);
    for (double k = 0.01; k < 0.2; k += 0.005) {
        approxPolyDP(hull, quad, k * peri, true);
        if (quad.size() <= 4) break;   // 逐步放宽，逼近出 4 个角点
    }

    Point2f pts[4];
    if (quad.size() == 4) {
        for (int i = 0; i < 4; i++) pts[i] = Point2f((float)quad[i].x, (float)quad[i].y);
    }
    else {
        // 兜底：逼近失败就改用最小外接矩形
        minAreaRect(hull).points(pts);
        cout << "多边形逼近失败，改用最小外接矩形" << endl;
    }

    // 5. 角点排序
    Point2f q[4];
    orderPoints(pts, q);
    cout << "4 个角点(左上,右上,右下,左下): "
         << q[0] << " " << q[1] << " " << q[2] << " " << q[3] << endl;

    // 6. 透视变换：目标宽高取对边长度的较大值
    float W = max(norm(q[1] - q[0]), norm(q[2] - q[3]));
    float H = max(norm(q[3] - q[0]), norm(q[2] - q[1]));
    Point2f dst[4] = { {0, 0}, {W - 1, 0}, {W - 1, H - 1}, {0, H - 1} };
    Mat M = getPerspectiveTransform(q, dst);
    Mat result;
    warpPerspective(src, result, M, Size(cvRound(W), cvRound(H)), INTER_CUBIC);
    cout << "转正后尺寸: " << result.cols << " x " << result.rows << endl;

    // 7. 保存结果
    imwrite("result.png", result);
    imwrite("mask.png", mask);
    cout << "已保存结果到 D:\\vs_code\\Project4_result.png" << endl;

    // 8. 显示：两个独立窗口（原图 / 转正后）
    Mat showImg, showResult;
    resize(src, showImg, Size(360, 480));
    resize(result, showResult, Size(360, 480));
    imshow("Original", showImg);
    imshow("Corrected", showResult);
    waitKey(0);
    destroyAllWindows();

    return 0;
}
