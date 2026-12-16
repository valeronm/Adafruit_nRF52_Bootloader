#include "hw.h"

#include <string.h>

#include "nrf.h"

#include "crc32.h"

#define PINNUM(port, pin) ((port) * 32 + (pin))
#include "board.h"

#define WATCHDOG_SECONDS 8u
#define TRIES            3
// HFINT, which runs the core after any reset.
#define CORE_CLOCK_HZ    64000000u

static uint32_t blink_every_calls;
static uint32_t progress_calls;

static void led(bool on) {
  if (on == (LED_STATE_ON == 1)) {
    NRF_P0->OUTSET = 1u << LED_PRIMARY_PIN;
  } else {
    NRF_P0->OUTCLR = 1u << LED_PRIMARY_PIN;
  }
}

void hw_feed(void) {
  for (uint32_t i = 0; i < 8; i++) {
    if (NRF_WDT->RREN & (1u << i)) {
      NRF_WDT->RR[i] = WDT_RR_RR_Reload;
    }
  }
}

void hw_init(uint32_t blink_every) {
  blink_every_calls = blink_every;
  led(false);
  NRF_P0->PIN_CNF[LED_PRIMARY_PIN] = GPIO_PIN_CNF_DIR_Output << GPIO_PIN_CNF_DIR_Pos;
  // A watchdog left running across a soft reset keeps its settings and can only be fed.
  if (!(NRF_WDT->RUNSTATUS & WDT_RUNSTATUS_RUNSTATUS_Msk)) {
    NRF_WDT->CONFIG = (WDT_CONFIG_HALT_Pause << WDT_CONFIG_HALT_Pos) | (WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos);
    NRF_WDT->CRV = WATCHDOG_SECONDS * 32768u - 1u;
    NRF_WDT->RREN = WDT_RREN_RR0_Msk;
    NRF_WDT->TASKS_START = 1;
  }
  hw_feed();
}

void hw_progress(void) {
  hw_feed();
  if (++progress_calls % blink_every_calls == 0) {
    led((progress_calls / blink_every_calls) & 1u);
  }
}

static void delay_ms(uint32_t ms, bool feed) {
  SysTick->LOAD = CORE_CLOCK_HZ / 1000u - 1u;
  SysTick->VAL = 0;
  SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
  while (ms--) {
    while (!(SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk)) {
    }
    if (feed) {
      hw_feed();
    }
  }
  SysTick->CTRL = 0;
}

void hw_fail(bool hold) {
  for (;;) {
    for (int blink = 0; blink < 3; blink++) {
      led(true);
      delay_ms(100, hold);
      led(false);
      delay_ms(100, hold);
    }
    delay_ms(700, hold);
  }
}

void hw_halt(void) {
  led(true);
  for (;;) {
  }
}

void hw_reboot(void) {
  NVIC_SystemReset();
  for (;;) {
  }
}

void hw_step_done(void) {
#if STEPPING
  hw_halt();
#endif
}

uint32_t region_crc(uint32_t addr, uint32_t len) {
  uint32_t crc = 0;
  for (uint32_t off = 0; off < len; off += PAGE_SIZE) {
    uint32_t n = len - off < PAGE_SIZE ? len - off : PAGE_SIZE;
    crc = crc32_update(crc, (const uint8_t *) (addr + off), n);
    hw_progress();
  }
  return crc;
}

bool region_blank(uint32_t addr, uint32_t len) {
  for (uint32_t off = 0; off < len; off += 4) {
    if (*(const volatile uint32_t *) (addr + off) != 0xFFFFFFFFu) {
      return false;
    }
  }
  return true;
}

static void nvmc_wait(void) {
  while (NRF_NVMC->READY == NVMC_READY_READY_Busy) {
  }
}

static void nvmc_mode(uint32_t wen) {
  NRF_NVMC->CONFIG = wen << NVMC_CONFIG_WEN_Pos;
  nvmc_wait();
}

static void flash_erase_page(uint32_t page) {
  nvmc_mode(NVMC_CONFIG_WEN_Een);
  NRF_NVMC->ERASEPAGE = page;
  nvmc_wait();
  nvmc_mode(NVMC_CONFIG_WEN_Ren);
}


static void flash_write_page(uint32_t dst, const uint8_t *src, uint32_t len) {
  nvmc_mode(NVMC_CONFIG_WEN_Wen);
  for (uint32_t off = 0; off < len; off += 4) {
    uint32_t word;
    memcpy(&word, src + off, 4);
    *(volatile uint32_t *) (dst + off) = word;
    nvmc_wait();
  }
  nvmc_mode(NVMC_CONFIG_WEN_Ren);
}

void flash_write_word(uint32_t addr, uint32_t value) {
  flash_write_page(addr, (const uint8_t *) &value, 4);
}

bool flash_copy(uint32_t dst, const uint8_t *src, uint32_t len, uint32_t crc) {
  for (int attempt = 0; attempt < TRIES; attempt++) {
    for (uint32_t off = 0; off < len; off += PAGE_SIZE) {
      uint32_t n = len - off < PAGE_SIZE ? len - off : PAGE_SIZE;
      if (memcmp((const void *) (dst + off), src + off, n) != 0) {
        flash_erase_page(dst + off);
        flash_write_page(dst + off, src + off, n);
      }
      hw_progress();
    }
    if (region_crc(dst, len) == crc) {
      return true;
    }
  }
  return false;
}

bool flash_erase_blank(uint32_t page) {
  for (int attempt = 0; attempt < TRIES; attempt++) {
    flash_erase_page(page);
    hw_progress();
    if (region_blank(page, PAGE_SIZE)) {
      return true;
    }
  }
  return false;
}

void uicr_erase(void) {
  nvmc_mode(NVMC_CONFIG_WEN_Een);
  NRF_NVMC->ERASEUICR = NVMC_ERASEUICR_ERASEUICR_Erase;
  nvmc_wait();
  nvmc_mode(NVMC_CONFIG_WEN_Ren);
}

bool uicr_write(volatile uint32_t *word, uint32_t value) {
  flash_write_word((uint32_t) word, value);
  return *word == value;
}
