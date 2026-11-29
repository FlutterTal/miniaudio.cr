require "./miniaudio/libminiaudio"

# TODO: Write documentation for `Miniaudio`
module Miniaudio
  VERSION = "0.3.0"

  # TODO: Put your code here
  def self.device_config_init
    config = uninitialized LibMiniaudio::DeviceConfig
    config.struct_size = sizeof(LibMiniaudio::DeviceConfig)
    config.listener_count = 0
    config.sample_rate = 0
    config.channels = 0
    config
  end
end
