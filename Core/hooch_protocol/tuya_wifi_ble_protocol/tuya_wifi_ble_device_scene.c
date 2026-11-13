#include "hooch_protocol_config.h"

#if HOOCH_PROTOCOL_ENABLE_TUYA_WIFI_BLE

/*
 * Tuya Wi-Fi/BLE DP Dispatch — Scene (DP 1~16)
 */
#include "tuya_wifi_ble_device_scene.h"
#include "protocol_ty_wifi_ble.h"
#include "hooch_scene_dispatch.h"

uint8_t tuya_wifi_ble_dp_dispatch_scene(uint8_t dp_id,
                                        const uint8_t *dp_data,
                                        uint16_t dp_len)
{
    (void)dp_data;
    (void)dp_len;

    switch (dp_id) {
    case DPID_SCENE_1:  (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_1);  return 1U;
    case DPID_SCENE_2:  (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_2);  return 1U;
    case DPID_SCENE_3:  (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_3);  return 1U;
    case DPID_SCENE_4:  (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_4);  return 1U;
    case DPID_SCENE_5:  (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_5);  return 1U;
    case DPID_SCENE_6:  (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_6);  return 1U;
    case DPID_SCENE_7:  (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_7);  return 1U;
    case DPID_SCENE_8:  (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_8);  return 1U;
    case DPID_SCENE_9:  (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_9);  return 1U;
    case DPID_SCENE_10: (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_10); return 1U;
    case DPID_SCENE_11: (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_11); return 1U;
    case DPID_SCENE_12: (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_12); return 1U;
    case DPID_SCENE_13: (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_13); return 1U;
    case DPID_SCENE_14: (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_14); return 1U;
    case DPID_SCENE_15: (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_15); return 1U;
    case DPID_SCENE_16: (void)HOOCH_PROTOCOL_SceneDispatch_Send(HOOCH_PROTOCOL_SCENE_DISPATCH_SCENE_16); return 1U;
    default: break;
    }
    return 0U;
}

#endif /* HOOCH_PROTOCOL_ENABLE_TUYA_WIFI_BLE */
