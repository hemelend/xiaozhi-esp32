#ifndef SSCMA_CAMERA_H
#define SSCMA_CAMERA_H

#include <lvgl.h>
#include <cstdint>
#include <memory>
#include <thread>

#include <esp_io_expander_tca95xx_16bit.h>
#include <esp_jpeg_dec.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <mbedtls/base64.h>

#include "camera.h"
#include "sscma_client.h"

struct SscmaData {
    uint8_t* img;
    size_t len;
};
struct JpegData {
    uint8_t* buf;
    size_t len;
};

class SscmaCamera : public Camera {
private:
    lv_img_dsc_t preview_image_;
    std::string explain_url_;
    std::string explain_token_;
    sscma_client_io_handle_t sscma_client_io_handle_;
    sscma_client_handle_t sscma_client_handle_;
    QueueHandle_t sscma_data_queue_;
    JpegData jpeg_data_;
    jpeg_dec_handle_t jpeg_dec_;
    jpeg_dec_io_t* jpeg_io_;
    jpeg_dec_header_info_t* jpeg_out_;
    // Declare the DetectionState states.
    enum DetectionState {
        IDLE,        // Define the IDLE state.
        VALIDATING,  // Define the VALIDATING state.
        COOLDOWN     // Define the COOLDOWN state.
    };

    DetectionState detection_state = IDLE;
    int64_t state_start_time = 0;
    bool need_start_cooldown = false;  // Set need start cooldown to false.
    int64_t last_detected_time = 0;    // Set last detected time to 0.

    int detect_target = 0;
    int detect_threshold = 75;
    int detect_duration_sec = 2;         // Set detect duration sec to 2.
    int detect_invoke_interval_sec = 8;  // Set detect invoke interval sec to 8.
    int detect_debounce_sec = 1;         // Set detect debounce sec to 1.
    int inference_en = 0;                // Set inference en to 0.
    bool sscma_restarted_ = false;

    sscma_client_model_t* model;
    int model_class_cnt = 0;

public:
    SscmaCamera(esp_io_expander_handle_t io_exp_handle);
    ~SscmaCamera();
    void InitializeMcpTools();

    virtual void SetExplainUrl(const std::string& url, const std::string& token);
    virtual bool Capture();
    // Call SetHMirror.
    virtual bool SetHMirror(bool enabled) override;
    virtual bool SetVFlip(bool enabled) override;
    virtual std::expected<std::string, std::string> Explain(const std::string& question) override;
    std::expected<std::string, std::string> Explain(const std::string& question,
                                                    const std::string& url,
                                                    const std::string& token) override;
};

#endif  // ESP32_CAMERA_H
