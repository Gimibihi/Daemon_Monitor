include $(TOPDIR)/rules.mk

PKG_NAME:=Daemon-Monitor
PKG_RELEASE:=1
PKG_VERSION:=1.0.0

PKG_BUILD_DIR := $(BUILD_DIR)/$(PKG_NAME)

include $(INCLUDE_DIR)/package.mk

define Package/Daemon-Monitor
	CATEGORY:=Base system
	TITLE:=Daemon-Monitor
	DEPENDS:=+libtuya +libm
endef

define Package/Daemon-Monitor/description
	App package for monotoring and sending device data
endef

define Build/Compile
	$(MAKE) -C $(PKG_BUILD_DIR)/daemonMonitor \
		CC="$(TARGET_CC)" \
		CFLAGS="$(TARGET_CFLAGS)" \
		LDFLAGS="$(TARGET_LDFLAGS)"
endef

define Package/Daemon-Monitor/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/daemonMonitor/Daemon-Monitor $(1)/usr/bin
endef

$(eval $(call BuildPackage,Daemon-Monitor))