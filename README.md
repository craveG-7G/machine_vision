# 机器视觉作业（Machine Vision）

本仓库用于存放机器视觉课程的作业代码与实验结果。每次作业放在一个独立的 `workN` 目录下。

## 目录结构

```
machine_vision/
├── README.md
├── .gitignore
├── work1/                 # 第一次作业：目标计数
│   ├── Project1/          # 回形针计数
│   ├── Project2/          # 硬币计数
│   └── Project3/          # 孔洞计数
├── work2/                 # 第二次作业：边缘/直线检测与图像校正
│   ├── Project1/          # 霍夫直线检测（2 条长边）
│   ├── Project2/          # 霍夫直线检测（5 条边）
│   ├── Project3/          # 倾斜照片回正
│   └── Project4/          # 斜拍书本回正
└── work3/                 # 第三次作业：图像增强
    ├── Project1/          # gamma 矫正（遍历法 + 查表法）
    ├── Project2/          # 直方图均衡（3 通道）
    └── Project3/          # gamma 矫正提取隐藏信息
```

## work1 —— 目标计数（连通域分析）

三个项目均使用 **OpenCV（C++）**，核心思路一致：灰度化 → 阈值分割（Otsu）→ 形态学处理 → 连通域分析（`connectedComponentsWithStats`）→ 按几何特征筛选 → 计数并标注。

| 项目 | 任务 | 输入图 | 结果图 | 主要方法 |
|------|------|--------|--------|----------|
| Project1 | 回形针计数 | `2181.png` | `result.png` | Otsu 反二值化 + 开运算 + 连通域 + 面积/边框过滤（排除图像左侧边框） |
| Project2 | 硬币计数 | `2183.png` | `result.png` | 高斯模糊 + Otsu + 闭运算填充空洞 + 面积过滤 |
| Project3 | 孔洞计数 | `3.png` | `result.png` | Otsu 反二值化 + 开运算 + 长宽比/填充率筛选圆形孔 |

每个 `ProjectX` 目录自包含：`main.cpp`（源码）、输入图片、`result.png`（运行结果）。

## work2 —— 边缘/直线检测与图像校正

四个项目均使用 **OpenCV（C++）**，涵盖边缘检测、霍夫直线检测和透视校正。

| 项目 | 任务 | 输入图 | 结果图 | 主要方法 |
|------|------|--------|--------|----------|
| Project1 | 霍夫直线检测（2 条长边） | `3916.jpg` | `result.png` | 放大 + Canny + HoughLines 找两条平行长边 |
| Project2 | 霍夫直线检测（5 条边） | `3916.jpg` | `result.png` | Canny + HoughLinesP + 共线合并 + 取最长 5 条 |
| Project3 | 倾斜照片回正 | `3914.png` | `result.png` | 反向阈值 + 最大轮廓 + minAreaRect + 透视变换 |
| Project4 | 斜拍书本回正 | `4.jpg` | `result.png` | HSV 蓝色分割 + 凸包 + 多边形逼近 + 透视变换 |

每个 `ProjectX` 目录自包含：`main.cpp`（源码）、输入图片、`result.png`（结果）以及中间过程图（`edges.png` / `mask.png`）。

## work3 —— 图像增强（gamma 矫正 / 直方图均衡）

三个项目均使用 **OpenCV（C++）**，涵盖 gamma 矫正和直方图均衡。

| 项目 | 任务 | 输入图 | 结果图 | 主要方法 |
|------|------|--------|--------|----------|
| Project1 | gamma 矫正 | `work1picture.png` | `result_direct.png` / `result_lut.png` | 遍历法 + 查表法（LUT），并验证两者结果一致 |
| Project2 | 直方图均衡（3 通道） | `work2picture.png` | `result_bgr.png` / `result_hsv.png` | BGR 三通道分别均衡 + HSV 均衡 V 通道 |
| Project3 | gamma 矫正提取隐藏信息 | `work3picture.png` | `result.png` | gamma 提亮（γ=0.4）揭示隐藏文字 |

每个 `ProjectX` 目录自包含：`main.cpp`（源码）、输入图片、结果图。

## 运行方式

1. 安装 OpenCV（并配置好 Visual Studio 的包含目录 / 库目录）。
2. 新建一个 C++ 空项目，将对应 `ProjectX` 目录下的 `main.cpp` 加入工程。
3. 把输入图片与 `main.cpp` 放在同一目录（程序用相对路径 `imread("xxx.png")` 读取）。
4. 编译运行，窗口会显示检测结果，同时自动保存 `result.png` 到程序工作目录。

> 说明：程序在显示结果的同时调用 `imwrite("result.png", ...)` 自动保存结果图，方便直接查看与提交。
