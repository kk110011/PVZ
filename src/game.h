#pragma once

// ============================================================================
//  game.h —— Game 类：游戏的全部状态与流程（声明，实现见 game.cpp）
//
//  每帧主循环（Game::Run）：
//      HandleEvents()  -> 处理输入：关窗 / 鼠标点击 / R 重开
//      Update(dt)      -> 推进游戏世界：计时、移动、碰撞、胜负
//      Render()        -> 把当前状态画成一帧
// ============================================================================

#include <SFML/Graphics.hpp>

#include <cstddef>
#include <optional>
#include <random>
#include <vector>

#include "config.h"
#include "entities.h"

// 游戏流程状态：进行中 / 胜利 / 失败（记录"这一局结束了没有"）
enum class GameState { kPlaying, kVictory, kDefeat };

class Game {
 public:
  Game();      // 构造函数：创建窗口 + 加载字体
  void Run();  // 主循环：窗口开着就一直跑

 private:
  void HandleEvents();  // 取事件队列：关闭窗口、鼠标左键、按 R 重开
  void Update(float dt);  // 推进一帧游戏逻辑（dt = 距上一帧的秒数）
  void Render();          // 画一整帧（只读状态，不改数据）
  void HandleClick(float mx, float my);  // 处理一次左键点击（窗口像素坐标）
  void Reset();  // 清空一切回到开局（结束画面按 R 时调用）

  sf::RenderWindow window_;  // 游戏窗口（960×600）
  sf::Clock clock_;          // 秒表：用来算每帧的 dt
  sf::Font font_;            // 中文字体（sf::Text 只引用不拥有，必须是成员）
  int sun_ = kInitialSun;    // 当前阳光数

  std::vector<Plant> plants_;    // 场上植物
  std::vector<Sun> suns_;        // 场上可收集的阳光
  std::vector<Zombie> zombies_;  // 场上僵尸
  std::vector<Pea> peas_;        // 场上飞行中的豌豆
  std::optional<PlantType> selected_;  // 卡片栏选中的植物（空 = 没选）

  GameState state_ = GameState::kPlaying;  // 当前流程状态
  float sky_timer_ = 0.f;    // 天空掉阳光的计时
  float elapsed_ = 0.f;      // 开局至今的秒数（波次表按它触发）
  std::size_t next_spawn_ = 0;  // 下一个要触发的 kWaveSpawns 下标
  float banner_timer_ = 0.f;    // > 0 时屏幕显示「一大波僵尸正在接近」
  std::mt19937 rng_{std::random_device{}()};  // 随机数引擎（刷怪行、阳光落点）
};