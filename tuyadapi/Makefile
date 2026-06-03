include $(TOPDIR)/rules.mk

PKG_NAME:=tuyadapi
PKG_RELEASE:=1
PKG_VERSION:=1.0.0

include $(INCLUDE_DIR)/package.mk

define Package/tuyadapi
	CATEGORY:=Utilities
	TITLE:=VUCI integration for tuyad
	DEPENDS := tuyad 
endef

define Package/tuyadapi/description
	VUCI integration for tuyad.
endef

define Build/Compile
endef

define Package/tuyadapi/install
	$(INSTALL_DIR) $(1)/usr/lib/lua/api/services
	$(INSTALL_DIR) $(1)/usr/share/rpcd/acl.d
	$(INSTALL_DIR) $(1)/usr/share/vuci/path.d
	$(INSTALL_DATA) ./files/service.lua $(1)/usr/lib/lua/api/services/tuyad.lua
	$(INSTALL_DATA) ./files/acl.json $(1)/usr/share/rpcd/acl.d/tuyad.json
	$(INSTALL_DATA) ./files/path.json $(1)/usr/share/vuci/path.d/tuyad.json
endef

$(eval $(call BuildPackage,tuyadapi))
