#include <opencv2/opencv.hpp>
#include <iostream>

using namespace cv;
using namespace std;

int main() {
    Mat src = imread("2181.png", IMREAD_GRAYSCALE);
    if (src.empty()) {
        cout << "无法读取图像，请检查路径！" << endl;
        return -1;
    }

    // 获取图像的高度和宽度
    int imgH = src.rows;
    int imgW = src.cols;
    cout << "图像尺寸: 宽 " << imgW << " x 高 " << imgH << endl;

    // 1. 二值化
    Mat binary;
    threshold(src, binary, 0, 255, THRESH_BINARY_INV | THRESH_OTSU);

    // 2. 形态学开运算
    Mat kernel = getStructuringElement(MORPH_RECT, Size(3, 3));
    Mat morph;
    morphologyEx(binary, morph, MORPH_OPEN, kernel);

    // 3. 连通域分析
    Mat labels, stats, centroids;
    int num_labels = connectedComponentsWithStats(morph, labels, stats, centroids, 8, CV_32S);

    // 准备两张用于显示过程的彩色图
    Mat result;
    cvtColor(src, result, COLOR_GRAY2BGR);

    // 专门用于展示所有特征（包含被剔除的）的图
    Mat process_img;
    cvtColor(src, process_img, COLOR_GRAY2BGR);

    int valid_count = 0;

    for (int i = 1; i < num_labels; i++) {
        int area = stats.at<int>(i, CC_STAT_AREA);
        int left = stats.at<int>(i, CC_STAT_LEFT);
        int top = stats.at<int>(i, CC_STAT_TOP);
        int width = stats.at<int>(i, CC_STAT_WIDTH);
        int height = stats.at<int>(i, CC_STAT_HEIGHT);

        // 过滤面积太小的噪点（这一步不仅过滤，在过程图中也不显示）
        if (area < 500) continue;

        // ================= 核心修改区 =================
        // 判断是否满足黑边特征
        bool isLeftBorder = (height > imgH * 0.7 && width < 30);

        // 【过程可视化】在 process_img 上把所有面积 > 500 的框都画出来
        if (isLeftBorder) {
            // 被判定为黑边：用【红色】框标出，并用红字写上它的高度和宽度
            rectangle(process_img, Rect(left, top, width, height), Scalar(0, 0, 255), 2);
            string feat = "H:" + to_string(height) + " W:" + to_string(width);
            putText(process_img, feat, Point(left + width + 5, top + height / 2),
                FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 0, 255), 2);
            continue; // 跳过，不参与计数
        }
        // ==============================================

        // 通过筛选，计数并画框
        valid_count++;
        rectangle(result, Rect(left, top, width, height), Scalar(0, 255, 0), 2);

        // 【过程可视化】在 process_img 上把保留下来的用【绿色】框标出
        rectangle(process_img, Rect(left, top, width, height), Scalar(0, 255, 0), 1);
    }

    // 在最终结果图上打印总数
    string text = "Total Paperclips: " + to_string(valid_count);
    putText(result, text, Point(20, 40), FONT_HERSHEY_SIMPLEX, 1.0, Scalar(0, 0, 255), 2);
    cout << "最终检测到曲别针数量: " << valid_count << " 个" << endl;

    // === 6. 显示过程图片 ===
    // 调整窗口大小，防止图片过大超出屏幕
    namedWindow("1. Binary (二值化)", WINDOW_NORMAL);
    namedWindow("2. Morph (形态学去噪)", WINDOW_NORMAL);
    namedWindow("3. Features Process (筛选过程)", WINDOW_NORMAL);
    namedWindow("4. Final Result (最终结果)", WINDOW_NORMAL);

    
    resizeWindow("1. Binary (二值化)", imgW / 2, imgH / 2);
    resizeWindow("2. Morph (形态学去噪)", imgW / 2, imgH / 2);
    resizeWindow("3. Features Process (筛选过程)", imgW / 2, imgH / 2);
    resizeWindow("4. Final Result (最终结果)", imgW / 2, imgH / 2);

    imshow("1. Binary (二值化)", binary);
    imshow("2. Morph (形态学去噪)", morph);
    imshow("3. Features Process (筛选过程)", process_img);
    imshow("4. Final Result (最终结果)", result);

    imwrite("result.png", result);
    waitKey(0);
    destroyAllWindows();
    return 0;
}