#include <SFML/Graphics.hpp>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {
constexpr unsigned WINDOW_WIDTH = 1400;
constexpr unsigned WINDOW_HEIGHT = 900;
constexpr float TARGET_FPS = 120.0f;
constexpr float TWO_PI = 6.28318530718f;

struct Particle {
  sf::Vector2f pos;
  sf::Vector2f vel;
  float mass = 1.0f;
  float heat = 0.0f;
};

float length(const sf::Vector2f& v) {
  return std::sqrt(v.x * v.x + v.y * v.y);
}

sf::Vector2f normalized(const sf::Vector2f& v) {
  const float len = length(v);
  if (len < 1e-5f) {
    return {0.0f, 0.0f};
  }
  return {v.x / len, v.y / len};
}

sf::Color lerpColor(const sf::Color& a, const sf::Color& b, float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  auto blend = [t](uint8_t v0, uint8_t v1) {
    return static_cast<uint8_t>(std::round((1.0f - t) * static_cast<float>(v0) + t * static_cast<float>(v1)));
  };
  return {blend(a.r, b.r), blend(a.g, b.g), blend(a.b, b.b), blend(a.a, b.a)};
}

class Simulator {
 public:
  explicit Simulator(std::size_t count)
      : rng_(std::random_device{}()),
        xDist_(30.0f, static_cast<float>(WINDOW_WIDTH - 30)),
        yDist_(static_cast<float>(WINDOW_HEIGHT) * 0.45f, static_cast<float>(WINDOW_HEIGHT - 30)),
        velDist_(-40.0f, 40.0f),
        massDist_(0.9f, 1.7f),
        jitterDist_(-1.0f, 1.0f) {
    particles_.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
      Particle p;
      p.pos = {xDist_(rng_), yDist_(rng_)};
      p.vel = {velDist_(rng_), velDist_(rng_) * 0.5f};
      p.mass = massDist_(rng_);
      particles_.push_back(p);
    }
  }

  void update(float dt, const sf::Vector2i& mouse, bool leftHeld, bool rightHeld) {
    std::vector<sf::Vector2f> acc(particles_.size(), {0.0f, antiGravity_});

    // Soft pair repulsion to create smooth fluid-like anti-clumping flow.
    const float rr2 = repulsionRadius_ * repulsionRadius_;
    for (std::size_t i = 0; i < particles_.size(); ++i) {
      for (std::size_t j = i + 1; j < particles_.size(); ++j) {
        sf::Vector2f delta = particles_[j].pos - particles_[i].pos;
        const float d2 = delta.x * delta.x + delta.y * delta.y;
        if (d2 < 1e-4f || d2 > rr2) {
          continue;
        }

        const float d = std::sqrt(d2);
        const sf::Vector2f n = delta / d;
        const float falloff = 1.0f - (d / repulsionRadius_);
        const float f = repulsionStrength_ * falloff;
        const sf::Vector2f impulse = f * n;

        acc[i] -= impulse / particles_[i].mass;
        acc[j] += impulse / particles_[j].mass;
      }
    }

    const sf::Vector2f mousePos(static_cast<float>(mouse.x), static_cast<float>(mouse.y));

    for (std::size_t i = 0; i < particles_.size(); ++i) {
      auto& p = particles_[i];

      // User-controlled field: left = gravitic attractor, right = anti-gravity pulse source.
      if (leftHeld || rightHeld) {
        sf::Vector2f toMouse = mousePos - p.pos;
        const float d = std::max(20.0f, length(toMouse));
        const sf::Vector2f dir = toMouse / d;
        if (leftHeld) {
          const float force = cursorAttractorStrength_ / (d * 0.6f);
          acc[i] += dir * force;
        }
        if (rightHeld) {
          const float force = cursorRepulsorStrength_ / (d * 0.45f);
          acc[i] -= dir * force;
          p.heat = std::min(1.0f, p.heat + 2.1f * dt);
        }
      }

      // Add tiny turbulence to avoid sterile symmetry.
      acc[i].x += jitterDist_(rng_) * turbulence_;
      acc[i].y += jitterDist_(rng_) * turbulence_;

      p.vel += acc[i] * dt;
      p.vel *= drag_;
      p.pos += p.vel * dt;
      p.heat = std::max(0.0f, p.heat - 1.2f * dt);

      bounce(p);
    }
  }

  void draw(sf::RenderTarget& target) const {
    sf::CircleShape sprite(particleRadius_);
    sprite.setOrigin(particleRadius_, particleRadius_);

    for (const auto& p : particles_) {
      const float speed = length(p.vel);
      const float t = std::clamp((speed / 520.0f) + p.heat * 0.6f, 0.0f, 1.0f);
      const sf::Color cool(110, 210, 255, 210);
      const sf::Color hot(255, 110, 200, 245);
      sprite.setFillColor(lerpColor(cool, hot, t));
      sprite.setPosition(p.pos);
      target.draw(sprite, sf::BlendAdd);
    }
  }

  [[nodiscard]] std::size_t count() const { return particles_.size(); }
  [[nodiscard]] float antiGravity() const { return antiGravity_; }
  [[nodiscard]] float repulsionStrength() const { return repulsionStrength_; }
  [[nodiscard]] float turbulence() const { return turbulence_; }

  void adjustAntiGravity(float delta) { antiGravity_ = std::clamp(antiGravity_ + delta, -2000.0f, 200.0f); }
  void adjustRepulsion(float factor) { repulsionStrength_ = std::clamp(repulsionStrength_ * factor, 100.0f, 12000.0f); }
  void adjustTurbulence(float delta) { turbulence_ = std::clamp(turbulence_ + delta, 0.0f, 180.0f); }

 private:
  void bounce(Particle& p) const {
    const float r = particleRadius_;

    if (p.pos.x < r) {
      p.pos.x = r;
      p.vel.x = -p.vel.x * wallBounce_;
    } else if (p.pos.x > static_cast<float>(WINDOW_WIDTH) - r) {
      p.pos.x = static_cast<float>(WINDOW_WIDTH) - r;
      p.vel.x = -p.vel.x * wallBounce_;
    }

    if (p.pos.y < r) {
      p.pos.y = r;
      p.vel.y = -p.vel.y * wallBounce_;
    } else if (p.pos.y > static_cast<float>(WINDOW_HEIGHT) - r) {
      p.pos.y = static_cast<float>(WINDOW_HEIGHT) - r;
      p.vel.y = -p.vel.y * wallBounce_;
    }
  }

  std::vector<Particle> particles_;

  // Tunable physics coefficients.
  float antiGravity_ = -460.0f;
  float repulsionStrength_ = 3200.0f;
  float repulsionRadius_ = 28.0f;
  float cursorAttractorStrength_ = 1750.0f;
  float cursorRepulsorStrength_ = 2300.0f;
  float turbulence_ = 28.0f;
  float drag_ = 0.995f;
  float wallBounce_ = 0.81f;
  float particleRadius_ = 2.2f;

  mutable std::mt19937 rng_;
  std::uniform_real_distribution<float> xDist_;
  std::uniform_real_distribution<float> yDist_;
  std::uniform_real_distribution<float> velDist_;
  std::uniform_real_distribution<float> massDist_;
  std::uniform_real_distribution<float> jitterDist_;
};

