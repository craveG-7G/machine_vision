#include <opencv2/opencv.hpp>
#include <iostream>

using namespace cv;
using namespace std;

int main() {
    Mat src = imread("3.png", IMREAD_GRAYSCALE);
    if (src.empty()) {
        cout << "无法读取图像！" << endl;
        return -1;
    }

    // 1. 二值化：因为孔是暗的，背景是亮的，必须用 INV（反转）
    Mat binary;
    threshold(src, binary, 0, 255, THRESH_BINARY_INV | THRESH_OTSU);

    // 2. 形态学开运算：去除细小的噪点，平滑孔的边缘
    Mat kernel = getStructuringElement(MORPH_ELLIPSE, Size(5, 5));
    Mat morph;
    morphologyEx(binary, morph, MORPH_OPEN, kernel);

    // 3. 连通域分析
    Mat labels, stats, centroids;
    int num_labels = connectedComponentsWithStats(morph, labels, stats, centroids, 8, CV_32S);

    Mat result;
    cvtColor(src, result, COLOR_GRAY2BGR);
    int hole_count = 0;

    // 4. 核心过滤逻辑
    for (int i = 1; i < num_labels; i++) {
        int area = stats.at<int>(i, CC_STAT_AREA);
        int left = stats.at<int>(i, CC_STAT_LEFT);
        int top = stats.at<int>(i, CC_STAT_TOP);
        int width = stats.at<int>(i, CC_STAT_WIDTH);
        int height = stats.at<int>(i, CC_STAT_HEIGHT);

        // 计算宽高比和填充率
        float aspect_ratio = (float)width / (float)height;
        float rect_area = (float)width * (float)height;
        float fill_ratio = (float)area / rect_area; // 孔的面积占它外接矩形的比例

        // 【精准过滤四个孔的条件】
        // 条件1(面积)：排除左边和右边极大的暗区(面积通常过万)，也排除极小噪点
        // 条件2(宽高比)：圆形的外接矩形宽高比一定接近 1.0
        // 条件3(填充率)：完美的圆，其面积占外接矩形的比例约为 π/4 ≈ 0.785。这里放宽到0.6，确保即使右下角被切掉一点也能识别出来。
        if (area > 800 && area < 20000 &&
            aspect_ratio > 0.7 && aspect_ratio < 1.3 &&
            fill_ratio > 0.6) {

            hole_count++;

            // 画框和中心点
            rectangle(result, Rect(left, top, width, height), Scalar(0, 255, 0), 2);
            int cx = static_cast<int>(centroids.at<double>(i, 0));
            int cy = static_cast<int>(centroids.at<double>(i, 1));
            drawMarker(result, Point(cx, cy), Scalar(0, 0, 255), MARKER_CROSS, 10, 1);

            putText(result, to_string(hole_count), Point(cx - 10, cy + 5),
                FONT_HERSHEY_SIMPLEX, 0.7, Scalar(255, 0, 0), 2);
        }
    }

    // 打印结果
    string text = "Total Holes: " + to_string(hole_count);
    putText(result, text, Point(20, 40), FONT_HERSHEY_SIMPLEX, 1.0, Scalar(0, 0, 255), 2);
    cout << "成功检测到完整圆孔数量: " << hole_count << " 个" << endl;

    imshow("1. Binary", binary);
    imshow("2. Result", result);
    imwrite("result.png", result);
    waitKey(0);
    return 0;
}