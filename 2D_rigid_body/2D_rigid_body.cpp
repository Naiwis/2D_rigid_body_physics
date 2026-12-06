#include <SFML/Graphics.hpp>
#include <cmath>
#include <iostream>
#include <random>
#include <vector>

// --- КОНСТАНТЫ ---
const float FPS = 60.0f;
const float DT_SLOW = 1.0f / 60.0f;
const float DT_FAST = 1.0f / 240.0f;
const float BULLET_SPEED = 2000.0f;

enum Mode { MODE_DISCRETE, MODE_CCD, MODE_MULTIRATE };

// Структура объекта (теперь может быть и кругом, и прямоугольником)
struct Entity {
  sf::Vector2f pos;
  sf::Vector2f vel;
  float radius;       // Для кругов
  sf::Vector2f size;  // Для прямоугольников (ширина, высота)
  sf::Color color;
  bool isStatic;
  bool isCircle;  // Флаг: true - круг, false - прямоугольник

  void update(float dt) {
    if (!isStatic) pos += vel * dt;
  }

  // Получить габариты (AABB) для проверки столкновений
  sf::FloatRect getBounds() const {
    if (isCircle) {
      return sf::FloatRect({pos.x - radius, pos.y - radius},
                           {radius * 2, radius * 2});
    } else {
      return sf::FloatRect({pos.x - size.x / 2, pos.y - size.y / 2}, size);
    }
  }
};

