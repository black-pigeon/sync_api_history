################################################################################
#
# dfone-firmware-updated
#
################################################################################

DFONE_FIRMWARE_UPDATED_VERSION = 1.1
DFONE_FIRMWARE_UPDATED_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/dfone/tools/dfone-firmware-updated
DFONE_FIRMWARE_UPDATED_SITE_METHOD = local
DFONE_FIRMWARE_UPDATED_LICENSE = Proprietary
DFONE_FIRMWARE_UPDATED_DEPENDENCIES = dfone-board-id

define DFONE_FIRMWARE_UPDATED_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) -Wall -Wextra -std=c11 \
		-o $(@D)/dfone-firmware-updated $(@D)/dfone-firmware-updated.c \
		$(TARGET_LDFLAGS)
endef

define DFONE_FIRMWARE_UPDATED_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/dfone-firmware-updated \
		$(TARGET_DIR)/usr/sbin/dfone-firmware-updated
	$(INSTALL) -D -m 0755 $(DFONE_FIRMWARE_UPDATED_PKGDIR)/S45dfone-firmware-updated \
		$(TARGET_DIR)/etc/init.d/S45dfone-firmware-updated
endef

$(eval $(generic-package))
