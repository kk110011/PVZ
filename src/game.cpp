// ============================================================================
//  game.cpp —— Game 类的实现
//
//  Run() 是主循环：每一帧做三件事
//      HandleEvents() -> Update(dt) -> Render()
//  分别对应：处理输入 / 更新逻辑 / 绘制画面。
//
//  Update(dt) 内部按编号顺序执行：
//      1 向日葵产阳光    2 豌豆射手发射   3 天空掉阳光    4 波次刷僵尸
//      5 僵尸移动/啃食   6 豌豆移动/碰撞  7 清理死亡实体  8 横幅倒计时
//      9 胜负判定
// ============================================================================

#include "game.h"

#include <cmath>     // std::abs
#include <cstdlib>   // std::exit
#include <iostream>  // std::cerr
#include <iterator>  // std::size
#include <optional>  // std::optional（pollEvent 的返回值）
#include <random>    // std::mt19937、std::uniform_int_distribution
#include <string>    // std::string、std::to_string

namespace {

// 两个以中心点描述的矩形是否相交（ahw/ahh = 一半宽、一半高；AABB 判定）
bool Overlaps(float ax, float ay, float ahw, float ahh,
              float bx, float by, float bhw, float bhh) {
  return std::abs(ax - bx) < ahw + bhw && std::abs(ay - by) < ahh + bhh;
}

// 按类型查僵尸的初始血量
int ZombieHp(ZombieType type) {
  for (const ZombieInfo& info : kZombieInfos) {
    if (info.type == type) {
      return info.hp;
    }
  }
  return 100;
}

// 在窗口上以 (center_x, center_y) 为居中点画一行 UTF-8 文字
void DrawCenteredText(sf::RenderWindow& window, const sf::Font& font,
                      const std::string& text, unsigned int size,
                      const sf::Color& color, float center_x,
                      float center_y) {
  const sf::String utf8 = sf::String::fromUtf8(text.begin(), text.end());
  sf::Text label(font, utf8, size);
  label.setFillColor(color);
  const sf::FloatRect bounds = label.getLocalBounds();
  label.setOrigin(sf::Vector2f{bounds.position.x + bounds.size.x / 2.f,
                               bounds.position.y + bounds.size.y / 2.f});
  label.setPosition(sf::Vector2f{center_x, center_y});
  window.draw(label);
}

}  // namespace

// ---- 构造函数：创建窗口 + 加载字体 -----------------------------------------
// ": window_(...)" 是成员初始化列表：在进入函数体之前，用给定参数构造成员。
Game::Game() : window_(sf::VideoMode({kWindowWidth, kWindowHeight}), "PVZ") {
  // 加载中文字体。SFML 3 的加载函数叫 openFromFile，返回 bool 表示成败。
  if (!font_.openFromFile("C:/Windows/Fonts/msyh.ttc")) {
    std::cerr << "字体加载失败: C:/Windows/Fonts/msyh.ttc\n";
    std::exit(1);
  }
}

// ---- 主循环 ----------------------------------------------------------------
void Game::Run() {
  // 限制最高 60 帧/秒（不限的话循环会空转，吃满一个 CPU 核心）
  window_.setFramerateLimit(60);

  while (window_.isOpen()) {
    // dt = 距上一帧过了多少秒（delta time）。
    // restart() 返回距上次 restart 的耗时，并同时把时钟归零。
    const float dt = clock_.restart().asSeconds();

    HandleEvents();
    Update(dt);
    Render();
  }
}

// ---- 处理事件 --------------------------------------------------------------
void Game::HandleEvents() {
  // pollEvent() 每次从事件队列取一个事件；
  // 队列空了返回 std::nullopt，while 条件为 false，循环结束。
  while (const std::optional event = window_.pollEvent()) {
    if (event->is<sf::Event::Closed>()) {
      window_.close();  // 点窗口 X -> 关闭，Run() 的 while 随之结束
    }
    if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
      if (mouse->button == sf::Mouse::Button::Left) {
        HandleClick(static_cast<float>(mouse->position.x),
                    static_cast<float>(mouse->position.y));
      }
    }
    if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
      if (key->code == sf::Keyboard::Key::R &&
          state_ != GameState::kPlaying) {
        Reset();  // 结束画面按 R：重新开始
      }
    }
  }
}

