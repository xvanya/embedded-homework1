
#pragma once
#include "policies.hpp"
#include "stm32f103.hpp"

template <typename Policy>
class NumberReader {
 public:
  using Return = typename Policy::result_type;

  [[nodiscard]] static Return read(unsigned max_polls) {
    using namespace stm32f103;

    std::uint16_t number = 0;
    bool has_digit = false;

    while (true) {
      bool received = false;
      std::uint8_t byte = 0;

      for (unsigned i = 0; i < max_polls; ++i) {
        const std::uint32_t status = usart1::Sr::read();

        if (status & usart1::sr_ore) {
          (void)usart1::Dr::read();
          return Policy::failure(Error::overrun);
        }

        if (status & usart1::sr_rxne) {
          byte = static_cast<std::uint8_t>(usart1::Dr::read());
          received = true;
          break;
        }
      }

      if (!received) {
        return Policy::failure(Error::timeout);
      }

      if (byte == '\n' || byte == '\r') {
        if (!has_digit) {
          return Policy::failure(Error::empty);
        }

        return Policy::success(
            static_cast<std::uint8_t>(number));
      }

      if (byte < '0' || byte > '9') {
        return Policy::failure(Error::not_a_digit);
      }

      number = number * 10 + (byte - '0');
      has_digit = true;

      if (number > 255) {
        return Policy::failure(Error::overflow);
      }
    }
  }
};
