// Result<T, E>: або значення T, або причина відмови E. Без heap і без винятків.
#pragma once
#include <cassert>
#include <type_traits>

template <typename T, typename E>
class [[nodiscard]] Result {
  // Прості типи: union можна копіювати побайтно, деструктор не потрібен
  static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");
  static_assert(std::is_trivially_copyable_v<E>, "E must be trivially copyable");

 public:
  static Result ok(T value) {
    Result r;
    r.value_ = value;
    r.ok_ = true;
    return r;
  }
  static Result fail(E error) {
    Result r;
    r.error_ = error;
    r.ok_ = false;
    return r;
  }

  bool has_value() const { return ok_; }
  explicit operator bool() const { return ok_; }

  // Читати можна лише активний член union: перевіряємо
  T value() const {
    assert(ok_ && "Result has no value");
    return value_;
  }
  E error() const {
    assert(!ok_ && "Result has no error");
    return error_;
  }

 private:
  Result() = default;   // лише через ok() і fail(): порожнього стану немає

  union {
    T value_;
    E error_;
  };
  bool ok_;
};
