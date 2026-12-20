#ifndef _CST816X_H_
#define _CST816X_H_

#include "esp_log.h"
#include "esp_err.h"
#include "driver/i2c.h"
#include "i2c_device.h"
#include <driver/i2c_master.h>
#include <sys/time.h>
#include <array>

#define ES8311_VOL_MIN 0
#define ES8311_VOL_MAX 100

enum class TouchEventType {
    SINGLE_CLICK,    // Define the SINGLE_CLICK state.
    DOUBLE_CLICK,    // Define the DOUBLE_CLICK state.
    LONG_PRESS_START,// Define the LONG_PRESS_START state.
    LONG_PRESS_END   // Define the LONG_PRESS_END state.
};

struct TouchEvent {
    TouchEventType type;  
    int x;                
    int y;               
};

class Cst816x : public I2cDevice {
private:
    struct TouchPoint_t {
        int num = 0; 
        int x = -1;   
        int y = -1;   
    };

    struct TouchThresholdConfig {
        int x;                          // Declare the x value.
        int y;                          // Declare the y value.
        int64_t single_click_thresh_us; // Declare the single click thresh us value.
        int64_t double_click_window_us; // Declare the double click window us value.
        int64_t long_press_thresh_us;   // Declare the long press thresh us value.
    };

    const TouchThresholdConfig DEFAULT_THRESHOLD = {
        .x = -1, .y = -1,                  
        .single_click_thresh_us = 120000,  // 150ms
        .double_click_window_us = 240000,  // 150ms
        .long_press_thresh_us = 4000000    // 4000ms
    };

    const std::array<TouchThresholdConfig, 3> TOUCH_THRESHOLD_TABLE = {
        {
            {20, 600, 200000, 240000, 2000000}, // Configure the bootbutton behavior.
            {40, 600, 200000, 240000, 4000000}, // bootbutton
            {60, 600, 200000, 240000, 2000000}  // Implement getThresholdConfig.
        }
    };

    const TouchThresholdConfig& getThresholdConfig(int x, int y);

    uint8_t* read_buffer_ = nullptr;  
    TouchPoint_t tp_;                 

    bool is_touching_ = false;              
    int64_t touch_start_time_ = 0;          // Set touch start time to 0.
    int64_t last_release_time_ = 0;         // Set last release time to 0.
    int click_count_ = 0;                   // Set click count to 0.
    bool long_press_started_ = false;       // Set long press started to false.

    bool is_volume_long_pressing_ = false;   // Set is volume long pressing to false.
    int volume_long_press_dir_ = 0;          // Set volume long press dir to 0.
    int64_t last_volume_adjust_time_ = 0;    // Set last volume adjust time to 0.
    const int64_t VOL_ADJ_INTERVAL_US = 200000; // Set VOL ADJ INTERVAL US to 200000.
    const int VOL_ADJ_STEP = 5;                // Set VOL ADJ STEP to 5.

    int64_t getCurrentTimeUs();

public:
    Cst816x(i2c_master_bus_handle_t i2c_bus, uint8_t addr);
    ~Cst816x();

    void InitCst816d();
    void UpdateTouchPoint();
    void resetTouchCounters();
    static void touchpad_daemon(void* param);
    
    const TouchPoint_t& GetTouchPoint() { return tp_; }
};

#endif