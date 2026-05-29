################################################################################
#
# dfone-init-ad9361
#
################################################################################

DFONE_INIT_AD9361_VERSION = 1.0
DFONE_INIT_AD9361_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/dfone/init_ad9361_dfone
DFONE_INIT_AD9361_SITE_METHOD = local
DFONE_INIT_AD9361_LICENSE = Proprietary
DFONE_INIT_AD9361_DEPENDENCIES = openssl

DFONE_INIT_AD9361_CONF_OPTS = \
	-DDFONE_BUILDROOT_HOST=$(HOST_DIR)

define DFONE_INIT_AD9361_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/init_ad9361 \
		$(TARGET_DIR)/usr/sbin/init_ad9361
endef

$(eval $(cmake-package))
