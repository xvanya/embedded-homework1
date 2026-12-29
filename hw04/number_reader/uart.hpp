// USART1 (вихід PA9, вхід PA10, 115200 бод) без printf і без heap
#pragma once
#include "stm32f103.hpp"

namespace uart {

constexpr std::uint32_t core_hz = 8'000'000u;   // після Reset працює HSI 8 МГц
constexpr std::uint32_t baud    = 115'200u;

inline void init() {
  using namespace stm32f103;
  Apb2Enr::set_bits(apb2::iopa | apb2::usart1);
  GpioPin<gpioa_base, 9>::configure(PinMode::af_pp_2mhz);
  usart1::Brr::write(core_hz / baud);
  // PA10 після Reset уже є входом; вмикаємо передавач і приймач
  usart1::Cr1::write(usart1::cr1_ue | usart1::cr1_te | usart1::cr1_re);
}

inline void putc(char c) {
  using namespace stm32f103;
  while (!(usart1::Sr::read() & usart1::sr_txe)) {}
  usart1::Dr::write(static_cast<std::uint32_t>(c));
}

inline void puts(const char *s) {
  for (; *s; ++s) putc(*s);
}

// Десяткове число без знака
inline void put_dec(std::uint32_t v) {
  char buf[10];
  int n = 0;
  do { buf[n++] = static_cast<char>('0' + v % 10u); v /= 10u; } while (v != 0u);
  while (n > 0) putc(buf[--n]);
}

// 32-бітне число як 0x2000ABCD
inline void put_hex(std::uint32_t v) {
  puts("0x");
  for (int shift = 28; shift >= 0; shift -= 4) putc("0123456789ABCDEF"[(v >> shift) & 0xFu]);
}

inline void put_ptr(const void *p) { put_hex(reinterpret_cast<std::uint32_t>(p)); }

}  // namespace uart
