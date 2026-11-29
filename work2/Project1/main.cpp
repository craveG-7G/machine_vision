#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <cmath>

using namespace cv;
using namespace std;

// 把 (rho, theta) 极坐标直线画成贯穿整幅图的线段
// scale：把在放大图上检测到的 rho 换算回原图尺度的系数（= 1/放大倍数）
void drawPolarLine(Mat& img, float rho, float theta, double scale, Scalar color) {
    double a = cos(theta), b = sin(theta);
    double x0 = a * rho * scale, y0 = b * rho * scale;
    double L = 2.0 * (img.cols + img.rows);   // 足够长，保证贯穿整幅图
    Point p1(cvRound(x0 - L * b), cvRound(y0 + L * a));
    Point p2(cvRound(x0 + L * b), cvRound(y0 - L * a));
    line(img, p1, p2, color, 2, LINE_AA);
}

int main() {
    // 1. 读取图片
    string imgPath = "3916.jpg";
    Mat src = imread(imgPath);
    if (src.empty()) {
        cout << "无法读取图片，请检查路径!" << endl;
        return -1;
    }

    // 2. 原图很小(108x48)，先放大 4 倍再做边缘检测，霍夫投票才稳定
    const int up = 4;
    Mat big, gray, blurred, edges;
    resize(src, big, Size(), up, up, INTER_CUBIC);
    cvtColor(big, gray, COLOR_BGR2GRAY);
    GaussianBlur(gray, blurred, Size(5, 5), 0);
    Canny(blurred, edges, 50, 150);

    // 3. 标准霍夫变换 HoughLines：阈值从高到低，直到找到两条平行且相距足够远的直线
    float r1 = 0, t1 = 0, r2 = 0, t2 = 0;
    bool found = false;
    for (int th = edges.cols / 2; th >= 20 && !found; th -= 5) {
        vector<Vec2f> lines;
        HoughLines(edges, lines, 1, CV_PI / 180, th);
        if (lines.size() < 2) continue;

        r1 = lines[0][0]; t1 = lines[0][1];   // 票数最高的作基准
        for (size_t i = 1; i < lines.size(); i++) {
            float r = lines[i][0], t = lines[i][1];
            // (rho,theta) 与 (-rho, theta±pi) 是同一条线，先统一到基准附近再比较
            if (fabs(t - t1) > CV_PI / 2) {
                r = -r;
                t += (t > t1) ? -(float)CV_PI : (float)CV_PI;
            }
            bool parallel = fabs(t - t1) < CV_PI / 180 * 5;   // 角度差 < 5°
            bool farAway  = fabs(r - r1) > edges.rows * 0.15; // 相距足够远
            if (parallel && farAway) { r2 = r; t2 = t; found = true; break; }
        }
        if (found) cout << "霍夫阈值: " << th << endl;
    }
    if (!found) {
        cout << "没有找到两条平行长边，请检查输入图或调低 Canny/Hough 参数" << endl;
        return -1;
    }
    cout << "长边1: 倾斜角=" << (t1 * 180 / CV_PI - 90) << "°  rho=" << r1 / up << endl;
    cout << "长边2: 倾斜角=" << (t2 * 180 / CV_PI - 90) << "°  rho=" << r2 / up << endl;

    // 4. 在原图尺度画出两条黄色长边
    Mat result = src.clone();
    drawPolarLine(result, r1, t1, 1.0 / up, Scalar(0, 255, 255));
    drawPolarLine(result, r2, t2, 1.0 / up, Scalar(0, 255, 255));

    // 5. 保存结果（放大保存，原图太小看不清）
    Mat resultBig;
    resize(result, resultBig, Size(), up, up, INTER_NEAREST);
    imwrite("result.png", resultBig);
    imwrite("edges.png", edges);
    cout << "已保存结果到 D:\\vs_code\\Project1_result.png" << endl;

    // 6. 显示：分别显示 Canny 边缘 和 检测结果（都放大到同尺寸便于查看）
    Mat showEdges, showResult;
    resize(edges, showEdges, Size(), 2, 2, INTER_NEAREST);   // 4x*2 = 8x原图
    resize(result, showResult, Size(), 8, 8, INTER_NEAREST); // 8x原图
    imshow("Canny Edges", showEdges);
    imshow("Detected Lines", showResult);
    waitKey(0);
    destroyAllWindows();

 

    return 0;
}
