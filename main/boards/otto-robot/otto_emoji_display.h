#pragma once

#include "display/lcd_display.h"

/**
 * @brief Otto robot GIF emoji display class
 * Inherits from SpiLcdDisplay and uses EmojiCollection to support GIF emojis
 */
class OttoEmojiDisplay : public SpiLcdDisplay {
   public:
    /* Call OttoEmojiDisplay. */
    OttoEmojiDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel, int width, int height, int offset_x, int offset_y, bool mirror_x, bool mirror_y, bool swap_xy);

    virtual ~OttoEmojiDisplay() = default;
    virtual void SetStatus(const char* status) override;
    virtual void SetPreviewImage(std::unique_ptr<LvglImage> image) override;
    virtual void SetupUI() override;
    void SetPreviewRotation(int rotation) { preview_rotation_ = rotation; }

   private:
    void InitializeOttoEmojis();
    void SetupPreviewImage();

    // Otto camera previews are mounted 270 degrees relative to LVGL's default
    // orientation. OV2640/OV3660 and GC2145 share the same preview path.
    int preview_rotation_ = 2700;
};