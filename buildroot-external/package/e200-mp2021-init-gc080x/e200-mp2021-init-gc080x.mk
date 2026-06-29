################################################################################
#
# e200-mp2021-init-gc080x
#
################################################################################

E200_MP2021_INIT_GC080X_VERSION = 1.0
E200_MP2021_INIT_GC080X_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/e200_mp2021/init_gc080x_e200_mp2021
E200_MP2021_INIT_GC080X_SITE_METHOD = local
E200_MP2021_INIT_GC080X_LICENSE = Proprietary
E200_MP2021_INIT_GC080X_SUPPORTS_IN_SOURCE_BUILD = NO

E200_MP2021_INIT_GC080X_CONF_OPTS = \
	-DGC080X_BUILD_DDS_TONE=OFF \
	-DGC080X_BUILD_GET_DNA=ON \
	-DGC080X_BUILD_AUTH_TOOL=ON \
	-DGC080X_LINK_STATIC=OFF

define E200_MP2021_INIT_GC080X_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/buildroot-build/e200_mp2021_v25_server \
		$(TARGET_DIR)/usr/sbin/e200_mp2021_v25_server
	ln -sf e200_mp2021_v25_server \
		$(TARGET_DIR)/usr/sbin/e100_v25_server
	$(INSTALL) -D -m 0755 $(@D)/buildroot-build/e200_mp2021_get_dna \
		$(TARGET_DIR)/usr/sbin/e200_mp2021_get_dna
	$(INSTALL) -D -m 0755 $(@D)/buildroot-build/e200_mp2021_auth \
		$(TARGET_DIR)/usr/sbin/e200_mp2021_auth
endef

$(eval $(cmake-package))
