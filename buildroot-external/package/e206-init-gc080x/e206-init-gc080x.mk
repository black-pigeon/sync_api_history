################################################################################
#
# e206-init-gc080x
#
################################################################################

E206_INIT_GC080X_VERSION = 1.0
E206_INIT_GC080X_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/e206/init_gc080x_e206
E206_INIT_GC080X_SITE_METHOD = local
E206_INIT_GC080X_LICENSE = Proprietary
E206_INIT_GC080X_SUPPORTS_IN_SOURCE_BUILD = NO

E206_INIT_GC080X_CONF_OPTS = \
	-DGC080X_BUILD_DDS_TONE=OFF \
	-DGC080X_BUILD_GET_DNA=ON \
	-DGC080X_BUILD_AUTH_TOOL=ON \
	-DGC080X_LINK_STATIC=OFF

define E206_INIT_GC080X_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/buildroot-build/e206_v25_server \
		$(TARGET_DIR)/usr/sbin/e206_v25_server
	$(INSTALL) -D -m 0755 $(@D)/buildroot-build/e206_get_dna \
		$(TARGET_DIR)/usr/sbin/e206_get_dna
	$(INSTALL) -D -m 0755 $(@D)/buildroot-build/e206_auth \
		$(TARGET_DIR)/usr/sbin/e206_auth
	$(INSTALL) -D -m 0755 $(E206_INIT_GC080X_PKGDIR)/S46init-mp2021 \
		$(TARGET_DIR)/etc/init.d/S46init-mp2021
	$(INSTALL) -D -m 0755 $(E206_INIT_GC080X_PKGDIR)/e206-status-led \
		$(TARGET_DIR)/usr/sbin/e206-status-led
endef

$(eval $(cmake-package))
