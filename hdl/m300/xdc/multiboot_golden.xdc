# M300 single boot image at Flash address 0.  Do not set NEXT_CONFIG_ADDR or
# NEXT_CONFIG_REBOOT here: this image must remain active after configuration.

set_property BITSTREAM.CONFIG.CONFIGRATE 50 [current_design]
set_property BITSTREAM.CONFIG.SPI_BUSWIDTH 4 [current_design]
set_property BITSTREAM.GENERAL.COMPRESS TRUE [current_design]
set_property BITSTREAM.CONFIG.CONFIGFALLBACK ENABLE [current_design]
