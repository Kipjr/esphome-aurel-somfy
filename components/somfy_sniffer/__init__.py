import json
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import automation, pins
from esphome.components import sensor
from esphome.const import CONF_ID

AUTO_LOAD = ["sensor", "json", "cover"]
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
SendGroupCommandAction = somfy_ns.class_("SendGroupCommandAction", automation.Action)
SetPositionAction = somfy_ns.class_("SetPositionAction", automation.Action)
SendFavouriteAction = somfy_ns.class_("SendFavouriteAction", automation.Action)
SetFavouritePositionAction = somfy_ns.class_("SetFavouritePositionAction", automation.Action)

DEVICE_SCHEMA = cv.Schema({
    cv.Required("name"): cv.All(cv.string, cv.Length(min=1, max=31)),
    cv.Required("address"): cv.int_range(min=1, max=0xFFFFFF),
    cv.Optional("rolling_code", default=0): cv.int_range(min=0, max=0xFFFF),
    cv.Optional("key", default=0xA7): cv.int_range(min=0, max=0xFF),
    cv.Optional("enabled", default=True): cv.boolean,
    cv.Optional("type", default="roller"): cv.one_of("roller", "venetian", "awning", "curtain", "garage", lower=True),
    cv.Optional("bit_length", default=56): cv.one_of(56, 80, int=True),
    cv.Optional("up_time_ms", default=10000): cv.int_range(min=1, max=300000),
    cv.Optional("down_time_ms", default=10000): cv.int_range(min=1, max=300000),
    cv.Optional("tilt_time_ms", default=7000): cv.int_range(min=1, max=120000),
    cv.Optional("favourite_position", default=-1.0): cv.float_range(min=-1.0, max=1.0),
    cv.Optional("linked_remotes", default=[]): cv.ensure_list(cv.int_range(min=1, max=0xFFFFFF)),
})
GROUP_SCHEMA = cv.Schema({
    cv.Required("name"): cv.All(cv.string, cv.Length(min=1, max=31)),
    cv.Required("address"): cv.int_range(min=1, max=0xFFFFFF),
    cv.Optional("key", default=0xA7): cv.int_range(min=0, max=0xFF),
    cv.Optional("rolling_code", default=0): cv.int_range(min=0, max=0xFFFF),
    cv.Optional("enabled", default=True): cv.boolean,
    cv.Required("members"): cv.All(cv.ensure_list(cv.int_range(min=1, max=0xFFFFFF)), cv.Length(min=1, max=16)),
})
SIGNAL_SCHEMA = cv.Schema({
    cv.Optional("min_pulse_us", default=100): cv.int_range(min=1, max=120000),
    cv.Optional("max_pulse_us", default=120000): cv.int_range(min=1, max=1000000),
    cv.Optional("timing_tolerance", default=25): cv.int_range(min=1, max=100),
    cv.Optional("repeat_window_ms", default=120): cv.int_range(min=1, max=5000),
})
PROTOCOLS_SCHEMA = cv.Schema({cv.Optional("somfy_rts", default={}): cv.Schema({cv.Optional("enabled", default=True): cv.boolean})})
STORAGE_SCHEMA = cv.Schema({cv.Optional("nvs", default=True): cv.boolean, cv.Optional("json_export", default=True): cv.boolean})
DEBUG_SCHEMA = cv.Schema({
    cv.Optional("raw_rf", default=False): cv.boolean, cv.Optional("pulse_timing", default=False): cv.boolean,
    cv.Optional("decoded_frames", default=True): cv.boolean, cv.Optional("checksum_failures", default=False): cv.boolean,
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
    cv.Optional("receive_enabled", default=True): cv.boolean, cv.Optional("transmit_enabled", default=False): cv.boolean,
    cv.Optional("signal", default={}): SIGNAL_SCHEMA, cv.Optional("protocols", default={}): PROTOCOLS_SCHEMA,
    cv.Optional("devices", default=[]): cv.ensure_list(DEVICE_SCHEMA), cv.Optional("groups", default=[]): cv.ensure_list(GROUP_SCHEMA),
    cv.Optional("storage", default={}): STORAGE_SCHEMA, cv.Optional("debug", default={}): DEBUG_SCHEMA,
}).extend(cv.COMPONENT_SCHEMA)

async def to_code(config):
    cg.add_global(cg.RawStatement('#include "esphome/components/somfy_sniffer/action.h"'))
    cg.add_global(cg.RawStatement('#include "esphome/components/somfy_sniffer/group_actions.h"'))
    var=cg.new_Pvariable(config[CONF_ID]); await cg.register_component(var,config)
    for key,setter in ((CONF_ENABLE_PIN,var.set_enable_pin),(CONF_DATA_OUT_PIN,var.set_data_out_pin),(CONF_DATA_IN_PIN,var.set_data_in_pin),(CONF_TX_RX_PIN,var.set_tx_rx_pin)):
        cg.add(setter(await cg.gpio_pin_expression(config[key])))
    for key,setter in ((CONF_ADDRESS,var.set_address_sensor),(CONF_CONTROL_CODE,var.set_control_code_sensor),(CONF_ROLLING_CODE,var.set_rolling_code_sensor)):
        cg.add(setter(await sensor.new_sensor(config[key])))
    types={"roller":0,"venetian":1,"awning":2,"curtain":3,"garage":4}; devices=[]
    for device in config["devices"]:
        item=dict(device); item["type"]=types[item["type"]]; devices.append(item)
    runtime={"radio":{"frequency_hz":config["frequency"],"receive_enabled":config["receive_enabled"],"transmit_enabled":config["transmit_enabled"]},
      "signal":{"minimum_pulse_us":config["signal"]["min_pulse_us"],"maximum_pulse_us":config["signal"]["max_pulse_us"],"timing_tolerance_percent":config["signal"]["timing_tolerance"],"repeat_window_ms":config["signal"]["repeat_window_ms"]},
      "protocols":{"somfy_rts":{"enabled":config["protocols"]["somfy_rts"]["enabled"]}},"devices":devices,"groups":config["groups"],"storage":config["storage"],"debug":config["debug"]}
    cg.add(var.set_json_config(json.dumps(runtime,separators=(",",":"))))

