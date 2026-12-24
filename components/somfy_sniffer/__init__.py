import json
from pathlib import Path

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
CONF_JSON_CONFIG = "json_config"
CONF_COMMAND = "command"

# Read the repository JSON while ESPHome loads the external component.
# The resulting string is passed to code generation and compiled into firmware.
DEFAULT_JSON_CONFIG = json.loads(
    (Path(__file__).parent / "config" / "rflink.json").read_text(encoding="utf-8")
)

somfy_ns = cg.esphome_ns.namespace(DOMAIN)
SomfySniffer = somfy_ns.class_("SomfySniffer", cg.Component)
SendCommandAction = somfy_ns.class_("SendCommandAction", automation.Action)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(SomfySniffer),
        cv.Required(CONF_ENABLE_PIN): pins.gpio_output_pin_schema,
        cv.Required(CONF_DATA_OUT_PIN): pins.internal_gpio_input_pin_schema,
        cv.Required(CONF_DATA_IN_PIN): pins.gpio_output_pin_schema,
        cv.Required(CONF_TX_RX_PIN): pins.gpio_output_pin_schema,
        cv.Required(CONF_ADDRESS): sensor.sensor_schema(accuracy_decimals=0),
        cv.Required(CONF_CONTROL_CODE): sensor.sensor_schema(accuracy_decimals=0),
        cv.Required(CONF_ROLLING_CODE): sensor.sensor_schema(accuracy_decimals=0),
        cv.Optional(CONF_JSON_CONFIG, default=DEFAULT_JSON_CONFIG): cv.Any(cv.string, dict),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    cg.add_global(cg.RawStatement('#include "esphome/components/somfy_sniffer/action.h"'))
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    enable_pin = await cg.gpio_pin_expression(config[CONF_ENABLE_PIN])
    cg.add(var.set_enable_pin(enable_pin))
    data_out_pin = await cg.gpio_pin_expression(config[CONF_DATA_OUT_PIN])
    cg.add(var.set_data_out_pin(data_out_pin))
    data_in_pin = await cg.gpio_pin_expression(config[CONF_DATA_IN_PIN])
    cg.add(var.set_data_in_pin(data_in_pin))
    tx_rx_pin = await cg.gpio_pin_expression(config[CONF_TX_RX_PIN])
    cg.add(var.set_tx_rx_pin(tx_rx_pin))

    address_sensor = await sensor.new_sensor(config[CONF_ADDRESS])
    cg.add(var.set_address_sensor(address_sensor))
    control_sensor = await sensor.new_sensor(config[CONF_CONTROL_CODE])
    cg.add(var.set_control_code_sensor(control_sensor))
    rolling_sensor = await sensor.new_sensor(config[CONF_ROLLING_CODE])
    cg.add(var.set_rolling_code_sensor(rolling_sensor))

    json_config = config[CONF_JSON_CONFIG]
    if isinstance(json_config, dict):
        json_config = json.dumps(json_config, separators=(",", ":"))
    cg.add(var.set_json_config(json_config))


@automation.register_action(
    "somfy_sniffer.send_command",
    SendCommandAction,
    cv.Schema(
        {
            cv.GenerateID(): cv.use_id(SomfySniffer),
            cv.Required(CONF_ADDRESS): cv.templatable(cv.hex_uint32_t),
            cv.Required(CONF_COMMAND): cv.templatable(cv.int_range(min=0, max=15)),
        }
    ),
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
