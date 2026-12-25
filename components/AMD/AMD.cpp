#include "esphome/core/log.h"
#include "AMD.h"
#include "../PHCController/PHCController.h"

namespace esphome
{
    namespace AMD_binary
    {

        static const char *TAG = "AMD";

        void AMD::setup()
        {
        }

        void AMD::loop()
        {
            if (get_state() == target_state || controller->has_pending_command(this))
                return;

            if (!commanded_)
            {
                // Outputs keep their state while the controller reboots, so accept what the module reports
                target_state = get_state();
                return;
            }

            // The module reports something else than requested, try to restore the requested state
            controller->enqueue_command(this, target_state);
        }

        void AMD::write_state(bool state)
        {
            commanded_ = true;
            target_state = state;
            // We don't publish the state here, we wait for the answer and use the callback to make sure the output acutally switched
            controller->enqueue_command(this, state);
        }

        void AMD::command_failed()
        {
            // Device cannot be reached, fall back to the last known state
            ESP_LOGW(TAG, "Device not responding! Is the device connected to the bus? (DIP: %i)", address);
            target_state = get_state();
            publish_state(get_state());
        }

        void AMD::send_state(bool state, bool new_message)
        {
            // Modules ignore messages with an unchanged toggle bit (retransmits), so only flip it for new messages
            if (new_message)
                toggle_map->flip_toggle(this);

            // 3 MSBits determine the channel, lower 5 bits are for functionality
            uint8_t function = (channel << 5) | (state ? 0x02 : 0x03);

            uint8_t message[5] = {static_cast<uint8_t>(AMD_MODULE_ADDRESS | address), static_cast<uint8_t>((toggle_map->get_toggle(this) ? 0x80 : 0x00) | 0x01), function, 0x00, 0x00};
            short crc = util::PHC_CRC(message, 3);

            message[3] = static_cast<uint8_t>(crc & 0xFF);
            message[4] = static_cast<uint8_t>((crc & 0xFF00) >> 8);

            write_array(message, 5, true);
        }

        void AMD::dump_config()
        {
            ESP_LOGCONFIG(TAG, "AMD DIP-ID: %u\t Channel: %u", address, channel);
        }

    } // namespace AMD_binary
} // namespace esphome