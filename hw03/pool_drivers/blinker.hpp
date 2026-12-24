#pragma once
#include "stm32f103.hpp"
#include "uart.hpp"

class Blinker 
{
 public:
  Blinker(std::uintptr_t port_base, unsigned pin,
          std::uint32_t period_ms)
      : port_(stm32f103::gpio_port(port_base)),
        pin_(pin),
        period_ms_(period_ms) 
        {
    port_.bsrr = 1u << pin_;
    set_mode(stm32f103::PinMode::output_pp_2mhz);
    log("Blinker  P");
  }
  ~Blinker() 
  {
    set_mode(stm32f103::PinMode::input_floating);
    log("~Blinker P");
  }
  Blinker(const Blinker &) = delete;
  Blinker &operator=(const Blinker &) = delete;
  void tick() 
  {
    ++elapsed_ms_;
    if (elapsed_ms_ >= period_ms_) 
    {
      elapsed_ms_ = 0;
      port_.odr = port_.odr ^ (1u << pin_);
      uart::puts("toggle P");
      uart::put_dec(pin_);
      uart::puts("\r\n");
    }
  }
 private:
  void set_mode(stm32f103::PinMode mode) 
  {
    volatile std::uint32_t &cfg =
        (pin_ < 8u) ? port_.crl : port_.crh;
    const unsigned shift = 4u * (pin_ % 8u);
    cfg = (cfg & ~(0xFu << shift)) |
          (static_cast<std::uint32_t>(mode) << shift);
  }
  void log(const char *what) const 
  {
    uart::puts(what);
    uart::put_dec(pin_);
    uart::puts(" at ");
    uart::put_ptr(this);
    uart::puts("\r\n");
  }
  stm32f103::GpioRegs &port_;
  unsigned pin_;
  std::uint32_t period_ms_;
  std::uint32_t elapsed_ms_ = 0;
};
