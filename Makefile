include $(TOPDIR)/rules.mk

PKG_NAME:=daemon_monitor
PKG_RELEASE:=1
PKG_VERSION:=1.0.140

PKG_BUILD_DIR := $(BUILD_DIR)/$(PKG_NAME)

include $(INCLUDE_DIR)/package.mk

PKG_BUILD_DEPENDS=argp-standalone

define Package/daemon_monitor
	CATEGORY:=Base system
	TITLE:=daemon_monitor
	DEPENDS:=+libtuya +libubus +libubox +libblobmsg-json
endef

define Package/daemon_monitor/description
	App package for monotoring and sending device data
endef

define Package/daemon_monitor/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/daemon_monitor $(1)/usr/bin
endef

$(eval $(call BuildPackage,daemon_monitor))