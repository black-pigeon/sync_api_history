################################################################################
#
# e206-firmware-updated
#
################################################################################

E206_FIRMWARE_UPDATED_VERSION = 1.0
E206_FIRMWARE_UPDATED_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/e206/tools/e206-firmware-updated
E206_FIRMWARE_UPDATED_SITE_METHOD = local
E206_FIRMWARE_UPDATED_LICENSE = Proprietary

define E206_FIRMWARE_UPDATED_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) -Wall -Wextra -std=c11 \
		-o $(@D)/e206-firmware-updated $(@D)/e206-firmware-updated.c \
		$(TARGET_LDFLAGS)
endef

define E206_FIRMWARE_UPDATED_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/e206-firmware-updated \
		$(TARGET_DIR)/usr/sbin/e206-firmware-updated
	$(INSTALL) -D -m 0755 $(E206_FIRMWARE_UPDATED_PKGDIR)/e206-fw-update \
		$(TARGET_DIR)/usr/sbin/e206-fw-update
	$(INSTALL) -D -m 0755 $(E206_FIRMWARE_UPDATED_PKGDIR)/S45e206-firmware-updated \
		$(TARGET_DIR)/etc/init.d/S45e206-firmware-updated
endef

$(eval $(generic-package))
