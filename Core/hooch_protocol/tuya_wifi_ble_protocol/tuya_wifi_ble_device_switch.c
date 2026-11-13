#include "hooch_protocol_config.h"

#if HOOCH_PROTOCOL_ENABLE_TUYA_WIFI_BLE

/*
 * Tuya Wi-Fi/BLE DP Dispatch — Switch (DP 24~29 / 开关1~6)
 */
#include "tuya_wifi_ble_device_switch.h"
#include "protocol_ty_wifi_ble.h"
#include "mcu_api_ty_wifi_ble.h"
#include "hooch_key_status.h"

#include <string.h>

uint8_t tuya_wifi_ble_dp_dispatch_switch(uint8_t dp_id,
                                         const uint8_t *dp_data,
                                         uint16_t dp_len)
{
    HOOCH_PROTOCOL_KeyStatusKey_t key;

    switch (dp_id) {
    case DPID_SWITCH_1: key = HOOCH_PROTOCOL_KEY_STATUS_KEY_1; break;
    case DPID_SWITCH_2: key = HOOCH_PROTOCOL_KEY_STATUS_KEY_2; break;
    case DPID_SWITCH_3: key = HOOCH_PROTOCOL_KEY_STATUS_KEY_3; break;
    case DPID_SWITCH_4: key = HOOCH_PROTOCOL_KEY_STATUS_KEY_4; break;
    case DPID_SWITCH_5: key = HOOCH_PROTOCOL_KEY_STATUS_KEY_5; break;
    case DPID_SWITCH_6: key = HOOCH_PROTOCOL_KEY_STATUS_KEY_6; break;
    default: return 0U;
    }

    HOOCH_PROTOCOL_KeyStatusFrame_t frame;
    (void)memset(&frame, 0, sizeof(frame));
    frame.key = key;
    frame.state = mcu_get_dp_download_bool(dp_data, dp_len)
        ? HOOCH_PROTOCOL_KEY_STATUS_STATE_ON
        : HOOCH_PROTOCOL_KEY_STATUS_STATE_OFF;
    frame.control_item = HOOCH_PROTOCOL_KEY_STATUS_CONTROL_ITEM_STATE;
    frame.source = HOOCH_PROTOCOL_SOURCE_TUYA;
    HOOCH_PROTOCOL_KeyStatus_DispatchFrame(&frame);

    return 1U;
}

#endif /* HOOCH_PROTOCOL_ENABLE_TUYA_WIFI_BLE */
