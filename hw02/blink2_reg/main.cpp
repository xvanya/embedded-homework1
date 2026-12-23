// Заняття 2. Blink на «голих» регістрах: STM32F103C8 (Blue Pill), без HAL.
// Адреси й біти — з Reference Manual RM0008.
#include <cstdint>

#ifdef NO_VOLATILE   // експеримент: що зробить оптимізатор без volatile
#define REG32(addr) (*reinterpret_cast<std::uint32_t *>(addr))
#else
#define REG32(addr) (*reinterpret_cast<volatile std::uint32_t *>(addr))
#endif

// RCC: тактування периферії
#define RCC_APB2ENR REG32(0x40021018u)
// GPIOA (PA9 = USART1_TX), GPIOC (PC13 = світлодіод)
#define GPIOA_CRH   REG32(0x40010804u)
#define GPIOB_CRH   REG32(0x40010C04u)
#define GPIOB_BSRR  REG32(0x40010C10u)
#define GPIOC_CRH   REG32(0x40011004u)
#define GPIOC_BSRR  REG32(0x40011010u) 
// USART1
#define USART1_SR   REG32(0x40013800u)
#define USART1_DR   REG32(0x40013804u)
#define USART1_BRR  REG32(0x40013808u)
#define USART1_CR1  REG32(0x4001380Cu)
// SysTick — таймер ядра Cortex-M3
#define SYST_CSR    REG32(0xE000E010u)
#define SYST_RVR    REG32(0xE000E014u)
#define SYST_CVR    REG32(0xE000E018u)

#define LED_PIN 13u
#define LED2_PIN 12u

// Три види даних — три різні секції прошивки
std::uint32_t blink_period_ms = 500;          // .data: початкове значення у Flash, живе в RAM
std::uint32_t toggle_count;                   // .bss: у Flash не зберігається, startup обнуляє
const char banner[] = "main: start\r\n";      // .rodata: лежить у Flash

extern "C" void SystemInit() {}   // startup викликає її першою; тактування лишаємо HSI 8 МГц

static void uart_init() {
  RCC_APB2ENR |= (1u << 2) | (1u << 14);                 // IOPAEN, USART1EN
  GPIOA_CRH = (GPIOA_CRH & ~(0xFu << 4)) | (0xAu << 4);  // PA9: AF push-pull, 2 МГц
  USART1_BRR = 8000000u / 115200u;                       // 69: 8 МГц / 115200 бод
  USART1_CR1 = (1u << 13) | (1u << 3);                   // UE, TE
}

static void uart_putc(char c) {
  while (!(USART1_SR & (1u << 7))) {}                    // чекаємо TXE: регістр даних вільний
  USART1_DR = static_cast<std::uint32_t>(c);
}

static void uart_puts(const char *s) {
  while (*s) uart_putc(*s++);
}

static void led_init() {
  RCC_APB2ENR |= (1u << 4) | (1u << 3);
  GPIOC_BSRR = (1u << LED_PIN);
  GPIOB_BSRR = (1u << LED2_PIN);
  const std::uint32_t shift_c = 4u * (LED_PIN - 8u);
  const std::uint32_t shift_b = 4u * (LED2_PIN - 8u);
  GPIOC_CRH = (GPIOC_CRH & ~(0xFu << shift_c))
            | (0x2u << shift_c);
  GPIOB_CRH = (GPIOB_CRH & ~(0xFu << shift_b))
            | (0x2u << shift_b);
}

static void delay_ms(std::uint32_t ms) {
  SYST_RVR = 8000u - 1u;                                 // 8 МГц / 8000 = 1 мс
  SYST_CVR = 0u;
  SYST_CSR = (1u << 2) | (1u << 0);                      // CLKSOURCE = ядро, ENABLE
  while (ms != 0u) {
    if (SYST_CSR & (1u << 16)) --ms;                     // COUNTFLAG скидається самим читанням
  }
  SYST_CSR = 0u;
}

// Глобальний об'єкт: його конструктор виконується ДО main (з __libc_init_array)
struct BootLog {
  BootLog() {
    uart_init();
    uart_puts("constructor: before main\r\n");
  }
};
BootLog boot_log;

int main() {
  led_init();
  uart_puts(banner);

  while (true) {
    GPIOB_BSRR = (1u << LED2_PIN);        // BS12: PB12 off
    GPIOC_BSRR = (1u << (LED_PIN + 16u)); // BR13: PC13 on

    ++toggle_count;
    uart_puts("PC13 on, PB12 off\r\n");
    delay_ms(blink_period_ms);

    GPIOC_BSRR = (1u << LED_PIN);          // BS13: PC13 off
    GPIOB_BSRR = (1u << (LED2_PIN + 16u)); // BR12: PB12 on

    ++toggle_count;
    uart_puts("PC13 off, PB12 on\r\n");
    delay_ms(blink_period_ms);
  }
}