// ---- 更新游戏逻辑 ----------------------------------------------------------
void Game::Update(float dt) {
  // 游戏结束（胜/负）后冻结一切逻辑：不再刷怪、不再移动，只等 R 重开
  if (state_ != GameState::kPlaying) {
    return;
  }

  elapsed_ += dt;  // 开局以来的总时间（波次按它触发）

  // 1) 向日葵：每 kSunflowerInterval 秒在脚下产一个阳光
  for (Plant& plant : plants_) {
    if (plant.type != PlantType::kSunflower) {
      continue;
    }
    plant.timer += dt;
    if (plant.timer >= kSunflowerInterval) {
      plant.timer -= kSunflowerInterval;
      const float cx =
          static_cast<float>(TileLeft(plant.col)) + kTileWidth / 2.f;
      const float cy =
          static_cast<float>(TileTop(plant.row)) + kTileHeight / 2.f;
      suns_.push_back(Sun{cx, cy, kSunValue});
    }
  }

  // 2) 豌豆射手：每 kPeaInterval 秒在格子中心发射一颗豌豆
  for (Plant& plant : plants_) {
    if (plant.type != PlantType::kPeashooter) {
      continue;
    }
    plant.timer += dt;
    if (plant.timer >= kPeaInterval) {
      plant.timer -= kPeaInterval;
      const float cx =
          static_cast<float>(TileLeft(plant.col)) + kTileWidth / 2.f;
      const float cy =
          static_cast<float>(TileTop(plant.row)) + kTileHeight / 2.f;
      peas_.push_back(Pea{cx, cy, plant.row});
    }
  }

  // 3) 天空：每 kSkySunInterval 秒在草坪随机位置掉一个阳光
  sky_timer_ += dt;
  if (sky_timer_ >= kSkySunInterval) {
    sky_timer_ = 0.f;
    const int margin = static_cast<int>(kSunRadius);
    std::uniform_int_distribution<int> x_dist(
        kLawnLeft + margin, kLawnLeft + kCols * kTileWidth - margin);
    std::uniform_int_distribution<int> y_dist(
        kLawnTop + margin, kLawnTop + kRows * kTileHeight - margin);
    suns_.push_back(Sun{static_cast<float>(x_dist(rng_)),
                        static_cast<float>(y_dist(rng_)), kSunValue});
  }

  // 4) 波次：把 kWaveSpawns 里已到时间的条目依次刷出来
  while (next_spawn_ < std::size(kWaveSpawns) &&
         kWaveSpawns[next_spawn_].time <= elapsed_) {
    const WaveSpawn& spawn = kWaveSpawns[next_spawn_];
    if (spawn.announce) {
      banner_timer_ = kBannerDuration;  // 显示「一大波僵尸正在接近」
    }
    std::uniform_int_distribution<int> row_dist(0, kRows - 1);
    zombies_.push_back(Zombie{spawn.type, row_dist(rng_),
                              static_cast<float>(kWindowWidth) + 30.f,
                              ZombieHp(spawn.type), 0.f});
    ++next_spawn_;
  }

  // 5) 僵尸：面前有植物就停下啃，没有就继续向左走
  for (Zombie& z : zombies_) {
    Plant* target = nullptr;  // 这一帧挡在僵尸面前的植物（没有就是 nullptr）

    // 僵尸当前所在列（只有进了草坪水平范围才可能啃到植物）
    if (z.x >= static_cast<float>(kLawnLeft) &&
        z.x < static_cast<float>(kLawnLeft + kCols * kTileWidth)) {
      const int col = static_cast<int>((z.x - kLawnLeft) / kTileWidth);
      for (Plant& plant : plants_) {
        if (plant.row == z.row && plant.col == col) {
          target = &plant;
          break;
        }
      }
    }

    if (target != nullptr) {
      // 停下来啃：每 kZombieEatInterval 秒扣一次血
      z.eat_timer += dt;
      if (z.eat_timer >= kZombieEatInterval) {
        z.eat_timer = 0.f;
        target->hp -= kZombieEatDamage;
      }
    } else {
      z.x -= kZombieSpeed * dt;  // 前面没植物，继续往左走
      z.eat_timer = 0.f;
    }
  }

  // 6) 豌豆：向右飞；碰到同行的僵尸就扣血（AABB 碰撞）
  //    先统一推进位置，再逐颗判碰撞；每颗豌豆只命中一个僵尸就 break
  for (Pea& pea : peas_) {
    pea.x += kPeaSpeed * dt;
  }
  for (Pea& pea : peas_) {
    if (pea.hit) {
      continue;
    }
    for (Zombie& z : zombies_) {
      if (z.hp <= 0 || z.row != pea.row) {
        continue;
      }
      const float zy =
          static_cast<float>(TileTop(z.row)) + kTileHeight / 2.f;
      if (Overlaps(pea.x, pea.y, kPeaRadius, kPeaRadius,
                   z.x, zy, kZombieRadius, kZombieRadius)) {
        z.hp -= kPeaDamage;
        pea.hit = true;
        break;  // 一颗豌豆只打一个僵尸
      }
    }
  }

  // 7) 清理：死植物、死僵尸、命中的 / 飞出屏幕的豌豆
  std::erase_if(plants_, [](const Plant& p) { return p.hp <= 0; });
  std::erase_if(zombies_, [](const Zombie& z) { return z.hp <= 0; });
  std::erase_if(peas_, [](const Pea& p) {
    return p.hit || p.x > static_cast<float>(kWindowWidth);
  });

  // 8) 提示横幅倒计时
  if (banner_timer_ > 0.f) {
    banner_timer_ -= dt;
  }

  // 9) 胜负判定
  //    负：任意一只僵尸越过草坪左边界（= 进屋了）
  for (const Zombie& z : zombies_) {
    if (z.x < static_cast<float>(kLawnLeft)) {
      state_ = GameState::kDefeat;
      return;
    }
  }
  //    胜：波次表已全部刷完 + 场上没有僵尸
  //    （开局 next_spawn_=0 不等于表长，所以不会一开局就误判胜利）
  if (next_spawn_ == std::size(kWaveSpawns) && zombies_.empty()) {
    state_ = GameState::kVictory;
  }
}

