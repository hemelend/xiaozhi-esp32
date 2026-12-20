#ifndef DUAL_NETWORK_BOARD_H
#define DUAL_NETWORK_BOARD_H

#include "board.h"
#include "wifi_board.h"
#include "ml307_board.h"
#include <memory>

//enum NetworkType
enum class NetworkType {
    WIFI,
    ML307
};

// Declare the DualNetworkBoard type.
class DualNetworkBoard : public Board {
private:
    // Declare the current board  value.
    std::unique_ptr<Board> current_board_;
    NetworkType network_type_ = NetworkType::ML307;  // Default to ML307

    // Declare the ml307 tx pin  value.
    gpio_num_t ml307_tx_pin_;
    gpio_num_t ml307_rx_pin_;
    gpio_num_t ml307_dtr_pin_;
    
    // Call LoadNetworkTypeFromSettings.
    NetworkType LoadNetworkTypeFromSettings(int32_t default_net_type);
    
    // Call SaveNetworkTypeToSettings.
    void SaveNetworkTypeToSettings(NetworkType type);

    // Call InitializeCurrentBoard.
    void InitializeCurrentBoard();
 
public:
    DualNetworkBoard(gpio_num_t ml307_tx_pin, gpio_num_t ml307_rx_pin, gpio_num_t ml307_dtr_pin = GPIO_NUM_NC, int32_t default_net_type = 1);
    virtual ~DualNetworkBoard() = default;
 
    // Call SwitchNetworkType.
    void SwitchNetworkType();
    
    // Call GetNetworkType.
    NetworkType GetNetworkType() const { return network_type_; }
    
    // Call GetCurrentBoard.
    Board& GetCurrentBoard() const { return *current_board_; }
    
    // Call GetBoardType.
    virtual std::string GetBoardType() override;
    virtual void StartNetwork() override;
    virtual void SetNetworkEventCallback(NetworkEventCallback callback) override;
    virtual NetworkInterface* GetNetwork() override;
    virtual const char* GetNetworkStateIcon() override;
    virtual void SetPowerSaveLevel(PowerSaveLevel level) override;
    virtual std::string GetBoardJson() override;
    virtual std::string GetDeviceStatusJson() override;
};

#endif // DUAL_NETWORK_BOARD_H