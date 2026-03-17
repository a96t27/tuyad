include $(TOPDIR)/rules.mk

PKG_NAME:=tuyad
PKG_RELEASE:=1
PKG_VERSION:=1.0.0

include $(INCLUDE_DIR)/package.mk

define Package/tuyad
	CATEGORY:=Tuya
	TITLE:=tuyad
	DEPENDS := libtuya libubus libubox libblobmsg-json 
endef

define Package/tuyad/description
	Daemon that communicates with tuya cloud
endef

define Package/tuyad/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/bin/tuyad $(1)/usr/bin
	$(INSTALL_BIN) ./files/tuyad.init $(1)/etc/init.d/tuyad
	$(INSTALL_CONF) ./files/tuyad.config $(1)/etc/config/tuyad
	$(INSTALL_DIR) $(1)/usr/lib/lua/api/services
	$(INSTALL_DIR) $(1)/usr/share/rpcd/acl.d
	$(INSTALL_DIR) $(1)/usr/share/vuci/path.d
	$(INSTALL_DATA) ./files/service.lua $(1)/usr/lib/lua/api/services/tuyad.lua
	$(INSTALL_DATA) ./files/acl.json $(1)/usr/share/rpcd/acl.d/tuyad.json
	$(INSTALL_DATA) ./files/path.json $(1)/usr/share/vuci/path.d/tuyad.json
endef

$(eval $(call BuildPackage,tuyad))