// ---- 重新开始：清空一切，回到开局 -------------------------------------------
// 窗口 window_、字体 font_、随机数引擎 rng_ 不用动（和这一局无关）
void Game::Reset() {
  sun_ = kInitialSun;
  plants_.clear();
  suns_.clear();
  zombies_.clear();
  peas_.clear();
  selected_.reset();
  state_ = GameState::kPlaying;
  sky_timer_ = 0.f;
  elapsed_ = 0.f;
  next_spawn_ = 0;
  banner_timer_ = 0.f;
}

// ---- 处理鼠标左键点击（mx、my 是窗口像素坐标）------------------------------
void Game::HandleClick(float mx, float my) {
  // 游戏结束后（胜/负）不接受种植、收集等点击
  if (state_ != GameState::kPlaying) {
    return;
  }

  // 1) 点在顶部栏上：判断点中哪张卡片 -> 选中 / 再点一次取消
  if (my < static_cast<float>(kTopBarHeight)) {
    for (int i = 0; i < 3; ++i) {
      const float card_x = 170.f + static_cast<float>(i) * 120.f;
      if (mx >= card_x && mx < card_x + 110.f && my >= 5.f && my < 95.f) {
        const PlantType type = kPlantInfos[i].type;
        if (selected_ && *selected_ == type) {
          selected_.reset();  // 再点同一张卡 -> 取消选中
        } else {
          selected_ = type;
        }
        return;
      }
    }
    return;  // 点在顶部栏但不在任何卡片上
  }

  // 2) 点在阳光上：收集（优先于种植：选中卡片时点阳光也是收阳光）
  for (std::size_t i = 0; i < suns_.size(); ++i) {
    const Sun& s = suns_[i];
    if (mx >= s.x - kSunRadius && mx <= s.x + kSunRadius &&
        my >= s.y - kSunRadius && my <= s.y + kSunRadius) {
      sun_ += s.value;
      suns_.erase(suns_.begin() + i);
      return;
    }
  }

  // 3) 点在草坪格子上：种下当前选中的植物
  if (!selected_) {
    return;
  }
  const float lawn_right =
      static_cast<float>(kLawnLeft + kCols * kTileWidth);
  const float lawn_bottom =
      static_cast<float>(kLawnTop + kRows * kTileHeight);
  if (mx < static_cast<float>(kLawnLeft) || mx >= lawn_right ||
      my < static_cast<float>(kLawnTop) || my >= lawn_bottom) {
    return;
  }

  // 屏幕坐标 -> 格子下标（先判过范围，差值为非负，截断即向下取整）
  const int col = static_cast<int>((mx - kLawnLeft) / kTileWidth);
  const int row = static_cast<int>((my - kLawnTop) / kTileHeight);

  // 该格已经有植物了？
  for (const Plant& plant : plants_) {
    if (plant.row == row && plant.col == col) {
      return;
    }
  }

  // 查选中植物的信息（花费 / HP）
  const PlantInfo* info = nullptr;
  for (const PlantInfo& candidate : kPlantInfos) {
    if (candidate.type == *selected_) {
      info = &candidate;
      break;
    }
  }
  if (info == nullptr || sun_ < info->cost) {
    return;  // 找不到信息或阳光不够
  }

  plants_.push_back(Plant{*selected_, row, col, info->hp, 0.f});
  sun_ -= info->cost;
  selected_.reset();  // 种完取消选中
}

