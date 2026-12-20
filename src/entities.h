#pragma once

// ============================================================================
//  entities.h —— 所有游戏实体的数据结构（只放数据，不放逻辑）
//
//  通用约定：
//    * 坐标单位是窗口像素（960×600 坐标系，左上角为原点）
//    * row：0 ~ kRows-1（从上往下）；col：0 ~ kCols-1（从左往右）
//    * 结构体只存字段；行为都写在 game.cpp 的 Update / Render 里
// ============================================================================

#include "config.h"

// 植物种类：向日葵（产阳光）/ 豌豆射手（发射豌豆）/ 坚果墙（纯肉盾）
enum class PlantType { kSunflower, kPeashooter, kWallnut };

// 场上的一株植物
struct Plant {
  PlantType type;     // 种类
  int row;            // 所在行
  int col;            // 所在列
  int hp;             // 当前血量（<= 0 后会被清理）
  float timer = 0.f;  // 计时累加器：向日葵攒到 8s 产阳光，豌豆射手攒到 1.5s 发射
};

// 场上可点击收集的阳光（向日葵产的 / 天空掉的）
struct Sun {
  float x;         // 圆心 x
  float y;         // 圆心 y
  int value = 25;  // 点一下加多少阳光
};

// 僵尸种类：普通僵尸 / 路障僵尸（血更多）
enum class ZombieType { kBasic, kCone };

// 场上的一只僵尸
struct Zombie {
  ZombieType type;        // 种类
  int row;                // 所在行（只在这一行上走）
  float x;                // 僵尸中心的屏幕 x（每帧 -= kZombieSpeed*dt 向左走）
  int hp;                 // 当前血量（<= 0 后会被清理）
  float eat_timer = 0.f;  // 啃食累加器：每满 0.6s 对面前的植物造成一次伤害
};

// 一颗飞行中的豌豆（豌豆射手的子弹）
struct Pea {
  float x;           // 豌豆中心的 x（每帧 += kPeaSpeed*dt 向右飞）
  float y;           // 豌豆中心的 y（= 发射时所在行的中心）
  int row;           // 所在行（只打同行的僵尸）
  bool hit = false;  // 已命中标记：标记后等循环结束统一删除
};

// ---- 植物数值表：名字 / 阳光花费 / 初始血量（加新植物就在这里加一行）-----
struct PlantInfo {
  PlantType type;
  const char* name;  // UTF-8 中文名（显示前要 sf::String::fromUtf8 转换）
  int cost;          // 种植花费的阳光
  int hp;            // 初始血量
};

inline constexpr PlantInfo kPlantInfos[] = {
    {PlantType::kSunflower, "向日葵", 50, 300},
    {PlantType::kPeashooter, "豌豆射手", 100, 300},
    {PlantType::kWallnut, "坚果墙", 50, 1200},
};

// ---- 僵尸数值表：初始血量 ---------------------------------------------------
struct ZombieInfo {
  ZombieType type;
  int hp;
};

inline constexpr ZombieInfo kZombieInfos[] = {
    {ZombieType::kBasic, 100},  // 普通僵尸：5 颗豌豆打死（20×5）
    {ZombieType::kCone, 200},   // 路障僵尸：10 颗豌豆
};

// ---- 波次表：整局游戏什么时候刷什么僵尸 -----------------------------------
// time = 从开局起算的秒数（和 Game::elapsed_ 比较触发），必须按时间升序写
struct WaveSpawn {
  float time;             // 第几秒出场
  ZombieType type;        // 出场僵尸的种类
  bool announce = false;  // true：这只出场时显示「一大波僵尸正在接近」
};

inline constexpr WaveSpawn kWaveSpawns[] = {
    // 第 1 波 t=10s：普通僵尸 x3
    {10.f, ZombieType::kBasic},
    {10.f, ZombieType::kBasic},
    {10.f, ZombieType::kBasic},
    // 第 2 波 t=35s：普通 x3 + 路障 x2
    {35.f, ZombieType::kBasic},
    {35.f, ZombieType::kBasic},
    {35.f, ZombieType::kBasic},
    {35.f, ZombieType::kCone},
    {35.f, ZombieType::kCone},
    // 第 3 波 t=60s：普通 x4 + 路障 x3（先显示「一大波僵尸」提示）
    {60.f, ZombieType::kBasic, true},
    {60.f, ZombieType::kBasic},
    {60.f, ZombieType::kBasic},
    {60.f, ZombieType::kBasic},
    {60.f, ZombieType::kCone},
    {60.f, ZombieType::kCone},
    {60.f, ZombieType::kCone},
};