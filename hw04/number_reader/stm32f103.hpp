// Опис периферії STM32F103C8 (RM0008): лише те, що потрібно для прикладів заняття
#pragma once
#include "register.hpp"

namespace stm32f103 {

constexpr std::uintptr_t rcc_base    = 0x40021000u;
constexpr std::uintptr_t gpioa_base  = 0x40010800u;
constexpr std::uintptr_t gpiob_base  = 0x40010C00u;
constexpr std::uintptr_t gpioc_base  = 0x40011000u;
constexpr std::uintptr_t usart1_base = 0x40013800u;
constexpr std::uintptr_t systick_base = 0xE000E010u;

using Apb2Enr = Reg<rcc_base + 0x18u>;
namespace apb2 {
constexpr std::uint32_t iopa = 1u << 2, iopb = 1u << 3, iopc = 1u << 4, usart1 = 1u << 14;
}

// 4 біти на пін: CNF[1:0] MODE[1:0]
enum class PinMode : std::uint32_t {
  input_floating  = 0x4u,
  output_pp_2mhz  = 0x2u,
  af_pp_2mhz      = 0xAu,
};

template <std::uintptr_t Port, unsigned Pin>
struct GpioPin {
  static_assert(Pin < 16, "GPIO pin must be 0..15");
  static constexpr unsigned number = Pin;

  // Піни 0..7 живуть у CRL (зсув 0x00), піни 8..15 — у CRH (0x04): вибір під час компіляції
  using Config = Reg<Port + (Pin < 8 ? 0x00u : 0x04u)>;
  using Mode   = Field<Config, 4u * (Pin % 8u), 4>;
  using Idr    = Reg<Port + 0x08u, ReadOnly>;
  using Odr    = Reg<Port + 0x0Cu>;
  using Bsrr   = Reg<Port + 0x10u, WriteOnly>;

  static void configure(PinMode mode) { Mode::write(static_cast<std::uint32_t>(mode)); }
  static void high()   { Bsrr::write(1u << Pin); }          // атомарно, без read-modify-write
  static void low()    { Bsrr::write(1u << (Pin + 16u)); }
  static void toggle() { Odr::write(Odr::read() ^ (1u << Pin)); }
  static bool is_high() { return (Idr::read() & (1u << Pin)) != 0u; }
};

// Той самий порт, коли адреса й номер піна відомі лише під час виконання:
// структура повторює розташування регістрів GPIO (RM0008, розділ 9.2)
struct GpioRegs {
  volatile std::uint32_t crl, crh, idr, odr, bsrr, brr, lckr;
};
inline GpioRegs &gpio_port(std::uintptr_t base) { return *reinterpret_cast<GpioRegs *>(base); }

namespace usart1 {
using Sr  = Reg<usart1_base + 0x00u>;
using Dr  = Reg<usart1_base + 0x04u>;
using Brr = Reg<usart1_base + 0x08u>;
using Cr1 = Reg<usart1_base + 0x0Cu>;
constexpr std::uint32_t sr_ore = 1u << 3, sr_rxne = 1u << 5, sr_txe = 1u << 7;
constexpr std::uint32_t cr1_re = 1u << 2, cr1_te = 1u << 3, cr1_ue = 1u << 13;
}

namespace systick {
using Csr = Reg<systick_base + 0x00u>;
using Rvr = Reg<systick_base + 0x04u>;
using Cvr = Reg<systick_base + 0x08u>;
constexpr std::uint32_t enable = 1u << 0, clk_core = 1u << 2, countflag = 1u << 16;
}

}  // namespace stm32f103
