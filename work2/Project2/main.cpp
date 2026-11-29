#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>

using namespace cv;
using namespace std;

// 一条共线线段组（把被打断的同一条边合并到一起）
struct Group {
    vector<Vec4i> segs;   // 组内所有原始线段
    float ang;            // 法向角（弧度），累加求平均
    float rho;            // 法向距离，累加求平均
    int n;                // 段数
    float totalLen;       // 总长度（用于排序）
};

int main() {
    // 1. 读取图片
    string imgPath = "3916.jpg";
    Mat src = imread(imgPath);
    if (src.empty()) {
        cout << "无法读取图片，请检查路径!" << endl;
        return -1;
    }

    // 2. 原图很小(108x48)，放大 4 倍再检测
    const int up = 4;
    Mat big, gray, edges;
    resize(src, big, Size(), up, up, INTER_CUBIC);
    cvtColor(big, gray, COLOR_BGR2GRAY);
    GaussianBlur(gray, gray, Size(5, 5), 0);
    Canny(gray, edges, 50, 150);

    // 3. 概率霍夫变换 HoughLinesP 检测线段
    vector<Vec4i> lines;
    HoughLinesP(edges, lines, 1, CV_PI / 180, 20, 40, 10);

    // 4. 计算每条线段的方向、法向距离、长度
    struct Seg { Vec4i l; float ang; float rho; float len; };
    vector<Seg> segs;
    for (const auto& l : lines) {
        float dx = (float)(l[2] - l[0]), dy = (float)(l[3] - l[1]);
        float len = sqrt(dx * dx + dy * dy);
        float ang = atan2(dy, dx);              // 线段方向角
        if (ang < 0) ang += (float)CV_PI;       // 归一化到 [0, pi)
        float na = ang + (float)CV_PI / 2;      // 法向角
        float rho = l[0] * cos(na) + l[1] * sin(na);
        segs.push_back({ l, na, rho, len });
    }

    // 5. 共线合并：法向角差 < 8° 且法向距离差 < 8px 的算同一条边
    vector<Group> groups;
    for (const auto& s : segs) {
        bool placed = false;
        for (auto& g : groups) {
            if (fabs(s.ang - g.ang) < 8 * CV_PI / 180 && fabs(s.rho - g.rho) < 8) {
                g.segs.push_back(s.l);
                g.ang = (g.ang * g.n + s.ang) / (g.n + 1);
                g.rho = (g.rho * g.n + s.rho) / (g.n + 1);
                g.n++;
                g.totalLen += s.len;
                placed = true;
                break;
            }
        }
        if (!placed) {
            Group g;
            g.segs.push_back(s.l);
            g.ang = s.ang; g.rho = s.rho; g.n = 1; g.totalLen = s.len;
            groups.push_back(g);
        }
    }

    // 6. 按总长度排序，取最长的 5 条
    sort(groups.begin(), groups.end(),
         [](const Group& a, const Group& b) { return a.totalLen > b.totalLen; });
    int K = min(5, (int)groups.size());
    cout << "共合并出 " << groups.size() << " 条边，标记前 " << K << " 条" << endl;

    // 7. 在放大图上画出这 5 条线段（黄色）
    Mat result = big.clone();
    Scalar color(0, 255, 255);
    for (int i = 0; i < K; i++) {
        Group& g = groups[i];
        float a = cos(g.ang), b = sin(g.ang);   // 法向量
        Point2f P0(g.rho * a, g.rho * b);       // 直线上离原点最近的点
        Point2f d(-b, a);                       // 直线方向向量
        float tmin = 1e9f, tmax = -1e9f;
        for (const auto& l : g.segs) {
            Point2f p1((float)l[0], (float)l[1]);
            Point2f p2((float)l[2], (float)l[3]);
            float t1 = (p1.x - P0.x) * d.x + (p1.y - P0.y) * d.y;
            float t2 = (p2.x - P0.x) * d.x + (p2.y - P0.y) * d.y;
            tmin = min(tmin, min(t1, t2));
            tmax = max(tmax, max(t1, t2));
        }
        Point p1(cvRound(P0.x + tmin * d.x), cvRound(P0.y + tmin * d.y));
        Point p2(cvRound(P0.x + tmax * d.x), cvRound(P0.y + tmax * d.y));
        line(result, p1, p2, color, 2, LINE_AA);
        cout << "  线" << (i + 1) << ": 长度约 " << g.totalLen / up << "px(原图)" << endl;
    }

    // 8. 保存结果（放大保存）
    Mat resultBig;
    resize(result, resultBig, Size(), 2, 2, INTER_NEAREST);   // 4x*2 = 8x原图
    imwrite("result.png", resultBig);
    imwrite("edges.png", edges);
    cout << "已保存结果到 D:\\vs_code\\Project2_result.png" << endl;

    // 9. 显示：两个独立窗口
    Mat showEdges, showResult;
    resize(edges, showEdges, Size(), 2, 2, INTER_NEAREST);
    resize(result, showResult, Size(), 2, 2, INTER_NEAREST);
    imshow("Canny Edges", showEdges);
    imshow("Detected 5 Lines", showResult);
    waitKey(0);
    destroyAllWindows();

    return 0;
}
