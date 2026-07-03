################################################################################
#
# e200-waterfall-web
#
################################################################################

E200_WATERFALL_WEB_VERSION = 0.1.0
E200_WATERFALL_WEB_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../host_app/e200/waterfall_web
E200_WATERFALL_WEB_SITE_METHOD = local
E200_WATERFALL_WEB_LICENSE = Proprietary
E200_WATERFALL_WEB_SUPPORTS_IN_SOURCE_BUILD = NO
E200_WATERFALL_WEB_DEPENDENCIES = e200-embedded-iqtaxi fftw-single host-pkgconf

define E200_WATERFALL_WEB_INSTALL_INIT_SYSV
	$(INSTALL) -D -m 0755 $(E200_WATERFALL_WEB_PKGDIR)/S70e200-waterfall-web \
		$(TARGET_DIR)/etc/init.d/S70e200-waterfall-web
	$(INSTALL) -D -m 0644 $(E200_WATERFALL_WEB_PKGDIR)/e200-waterfall-web.default \
		$(TARGET_DIR)/etc/default/e200-waterfall-web
endef

$(eval $(cmake-package))
