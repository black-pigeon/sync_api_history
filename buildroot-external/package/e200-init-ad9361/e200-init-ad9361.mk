################################################################################
#
# e200-init-ad9361
#
################################################################################

E200_INIT_AD9361_VERSION = 1.0
E200_INIT_AD9361_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/e200/init_ad9361_e200
E200_INIT_AD9361_SITE_METHOD = local
E200_INIT_AD9361_LICENSE = Proprietary

define E200_INIT_AD9361_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) -std=gnu11 -Wall -Wextra \
		-I$(@D)/include \
		-I$(@D)/lib/ad9361 \
		-I$(@D)/lib/linux_platform \
		-I$(@D)/lib/no_os \
		$(@D)/main.c \
		$(@D)/e200_ad9361_config.c \
		$(@D)/lib/platform/e200_ad9361_defaults.c \
		$(@D)/lib/ad9361/ad9361.c \
		$(@D)/lib/ad9361/ad9361_api.c \
		$(@D)/lib/ad9361/ad9361_conv.c \
		$(@D)/lib/ad9361/ad9361_util.c \
		$(@D)/lib/ad9361/axi_adc_core.c \
		$(@D)/lib/ad9361/axi_dac_core.c \
		$(@D)/lib/ad9361/delay.c \
		$(@D)/lib/linux_platform/linux_gpio.c \
		$(@D)/lib/no_os/no_os_gpio.c \
		$(@D)/lib/no_os/no_os_spi.c \
		$(@D)/lib/no_os/no_os_util.c \
		-o $(@D)/init_ad9361 -lm
	$(TARGET_CC) $(TARGET_CFLAGS) -std=gnu11 -Wall -Wextra \
		-I$(@D)/include \
		-I$(@D)/lib/platform \
		-I$(@D)/lib/ad9361 \
		-I$(@D)/lib/linux_platform \
		-I$(@D)/lib/no_os \
		$(@D)/e200_v25_server.c \
		$(@D)/e200_ad9361_config.c \
		$(@D)/lib/platform/axi_dma_control.c \
		$(@D)/lib/platform/axi_sdr_ctrl.c \
		$(@D)/lib/platform/e100_manager.c \
		$(@D)/lib/platform/e200_ad9361_defaults.c \
		$(@D)/lib/platform/epoll_loop.c \
		$(@D)/lib/platform/legacy_auth.c \
		$(@D)/lib/platform/md5.c \
		$(@D)/lib/platform/uoe_net_config.c \
		$(@D)/lib/chdr/seq_fifo.c \
		$(@D)/lib/ad9361/ad9361.c \
		$(@D)/lib/ad9361/ad9361_api.c \
		$(@D)/lib/ad9361/ad9361_conv.c \
		$(@D)/lib/ad9361/ad9361_util.c \
		$(@D)/lib/ad9361/axi_adc_core.c \
		$(@D)/lib/ad9361/axi_dac_core.c \
		$(@D)/lib/ad9361/delay.c \
		$(@D)/lib/linux_platform/linux_gpio.c \
		$(@D)/lib/no_os/no_os_gpio.c \
		$(@D)/lib/no_os/no_os_spi.c \
		$(@D)/lib/no_os/no_os_util.c \
		-o $(@D)/e200_v25_server -lm
	$(TARGET_CC) $(TARGET_CFLAGS) -std=gnu11 -Wall -Wextra \
		-I$(@D)/include \
		-I$(@D)/lib/platform \
		-I$(@D)/lib/ad9361 \
		-I$(@D)/lib/linux_platform \
		-I$(@D)/lib/no_os \
		$(@D)/e200_auth.c \
		$(@D)/lib/platform/axi_sdr_ctrl.c \
		$(@D)/lib/platform/legacy_auth.c \
		$(@D)/lib/platform/md5.c \
		-o $(@D)/e200_auth -lm
	$(TARGET_CC) $(TARGET_CFLAGS) -std=gnu11 -Wall -Wextra \
		-I$(@D)/include \
		$(@D)/e200_get_dna.c \
		$(@D)/lib/platform/axi_sdr_ctrl.c \
		-o $(@D)/e200_get_dna -lm
endef

define E200_INIT_AD9361_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/init_ad9361 \
		$(TARGET_DIR)/usr/sbin/init_ad9361
	$(INSTALL) -D -m 0755 $(@D)/e200_v25_server \
		$(TARGET_DIR)/usr/sbin/e200_v25_server
	$(INSTALL) -D -m 0755 $(@D)/e200_auth \
		$(TARGET_DIR)/usr/sbin/e200_auth
	$(INSTALL) -D -m 0755 $(@D)/e200_get_dna \
		$(TARGET_DIR)/usr/sbin/e200_get_dna
	$(INSTALL) -D -m 0755 $(E200_INIT_AD9361_PKGDIR)/S46init-ad9361 \
		$(TARGET_DIR)/etc/init.d/S46init-ad9361
	$(INSTALL) -D -m 0755 $(E200_INIT_AD9361_PKGDIR)/e200-status-led \
		$(TARGET_DIR)/usr/sbin/e200-status-led
endef

$(eval $(generic-package))
