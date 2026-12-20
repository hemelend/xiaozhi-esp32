#pragma once

#include "display/lcd_display.h"

/**
 * @brief Electron robot GIF emoji display class
 * Inherits from SpiLcdDisplay and uses EmojiCollection to support GIF emojis
 */
class ElectronEmojiDisplay : public SpiLcdDisplay {
   public:
    /* Call ElectronEmojiDisplay. */
    ElectronEmojiDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel, int width, int height, int offset_x, int offset_y, bool mirror_x, bool mirror_y, bool swap_xy);

    virtual ~ElectronEmojiDisplay() = default;
    virtual void SetStatus(const char* status) override;
    virtual void SetupUI() override;
};
