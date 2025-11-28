#include "wifi_board.h"
#include "codecs/no_audio_codec.h"
#include "display/lcd_display.h"
#include "system_reset.h"
#include "application.h"
#include "button.h"
#include "config.h"
#include "power_save_timer.h"
#include "mcp_server.h"
// #include "led/single_led.h"
#include "power_manager.h"
#include "assets/lang_config.h"
// #include "led/circular_strip.h"
// #include "smart_screen.h"
// #include "touch_button.h"
// #include "touch_sensor_lowlevel.h"
// #include "ecircular_strip.h"


#include <wifi_station.h>
#include <esp_log.h>
// #include <driver/i2c_master.h>
#include <esp_lcd_panel_vendor.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <driver/spi_common.h>

// 触摸阈值定义
#define LIGHT_TOUCH_THRESHOLD  (0.1)

#define TAG "Nova"

LV_FONT_DECLARE(font_puhui_20_4);
LV_FONT_DECLARE(font_awesome_20_4);

class nova_wifi : public WifiBoard {
private:
 
    Button power_button_;
    Button volume_up_button_;
    Button volume_down_button_;
    LcdDisplay *display_;
    PowerSaveTimer* power_save_timer_;
    PowerManager* power_manager_;

    // button_handle_t touch_btn_light_1_ = nullptr;

    void InitializePowerManager() {
        power_manager_ = new PowerManager(GPIO_NUM_2);
        power_manager_->OnChargingStatusChanged([this](bool is_charging) {
            if (is_charging) {
                power_save_timer_->SetEnabled(false);
            } else {
                power_save_timer_->SetEnabled(true);
            }
        });
    } 

    void InitializePowerSaveTimer() {
        power_save_timer_ = new PowerSaveTimer(-1, (60*10), (60*30));
        power_save_timer_->OnEnterSleepMode([this]() {
            ESP_LOGI(TAG, "Enabling sleep mode");
            display_->SetChatMessage("system", "");
            display_->SetEmotion("sleepy");
            GetBacklight()->SetBrightness(10);
        });
        power_save_timer_->OnExitSleepMode([this]() {
            display_->SetChatMessage("system", "");
            display_->SetEmotion("neutral");
            GetBacklight()->RestoreBrightness();
        });
        power_save_timer_->SetEnabled(true);
    }

    void InitializeSpi() {
        spi_bus_config_t buscfg = {};
        buscfg.mosi_io_num = DISPLAY_MOSI_PIN;
        buscfg.miso_io_num = GPIO_NUM_NC;
        buscfg.sclk_io_num = DISPLAY_CLK_PIN;
        buscfg.quadwp_io_num = GPIO_NUM_NC;
        buscfg.quadhd_io_num = GPIO_NUM_NC;
        buscfg.max_transfer_sz = DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(uint16_t);
        ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST, &buscfg, SPI_DMA_CH_AUTO));
    }

    void InitializeLcdDisplay() {
        esp_lcd_panel_io_handle_t panel_io = nullptr;
        esp_lcd_panel_handle_t panel = nullptr;
        // 液晶屏控制IO初始化
        ESP_LOGD(TAG, "Install panel IO");
        esp_lcd_panel_io_spi_config_t io_config = {};
        io_config.cs_gpio_num = DISPLAY_CS_PIN;
        io_config.dc_gpio_num = DISPLAY_DC_PIN;
        io_config.spi_mode = DISPLAY_SPI_MODE;
        io_config.pclk_hz = 40 * 1000 * 1000;
        io_config.trans_queue_depth = 10;
        io_config.lcd_cmd_bits = 8;
        io_config.lcd_param_bits = 8;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI3_HOST, &io_config, &panel_io));

        // 初始化液晶屏驱动芯片
        ESP_LOGD(TAG, "Install LCD driver");
        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.reset_gpio_num = DISPLAY_RST_PIN;
        panel_config.rgb_ele_order = DISPLAY_RGB_ORDER;
        panel_config.bits_per_pixel = 16;

        ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(panel_io, &panel_config, &panel));
        ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel, DISPLAY_INVERT_COLOR));
        ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel, DISPLAY_SWAP_XY));
        ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y));

