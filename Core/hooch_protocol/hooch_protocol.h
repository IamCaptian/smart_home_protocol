#ifndef HOOCH_PROTOCOL_H
#define HOOCH_PROTOCOL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hooch_protocol_common.h"

/* 协议模块裁剪开关（是否编译对应模块） */
#include "hooch_protocol_config.h"

/* 聚合 `Core/hooch_protocol` 目录下所有对外头文件 */
#include "hooch_air_conditioner.h"
#include "hooch_code_match_dispatch_dispatch.h"
#include "hooch_code_match_dispatch_report.h"
#include "hooch_curtain.h"
#include "hooch_dimmer_light.h"
#include "hooch_floor_heating.h"
#include "hooch_fresh_air.h"
#include "hooch_key_click_report.h"
#include "hooch_key_mode.h"
#include "hooch_key_name.h"
#include "hooch_key_status.h"
#include "hooch_page_adjust.h"
#include "hooch_relay.h"
#include "hooch_scene_dispatch.h"
#include "hooch_scene_key_name.h"
#include "hooch_scene_report.h"
#include "hooch_setting.h"
#include "hooch_setting_report.h"
#include "hooch_unsupported_attribute.h"
#include "hooch_wireless_panel_86box.h"

#ifdef __cplusplus
}
#endif

#endif /* HOOCH_PROTOCOL_H */
