// Заняття 4. Драйвер із політикою обробки помилок: std::optional або Result
#include <cassert>
#include "number_reader.hpp"
#include "uart.hpp"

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

using Led = GpioPin<gpioc_base, 13>;

// Скільки разів опитати регістр статусу, перш ніж здатися
constexpr unsigned poll_budget = 4'000'000u;

using Number = std::uint8_t;
using Policy = CountingPolicy<Number>;
using Reader = NumberReader<Policy>;
static_assert(sizeof(std::optional<Number>) == 2);
static_assert(sizeof(Result<Number, Error>) == 2);

static const char *text(Error e) 
{
  switch (e) 
  {
    case Error::timeout:     return "timeout";
    case Error::overrun:     return "overrun";
    case Error::not_a_digit: return "not a digit";
    case Error::overflow:    return "overflow";
    case Error::empty:       return "empty";
  }
  return "?";
}

// Викликач мусить розібрати обидва випадки: значення без перевірки не дістати
static void report(std::optional<Number> r) {
  if (r) {
    uart::puts("number ");
    uart::put_dec(*r);
  } else {
    uart::puts("no number");          // чому — невідомо
  }
  uart::puts("\r\n");
}

static void report(Result<Number, Error> r) {
  if (r) {
    uart::puts("number ");
    uart::put_dec(r.value());
  } else {
    uart::puts("error: ");
    uart::puts(text(r.error()));
  }
  uart::puts("\r\n");
}
template <typename P>
static void report_stats() 
{
  uart::puts("stats: ok ");
  uart::put_dec(P::successes);
  uart::puts(", timeout ");
  uart::put_dec(P::timeouts);
  uart::puts(", overrun ");
  uart::put_dec(P::overruns);
  uart::puts(", not a digit ");
  uart::put_dec(P::not_a_digits);
  uart::puts(", overflow ");
  uart::put_dec(P::overflows);
  uart::puts(", empty ");
  uart::put_dec(P::empties);
  uart::puts("\r\n");
}
template <typename P>
static void update_stats(unsigned &readings) 
{
  if constexpr (std::is_same_v<P, CountingPolicy<Number>>) 
  {
    if (++readings == 5) 
    {
      report_stats<P>();
      readings = 0;
    }
  }
}

int main() {
  Apb2Enr::set_bits(apb2::iopc);
  Led::configure(PinMode::output_pp_2mhz);
  uart::init();
  uart::puts("main: start\r\n");

  uart::puts("sizeof optional = ");
  uart::put_dec(sizeof(std::optional<Number>));
  uart::puts(", Result = ");
  uart::put_dec(sizeof(Result<Number, Error>));
  uart::puts("\r\n");

    unsigned readings = 0;

  while (true) 
  {
    Led::toggle();                   // світлодіод блимає: програма не зависла
    report(Reader::read(poll_budget));
    update_stats<Policy>(readings);
  }
}
