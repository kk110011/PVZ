// ============================================================================
//  main.cpp —— 阶段 0：SFML 冒烟测试
//
//  目标：验证「CMake + vcpkg + SFML 3」整条工具链是否打通。
//  运行后应弹出一个 960x600 的草地绿窗口，点右上角 X 能正常关闭。
//
//  SFML 3 和网上大量 SFML 2 教程的 API 不同，注意三处：
//    1. sf::VideoMode 用花括号构造：sf::VideoMode({960, 600})
//    2. pollEvent() 返回 std::optional<sf::Event>，不再是 bool + 出参
//    3. 事件用 event->is<sf::Event::Closed>() 这种"类型判断"写法
// ============================================================================

#include <SFML/Graphics.hpp>

#include <optional> // std::optional（pollEvent 的返回值；Graphics.hpp 没直接带，显式包含更清楚）

int main()
{
    // ---- 1. 创建窗口 -------------------------------------------------------
    // 第二个参数是标题。sf::String 直接从 const char* 构造时按 ANSI 编码解释，
    // Windows 上直接塞中文会乱码 —— 阶段 1 显示中文用 sf::String::fromUtf8(...)。
    sf::RenderWindow window(sf::VideoMode({960, 600}), "PVZ - Plants vs. Zombies (Simplified)");

    // ---- 2. 主循环：处理事件 + 渲染 ---------------------------------------
    while (window.isOpen())
    {
        // 取出所有待处理事件；pollEvent() 没事件时返回 std::nullopt，while 结束
        while (const std::optional event = window.pollEvent())
        {
            // 点窗口关闭按钮 -> 结束主循环
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
        }

        // ---- 3. 渲染一帧 ----
        // clear  : 把整屏涂成草地绿（RGB 116, 188, 80）
        // display: 把缓冲区内容真正画到窗口上（双缓冲，防闪烁）
        window.clear(sf::Color(116, 188, 80));
        window.display();
    }

    return 0;
}
