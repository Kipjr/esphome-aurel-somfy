import json
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import automation, pins
from esphome.components import sensor
from esphome.const import CONF_ID

AUTO_LOAD = ["sensor", "json"]
DOMAIN = "somfy_sniffer"
CONF_ENABLE_PIN = "enable_pin"
CONF_DATA_OUT_PIN = "data_out_pin"
CONF_DATA_IN_PIN = "data_in_pin"
CONF_TX_RX_PIN = "tx_rx_pin"
CONF_ADDRESS = "address"
CONF_CONTROL_CODE = "control_code"
CONF_ROLLING_CODE = "rolling_code"
CONF_COMMAND = "command"

somfy_ns = cg.esphome_ns.namespace(DOMAIN)
SomfySniffer = somfy_ns.class_("SomfySniffer", cg.Component)
SendCommandAction = somfy_ns.class_("SendCommandAction", automation.Action)

DEVICE_SCHEMA = cv.Schema({
    cv.Required("name"): cv.All(cv.string, cv.Length(min=1, max=31)),
    cv.Required("address"): cv.int_range(min=1, max=0xFFFFFF),
    cv.Optional("rolling_code", default=0): cv.int_range(min=0, max=0xFFFF),
    cv.Optional("key", default=0xA7): cv.int_range(min=0, max=0xFF),
    cv.Optional("enabled", default=True): cv.boolean,
})
SIGNAL_SCHEMA = cv.Schema({
    cv.Optional("min_pulse_us", default=100): cv.int_range(min=1, max=120000),
    cv.Optional("max_pulse_us", default=120000): cv.int_range(min=1, max=1000000),
    cv.Optional("timing_tolerance", default=25): cv.int_range(min=1, max=100),
    cv.Optional("repeat_window_ms", default=120): cv.int_range(min=1, max=5000),
})
PROTOCOLS_SCHEMA = cv.Schema({
    cv.Optional("somfy_rts", default={}): cv.Schema({
        cv.Optional("enabled", default=True): cv.boolean,
    }),
})
STORAGE_SCHEMA = cv.Schema({
    cv.Optional("nvs", default=True): cv.boolean,
    cv.Optional("json_export", default=True): cv.boolean,
})
DEBUG_SCHEMA = cv.Schema({
    cv.Optional("raw_rf", default=False): cv.boolean,
    cv.Optional("pulse_timing", default=False): cv.boolean,
    cv.Optional("decoded_frames", default=True): cv.boolean,
    cv.Optional("checksum_failures", default=False): cv.boolean,
    cv.Optional("filter_statistics", default=False): cv.boolean,
})

CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(SomfySniffer),
    cv.Required(CONF_ENABLE_PIN): pins.gpio_output_pin_schema,
    cv.Required(CONF_DATA_OUT_PIN): pins.internal_gpio_input_pin_schema,
    cv.Required(CONF_DATA_IN_PIN): pins.gpio_output_pin_schema,
    cv.Required(CONF_TX_RX_PIN): pins.gpio_output_pin_schema,
    cv.Required(CONF_ADDRESS): sensor.sensor_schema(accuracy_decimals=0),
    cv.Required(CONF_CONTROL_CODE): sensor.sensor_schema(accuracy_decimals=0),
    cv.Required(CONF_ROLLING_CODE): sensor.sensor_schema(accuracy_decimals=0),
    cv.Optional("frequency", default=433420000): cv.int_range(min=300000000, max=928000000),
    cv.Optional("receive_enabled", default=True): cv.boolean,
    cv.Optional("transmit_enabled", default=False): cv.boolean,
    cv.Optional("signal", default={}): SIGNAL_SCHEMA,
    cv.Optional("protocols", default={}): PROTOCOLS_SCHEMA,
    cv.Optional("devices", default=[]): cv.ensure_list(DEVICE_SCHEMA),
    cv.Optional("storage", default={}): STORAGE_SCHEMA,
    cv.Optional("debug", default={}): DEBUG_SCHEMA,
}).extend(cv.COMPONENT_SCHEMA)

async def to_code(config):
    cg.add_global(cg.RawStatement('#include "esphome/components/somfy_sniffer/action.h"'))
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    for key, setter in (
        (CONF_ENABLE_PIN, var.set_enable_pin),
        (CONF_DATA_OUT_PIN, var.set_data_out_pin),
        (CONF_DATA_IN_PIN, var.set_data_in_pin),
        (CONF_TX_RX_PIN, var.set_tx_rx_pin),
    ):
        pin = await cg.gpio_pin_expression(config[key])
        cg.add(setter(pin))
    for key, setter in (
        (CONF_ADDRESS, var.set_address_sensor),
        (CONF_CONTROL_CODE, var.set_control_code_sensor),
        (CONF_ROLLING_CODE, var.set_rolling_code_sensor),
    ):
        entity = await sensor.new_sensor(config[key])
        cg.add(setter(entity))

    runtime_config = {
        "radio": {
            "frequency_hz": config["frequency"],
            "receive_enabled": config["receive_enabled"],
            "transmit_enabled": config["transmit_enabled"],
        },
        "signal": {
            "minimum_pulse_us": config["signal"]["min_pulse_us"],
            "maximum_pulse_us": config["signal"]["max_pulse_us"],
            "timing_tolerance_percent": config["signal"]["timing_tolerance"],
            "repeat_window_ms": config["signal"]["repeat_window_ms"],
        },
        "protocols": {"somfy_rts": {"enabled": config["protocols"]["somfy_rts"]["enabled"]}},
        "devices": config["devices"],
        "storage": config["storage"],
        "debug": config["debug"],
    }
    cg.add(var.set_json_config(json.dumps(runtime_config, separators=(",", ":"))))

@automation.register_action(
    "somfy_sniffer.send_command",
    SendCommandAction,
    cv.Schema({
        cv.GenerateID(): cv.use_id(SomfySniffer),
        cv.Required(CONF_ADDRESS): cv.templatable(cv.hex_uint32_t),
        cv.Required(CONF_COMMAND): cv.templatable(cv.int_range(min=0, max=15)),
    }),
    synchronous=True,
)
async def send_command_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    address = await cg.templatable(config[CONF_ADDRESS], args, cg.uint32)
    command = await cg.templatable(config[CONF_COMMAND], args, cg.uint8)
    cg.add(var.set_address(address))
    cg.add(var.set_command(command))
    return var
