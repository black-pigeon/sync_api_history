################################################################################
#
# e206-waterfall-web
#
################################################################################

E206_WATERFALL_WEB_VERSION = 0.1.0
E206_WATERFALL_WEB_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../host_app/e200/waterfall_web
E206_WATERFALL_WEB_SITE_METHOD = local
E206_WATERFALL_WEB_LICENSE = Proprietary
E206_WATERFALL_WEB_SUPPORTS_IN_SOURCE_BUILD = NO
E206_WATERFALL_WEB_DEPENDENCIES = e206-embedded-iqtaxi fftw-single host-pkgconf

E206_WATERFALL_WEB_CONF_OPTS = \
	-DWATERFALL_WEB_TARGET=e206_waterfall_web \
	-DWATERFALL_WEB_INSTALL_DIR=e206-waterfall-web \
	-DWATERFALL_WEB_BOARD_NAME=E206 \
	-DWATERFALL_WEB_SOURCE_NAME=e206-iqtaxi-dma

define E206_WATERFALL_WEB_INSTALL_INIT_SYSV
	$(INSTALL) -D -m 0755 $(E206_WATERFALL_WEB_PKGDIR)/S70e206-waterfall-web \
		$(TARGET_DIR)/etc/init.d/S70e206-waterfall-web
	$(INSTALL) -D -m 0644 $(E206_WATERFALL_WEB_PKGDIR)/e206-waterfall-web.default \
		$(TARGET_DIR)/etc/default/e206-waterfall-web
endef

$(eval $(cmake-package))
