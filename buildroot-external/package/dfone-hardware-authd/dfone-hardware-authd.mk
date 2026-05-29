################################################################################
#
# dfone-hardware-authd
#
################################################################################

DFONE_HARDWARE_AUTHD_VERSION = 1.2
DFONE_HARDWARE_AUTHD_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/dfone/tools/dfone-hardware-authd
DFONE_HARDWARE_AUTHD_SITE_METHOD = local
DFONE_HARDWARE_AUTHD_LICENSE = Proprietary
DFONE_HARDWARE_AUTHD_DEPENDENCIES = openssl

define DFONE_HARDWARE_AUTHD_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) -Wall -Wextra -std=c11 \
		-I$(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/dfone/init_ad9361_dfone/include \
		-o $(@D)/dfone-hardware-authd $(@D)/dfone-hardware-authd.c \
		$(TARGET_LDFLAGS) -lcrypto
endef

define DFONE_HARDWARE_AUTHD_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/dfone-hardware-authd \
		$(TARGET_DIR)/usr/sbin/dfone-hardware-authd
	$(INSTALL) -D -m 0755 $(DFONE_HARDWARE_AUTHD_PKGDIR)/S44dfone-hardware-authd \
		$(TARGET_DIR)/etc/init.d/S44dfone-hardware-authd
endef

$(eval $(generic-package))
