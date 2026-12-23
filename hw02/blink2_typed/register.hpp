// Типобезпечний доступ до memory-mapped регістрів. Об'єктів у RAM не створює.
#pragma once
#include <cstdint>

// Політики доступу: що дозволено робити з регістром
struct ReadWrite {
  static constexpr bool can_read = true;
  static constexpr bool can_write = true;
  static constexpr bool can_clear = false;
};
struct ReadOnly {
  static constexpr bool can_read = true;
  static constexpr bool can_write = false;
  static constexpr bool can_clear = false;
};
struct WriteOnly {
  static constexpr bool can_read = false;
  static constexpr bool can_write = true;
  static constexpr bool can_clear = false;
};
struct W1C {
  static constexpr bool can_read = true;
  static constexpr bool can_write = false;
  static constexpr bool can_clear = true;
};
// Регістр: адреса й політика доступу — частина типу
template <std::uintptr_t Address, typename Access = ReadWrite>
struct Reg {
  static constexpr std::uintptr_t address = Address;
  static std::uint32_t read() {
    static_assert(Access::can_read, "this register is write-only");
    return ref();
  }
  static void write(std::uint32_t value) {
    static_assert(Access::can_write, "write is`nt allowed for this register");
    ref() = value;
  }
static void set_bits(std::uint32_t mask) {
  static_assert(Access::can_read && Access::can_write,
                "set_bits requires read-write access");
  write(read() | mask);
}
static void clear_bits(std::uint32_t mask) {
  static_assert(Access::can_read && Access::can_write,
                "clear_bits requires read-write access");
  write(read() & ~mask);
}
static void clear(std::uint32_t mask) {
  static_assert(Access::can_clear,
                "clear requires W1C access");
  ref() = mask;
}
 private:
  // reinterpret_cast не може бути constexpr, тому адреса — число, а приведення — тут
  static volatile std::uint32_t &ref() {
    return *reinterpret_cast<volatile std::uint32_t *>(Address);
  }
};

// Поле регістра: Width бітів, починаючи з біта Pos
template <typename Register, unsigned Pos, unsigned Width>
struct Field {
  static_assert(Width >= 1 && Width < 32 && Pos + Width <= 32, "field does not fit into 32 bits");
  static constexpr std::uint32_t mask = ((1u << Width) - 1u) << Pos;

  static std::uint32_t read() { return (Register::read() & mask) >> Pos; }
  static void write(std::uint32_t value) {
    Register::write((Register::read() & ~mask) | ((value << Pos) & mask));
  }
};
