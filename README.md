# tuyad

OpenWrt feed for Tuya IoT integration.

This feed provides OpenWrt packages for integrating devices with Tuya Cloud.

## Packages

### libtuya

Tuya IoT Core SDK shared libraries built for OpenWrt.

### tuyad

Daemon that communicates with Tuya Cloud and provides UBUS integration.

### tuyadapi

RPCD/Lua API layer (LuCI/VUCI integration) for `tuyad`.

## Dependencies

### libtuya

- None (builds from external SDK source)

### tuyad

- cJSON
- libtuya
- libubus
- libubox
- libblobmsg-json

### tuyadapi

- tuyad

## Installation

Add feed:

```text
src-git tuyad https://github.com/a96t27/tuyad.git
```

Update and install:

```bash
./scripts/feeds update tuyad
./scripts/feeds install -a -p tuyad
```

## Configuration (menuconfig)

Run configuration menu:

```bash
make menuconfig
```

Then locate packages:

### libtuya

```
Libraries  --->
    <*> libtuya
```

### tuyad

```
Network  --->
    <*> tuyad
```

### tuyadapi

```
Utilities  --->
    <*> tuyadapi
```

After selecting packages:

- Save configuration
- Exit menuconfig

## Build

Build individual packages:

```bash
make package/libtuya/compile V=s
make package/tuyad/compile V=s
make package/tuyadapi/compile V=s
```

Or build full firmware:

```bash
make -j$(nproc)
```

## Installing produced .ipk packages

After building, the generated `.ipk` packages will be located in:

```text
bin/packages/<arch>/tuyad/
bin/packages/<arch>/base/
```

Example:

```text
bin/packages/aarch64_cortex-a53/tuyad/
```

### Find generated packages

```bash
find bin/packages -name "*.ipk"
```

## Installing on a running OpenWrt device

Copy packages to the router:

```bash
# Replace <DEVICE_IP> with your OpenWrt device IP
scp bin/packages/*/tuyad/*.ipk root@<DEVICE_IP>:/tmp/
```

Install with opkg:

```bash
opkg install /tmp/libtuya_*.ipk
opkg install /tmp/tuyad_*.ipk
opkg install /tmp/tuyadapi_*.ipk
```

If dependencies are missing:

```bash
opkg install /tmp/*.ipk --force-depends
```

## Verify installation

```bash
opkg list-installed | grep tuyad
```

## Tuya Cloud Setup

Create an account or log in to an existing one on Tuya Cloud.

Create device following [official tuya documentation](https://developer.tuya.com/en/docs/iot/create-product?id=K914jp1ijtsfe). At product creation step make sure to choose those parameters:

- Category: custom category.
- Smart mode: TuyaLink
- Device type: Common Device
- Data Protocol: Tuya Standard Protocol
- Protocol Ethernet

After product creation add following [Custom functions](https://developer.tuya.com/en/docs/iot/define-product-features?id=K97vug7wgxpoq):

### Telemetry

|     Parameter      |             Value              |
| :----------------: | :----------------------------: |
|   Function Name    |           Telemetry            |
|     Identifier     |           telemetry            |
|   Function Type    |            Property            |
|     Data type      |             struct             |
|  Data Definition   | See _telemetry datatype_ table |
| Data Transfer Type |          Report Only           |

#### Telemetry datatype

|    Field     |   Parameter    |    Value     |
| :----------: | :------------: | :----------: |
|  cpu_usage   | Parameter Name |  cpu_usage   |
|              |   Identifier   |  cpu_usage   |
|              |   Data type    |    String    |
|              | Maximum Length |   32 Byte    |
| free_memory  | Parameter Name | free_memory  |
|              |   Identifier   | free_memory  |
|              |   Data type    |    String    |
|              | Maximum Length |   32 Byte    |
| total_memory | Parameter Name | total_memory |
|              |   Identifier   | total_memory |
|              |   Data type    |    String    |
|              | Maximum Length |   32 Byte    |
|    uptime    | Parameter Name |    uptime    |
|              |   Identifier   |    uptime    |
|              |   Data type    |    String    |
|              | Maximum Length |   32 Byte    |

### Network interfaces

|     Parameter      |       Value        |
| :----------------: | :----------------: |
|   Function Name    | Network interfaces |
|     Identifier     | network_interfaces |
|   Function Type    |      Property      |
|     Data type      |       Array        |
|    Element Type    |       String       |
|  Maximum Elements  |        512         |
| Data Transfer Type |    Report Only     |

### Save msg

|     Parameter     |                 Value                 |
| :---------------: | :-----------------------------------: |
|   Function Name   |               Save msg                |
|    Identifier     |               save_msg                |
|   Function Type   |                Action                 |
| Input Parameters  | See _Save msg Input parameters_ table |
| Output Parameters |                 None                  |

#### Input parameters

| Input parameter |   Parameter    |  Value  |
| :-------------: | :------------: | :-----: |
|    cpu_usage    | Parameter Name |   txt   |
|                 |   Identifier   |   txt   |
|                 |   Data type    | String  |
|                 | Maximum Length | 64 Byte |

### Success

|     Parameter      |    Value    |
| :----------------: | :---------: |
|   Function Name    |   Success   |
|     Identifier     |   success   |
|   Function Type    |  Property   |
|     Data Type      |    Bool     |
| Data Transfer Type | Report Only |

### Message

|     Parameter      |    Value    |
| :----------------: | :---------: |
|   Function Name    |   Message   |
|     Identifier     |     msg     |
|   Function Type    |   String    |
|   Maximum Length   |  1024 byte  |
| Data Transfer Type | Report Only |

## Tuya Cloud Device Setup

Follow [official instruction](https://developer.tuya.com/en/docs/iot/link-sdk?id=Kaiuyfihfgkr5) to get license, create and activate device. Product Id, Device Id and Device Secret are needed for later configuration.

## Configuration

File: `/etc/config/tuyad`

Example:

```uci
config tuyad 'tuyad_pr'
	option enable '0'
	option product_id ''
	option device_id ''
	option device_secret ''
```

## Service

```bash
/etc/init.d/tuyad enable
/etc/init.d/tuyad start
/etc/init.d/tuyad stop
/etc/init.d/tuyad restart
```
