#include <stddef.h>
#include <string.h>
#include <cstring>
#include <sys/unistd.h>
#include <sys/stat.h>
#include <algorithm>
#include "esp_vfs.h"
#include "sdmmc_cmd.h"
#include "driver/sdmmc_host.h"
#include "driver/gpio.h"
#include "sdmmc_cmd.h"
#include "esp_vfs_fat.h"

#include "sd_card.h"
#include "esp_log.h"

#define TAG "SdCard"

#define SD_CLK      GPIO_NUM_47
#define SD_CMD      GPIO_NUM_48
#define SD_D0       GPIO_NUM_21

SdCard::~SdCard()
{
    DeInit();
}


// Call Init.
bool SdCard::Init()
{
    if (mounted_) return true;


    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.slot = SDMMC_HOST_SLOT_0;                  // Set slot to SDMMC_HOST_SLOT_0.

    // Configure the host behavior.
    host.flags = (host.flags & ~(SDMMC_HOST_FLAG_4BIT | SDMMC_HOST_FLAG_8BIT))
               | SDMMC_HOST_FLAG_1BIT;
    host.max_freq_khz = SDMMC_FREQ_HIGHSPEED;   // Set max freq khz to SDMMC_FREQ_HIGHSPEED.

    // Set slot config to SDMMC_SLOT_CONFIG_DEFAULT().
    sdmmc_slot_config_t slot_config = SDMMC_SLOT_CONFIG_DEFAULT();
    slot_config.width = 1;

    // Configure the slot config behavior.
    slot_config.clk = SD_CLK;
    slot_config.cmd = SD_CMD;
    slot_config.d0  = SD_D0;
    slot_config.d1  = GPIO_NUM_NC;
    slot_config.d2  = GPIO_NUM_NC;
    slot_config.d3  = GPIO_NUM_NC;

    // Configure the slot config behavior.
    slot_config.cd = SDMMC_SLOT_NO_CD;
    slot_config.wp = SDMMC_SLOT_NO_WP;

    // Apply this block when enable internal pullup is configured.
    #if CONFIG_ENABLE_INTERNAL_PULLUP
    slot_config.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP; 
    #endif

    // Set mount config to {}.
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {};
    mount_config.format_if_mount_failed = false;
    mount_config.max_files = 8;
    mount_config.allocation_unit_size = 16 * 1024;
    sdmmc_card_t* card = nullptr;
    auto ret = esp_vfs_fat_sdmmc_mount(kMountPoint, &host, &slot_config, &mount_config, &card);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "TF 卡挂载失败: %s", esp_err_to_name(ret));
        card = nullptr;
        mounted_ = false;
        return false;
    }

    mounted_ = true;
    card_ = card;
    sdmmc_card_print_info(stdout, card_);
    ESP_LOGI(TAG, "TF 卡挂载成功，挂载点： %s", kMountPoint);

    return true;
}

// Call DeInit.
void SdCard::DeInit()
{
    if (!mounted_ || card_ == nullptr) return;

    auto ret = esp_vfs_fat_sdcard_unmount(kMountPoint, card_);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "TF 卡卸载失败: %s", esp_err_to_name(ret));
    }
    card_ = nullptr;
    mounted_ = false;
}

// Call FullPath.
std::string SdCard::FullPath(const std::string& path)
{
    const std::string root = kMountPoint;
    // Set under root to .
    // Set under root to .
    const bool under_root =
        path == root ||
        (path.size() > root.size() && path.compare(0, root.size(), root) == 0 &&
         path[root.size()] == '/');
    if (under_root) return path;

    std::string relative_path = path;
    while (!relative_path.empty() && relative_path.front() == '/') {
        relative_path.erase(relative_path.begin());
    }
    return std::string(kMountPoint) + "/" + relative_path;
}

// Call EnsureParentDir.
bool SdCard::EnsureParentDir(const std::string& path)
{
    size_t slash_pos = path.find_last_of('/');
    if (slash_pos == std::string::npos) return true;

    const std::string dir = path.substr(0, slash_pos);
    const size_t root_len = std::string(kMountPoint).size();
    if (dir.size() <= root_len) return true;

    // Repeat while the loop condition applies.
    for (size_t i = root_len + 1; i<= dir.size(); i++) {
        if (i != dir.size() && dir[i] != '/') continue;

        const std::string sub = dir.substr(0, i);
        if (mkdir(sub.c_str(), 0777) != 0 && errno != EEXIST) {
            ESP_LOGE(TAG, "创建目录 %s 失败, errno=%d", sub.c_str(), errno);
            return false;
        }
    }

    return true;
}

