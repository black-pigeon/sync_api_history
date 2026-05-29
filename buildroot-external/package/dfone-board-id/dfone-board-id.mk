################################################################################
#
# dfone-board-id
#
################################################################################

DFONE_BOARD_ID_VERSION = 1.2
DFONE_BOARD_ID_SITE = $(BR2_EXTERNAL_MPSOC_IMAGE_BUILDER_PATH)/../board/dfone/tools/dfone-board-id
DFONE_BOARD_ID_SITE_METHOD = local
DFONE_BOARD_ID_LICENSE = Proprietary
DFONE_BOARD_ID_DEPENDENCIES = openssl

define DFONE_BOARD_ID_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) -Wall -Wextra -std=c11 \
		-o $(@D)/dfone-board-id $(@D)/dfone-board-id.c \
		$(TARGET_LDFLAGS) -lcrypto
endef

define DFONE_BOARD_ID_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/dfone-board-id \
		$(TARGET_DIR)/usr/sbin/dfone-board-id
endef

$(eval $(generic-package))
