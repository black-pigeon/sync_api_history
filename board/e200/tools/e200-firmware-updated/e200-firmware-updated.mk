################################################################################
#
# e200-firmware-updated
#
################################################################################

E200_FIRMWARE_UPDATED_VERSION = 1.0
E200_FIRMWARE_UPDATED_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/e200/tools/e200-firmware-updated
E200_FIRMWARE_UPDATED_SITE_METHOD = local
E200_FIRMWARE_UPDATED_LICENSE = Proprietary

define E200_FIRMWARE_UPDATED_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) -Wall -Wextra -std=c11 \
		-o $(@D)/e200-firmware-updated $(@D)/e200-firmware-updated.c \
		$(TARGET_LDFLAGS)
endef

define E200_FIRMWARE_UPDATED_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/e200-firmware-updated \
		$(TARGET_DIR)/usr/sbin/e200-firmware-updated
	$(INSTALL) -D -m 0755 $(E200_FIRMWARE_UPDATED_PKGDIR)/e200-fw-update \
		$(TARGET_DIR)/usr/sbin/e200-fw-update
	$(INSTALL) -D -m 0755 $(E200_FIRMWARE_UPDATED_PKGDIR)/S45e200-firmware-updated \
		$(TARGET_DIR)/etc/init.d/S45e200-firmware-updated
endef

$(eval $(generic-package))
