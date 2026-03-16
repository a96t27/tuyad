include $(TOPDIR)/rules.mk
PKG_NAME:=libtuya
PKG_RELEASE:=1
PKG_VERSION:=1.0.0
PKG_SOURCE_PROTO:=git
PKG_SOURCE_URL := https://github.com/tuya/tuya-iot-core-sdk.git
PKG_SOURCE_VERSION:=0208badefb2003d30e70b5b875395e3187c850d9

CMAKE_BINARY_SUBDIR:=tuya-build

include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/cmake.mk


define Package/libtuya
	CATEGORY:=Tuya
	TITLE:=libtuya
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)/$(CMAKE_BINARY_SUBDIR)
	$(call Build/Prepare/Default)
endef

define Package/libtuya/description
	Tuya IoT Core SDK for Embedded C. With patches to output shared libraries. 
endef

define Build/InstallDev
	$(INSTALL_DIR) $(1)/usr/lib/ $(1)/usr/include/
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/$(CMAKE_BINARY_SUBDIR)/lib/lib{link_core,middleware_implementation,platform_port,utils_modules}.so  $(1)/usr/lib/
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/output/tuya_linksdk_c/include/{cipher_wrapper,http_client_interface,mqtt_client_interface,network_interface,storage_interface,system_interface,tuya_config_defaults,tuya_endpoint,tuyalink_core}.h $(1)/usr/include/
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/utils/{base64,cJSON,log,MultiTimer,tuya_cloud_types,tuya_error_code,tuya_log}.h $(1)/usr/include/
endef

define Build/Install
endef

define Package/libtuya/install
	$(INSTALL_DIR) $(1)/usr/lib/
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/$(CMAKE_BINARY_SUBDIR)/lib/lib{link_core,middleware_implementation,platform_port,utils_modules}.so  $(1)/usr/lib/
endef

$(eval $(call BuildPackage,libtuya))
