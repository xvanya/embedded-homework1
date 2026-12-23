// Заняття 2. Той самий Blink, але регістри — це типи, а не макроси
#include "stm32f103.hpp"

using namespace stm32f103;

constexpr std::uint32_t core_hz = 8'000'000u;   // після Reset працює HSI 8 МГц
constexpr std::uint32_t baud    = 115'200u;

using Led  = GpioPin<gpioc_base, 13>;
using Led2 = GpioPin<gpiob_base, 12>;
using Tx   = GpioPin<gpioa_base, 9>;

extern "C" void SystemInit() {}

static void uart_init() {
  Apb2Enr::set_bits(apb2::iopa | apb2::usart1);
  Tx::configure(PinMode::af_pp_2mhz);
  usart1::Brr::write(core_hz / baud);
  usart1::Cr1::write(usart1::cr1_ue | usart1::cr1_te);
}

static void uart_puts(const char *s) {
  for (; *s; ++s) {
    while (!(usart1::Sr::read() & usart1::sr_txe)) {}
    usart1::Dr::write(static_cast<std::uint32_t>(*s));
  }
}

static void delay_ms(std::uint32_t ms) {
  systick::Rvr::write(core_hz / 1000u - 1u);
  systick::Cvr::write(0u);
  systick::Csr::write(systick::clk_core | systick::enable);
  while (ms != 0u) {
    if (systick::Csr::read() & systick::countflag) --ms;
  }
  systick::Csr::write(0u);
}

int main() {
  Apb2Enr::set_bits(apb2::iopc | apb2::iopb);
  Led::high();
  Led2::high();
  Led::configure(PinMode::output_pp_2mhz);
  Led2::configure(PinMode::output_pp_2mhz);
  uart_init();
  uart_puts("main: start\r\n");
ExtiPr::clear(exti::line0);
// ExtiPr::set_bits(exti::line0);
// ExtiPr::write(exti::line0);
// Led::Odr::clear(exti::line0);
  while (true) {
    Led2::high();
    Led::low();
    uart_puts("PC13 on, PB12 off\r\n");
    delay_ms(500);
    Led::high();
    Led2::low();
    uart_puts("PC13 off, PB12 on\r\n");
    delay_ms(500);
  }
}
