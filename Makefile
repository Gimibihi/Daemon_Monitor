include $(TOPDIR)/rules.mk

PKG_NAME:=tuyad
PKG_RELEASE:=1
PKG_VERSION:=1.1.05

PKG_BUILD_DIR := $(BUILD_DIR)/$(PKG_NAME)

include $(INCLUDE_DIR)/package.mk

PKG_BUILD_DEPENDS=argp-standalone

define Package/tuyad
	CATEGORY:=Base system
	TITLE:=tuyad
	DEPENDS:=+libtuya +libubus +libubox +libblobmsg-json +libuci
endef

define Package/tuyad/description
	App package for monotoring and sending device data
endef

define Package/tuyad/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/tuyad $(1)/usr/bin
	$(INSTALL_BIN) ./files/daemon.init $(1)/etc/init.d/tuyad
	$(INSTALL_CONF) ./files/daemon.config $(1)/etc/config/tuyad

endef

$(eval $(call BuildPackage,tuyad))