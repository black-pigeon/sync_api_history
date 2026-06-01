################################################################################
#
# dfone-init-ad9361
#
################################################################################

DFONE_INIT_AD9361_VERSION = 1.0
DFONE_INIT_AD9361_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/dfone/prebuilt/init_ad9361
DFONE_INIT_AD9361_SITE_METHOD = local
DFONE_INIT_AD9361_LICENSE = Proprietary
DFONE_INIT_AD9361_DEPENDENCIES = openssl

define DFONE_INIT_AD9361_BUILD_CMDS
	test -s $(@D)/init_ad9361
endef

define DFONE_INIT_AD9361_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/init_ad9361 \
		$(TARGET_DIR)/usr/sbin/init_ad9361
	$(INSTALL) -D -m 0755 $(DFONE_INIT_AD9361_PKGDIR)/S46init-ad9361 \
		$(TARGET_DIR)/etc/init.d/S46init-ad9361
endef

$(eval $(generic-package))
