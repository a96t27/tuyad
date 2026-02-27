include $(TOPDIR)/rules.mk

PKG_NAME:=libtuya
PKG_RELEASE:=1
PKG_VERSION:=1.0.0
PKG_SOURCE_PROTO:=git
PKG_SOURCE_URL := https://github.com/tuya/tuya-iot-core-sdk.git
PKG_SOURCE_VERSION:=0208badefb2003d30e70b5b875395e3187c850d9

INC_DIRS := output/tuya_linksdk_c/include/ utils/ #libraries/coreJSON/source/include  include #libraries/coreHTTP/source/include libraries/coreMQTT/source/include libraries/mbedtls/include

include $(INCLUDE_DIR)/package.mk

define Package/libtuya
	CATEGORY:=Tuya
	TITLE:=libtuya
endef

define Package/libtuya/description
	Tuya IoT Core SDK for Embedded C. With patches to output shared libraries. 
endef

define Build/InstallDev
	$(INSTALL_DIR) $(1)/usr/lib/ $(1)/usr/include/
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/build/lib/lib{link_core,middleware_implementation,platform_port,utils_modules}.so  $(1)/usr/lib/
	$(INSTALL_DATA) $(foreach inc,$(addprefix $(PKG_BUILD_DIR)/,$(INC_DIRS)),`find $(inc)/ -name '*.h' -printf ' %p '`) $(1)/usr/include/
endef

define Package/libtuya/install
	$(INSTALL_DIR) $(1)/usr/lib/
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/build/lib/lib{link_core,middleware_implementation,platform_port,utils_modules}.so  $(1)/usr/lib/
endef

$(eval $(call BuildPackage,libtuya))