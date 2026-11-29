#include <opencv2/opencv.hpp>
#include <iostream>

using namespace cv;
using namespace std;

int main() {
    // 1. 读取图像（灰度模式）
    // 请将 "coins.jpg" 替换为你实际图片的路径
    Mat src = imread("2183.png", IMREAD_GRAYSCALE);
    if (src.empty()) {
        cout << "无法读取图像，请检查路径！" << endl;
        return -1;
    }

    // 2. 图像预处理（平滑去噪）
    // 稍微模糊一下，去除背景的颗粒噪点
    Mat blurred;
    GaussianBlur(src, blurred, Size(5, 5), 0);

    // 3. 二值化（自动阈值 Otsu）
    Mat binary;
    // 注意：硬币是亮的，背景是暗的，所以用 THRESH_BINARY 即可
    threshold(blurred, binary, 0, 255, THRESH_BINARY | THRESH_OTSU);

    // 4. 形态学操作（填补硬币内部的空洞）
    Mat kernel = getStructuringElement(MORPH_ELLIPSE, Size(5, 5)); // 用圆/椭圆核
    Mat morph;
    // 闭运算：先膨胀后腐蚀。能把硬币表面凹凸不平产生的黑色小洞填满
    morphologyEx(binary, morph, MORPH_CLOSE, kernel, Point(-1, -1), 2);
    // 再做个开运算清理一下背景可能残留的极小噪点
    morphologyEx(morph, morph, MORPH_OPEN, getStructuringElement(MORPH_RECT, Size(3, 3)));

    // 5. 连通域标记与统计
    Mat labels, stats, centroids;
    int num_labels = connectedComponentsWithStats(morph, labels, stats, centroids, 8, CV_32S);

    // 6. 遍历统计结果，绘制
    Mat result;
    cvtColor(src, result, COLOR_GRAY2BGR); // 原图转为彩色，方便画框

    int coin_count = 0; // 硬币计数

    // 从 1 开始遍历，跳过背景(0)
    for (int i = 1; i < num_labels; i++) {
        // 提取面积
        int area = stats.at<int>(i, CC_STAT_AREA);

        // 核心过滤：硬币面积较大。这里设定面积大于 800 的才算硬币
        // （具体数值需要根据你实际图片的像素大小调整）
        if (area > 800) {
            coin_count++;

            // 获取外接矩形参数
            int left = stats.at<int>(i, CC_STAT_LEFT);
            int top = stats.at<int>(i, CC_STAT_TOP);
            int width = stats.at<int>(i, CC_STAT_WIDTH);
            int height = stats.at<int>(i, CC_STAT_HEIGHT);

            // 画出绿色矩形框
            rectangle(result, Rect(left, top, width, height), Scalar(0, 255, 0), 2);

            // 获取质心坐标
            int cx = static_cast<int>(centroids.at<double>(i, 0));
            int cy = static_cast<int>(centroids.at<double>(i, 1));

            // 画个小十字准星标记中心
            drawMarker(result, Point(cx, cy), Scalar(0, 0, 255), MARKER_CROSS, 10, 1);

            // 给每个硬币标个号
            putText(result, to_string(coin_count), Point(cx - 10, cy + 5),
                FONT_HERSHEY_SIMPLEX, 0.6, Scalar(255, 0, 0), 2);
        }
    }

    // 打印总数
    string text = "Total Coins: " + to_string(coin_count);
    putText(result, text, Point(20, 40), FONT_HERSHEY_SIMPLEX, 1.0, Scalar(0, 0, 255), 2);
    cout << "检测到硬币总数: " << coin_count << " 个" << endl;

    // 7. 显示结果
    imshow("1. Original", src);
    imshow("2. Binary (Otsu)", binary);
    imshow("3. Morphology (Holes Filled)", morph);
    imshow("4. Result", result);

    imwrite("result.png", result);
    waitKey(0);
    destroyAllWindows();

    return 0;
}