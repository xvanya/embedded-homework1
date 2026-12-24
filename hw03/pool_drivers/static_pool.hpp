// Пул фіксованої місткості: пам'ять на N об'єктів T зарезервована під час компонування
#pragma once
#include <array>
#include <cstddef>
#include <new>
#include <utility>

template <typename T, std::size_t N>
class StaticPool {
  static_assert(N > 0, "pool capacity must be greater than zero");

 public:
  StaticPool() = default;
  StaticPool(const StaticPool &) = delete;
  StaticPool &operator=(const StaticPool &) = delete;

  // Створює об'єкт у вільному слоті. Місця немає — повертає nullptr.
  template <typename... Args>
  T *create(Args &&...args) {
    for (Slot &slot : slots_) {
      if (!slot.used) {
        slot.used = true;
        if (used()>high_water_)
        {
          high_water_ = used();
        }
        return ::new (static_cast<void *>(slot.storage)) T(std::forward<Args>(args)...);
      }
    }
    return nullptr;
  }

  // Викликає деструктор і звільняє слот. Чужий або порожній вказівник — false.
  bool destroy(T *object) {
    for (Slot &slot : slots_) {
      if (slot.used && static_cast<void *>(slot.storage) == static_cast<void *>(object)) {
        object->~T();
        slot.used = false;
        return true;
      }
    }
    return false;
  }

  static constexpr std::size_t capacity() { return N; }

  std::size_t used() const {
    std::size_t count = 0;
    for (const Slot &slot : slots_) count += slot.used ? 1u : 0u;
    return count;
  }
  std::size_t high_water() const 
  {
    return high_water_;
  }

 private:
  struct Slot {
    alignas(T) std::byte storage[sizeof(T)];   // місце під один об'єкт T, сам об'єкт тут ще не існує
    bool used = false;
  };
  std::array<Slot, N> slots_{};
  std::size_t high_water_ = 0;
};

template <typename T, std::size_t N>
class PoolGuard 
{
  public:
  PoolGuard(StaticPool<T, N>& pool, T* ptr)
      : pool_(pool), ptr_(ptr) {}

  ~PoolGuard() 
  {
    if (ptr_ != nullptr) 
    {
      pool_.destroy(ptr_);
    }
  }
  PoolGuard(const PoolGuard&) = delete;
  PoolGuard& operator=(const PoolGuard&) = delete;
  explicit operator bool() const 
  {
    return ptr_ != nullptr;
  }
  T* operator->() const 
  {
    return ptr_;
  }

 private:
  StaticPool<T, N>& pool_;
  T* ptr_;
};