//         display_ = new CustomLcdDisplay(panel_io, panel,
//                                     DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY,
//                                     {
//                                         .text_font = &font_puhui_20_4,
//                                         .icon_font = &font_awesome_20_4,
// #if CONFIG_USE_WECHAT_MESSAGE_STYLE
//                                         .emoji_font = font_emoji_32_init(),
// #else
//                                         .emoji_font = DISPLAY_HEIGHT >= 240 ? font_emoji_64_init() : font_emoji_32_init(),
// #endif
//                                     });

        display_ = new SpiLcdDisplay(panel_io, panel,
                                DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY
                                );
    }

    void InitializeButtons() {
        power_button_.OnClick([this]() {
            ESP_LOGI(TAG, "%s %d",__FUNCTION__,__LINE__);
            power_save_timer_->WakeUp();
            Application::GetInstance().ToggleChatState();
        });

        volume_up_button_.OnClick([this]() {
            auto codec = GetAudioCodec();
            auto volume = codec->output_volume() + 10;
            if (volume > 100) {
                volume = 100;
            }
            codec->SetOutputVolume(volume);
            GetDisplay()->ShowNotification(Lang::Strings::VOLUME + std::to_string(volume));
        });

    // volume_up_button_.OnLongPress([this]() {
    //     power_save_timer_->WakeUp();
    //     auto& app = Application::GetInstance();
    //     if (app.GetDeviceState() != kDeviceStateIdle){

    //     }else{
    //         // 获取当前运行的应用
    //         AppBase* current_app = display_->GetCurrentApp();
    //         if (current_app != nullptr) {
    //             ESP_LOGI(TAG, "当前应用: %s", current_app->GetName());
    //             // 这里可以对当前应用进行其他操作
    //             current_app->OnLongPress(BUTTON_RIGHT_ID);
    //         }
    //     }
    // });

    // volume_up_button_.OnDoubleClick([this]() {
    //     power_save_timer_->WakeUp();
    //     auto& app = Application::GetInstance();
    //     if (app.GetDeviceState() != kDeviceStateIdle){

    //     }else{
    //         // 获取当前运行的应用
    //         AppBase* current_app = display_->GetCurrentApp();
    //         if (current_app != nullptr) {
    //             // 这里可以对当前应用进行其他操作
    //             current_app->OnDoubleClick(BUTTON_RIGHT_ID);
    //         }
    //     }
    // });

        volume_down_button_.OnClick([this]() {
            auto codec = GetAudioCodec();
            auto volume = codec->output_volume() - 10;
            if (volume < 0) {
                volume = 0;
            }
            codec->SetOutputVolume(volume);
            GetDisplay()->ShowNotification(Lang::Strings::VOLUME + std::to_string(volume));
        });

    // volume_down_button_.OnLongPress([this]() {
    //     power_save_timer_->WakeUp();
    //     auto& app = Application::GetInstance();
    //     if (app.GetDeviceState() != kDeviceStateIdle){

    //     }else{
    //         // 获取当前运行的应用
    //         AppBase* current_app = display_->GetCurrentApp();
    //         if (current_app != nullptr) {
    //             ESP_LOGI(TAG, "当前应用: %s", current_app->GetName());
    //             // 这里可以对当前应用进行其他操作
    //             current_app->OnLongPress(BUTTON_LEFT_ID);
    //         }
    //     }
    // });


    // volume_down_button_.OnDoubleClick([this]() {
    //     power_save_timer_->WakeUp();
    //     auto& app = Application::GetInstance();
    //     if (app.GetDeviceState() != kDeviceStateIdle){

    //     }else{
    //         // 获取当前运行的应用
    //         AppBase* current_app = display_->GetCurrentApp();
    //         if (current_app != nullptr) {
    //             // 这里可以对当前应用进行其他操作
    //             current_app->OnDoubleClick(BUTTON_LEFT_ID);
    //         }
    //     }
    // });

    }

    void InitializeTools()
    {
        // static LampController lamp(BUILTIN_LED_GPIO);
        // 可扩展工具初始化
        auto& mcp_server = McpServer::GetInstance();

        ESP_LOGI(TAG, "开始注册MCP工具...");
                // 系统工具
        mcp_server.AddTool("self.system.control", 
                            "开关阀门", // "reboot or restart system", 
                            PropertyList(),
                            [this](const PropertyList& properties) -> ReturnValue {
                                auto& application = Application::GetInstance();
                                application.Reboot();
                                return true;
                            });
    }


public:
    nova_wifi() :
        power_button_(POWER_BUTTON_GPIO),
        volume_up_button_(VOLUME_UP_BUTTON_GPIO),
        volume_down_button_(VOLUME_DOWN_BUTTON_GPIO){
        InitializePowerSaveTimer() ;
        InitializePowerManager(); 
        InitializeSpi();
        InitializeLcdDisplay();
        InitializeButtons();
        InitializeTools();
        // InitializeTouchButtons();
        if (DISPLAY_BACKLIGHT_PIN != GPIO_NUM_NC) {
            GetBacklight()->RestoreBrightness();
        }
        
    }

    // virtual Led* GetLed() override {
    //     static eCircularStrip led(BUILTIN_LED_GPIO,12);
    //     return &led;
    // }

    virtual AudioCodec* GetAudioCodec() override {
#if CONFIG_AUDIO_ENABLE_STEREO
        static NoAudioCodecSimplex audio_codec(AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
                                               AUDIO_I2S_SPK_GPIO_BCLK, AUDIO_I2S_SPK_GPIO_LRCK,
                                               AUDIO_I2S_SPK_GPIO_DOUT, I2S_STD_SLOT_BOTH,
                                               AUDIO_I2S_MIC_GPIO_SCK, AUDIO_I2S_MIC_GPIO_WS,
                                               AUDIO_I2S_MIC_GPIO_DIN, I2S_STD_SLOT_LEFT);                         
#else
        static NoAudioCodecSimplex audio_codec(AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
                                               AUDIO_I2S_SPK_GPIO_BCLK, AUDIO_I2S_SPK_GPIO_LRCK,
                                               AUDIO_I2S_SPK_GPIO_DOUT, AUDIO_I2S_MIC_GPIO_SCK,
                                               AUDIO_I2S_MIC_GPIO_WS, AUDIO_I2S_MIC_GPIO_DIN);
#endif
        return &audio_codec;
    }

    virtual Display* GetDisplay() override {
        return display_;
    }

    virtual Backlight* GetBacklight() override {
        if (DISPLAY_BACKLIGHT_PIN != GPIO_NUM_NC) {
            static PwmBacklight backlight(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_OUTPUT_INVERT);
            return &backlight;
        }
        return nullptr;
    }

    virtual bool GetBatteryLevel(int& level, bool& charging, bool& discharging) override {
        static bool last_discharging = false;
        charging = power_manager_->IsCharging();
        discharging = power_manager_->IsDischarging();
        if (discharging != last_discharging) {
            power_save_timer_->SetEnabled(discharging);
            last_discharging = discharging;
        }
        level = power_manager_->GetBatteryLevel();
        return true;
    }
};

DECLARE_BOARD(nova_wifi);

