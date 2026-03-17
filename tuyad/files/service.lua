local ConfigService = require("api/ConfigService")

local tuyaService = ConfigService:new({
        -- delete = false,      
})

local configTuyad = tuyaService:section(
        "tuyad",
        "tuyad"
)
configTuyad:make_primary()
configTuyad.default_options.id.maxlength = 8

function configTuyad:create_defaults(sid)
	return {
		enable = true,
	}
end

local optEnable = configTuyad:option("enable")

function optEnable:validate(value)
        return self.dt:is_bool(value)
end
function optEnable:set(value)
        return self:table_set(self.config, self.sid, "enable", value)
end

function optEnable:get()
        return self:table_get(self.config, self.sid, "enable")
end

local maxParamLength = 50

local optDeviceID = configTuyad:option("device_id")

optDeviceID.maxlength = maxParamLength

function optDeviceID:set(value)
        return self:table_set(self.config, self.sid, "device_id", value)
end

function optDeviceID:get()
        return self:table_get(self.config, self.sid, "device_id")
end

local optProductID = configTuyad:option("product_id")


optProductID.maxlength = maxParamLength

function optProductID:set(value)
        return self:table_set(self.config, self.sid, "product_id", value)
end

function optProductID:get()
        return self:table_get(self.config, self.sid, "product_id")
end

local optDeviceSecret = configTuyad:option("device_secret")


optDeviceSecret.maxlength = maxParamLength

function optDeviceSecret:set(value)
        return self:table_set(self.config, self.sid, "device_secret", value)
end

function optDeviceSecret:get()
        return self:table_get(self.config, self.sid, "device_secret")
end

return tuyaService