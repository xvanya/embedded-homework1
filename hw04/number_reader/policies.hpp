// Політики обробки помилок: тип результату і спосіб його створити
#pragma once
#include <cstdint>
#include <optional>
#include "result.hpp"

// Причина відмови. Один байт: інакше enum займе чотири
enum class Error : std::uint8_t {
  timeout,      // бюджет опитувань вичерпано, даних немає
  overrun,      // приймач утратив байт: попередній не встигли прочитати
  not_a_digit,  // байт прийнято, але це не цифра
  overflow,
  empty,
};

// Коротка відповідь: значення або «немає». Причина губиться
template <typename T>
struct OptionalPolicy {
  using result_type = std::optional<T>;
  static result_type success(T value) { return value; }
  static result_type failure(Error) { return std::nullopt; }
};

// Повна відповідь: значення або причина
template <typename T>
struct ResultPolicy {
  using result_type = Result<T, Error>;
  static result_type success(T value) { return result_type::ok(value); }
  static result_type failure(Error error) { return result_type::fail(error); }
};
template <typename T>
struct CountingPolicy 
{
  using result_type = Result<T, Error>;
  static inline std::uint32_t successes = 0;
  static inline std::uint32_t timeouts = 0;
  static inline std::uint32_t overruns = 0;
  static inline std::uint32_t not_a_digits = 0;
  static inline std::uint32_t overflows = 0;
  static inline std::uint32_t empties = 0;
  static result_type success(T value) 
  {
    ++successes;
    return result_type::ok(value);
  }
  static result_type failure(Error error) 
  {
    switch (error) 
    {
      case Error::timeout:     ++timeouts; break;
      case Error::overrun:     ++overruns; break;
      case Error::not_a_digit: ++not_a_digits; break;
      case Error::overflow:    ++overflows; break;
      case Error::empty:       ++empties; break;
    }
    return result_type::fail(error);
  }
};

