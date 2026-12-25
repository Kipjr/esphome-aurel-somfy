import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import cover
from esphome.const import CONF_ID
from . import somfy_ns, SomfySniffer

SomfyCover = somfy_ns.class_("SomfyCover", cover.Cover, cg.PollingComponent)
CONF_SOMFY_ID = "somfy_id"
CONF_ADDRESS = "address"

CONFIG_SCHEMA = cover.cover_schema(SomfyCover).extend({
    cv.Required(CONF_SOMFY_ID): cv.use_id(SomfySniffer),
    cv.Required(CONF_ADDRESS): cv.int_range(min=1, max=0xFFFFFF),
}).extend(cv.polling_component_schema("1s"))

async def to_code(config):
    cg.add_global(cg.RawStatement('#include "esphome/components/somfy_sniffer/cover.h"'))
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await cover.register_cover(var, config)
    parent = await cg.get_variable(config[CONF_SOMFY_ID])
    cg.add(var.set_parent(parent))
    cg.add(var.set_address(config[CONF_ADDRESS]))
