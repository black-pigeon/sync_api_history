################################################################################
#
# dfone-status-led
#
################################################################################

DFONE_STATUS_LED_VERSION = 1.0
DFONE_STATUS_LED_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/dfone/tools/dfone-status-led
DFONE_STATUS_LED_SITE_METHOD = local
DFONE_STATUS_LED_LICENSE = Proprietary

define DFONE_STATUS_LED_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) -Wall -Wextra -std=c11 \
		-o $(@D)/dfone-status-led $(@D)/dfone-status-led.c \
		$(TARGET_LDFLAGS)
endef

define DFONE_STATUS_LED_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/dfone-status-led \
		$(TARGET_DIR)/usr/sbin/dfone-status-led
	$(INSTALL) -D -m 0755 $(DFONE_STATUS_LED_PKGDIR)/S10dfone-status-led \
		$(TARGET_DIR)/etc/init.d/S10dfone-status-led
endef

$(eval $(generic-package))