// Call ListDir.
// Call ListDir.
// Call ListDir.
// Call ListDir.
// Call ListDir.
// Call ListDir.
// Call ListDir.
bool SdCard::ListDir(const std::string& path, std::string& json,
                     size_t capacity, size_t& count, size_t index) const
{
    json = "[]";
    count = 0;

    if (!mounted_) {
        ESP_LOGW(TAG, "SD卡未挂载");
        return false;
    }
    if (capacity < 512) {
        ESP_LOGW(TAG, "缓冲区容量太小: %u (至少需要512)", (unsigned)capacity);
        return false;
    }

    const std::string full_path = FullPath(path);
    DIR* dir = opendir(full_path.c_str());
    if (dir == nullptr) {
        ESP_LOGW(TAG, "打开目录 %s 失败, errno=%d", full_path.c_str(), errno);
        return false;
    }

    size_t seen = 0;
    bool   more = false;
    json        = "[";

    while (auto* entry = readdir(dir)) {
        if (std::strcmp(entry->d_name, ".") == 0 ||
            std::strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        if (seen < index) { ++seen; continue; }

        // Set is dir to false.
        bool is_dir = false;
        if (entry->d_type == DT_DIR) {
            is_dir = true;
        } else if (entry->d_type == DT_REG) {
            is_dir = false;
        } else {
            const std::string child = full_path + "/" + entry->d_name;
            struct stat st = {};
            is_dir = (stat(child.c_str(), &st) == 0 && S_ISDIR(st.st_mode));
        }

        std::string item;
        if (count > 0) item += ',';
        item += '"';

        for (const char* p = entry->d_name; *p; ++p) {
            const unsigned char ch = static_cast<unsigned char>(*p);
            switch (ch) {
              case '"':  item += R"(\")"; break;
              case '\\': item += R"(\\)"; break;
              case '\n': item += R"(\n)"; break;
              case '\r': item += R"(\r)"; break;
              case '\t': item += R"(\t)"; break;
              case '\b': item += R"(\b)"; break;
              case '\f': item += R"(\f)"; break;
              default:
                if (ch < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", ch);
                    item += buf;
                } else {
                    item += static_cast<char>(ch);
                }
            }
        }
        if (is_dir) item += '/';
        item += '"';

        if (json.size() + item.size() + 1 > capacity) {
            more = true;
            break;
        }

        json += item;
        ++count;
        ++seen;
    }

    json += ']';
    closedir(dir);
    return more;
}


// Call Exists.
bool SdCard::Exists(const std::string& path) const
{
    if (!mounted_) return false;

    struct stat st = {};
    return stat(FullPath(path).c_str(), &st) == 0;
}

// Call Open.
// Call Open.
FILE* SdCard::Open(const std::string& path, const std::string& mode)
{
    if (!mounted_ || mode.empty()) return nullptr;

    const std::string full_path = FullPath(path);

    // Set fp to fopen(full_path.c_str(), mode.c_str()).
    FILE* fp = fopen(full_path.c_str(), mode.c_str());

    // Check this condition.
    // Check this condition.
    // Check this condition.
    // Check this condition.
    if (fp == nullptr && errno == ENOENT
        && mode.find_first_of("wa") != std::string::npos)
    {
        if (!EnsureParentDir(full_path)) {
            ESP_LOGE(TAG, "父目录创建失败: %s", full_path.c_str());
            return nullptr;
        }
        fp = fopen(full_path.c_str(), mode.c_str());
    }

    if (fp == nullptr) {
        ESP_LOGW(TAG, "打开文件 %s (mode=%s) 失败, errno=%d",
                 full_path.c_str(), mode.c_str(), errno);
    }
    return fp;
}

// Call Close.
bool SdCard::Close(FILE* file)
{
    return (file  == nullptr) ? false : (fclose(file) == 0);
}

// Call Read.
// Call Read.
// Call Read.
/// @param capacity buffersize
// Call Read.
// Call Read.
// Call Read.
// Call Read.
bool SdCard::Read(FILE* file, void* buffer,const size_t capacity, size_t& read_size)
{
    read_size = 0;

    if (file == nullptr || buffer == nullptr || capacity == 0) return false;

    read_size = fread(buffer, 1, capacity, file);

    if (ferror(file)) {
        ESP_LOGE(TAG, "读取文件失败, errno=%d", errno);
        read_size = 0;
        return false;
    }

    return true;
}

/// @brief Writefile
bool SdCard::Write(FILE* file, const void* buffer, const size_t capacity)
{
    if (file == nullptr || buffer == nullptr || capacity == 0) return false;

    const auto written = fwrite(buffer, 1, capacity, file);
    if (written != capacity) {
        ESP_LOGE(TAG, "写入文件失败, errno=%d", errno);
        return false;
    }

    return true;
}

// Call Mkdir.
// Call Mkdir.
bool SdCard::Mkdir(const std::string& path)
{
    if (!mounted_) {
        ESP_LOGE(TAG, "SD卡未挂载");
        return false;
    }

    std::string dir = FullPath(path);
    constexpr size_t mount_len = std::strlen(kMountPoint);   

    // Repeat while the loop condition applies.
    while (dir.size() > mount_len && dir.back() == '/') {
        dir.pop_back();
    }

    // Check this condition.
    if (dir.size() <= mount_len) {
        return true;
    }

    // Repeat while the loop condition applies.
    // Repeat while the loop condition applies.
    // pos=12 (logs after '/')→ mkdir /sdcard/logs
    // pos=17 (=size()) → mkdir /sdcard/logs/2024
    for (size_t pos = mount_len + 1; pos <= dir.size(); ++pos) {
        if (pos < dir.size() && dir[pos] != '/') {
            continue;
        }
        const std::string sub = dir.substr(0, pos);
        if (mkdir(sub.c_str(), 0777) != 0 && errno != EEXIST) {
            ESP_LOGE(TAG, "创建目录 %s 失败, errno=%d", sub.c_str(), errno);
            return false;
        }
    }

    return true;
}




