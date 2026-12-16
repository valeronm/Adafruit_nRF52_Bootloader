#ifndef INSTALLER_HW_H
#define INSTALLER_HW_H

#include <stdbool.h>
#include <stdint.h>

#define PAGE_SIZE 0x1000u

void hw_init(uint32_t blink_every);
void hw_feed(void);
void hw_progress(void);
__attribute__((noreturn)) void hw_fail(bool hold);
__attribute__((noreturn)) void hw_halt(void);
__attribute__((noreturn)) void hw_reboot(void);
void hw_step_done(void);

uint32_t region_crc(uint32_t addr, uint32_t len);
bool region_blank(uint32_t addr, uint32_t len);
void flash_write_word(uint32_t addr, uint32_t value);
bool flash_copy(uint32_t dst, const uint8_t *src, uint32_t len, uint32_t crc);
bool flash_erase_blank(uint32_t page);
void uicr_erase(void);
bool uicr_write(volatile uint32_t *word, uint32_t value);

#endif
