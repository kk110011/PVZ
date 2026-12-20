#pragma once
#include "config.h"

enum class PlantType { kSunflower, kPeashooter, kWallnut };

struct Plant {
  PlantType type;
  int row;
  int col;
  int hp;
  float timer = 0.f;   // 阶段 2B 产阳光用，阶段 3 做射击冷却
};

struct Sun {
  float x;
  float y;
  int value = 25;
};

enum class ZombieType { kBasic, kCone };

struct Zombie {
  ZombieType type;
  int row;
  float x;                // 僵尸中心的屏幕 x 坐标
  int hp;
  float eat_timer = 0.f;  // 啃食计时
};

struct Pea {
  float x;
  float y;
  int row;
  bool hit = false;  // 命中后标记删除
};

struct PlantInfo {
  PlantType type;
  const char* name;   // UTF-8 中文名
  int cost;
  int hp;
};

inline constexpr PlantInfo kPlantInfos[] = {
    {PlantType::kSunflower, "向日葵", 50, 300},
    {PlantType::kPeashooter, "豌豆射手", 100, 300},
    {PlantType::kWallnut, "坚果墙", 50, 1200},
};

struct ZombieInfo {
  ZombieType type;
  int hp;
};

inline constexpr ZombieInfo kZombieInfos[] = {
    {ZombieType::kBasic, 100},
    {ZombieType::kCone, 200},
};

// 波次表：time 是从开局起第几秒出现（必须按时间顺序写）
struct WaveSpawn {
  float time;
  ZombieType type;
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
    // 第 3 波 t=60s：普通 x4 + 路障 x3（先提示一大波僵尸）
    {60.f, ZombieType::kBasic, true},
    {60.f, ZombieType::kBasic},
    {60.f, ZombieType::kBasic},
    {60.f, ZombieType::kBasic},
    {60.f, ZombieType::kCone},
    {60.f, ZombieType::kCone},
    {60.f, ZombieType::kCone},
};