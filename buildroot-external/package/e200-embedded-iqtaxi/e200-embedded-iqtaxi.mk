################################################################################
#
# e200-embedded-iqtaxi
#
################################################################################

E200_EMBEDDED_IQTAXI_VERSION = 0.1.0
E200_EMBEDDED_IQTAXI_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../host_app/e200/embedded_iqtaxi
E200_EMBEDDED_IQTAXI_SITE_METHOD = local
E200_EMBEDDED_IQTAXI_INSTALL_STAGING = YES
E200_EMBEDDED_IQTAXI_LICENSE = Proprietary
E200_EMBEDDED_IQTAXI_SUPPORTS_IN_SOURCE_BUILD = NO

E200_EMBEDDED_IQTAXI_CONF_OPTS = \
	-DEMBEDDED_IQTAXI_BOARD_INCLUDE=$(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/e200/init_ad9361_e200/include \
	-DEMBEDDED_IQTAXI_BOARD_EXTRA_INCLUDES=$(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/e200/init_ad9361_e200/business/chdr

$(eval $(cmake-package))
