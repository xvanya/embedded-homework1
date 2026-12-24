 // Заняття 3. Placement new і пул фіксованої місткості замість heap
#include <cassert>
#include <cstddef>
#include <new>
#include "blinker.hpp"
#include "static_pool.hpp"

using namespace stm32f103;

extern "C" void SystemInit() {}

// assert без printf і abort: рядок в UART і зупинка
extern "C" [[noreturn]] void __assert_func(const char *file, int line, const char *, const char *expr) {
  const char *name = file;
  for (const char *p = file; *p; ++p) {
    if (*p == '/' || *p == '\\') name = p + 1;
  }
  uart::puts("ASSERT ");
  uart::puts(name);
  uart::puts(":");
  uart::put_dec(static_cast<std::uint32_t>(line));
  uart::puts(": ");
  uart::puts(expr);
  uart::puts("\r\n");
  while (true) {}
}

static void delay_ms(std::uint32_t ms) {
  systick::Rvr::write(uart::core_hz / 1000u - 1u);
  systick::Cvr::write(0u);
  systick::Csr::write(systick::clk_core | systick::enable);
  while (ms != 0u) {
    if (systick::Csr::read() & systick::countflag) --ms;
  }
  systick::Csr::write(0u);
}

static void line(const char *name, const void *p) {
  uart::puts(name);
  uart::put_ptr(p);
  uart::puts("\r\n");
}

// Пул: три слоти в .bss
static StaticPool<Blinker, 3> blinkers;
//static StaticPool<Blinker, 0> test_pool;
static void print_stats(const char *name) 
{
  uart::puts(name);
  uart::puts(": used = ");
  uart::put_dec(blinkers.used());
  uart::puts(", high_water = ");
  uart::put_dec(blinkers.high_water());
  uart::puts("\r\n");
}

// 1. RAII: автоматичне звільнення слота при виході з функції
static bool flash_once(bool cancel) {
  PoolGuard<Blinker, 3> guard(blinkers, blinkers.create(gpiob_base, 15, 50));

  if (!guard) return false;
  if (cancel) return false;

  for (int i = 0; i < 100; ++i) {
    guard->tick();
    delay_ms(1);
  }
  return true;
}

static void guard_demo() 
{
  uart::puts("--- guard ---\r\n");
  print_stats("before");
  flash_once(false);
  print_stats("normal exit");
  flash_once(true);
  print_stats("early return");
}

// 2. Пул: три об'єкти з різними періодами
static void pool_demo() 
{
  uart::puts("--- three blinkers ---\r\n");
  line("pool object  ", &blinkers);
  uart::puts("sizeof(Blinker) = ");
  uart::put_dec(sizeof(Blinker));
  uart::puts(", sizeof(pool) = ");
  uart::put_dec(sizeof(blinkers));
  uart::puts("\r\n");

  Blinker *list[3] = {
    blinkers.create(gpioc_base, 13, 200),
    blinkers.create(gpiob_base, 12, 300),
    blinkers.create(gpiob_base, 14, 500)
  };

  print_stats("created");

  // Робота трьох світлодіодів протягом 3 секунд
  for (int i = 0; i < 3000; ++i) 
  {
    for (Blinker *b : list) 
    {
      b->tick();
    }
    delay_ms(1);
  }

  uart::puts("--- replace ---\r\n");

  blinkers.destroy(list[1]);                         // слот вільний
  list[1] = blinkers.create(gpiob_base, 15, 300);     // той самий слот, новий об'єкт

  print_stats("replaced");

  // Продовжуємо роботу ще 1 секунду
  for (int i = 0; i < 1000; ++i) 
  {
    for (Blinker *b : list) {
      b->tick();
    }
    delay_ms(1);
  }
  // 3. Вичерпання місткості як помилка програми
  uart::puts("--- exhaustion ---\r\n");
  Blinker *extra = blinkers.create(gpiob_base, 12, 300);
  assert(extra != nullptr && "Blinker pool exhausted");
}
int main() 
{
  Apb2Enr::set_bits(apb2::iopb | apb2::iopc);
  uart::init();
  uart::puts("main: start\r\n");
  guard_demo();
  pool_demo();
  uart::puts("main: done\r\n");   // сюди не дійдемо: зупинить assert
  while (true) {}
}