// ---- 渲染一帧 --------------------------------------------------------------
// 绘制顺序 = 叠放顺序（后画的盖住先画的）：
//   背景 -> 顶部栏 -> 卡片 -> 网格 -> 植物 -> 僵尸 -> 豌豆 -> 阳光
//   -> 阳光数字 -> 横幅 -> 结束画面 -> display()
void Game::Render() {
  // 1) 整屏清成草地绿（RGB）
  window_.clear(sf::Color(116, 188, 80));

  // 2) 顶部栏：960x100 的深色矩形，放在左上角 (0, 0)
  sf::RectangleShape top_bar(sf::Vector2f{kWindowWidth, kTopBarHeight});
  top_bar.setPosition(sf::Vector2f{0.f, 0.f});
  top_bar.setFillColor(sf::Color(74, 56, 34));
  window_.draw(top_bar);

  // 3) 顶部栏的 3 张卡片：i=0,1,2 对应 x = 170 + i*120, y = 5, 110x90
  for (int i = 0; i < 3; ++i) {
    const PlantInfo& info = kPlantInfos[i];
    const float card_x = 170.f + static_cast<float>(i) * 120.f;

    sf::RectangleShape card(sf::Vector2f{110.f, 90.f});
    card.setPosition(sf::Vector2f{card_x, 5.f});
    card.setFillColor(sf::Color(96, 74, 46));

    // 选中的卡片：亮黄色粗边框
    if (selected_ && *selected_ == info.type) {
      card.setOutlineColor(sf::Color::Yellow);
      card.setOutlineThickness(3.f);
    } else {
      card.setOutlineColor(sf::Color(60, 44, 28));
      card.setOutlineThickness(1.f);
    }
    window_.draw(card);

    // 卡片文字："向日葵 50"
    const std::string label =
        std::string(info.name) + " " + std::to_string(info.cost);
    const sf::String label_utf8 =
        sf::String::fromUtf8(label.begin(), label.end());
    sf::Text label_text(font_, label_utf8, 18);
    label_text.setFillColor(sf::Color::White);
    label_text.setPosition(sf::Vector2f{card_x + 6.f, 36.f});
    window_.draw(label_text);
  }

  // 4) 草坪网格：5 行 x 9 列，每格 96x100，用边框画出格子边线
  for (int row = 0; row < kRows; ++row) {
    for (int col = 0; col < kCols; ++col) {
      sf::RectangleShape tile(sf::Vector2f{kTileWidth, kTileHeight});
      const float x = static_cast<float>(TileLeft(col));
      const float y = static_cast<float>(TileTop(row));
      tile.setPosition(sf::Vector2f{x, y});
      tile.setFillColor(sf::Color(102, 170, 70));
      tile.setOutlineColor(sf::Color(60, 110, 45));
      tile.setOutlineThickness(1.f);
      window_.draw(tile);
    }
  }

  // 5) 植物：素材到位前用圆形占位，按类型换颜色
  for (const Plant& plant : plants_) {
    const float center_x =
        static_cast<float>(TileLeft(plant.col)) + kTileWidth / 2.f;
    const float center_y =
        static_cast<float>(TileTop(plant.row)) + kTileHeight / 2.f;

    sf::CircleShape shape(30.f);
    shape.setOrigin(sf::Vector2f{30.f, 30.f});  // 把锚点挪到圆心
    shape.setPosition(sf::Vector2f{center_x, center_y});

    switch (plant.type) {
      case PlantType::kSunflower:
        shape.setFillColor(sf::Color(250, 210, 50));  // 黄
        break;
      case PlantType::kPeashooter:
        shape.setFillColor(sf::Color(90, 200, 90));   // 绿
        break;
      case PlantType::kWallnut:
        shape.setFillColor(sf::Color(170, 110, 60));  // 棕
        break;
    }
    window_.draw(shape);
  }

  // 6) 僵尸：灰绿圆占位（画在植物之上，啃食时能看清重叠）
  for (const Zombie& z : zombies_) {
    const float cy =
        static_cast<float>(TileTop(z.row)) + kTileHeight / 2.f;
    sf::CircleShape body(kZombieRadius);
    body.setOrigin(sf::Vector2f{kZombieRadius, kZombieRadius});
    body.setPosition(sf::Vector2f{z.x, cy});
    body.setFillColor(sf::Color(110, 120, 110));
    window_.draw(body);
  }

  // 7) 豌豆：亮绿色小圆（子弹，画在最上层）
  for (const Pea& pea : peas_) {
    sf::CircleShape dot(kPeaRadius);
    dot.setOrigin(sf::Vector2f{kPeaRadius, kPeaRadius});
    dot.setPosition(sf::Vector2f{pea.x, pea.y});
    dot.setFillColor(sf::Color(140, 255, 140));
    window_.draw(dot);
  }

  // 8) 阳光：亮黄色小圆（画在植物之上、文字之下）
  for (const Sun& s : suns_) {
    sf::CircleShape circle(kSunRadius);
    circle.setOrigin(sf::Vector2f{kSunRadius, kSunRadius});
    circle.setPosition(sf::Vector2f{s.x, s.y});
    circle.setFillColor(sf::Color(255, 235, 60));
    circle.setOutlineColor(sf::Color(200, 160, 0));
    circle.setOutlineThickness(2.f);
    window_.draw(circle);
  }

  // 9) 左上角显示阳光数。
  //    源文件是 UTF-8，必须用 sf::String::fromUtf8 转成 sf::String；
  //    直接传 const char* 会被按 ANSI（GBK）解释 -> 中文乱码。
  const std::string sun_text = "阳光: " + std::to_string(sun_);
  const sf::String utf8_text =
      sf::String::fromUtf8(sun_text.begin(), sun_text.end());
  sf::Text text(font_, utf8_text, 28);
  text.setFillColor(sf::Color::White);
  text.setPosition(sf::Vector2f{20.f, 30.f});
  window_.draw(text);

  // 10) 「一大波僵尸正在接近」提示横幅
  if (banner_timer_ > 0.f) {
    DrawCenteredText(window_, font_, "一大波僵尸正在接近！", 40,
                     sf::Color(255, 90, 60), kWindowWidth / 2.f, 250.f);
  }

  // 11) 结束画面：半透明遮罩 + 胜负文字 + 重开提示
  if (state_ != GameState::kPlaying) {
    sf::RectangleShape overlay(sf::Vector2f{kWindowWidth, kWindowHeight});
    overlay.setFillColor(sf::Color(0, 0, 0, 160));
    window_.draw(overlay);

    if (state_ == GameState::kVictory) {
      DrawCenteredText(window_, font_, "胜利！", 56, sf::Color(255, 230, 120),
                       kWindowWidth / 2.f, 250.f);
    } else {
      DrawCenteredText(window_, font_, "僵尸吃掉了你的脑子！", 56,
                       sf::Color(255, 120, 100), kWindowWidth / 2.f, 250.f);
    }
    DrawCenteredText(window_, font_, "按 R 重新开始", 28, sf::Color::White,
                     kWindowWidth / 2.f, 340.f);
  }

  // 12) 把这一帧真正显示到窗口上（双缓冲，防闪烁）
  window_.display();
}