std::string buildHudText(const Simulator& sim, float fps) {
  std::ostringstream out;
  out << "Kavan-Style Anti-Gravity Propulsion Lab\\n"
      << "Particles: " << sim.count() << " | FPS: " << std::fixed << std::setprecision(1) << fps << "\\n"
      << "Anti-Gravity: " << sim.antiGravity() << "  (W/S)\\n"
      << "Repulsion: " << sim.repulsionStrength() << "  (A/D)\\n"
      << "Turbulence: " << sim.turbulence() << "  (Q/E)\\n"
      << "Mouse Left: attractor well | Mouse Right: anti-gravity pulse\\n"
      << "Esc: quit";
  return out.str();
}

}  // namespace

int main() {
  sf::RenderWindow window(sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), "Anti-Gravity Propulsion Simulator", sf::Style::Close);
  window.setVerticalSyncEnabled(true);

  sf::RenderTexture trailLayer;
  if (!trailLayer.create(WINDOW_WIDTH, WINDOW_HEIGHT)) {
    return 1;
  }
  trailLayer.clear(sf::Color(8, 10, 18));
  trailLayer.display();

  sf::Font font;
  const bool hasFont = font.loadFromFile("/System/Library/Fonts/Supplemental/Menlo.ttc") ||
                       font.loadFromFile("/System/Library/Fonts/SFNS.ttf");

  sf::Text hud;
  hud.setFont(font);
  hud.setCharacterSize(17);
  hud.setFillColor(sf::Color(220, 230, 255, 220));
  hud.setPosition(18.0f, 16.0f);

  Simulator sim(1600);
  sf::Clock clock;
  float fpsSmoothed = TARGET_FPS;

  while (window.isOpen()) {
    sf::Event event;
    while (window.pollEvent(event)) {
      if (event.type == sf::Event::Closed) {
        window.close();
      }
      if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
        window.close();
      }
    }

    const float dt = std::min(clock.restart().asSeconds(), 0.033f);
    fpsSmoothed = 0.92f * fpsSmoothed + 0.08f * (1.0f / std::max(0.0001f, dt));

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) sim.adjustAntiGravity(-460.0f * dt);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) sim.adjustAntiGravity(460.0f * dt);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) sim.adjustRepulsion(1.0f - 0.9f * dt);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) sim.adjustRepulsion(1.0f + 0.9f * dt);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Q)) sim.adjustTurbulence(-55.0f * dt);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::E)) sim.adjustTurbulence(55.0f * dt);

    const sf::Vector2i mouse = sf::Mouse::getPosition(window);
    const bool leftHeld = sf::Mouse::isButtonPressed(sf::Mouse::Left);
    const bool rightHeld = sf::Mouse::isButtonPressed(sf::Mouse::Right);
    sim.update(dt, mouse, leftHeld, rightHeld);

    // Fade trails gradually for cinematic propulsion streams.
    sf::RectangleShape fadeRect({static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)});
    fadeRect.setFillColor(sf::Color(0, 0, 0, 20));
    trailLayer.draw(fadeRect);
    sim.draw(trailLayer);
    trailLayer.display();

    window.clear(sf::Color(4, 6, 12));
    sf::Sprite trailSprite(trailLayer.getTexture());
    window.draw(trailSprite, sf::BlendAlpha);

    if (hasFont) {
      hud.setString(buildHudText(sim, fpsSmoothed));
      window.draw(hud);
    }

    window.display();
  }

  return 0;
}
