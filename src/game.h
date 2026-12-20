#pragma once

#include <SFML/Graphics.hpp>

#include <cstddef>
#include <optional>
#include <random>
#include <vector>

#include "config.h"
#include "entities.h"

// 游戏流程状态机：进行中 / 胜利 / 失败
enum class GameState { kPlaying, kVictory, kDefeat };

class Game {
 public:
  Game();
  void Run();

 private:
  void HandleEvents();
  void Update(float dt);
  void Render();
  void HandleClick(float mx, float my);
  void Reset();  // 回到开局状态（按 R 重开）

  sf::RenderWindow window_;
  sf::Clock clock_;
  sf::Font font_;
  int sun_ = kInitialSun;
  std::vector<Plant> plants_;
  std::vector<Sun> suns_;
  std::vector<Zombie> zombies_;
  std::vector<Pea> peas_;
  std::optional<PlantType> selected_;
  GameState state_ = GameState::kPlaying;
  float sky_timer_ = 0.f;
  float elapsed_ = 0.f;         // 开局以来经过的秒数（波次表按它触发）
  std::size_t next_spawn_ = 0;  // 下一个要触发的 kWaveSpawns 下标
  float banner_timer_ = 0.f;    // > 0 时显示「一大波僵尸正在接近」
  std::mt19937 rng_{std::random_device{}()};
};