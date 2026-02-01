import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import uart
from esphome.const import (
    CONF_ID,
    CONF_UART_ID,
    CONF_DISTANCE,
    CONF_ENERGY,
)

# 注册组件命名空间，与C++头文件严格一致
ld2410_simple_ns = cg.esphome_ns.namespace("ld2410_simple")
LD2410SimpleComponent = ld2410_simple_ns.class_(
    "LD2410SimpleComponent", cg.Component, uart.UARTDevice
)

# 自定义配置键（用于YAML中绑定传感器ID）
CONF_PRESENCE = "presence"
CONF_STATIC = "static_target"
CONF_DYNAMIC = "dynamic_target"

# 组件配置Schema：仅绑定UART + 传感器ID引用（ESPHome 2025+ 官方规范）
CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(LD2410SimpleComponent),
            cv.GenerateID(CONF_UART_ID): cv.use_id(uart.UARTComponent),
            # 引用YAML中定义的传感器ID（仅关联，不创建）
            cv.Required(CONF_DISTANCE): cv.use_id(cg.esphome_ns.class_("sensor::Sensor")),
            cv.Required(CONF_ENERGY): cv.use_id(cg.esphome_ns.class_("sensor::Sensor")),
            cv.Required(CONF_PRESENCE): cv.use_id(cg.esphome_ns.class_("binary_sensor::BinarySensor")),
            cv.Required(CONF_STATIC): cv.use_id(cg.esphome_ns.class_("binary_sensor::BinarySensor")),
            cv.Required(CONF_DYNAMIC): cv.use_id(cg.esphome_ns.class_("binary_sensor::BinarySensor")),
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(uart.UART_DEVICE_SCHEMA)
)

# 代码生成逻辑：仅绑定传感器ID到C++组件，无任何创建逻辑
async def to_code(config):
    # 获取UART组件
    uart_component = await cg.get_variable(config[CONF_UART_ID])
    
    # 初始化主组件并注册（传递UART组件给构造函数）
    var = cg.new_Pvariable(config[CONF_ID], uart_component)
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)

    # 从YAML中获取传感器ID，绑定到C++组件的对应方法
    distance_sensor = await cg.get_variable(config[CONF_DISTANCE])
    cg.add(var.set_distance_sensor(distance_sensor))

    energy_sensor = await cg.get_variable(config[CONF_ENERGY])
    cg.add(var.set_energy_sensor(energy_sensor))

    presence_sensor = await cg.get_variable(config[CONF_PRESENCE])
    cg.add(var.set_presence_sensor(presence_sensor))

    static_sensor = await cg.get_variable(config[CONF_STATIC])
    cg.add(var.set_static_sensor(static_sensor))

    dynamic_sensor = await cg.get_variable(config[CONF_DYNAMIC])
    cg.add(var.set_dynamic_sensor(dynamic_sensor))