int main() {
  sf::RenderWindow window(sf::VideoMode({1000, 600}, 32),
                          "Rigid Body: CCD & Multi-rate");
  window.setFramerateLimit(FPS);

  Mode currentMode = MODE_DISCRETE;

  // ==========================================
  // ПЕРЕМЕННЫЕ ДЛЯ ЧАСТИ 1 (CCD и Discrete)
  // ==========================================
  sf::RectangleShape wall(sf::Vector2f(10, 200));
  wall.setPosition(sf::Vector2f(500, 200));
  wall.setFillColor(sf::Color::White);

  Entity ccdBullet;
  ccdBullet.pos = sf::Vector2f(100, 300);
  ccdBullet.vel = sf::Vector2f(BULLET_SPEED, 0);
  ccdBullet.radius = 5;
  ccdBullet.color = sf::Color::Red;
  ccdBullet.isStatic = false;
  ccdBullet.isCircle = true;

  auto resetCCD = [&]() {
    ccdBullet.pos = sf::Vector2f(100, 300);
    ccdBullet.vel = sf::Vector2f(BULLET_SPEED, 0);
  };

  // ==========================================
  // ПЕРЕМЕННЫЕ ДЛЯ ЧАСТИ 2 (Multi-rate)
  // ==========================================
  std::vector<Entity> slowObjects;  // Статические + обычные (60 Гц)
  std::vector<Entity> fastObjects;  // Быстрые снаряды (240 Гц)

  std::mt19937 rng(42);
  std::uniform_real_distribution<float> distX(50, 950);
  std::uniform_real_distribution<float> distY(50, 550);
  std::uniform_real_distribution<float> distVel(-80, 80);

  // 1. Неподвижные (3-10 шт, вертикальные прямоугольники)
  for (int i = 0; i < 5; i++) {
    Entity e;
    e.pos = {distX(rng), distY(rng)};
    e.vel = {0, 0};
    e.size = {30.0f, 80.0f};  // Вертикальный прямоугольник
    e.color = sf::Color(150, 150, 150);
    e.isStatic = true;
    e.isCircle = false;
    slowObjects.push_back(e);
  }

  // 2. Обычные (10-100 шт, вертикальные прямоугольники разного размера)
  for (int i = 0; i < 30; i++) {
    Entity e;
    e.pos = {distX(rng), distY(rng)};
    e.vel = {distVel(rng), distVel(rng)};
    e.size = {15.0f + (rand() % 10), 40.0f + (rand() % 20)};  // Разные размеры
    e.color = sf::Color(100, 100, 255);
    e.isStatic = false;
    e.isCircle = false;
    slowObjects.push_back(e);
  }

  // 3. Быстрые (1-10 шт, оставляем кругами)
  auto resetFastObjects = [&]() {
    fastObjects.clear();
    for (int i = 0; i < 5; i++) {
      Entity e;
      e.pos = {50.0f, 100.0f + i * 100.0f};
      e.vel = {BULLET_SPEED, 0};
      e.radius = 5.0f;
      e.color = sf::Color::Red;
      e.isStatic = false;
      e.isCircle = true;
      fastObjects.push_back(e);
    }
  };
  resetFastObjects();

  while (window.isOpen()) {
    while (const std::optional event = window.pollEvent()) {
      if (event->is<sf::Event::Closed>()) window.close();

      if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
        if (keyPressed->code == sf::Keyboard::Key::Num1) {
          currentMode = MODE_DISCRETE;
          resetCCD();
        }
        if (keyPressed->code == sf::Keyboard::Key::Num2) {
          currentMode = MODE_CCD;
          resetCCD();
        }
        if (keyPressed->code == sf::Keyboard::Key::Num3) {
          currentMode = MODE_MULTIRATE;
          resetFastObjects();
        }
        if (keyPressed->code == sf::Keyboard::Key::R) {
          if (currentMode == MODE_MULTIRATE)
            resetFastObjects();
          else
            resetCCD();
        }
      }
    }

    // --- ФИЗИКА ---

    if (currentMode == MODE_DISCRETE) {
      ccdBullet.pos.x += ccdBullet.vel.x * DT_SLOW;
      if (ccdBullet.pos.x + ccdBullet.radius > wall.getPosition().x &&
          ccdBullet.pos.x - ccdBullet.radius < wall.getPosition().x + 10) {
        ccdBullet.vel.x *= -1;
        if (ccdBullet.pos.x < wall.getPosition().x)
          ccdBullet.pos.x = wall.getPosition().x - ccdBullet.radius;
        else
          ccdBullet.pos.x = wall.getPosition().x + 10 + ccdBullet.radius;
      }

    } else if (currentMode == MODE_CCD) {
      float t_hit = -1.0f;
      if (ccdBullet.vel.x > 0) {
        float distToWall =
            wall.getPosition().x - (ccdBullet.pos.x + ccdBullet.radius);
        if (distToWall > 0)
          t_hit = distToWall / ccdBullet.vel.x;
        else
          t_hit = 0;
      }
      if (t_hit >= 0 && t_hit < DT_SLOW) {
        ccdBullet.pos.x += ccdBullet.vel.x * t_hit;
        ccdBullet.vel.x *= -1;
        ccdBullet.pos.x += ccdBullet.vel.x * (DT_SLOW - t_hit);
      } else {
        ccdBullet.pos.x += ccdBullet.vel.x * DT_SLOW;
      }

    } else if (currentMode == MODE_MULTIRATE) {
      // Медленные объекты (60 Гц)
      for (auto& e : slowObjects) {
        e.update(DT_SLOW);
        // Отскок от краев экрана
        sf::FloatRect bounds = e.getBounds();
        if (bounds.position.x < 0 || bounds.position.x + bounds.size.x > 1000)
          e.vel.x *= -1;
        if (bounds.position.y < 0 || bounds.position.y + bounds.size.y > 600)
          e.vel.y *= -1;
      }

      // Быстрые объекты (240 Гц)
      for (int step = 0; step < 4; step++) {
        for (auto& b : fastObjects) {
          b.update(DT_FAST);

          // Проверка столкновений с медленными прямоугольниками
          for (auto& wallObj : slowObjects) {
            sf::FloatRect bounds = wallObj.getBounds();

            // Проверка "Круг против Прямоугольника" (Circle vs AABB)
            // Находим ближайшую точку на прямоугольнике к центру круга
            float closestX =
                std::max(bounds.position.x,
                         std::min(b.pos.x, bounds.position.x + bounds.size.x));
            float closestY =
                std::max(bounds.position.y,
                         std::min(b.pos.y, bounds.position.y + bounds.size.y));

            float dx = b.pos.x - closestX;
            float dy = b.pos.y - closestY;
            float distSq = dx * dx + dy * dy;

            if (distSq < b.radius * b.radius) {
              // Столкновение!
              b.vel.x *= -1;
              b.vel.y *= -1;

              // Простое выталкивание по X или Y (в зависимости от того, куда
              // ближе)
              if (std::abs(dx) > std::abs(dy)) {
                if (dx > 0)
                  b.pos.x = bounds.position.x + bounds.size.x + b.radius;
                else
                  b.pos.x = bounds.position.x - b.radius;
              } else {
                if (dy > 0)
                  b.pos.y = bounds.position.y + bounds.size.y + b.radius;
                else
                  b.pos.y = bounds.position.y - b.radius;
              }
            }
          }
        }
      }

      bool needReset = false;
      for (auto& b : fastObjects) {
        if (b.pos.x > 1100 || b.pos.x < -100) needReset = true;
      }
      if (needReset) resetFastObjects();
    }

    if (currentMode != MODE_MULTIRATE) {
      if (ccdBullet.pos.x > 1100.0f || ccdBullet.pos.x < -100.0f) resetCCD();
    }

    // --- ОТРИСОВКА ---
    window.clear(sf::Color::Black);

    if (currentMode == MODE_DISCRETE || currentMode == MODE_CCD) {
      window.draw(wall);
      sf::CircleShape shape(ccdBullet.radius);
      shape.setPosition(ccdBullet.pos -
                        sf::Vector2f(ccdBullet.radius, ccdBullet.radius));
      shape.setFillColor(ccdBullet.color);
      window.draw(shape);
    } else {
      // Рисуем медленные (прямоугольники)
      for (const auto& e : slowObjects) {
        sf::RectangleShape shape(e.size);
        shape.setOrigin(e.size / 2.0f);
        shape.setPosition(e.pos);
        shape.setFillColor(e.color);
        window.draw(shape);
      }
      // Рисуем быстрые (круги)
      for (const auto& e : fastObjects) {
        sf::CircleShape shape(e.radius);
        shape.setPosition(e.pos - sf::Vector2f(e.radius, e.radius));
        shape.setFillColor(e.color);
        window.draw(shape);
      }
    }

    window.display();
  }
  return 0;
}