def _register_address_action(name, cls, method):
    @automation.register_action(name, cls, cv.Schema({
        cv.GenerateID(): cv.use_id(SomfySniffer),
        cv.Required(CONF_ADDRESS): cv.templatable(cv.int_range(min=1,max=0xFFFFFF)),
    }), synchronous=True)
    async def to_code_(config, action_id, template_arg, args):
        var=cg.new_Pvariable(action_id,template_arg); await cg.register_parented(var,config[CONF_ID])
        cg.add(var.set_address(await cg.templatable(config[CONF_ADDRESS],args,cg.uint32)))
        return var
    return to_code_

@automation.register_action("somfy_sniffer.send_command",SendCommandAction,cv.Schema({
    cv.GenerateID():cv.use_id(SomfySniffer),cv.Required(CONF_ADDRESS):cv.templatable(cv.int_range(min=1,max=0xFFFFFF)),
    cv.Required(CONF_COMMAND):cv.templatable(cv.int_range(min=1,max=255))}),synchronous=True)
async def send_command_to_code(config,action_id,template_arg,args):
    var=cg.new_Pvariable(action_id,template_arg);await cg.register_parented(var,config[CONF_ID])
    cg.add(var.set_address(await cg.templatable(config[CONF_ADDRESS],args,cg.uint32)))
    cg.add(var.set_command(await cg.templatable(config[CONF_COMMAND],args,cg.uint8)));return var

@automation.register_action("somfy_sniffer.send_group_command",SendGroupCommandAction,cv.Schema({
    cv.GenerateID():cv.use_id(SomfySniffer),cv.Required("group_address"):cv.templatable(cv.int_range(min=1,max=0xFFFFFF)),
    cv.Required(CONF_COMMAND):cv.templatable(cv.int_range(min=1,max=10))}),synchronous=True)
async def send_group_command_to_code(config,action_id,template_arg,args):
    var=cg.new_Pvariable(action_id,template_arg);await cg.register_parented(var,config[CONF_ID])
    cg.add(var.set_group_address(await cg.templatable(config["group_address"],args,cg.uint32)))
    cg.add(var.set_command(await cg.templatable(config[CONF_COMMAND],args,cg.uint8)));return var

@automation.register_action("somfy_sniffer.set_position",SetPositionAction,cv.Schema({
    cv.GenerateID():cv.use_id(SomfySniffer),cv.Required(CONF_ADDRESS):cv.templatable(cv.int_range(min=1,max=0xFFFFFF)),
    cv.Required("position"):cv.templatable(cv.float_range(min=0.0,max=1.0))}),synchronous=True)
async def set_position_to_code(config,action_id,template_arg,args):
    var=cg.new_Pvariable(action_id,template_arg);await cg.register_parented(var,config[CONF_ID])
    cg.add(var.set_address(await cg.templatable(config[CONF_ADDRESS],args,cg.uint32)))
    cg.add(var.set_position(await cg.templatable(config["position"],args,cg.float_)));return var

@automation.register_action("somfy_sniffer.send_favourite",SendFavouriteAction,cv.Schema({
    cv.GenerateID():cv.use_id(SomfySniffer),cv.Required(CONF_ADDRESS):cv.templatable(cv.int_range(min=1,max=0xFFFFFF))}),synchronous=True)
async def send_favourite_to_code(config,action_id,template_arg,args):
    var=cg.new_Pvariable(action_id,template_arg);await cg.register_parented(var,config[CONF_ID])
    cg.add(var.set_address(await cg.templatable(config[CONF_ADDRESS],args,cg.uint32)));return var

@automation.register_action("somfy_sniffer.set_favourite_position",SetFavouritePositionAction,cv.Schema({
    cv.GenerateID():cv.use_id(SomfySniffer),cv.Required(CONF_ADDRESS):cv.templatable(cv.int_range(min=1,max=0xFFFFFF)),
    cv.Required("position"):cv.templatable(cv.float_range(min=0.0,max=1.0))}),synchronous=True)
async def set_favourite_position_to_code(config,action_id,template_arg,args):
    var=cg.new_Pvariable(action_id,template_arg);await cg.register_parented(var,config[CONF_ID])
    cg.add(var.set_address(await cg.templatable(config[CONF_ADDRESS],args,cg.uint32)))
    cg.add(var.set_position(await cg.templatable(config["position"],args,cg.float_)));return var
