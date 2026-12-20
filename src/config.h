#pragma once

// ============================================================================
//  config.h —— 全局配置常量（调数值 / 改平衡只改这里）
//
//  约定：
//    * 常量一律 k 前缀 + inline constexpr（头文件被多个 .cpp 包含也不会重定义）
//    * 速度单位 px/s，时间单位 秒，距离单位 像素
// ============================================================================

// 布局常量

// 窗口
inline constexpr int kWindowWidth = 960;   // 窗口宽（像素）
inline constexpr int kWindowHeight = 600;  // 窗口高（像素）

// 顶部栏
inline constexpr int kTopBarHeight = 100;  // 顶部栏高度（放阳光数和植物卡片）

// 草坪网格
inline constexpr int kRows = 5;           // 草坪行数
inline constexpr int kCols = 9;           // 草坪列数
inline constexpr int kTileWidth = 96;     // 每格宽度（像素）
inline constexpr int kTileHeight = 100;   // 每格高度（像素）
inline constexpr int kLawnLeft = 48;      // 草坪左边缘的 x 坐标
inline constexpr int kLawnTop = 100;      // 草坪上边缘的 y 坐标（= 顶部栏下沿）

// 初始阳光
inline constexpr int kInitialSun = 500;   // 开局阳光数（测试 500，正式 50）

// 阳光系统
inline constexpr int kSunValue = 25;              // 每个阳光的价值
inline constexpr float kSunRadius = 25.f;         // 阳光圆的半径
inline constexpr float kSunflowerInterval = 8.f;  // 向日葵产阳光间隔（秒）
inline constexpr float kSkySunInterval = 10.f;    // 天空掉阳光间隔（秒）

// 僵尸
inline constexpr float kZombieSpeed = 20.f;         // 移动速度（px/s）
inline constexpr int kZombieEatDamage = 10;         // 每次啃食伤害
inline constexpr float kZombieEatInterval = 0.6f;   // 啃食间隔（秒）
inline constexpr float kZombieRadius = 30.f;        // 占位圆半径
inline constexpr float kBannerDuration = 3.f;       // 「一大波僵尸」提示显示时长（秒）

// 豌豆
inline constexpr float kPeaSpeed = 300.f;    // 豌豆飞行速度（px/s）
inline constexpr float kPeaInterval = 1.5f;  // 豌豆射手发射间隔（秒）
inline constexpr int kPeaDamage = 20;        // 每颗豌豆伤害
inline constexpr float kPeaRadius = 8.f;     // 豌豆半径（绘制 + 碰撞）

// ---- 格子行列 -> 像素坐标 ----------------------------------------------
//   TileLeft(col)：第 col 列格子左边缘的 x（例：0→48、1→144、8→816）
//   TileTop(row) ：第 row 行格子上边缘的 y（例：0→100、1→200、4→500）
inline constexpr int TileLeft(int col) {
  return kLawnLeft + col * kTileWidth;
}

inline constexpr int TileTop(int row) {
  return kLawnTop + row * kTileHeight;
}