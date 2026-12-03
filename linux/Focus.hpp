#pragma once
#include <functional>
#include <memory>
class Focus {
  public:
    explicit Focus(std::function<void()> changed);
    ~Focus();
    bool available() const;
    bool sober() const;

  private:
    struct Connection;
    std::unique_ptr<Connection> connection;
};
