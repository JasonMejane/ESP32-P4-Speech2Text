// SPDX-License-Identifier: Apache-2.0
// Speech2Text firmware: the drivers, the recogniser chosen in menuconfig (the Model, or the step 2 stand-in), and the
// dictation task. Logs and the debug console on the board's own USB-C.
#include "dictation_app.hpp"
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#include "esp_journal.hpp"
#include "esp_log.h"
#include "sdkconfig.h"
#include "status_led.hpp"
#include "text_typer.hpp"
#include "usb_keyboard.hpp"
#if CONFIG_SPEECH2TEXT_STAND_IN_RECOGNISER
#include "stand_in_recogniser.hpp"
#else
#include "asr_recogniser.hpp"
#include "asr_service.hpp"
#include "asr_setup.hpp"
#include "transcript.hpp"
#endif

namespace {

#if CONFIG_SPEECH2TEXT_STAND_IN_RECOGNISER
const char *TAG = "app";

dictation::Recogniser &prepare_recogniser(TextSink &typer)
{
    ESP_LOGI(TAG, "stand-in recogniser: no Model, no microphone");
    static dictation::StandInRecogniser recogniser(typer, 0);
    return recogniser;
}

void run_recogniser() {} // app_main returns; the dictation task goes on
#else
dictation::Recogniser &prepare_recogniser(TextSink &typer)
{
    configure_asr();
    transcript::init(); // before the dictation task reads it
    static AsrRecogniser recogniser(typer);
    return recogniser;
}

void run_recogniser() { asr::run(); } // never returns: the service runs on the main task, for its 32 KB stack
#endif

void start_console()
{
    usb_serial_jtag_driver_config_t config = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&config));
    usb_serial_jtag_vfs_use_driver(); // printf through the driver too, not straight to the FIFO
}

} // namespace

extern "C" void app_main(void)
{
    static UsbKeyboard usb;
    static StatusLed led;
    if (!usb.start() || !led.start())
        return;
    start_console();
    static keyboard::TextTyper typer(keyboard::cms_layout(), usb);
    static EspJournal journal;
    static DictationApp app(usb, led, typer, prepare_recogniser(typer), journal);
    app.start_task();
    run_recogniser();
}
