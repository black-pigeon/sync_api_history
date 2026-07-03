################################################################################
#
# e206-embedded-iqtaxi
#
################################################################################

E206_EMBEDDED_IQTAXI_VERSION = 0.1.0
E206_EMBEDDED_IQTAXI_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../host_app/e200/embedded_iqtaxi
E206_EMBEDDED_IQTAXI_SITE_METHOD = local
E206_EMBEDDED_IQTAXI_INSTALL_STAGING = YES
E206_EMBEDDED_IQTAXI_LICENSE = Proprietary
E206_EMBEDDED_IQTAXI_SUPPORTS_IN_SOURCE_BUILD = NO

E206_EMBEDDED_IQTAXI_CONF_OPTS = \
	-DEMBEDDED_IQTAXI_BOARD_INCLUDE=$(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/e206/init_gc080x_e206/include \
	-DEMBEDDED_IQTAXI_BOARD_EXTRA_INCLUDES=$(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/e206/init_gc080x_e206/business/chdr

$(eval $(cmake-package))
